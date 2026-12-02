// SPDX-License-Identifier: MPL-2.0
// Copyright © 2020 Skyline Team and Contributors (https://github.com/skyline-emu/)

#include <unistd.h>

#include <os.h>
#include <loader/loader.h>

#include "mod_manager.h"
#include "os_filesystem.h"
#include "rom_filesystem.h"
#include "romfs_backing.h"
#include "romfs_builder.h"

namespace skyline::vfs {
    std::shared_ptr<Backing> ModManager::TryBuildModdedRomFs(const DeviceState &state) {
        if (!state.loader || !state.loader->romFs || !state.loader->nacp)
            return nullptr;

        auto titleId{state.loader->nacp->GetSaveDataOwnerId()};
        auto basePath{state.os->downloadPath.empty() ? state.os->publicAppFilesPath : state.os->downloadPath};
        auto modPath{basePath + "mods/" + titleId + "/romfs/"};

        bool hasMods{access(modPath.c_str(), F_OK) == 0};

        // Update via driver do Eden — retorna RomFS final (base+update já mergeado)
        std::shared_ptr<Backing> updateBacking;
        try {
            /* Strato: UpdateManager removido */
        } catch (const std::exception &e) {
            LOGW("ModManager: update lookup failed: {}", e.what());
        }
        bool hasUpdate{updateBacking != nullptr};

        // Sem update e sem mods: nada a fazer
        if (!hasMods && !hasUpdate)
            return nullptr;

        // Só update, sem mods: o backing do update JÁ É o RomFS final. Retorna direto.
        if (hasUpdate && !hasMods) {
            LOGI("ModManager: using update RomFS directly for title {} ({} bytes)",
                 titleId, updateBacking->size);
            return updateBacking;
        }

        // Daqui pra baixo: tem mods. Aplica mods SOBRE (update | base)
        auto originalBacking{state.loader->romFs};
        auto currentBacking{hasUpdate ? updateBacking : originalBacking};

        try {
            auto baseFs{std::make_shared<RomFileSystem>(currentBacking)};

            auto modFs{std::make_shared<OsFileSystem>(modPath)};
            auto modDir{modFs->OpenDirectory("")};

            if (modDir && !modDir->Read().empty()) {
                RomFSBuildContext modBuilder(baseFs, modFs);
                auto modResult{modBuilder.Build()};

                if (!modResult.segments.empty()) {
                    auto segCount{modResult.segments.size()};
                    auto totalSize{modResult.totalSize};
                    currentBacking = std::make_shared<RomFsBacking>(
                        std::move(modResult.segments), modResult.totalSize);
                    LOGI("ModManager: applied mods for title {} ({} segments, {} bytes) on top of {}",
                         titleId, segCount, totalSize, hasUpdate ? "update" : "base");
                }
            }

            if (currentBacking == originalBacking)
                return nullptr;

            return currentBacking;
        } catch (const std::exception &e) {
            LOGE("ModManager: failed for title {}: {}", titleId, e.what());
            return nullptr;
        }
    }
}
