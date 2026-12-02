// SPDX-License-Identifier: MPL-2.0
// Copyright © 2020 Skyline Team and Contributors (https://github.com/skyline-emu/)

#pragma once

#include <memory>
#include <string>
#include "backing.h"

namespace skyline::crypto {
    class KeyStore;
}

namespace skyline::vfs {
    enum class NcaContentType : u8;

    /**
     * @brief Manages the NAND "registered" folder where installed NCAs (updates, DLCs) live
     * @note Layout: <publicAppFilesPath>/switch/nand/system/Contents/registered/<name>.nca
     * @note Mirrors the Yuzu/Eden installed-content model: NSPs are extracted to NCAs at install time
     */
    class RegisteredCache {
      public:
        /**
         * @brief Extracts every NCA from the given NSP (backing) into the registered folder
         * @return Number of NCAs extracted, or -1 on failure
         */
        static int InstallNsp(const std::string &publicAppFilesPath,
                              const std::string &privateAppFilesPath,
                              std::shared_ptr<Backing> nspBacking);

        /**
         * @brief Loads every .tik file in the registered folder into the given KeyStore
         */
        static void LoadTickets(const std::string &publicAppFilesPath,
                                const std::shared_ptr<crypto::KeyStore> &keyStore);

        /**
         * @brief Searches the registered folder for an NCA matching the given programId + contentType
         * @return A Backing for the matched NCA, or nullptr if not found
         */
        static std::shared_ptr<Backing> FindNca(const std::string &publicAppFilesPath,
                                                const std::string &privateAppFilesPath,
                                                u64 programId,
                                                NcaContentType type);

        /**
         * @brief Returns the game version string (e.g. "1.0.3") for the given base title
         * @note Prefers the update's Control NCA; falls back to the base Control NCA
         */
        static std::string GetInstalledVersion(const std::string &publicAppFilesPath,
                                               const std::string &privateAppFilesPath,
                                               u64 baseTitleId);
    };
}
