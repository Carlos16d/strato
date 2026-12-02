// SPDX-License-Identifier: MPL-2.0
// Copyright © 2020 Skyline Team and Contributors (https://github.com/skyline-emu/)

#include <dirent.h>
#include <sys/stat.h>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <vector>

#include <crypto/key_store.h>
#include <crypto/aes_cipher.h>
#include <loader/loader.h>

#include "registered_cache.h"
#include "os_filesystem.h"
#include "partition_filesystem.h"
#include "rom_filesystem.h"
#include "ticket.h"
#include "nca.h"
#include "nacp.h"

namespace skyline::vfs {
    namespace {
        constexpr const char *RegisteredSubpath{"switch/nand/system/Contents/registered/"};
        constexpr u64 UpdateTitleFlag{0x800};

        std::string RegisteredPath(const std::string &publicAppFilesPath) {
            return publicAppFilesPath + RegisteredSubpath;
        }

        std::shared_ptr<crypto::KeyStore> MakeKeyStore(const std::string &privateAppFilesPath) {
            return std::make_shared<crypto::KeyStore>(privateAppFilesPath + "keys/");
        }

        std::vector<std::string> ListFilesByExt(const std::string &dir, const std::string &ext) {
            std::vector<std::string> out;
            DIR *d{opendir(dir.c_str())};
            if (!d) return out;
            std::string suffix{"." + ext};
            struct dirent *e;
            while ((e = readdir(d))) {
                std::string name{e->d_name};
                if (name.size() > suffix.size() &&
                    name.substr(name.size() - suffix.size()) == suffix)
                    out.push_back(name);
            }
            closedir(d);
            return out;
        }

        void WriteFile(const std::string &path, const std::shared_ptr<Backing> &src) {
            std::ofstream out(path, std::ios::binary | std::ios::trunc);
            if (!out) return;
            std::vector<u8> buf(src->size);
            src->Read(span(buf), 0);
            out.write(reinterpret_cast<const char *>(buf.data()),
                      static_cast<std::streamsize>(buf.size()));
        }

        bool TryDecryptHeader(const std::shared_ptr<crypto::KeyStore> &keyStore, std::vector<u8> &hdr) {
            if (!keyStore->headerKey)
                return false;
            try {
                crypto::AesCipher cipher(*keyStore->headerKey, MBEDTLS_CIPHER_AES_128_XTS);
                cipher.XtsDecrypt(span(hdr), 0, 0x200);
            } catch (...) {
                return false;
            }
            return *reinterpret_cast<u32 *>(hdr.data() + 0x200) == util::MakeMagic<u32>("NCA3");
        }
    }

    void RegisteredCache::LoadTickets(const std::string &publicAppFilesPath,
                                      const std::shared_ptr<crypto::KeyStore> &keyStore) {
        auto dir{RegisteredPath(publicAppFilesPath)};
        auto regFs{std::make_shared<OsFileSystem>(dir)};
        for (const auto &name : ListFilesByExt(dir, "tik")) {
            try {
                auto tik{regFs->OpenFile(name)};
                if (!tik) continue;
                Ticket t{tik};
                auto tk{span(t.titleKeyBlock).subspan(0, 16).as<crypto::KeyStore::Key128>()};
                keyStore->PopulateTitleKey(t.rightsId, tk);
                LOGI("RegisteredCache: loaded ticket {}", name);
            } catch (...) {}
        }
    }

