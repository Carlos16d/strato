// SPDX-License-Identifier: MPL-2.0
// Ported from Eden (GPL-3.0) - fssystem_aes_ctr_counter_extended_storage

#pragma once

#include <array>
#include <memory>

#include "backing.h"

namespace skyline::vfs {
    class BktrTree;

    /**
     * @brief BKTR (AesCtrCounterExtended) decryption for Switch game updates
     */
    class BktrBacking : public Backing {
      public:
        static constexpr size_t BlockSize{0x10};
        static constexpr size_t KeySize{0x10};
        static constexpr size_t IvSize{0x10};

        /**
         * @brief Sets a fallback backing used when the read offset is beyond the update data
         * @note Pass the base game's RomFS backing — sparse BKTR regions read from there
         */
        void SetFallback(std::shared_ptr<Backing> fb) { fallback = std::move(fb); }

      private:
        std::shared_ptr<Backing> dataStorage;
        std::shared_ptr<Backing> tableStorage;
        std::shared_ptr<BktrTree> tree;
        std::shared_ptr<Backing> fallback;
        std::array<u8, KeySize> key;
        u32 secureValue{};
        i64 counterOffset{};

      protected:
        size_t ReadImpl(span<u8> output, size_t offset) override;

      public:
        BktrBacking(std::shared_ptr<Backing> pDataStorage,
                    std::shared_ptr<Backing> pTableStorage,
                    std::array<u8, KeySize> pKey,
                    u32 pSecureValue,
                    i64 pCounterOffset);
    };
}
