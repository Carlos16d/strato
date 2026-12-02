// SPDX-License-Identifier: MPL-2.0
// Ported from Eden (GPL-3.0) - fssystem_bucket_tree

#pragma once

#include <array>
#include <memory>
#include <optional>
#include <vector>

#include "backing.h"
#include <common/base.h>
#include <common/utils.h>

namespace skyline::vfs {
    /**
     * @brief One entry in a BKTR (AesCtrCounterExtended) bucket tree
     */
    struct BktrEntry {
        i64 offset;
        i32 generation;
        bool encrypted;
    };

    /**
     * @brief BKTR bucket tree parser — reads L1 + L2 + entry sets to locate entries
     * @note Direct port of the essential parts of Eden's BucketTree
     */
    class BktrTree {
      public:
        static constexpr u32 Magic{util::MakeMagic<u32>("BKTR")};
        static constexpr u32 Version{1};
        static constexpr size_t NodeSize{0x4000};
        static constexpr size_t EntrySize{0x10};

        struct Header {
            u32 magic;
            u32 version;
            i32 entryCount;
            i32 reserved;
        };
        static_assert(sizeof(Header) == 0x10);

        struct NodeHeader {
            i32 index;
            i32 count;
            i64 offset;
        };
        static_assert(sizeof(NodeHeader) == 0x10);

        struct Offsets {
            i64 startOffset;
            i64 endOffset;
            bool IsInclude(i64 offset) const { return startOffset <= offset && offset < endOffset; }
        };

      private:
        std::shared_ptr<Backing> storage; // The whole bucket tree storage (header + nodes + entry sets)

        size_t nodeSize{NodeSize};
        i32 entryCount{};
        i32 offsetCount{};
        i32 entrySetCount{};
        i32 entryCountPerNode{};
        i32 nodeL2Count{};
        i64 nodeStorageStart{}; // offset of L1 in storage
        i64 nodeStorageSize{};
        i64 entryStorageStart{};

        std::vector<u8> l1Buffer; // 1 node worth of bytes

        /**
         * @brief Reads a chunk of storage safely (returns empty on failure)
         */
        bool ReadBytes(span<u8> out, size_t offset);

        /**
         * @brief Binary search inside a node buffer for the entry whose offset <= virtualAddress
         * @param buffer Pointer to the node data (after the NodeHeader)
         * @param count Number of entries in this node
         * @param stride Bytes per entry (8 for L1 offsets, 0x10 for actual entries)
         * @param entryOffsetOffset Offset within the entry to the i64 offset field (0 for both)
         * @param virtualAddress What we're looking for
         * @return index within node, or -1
         */
        static i32 BinarySearchNode(const u8 *buffer, i32 count, size_t stride, size_t fieldOffset, i64 virtualAddress);

      public:
        BktrTree() = default;

        /**
         * @brief Parses the bucket tree header and L1 to compute extents
         * @param storage The full table storage
         * @return true on success
         */
        bool Initialize(std::shared_ptr<Backing> storage);

        bool IsInitialized() const { return !l1Buffer.empty(); }
        i32 GetEntryCount() const { return entryCount; }
        const Offsets &GetOffsets() const;

        /**
         * @brief Finds the entry that covers the given virtual address
         * @return The entry or nullopt
         */
        std::optional<BktrEntry> Find(i64 virtualAddress);

        /**
         * @brief Like Find, but also returns the entry-set boundaries (used for decryption ranges)
         */
        struct Found {
            BktrEntry entry;
            i64 entrySetStart; // start of the entry set that contains this entry
            i64 entrySetEnd;   // end of that entry set
        };
        std::optional<Found> FindWithSet(i64 virtualAddress);

      private:
        Offsets offsets{};
    };
}