    int RegisteredCache::InstallNsp(const std::string &publicAppFilesPath,
                                    const std::string &privateAppFilesPath,
                                    std::shared_ptr<Backing> nspBacking) {
        try {
            auto nsp{std::make_shared<PartitionFileSystem>(nspBacking)};
            auto root{nsp->OpenDirectory("", {false, true})};
            if (!root) return -1;

            auto regDir{RegisteredPath(publicAppFilesPath)};
            std::filesystem::create_directories(regDir);

            int count{};

            // Save .tik files first (title keys for the NCAs in this NSP)
            for (const auto &entry : root->Read()) {
                auto dot{entry.name.find_last_of('.')};
                if (dot == std::string::npos || entry.name.substr(dot + 1) != "tik") continue;
                try {
                    auto src{nsp->OpenFile(entry.name)};
                    if (!src) continue;
                    WriteFile(regDir + entry.name, src);
                    LOGI("RegisteredCache: saved ticket {}", entry.name);
                } catch (...) {}
            }

            // Save .nca files
            for (const auto &entry : root->Read()) {
                auto dot{entry.name.find_last_of('.')};
                if (dot == std::string::npos || entry.name.substr(dot + 1) != "nca") continue;
                try {
                    auto src{nsp->OpenFile(entry.name)};
                    if (!src) continue;
                    WriteFile(regDir + entry.name, src);
                    count++;
                    LOGI("RegisteredCache: extracted {} ({} bytes)", entry.name, src->size);
                } catch (const std::exception &e) {
                    LOGW("RegisteredCache: skipped {}: {}", entry.name, e.what());
                }
            }
            return count;
        } catch (const std::exception &e) {
            LOGE("RegisteredCache::InstallNsp failed: {}", e.what());
            return -1;
        }
    }

    std::shared_ptr<Backing> RegisteredCache::FindNca(const std::string &publicAppFilesPath,
                                                      const std::string &privateAppFilesPath,
                                                      u64 programId,
                                                      NcaContentType type) {
        auto dir{RegisteredPath(publicAppFilesPath)};
        auto files{ListFilesByExt(dir, "nca")};
        if (files.empty()) return nullptr;

        auto keyStore{MakeKeyStore(privateAppFilesPath)};

        auto regFs{std::make_shared<OsFileSystem>(dir)};

        for (const auto &name : files) {
            std::shared_ptr<Backing> backing;
            try {
                backing = regFs->OpenFile(name);
            } catch (...) { continue; }
            if (!backing) continue;

            // Read raw NCA header (0xC00 bytes) — do NOT construct NCA, to avoid exception path
            std::vector<u8> hdr(0xC00);
            try {
                backing->Read(span(hdr), 0);
            } catch (...) { continue; }

            u32 magic{*reinterpret_cast<u32 *>(hdr.data() + 0x200)};
            if (magic != util::MakeMagic<u32>("NCA3")) {
                if (!TryDecryptHeader(keyStore, hdr))
                    continue;
            }

            u8 ncaContentType{hdr[0x205]};
            u64 ncaProgramId{*reinterpret_cast<u64 *>(hdr.data() + 0x210)};
            LOGI("FindNca: {} programId={:016X} type={} (procurado pid={:016X} type={})",
                 name, ncaProgramId, static_cast<u8>(ncaContentType),
                 programId, static_cast<u8>(type));

            if (ncaProgramId != programId) continue;
            if (ncaContentType != static_cast<u8>(type)) continue;

            LOGI("RegisteredCache: matched NCA {} (programId={:016X}, type={})",
                 name, ncaProgramId, static_cast<u8>(ncaContentType));
            return backing;
        }
        return nullptr;
    }

    std::string RegisteredCache::GetInstalledVersion(const std::string &publicAppFilesPath,
                                                     const std::string &privateAppFilesPath,
                                                     u64 baseTitleId) {
        auto keyStore{MakeKeyStore(privateAppFilesPath)};
        LoadTickets(publicAppFilesPath, keyStore);

        for (u64 pid : {baseTitleId | UpdateTitleFlag, baseTitleId}) {
            auto backing{FindNca(publicAppFilesPath, privateAppFilesPath, pid, NcaContentType::Control)};
            if (!backing) continue;
            try {
                NCA nca{backing, keyStore};
                if (!nca.romFs) continue;

                RomFileSystem romfs{nca.romFs};
                auto nacpFile{romfs.OpenFileUnchecked("control.nacp")};
                if (!nacpFile) continue;

                NACP nacp{nacpFile};
                auto v{nacp.GetApplicationVersion()};
                if (!v.empty()) return v;
            } catch (...) {}
        }
        return {};
    }
}
