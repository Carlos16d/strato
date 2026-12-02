// SPDX-License-Identifier: MPL-2.0
// Copyright © 2020 Skyline Team and Contributors
// Bridges entre o vfs do Strato e o VfsFile/IStorage do Eden.
// Header-only — não precisa entrar no CMakeLists.

#pragma once

#include <algorithm>
#include <atomic>
#include <cstring>
#include <memory>
#include <vector>

#include <vfs/backing.h>
#include <core/file_sys/vfs/vfs.h>
#include <core/file_sys/fssystem/fs_i_storage.h>

namespace skyline::vfs::eden_port {

/**
 * @brief Adapta um skyline::vfs::Backing (Strato) para FileSys::IReadOnlyStorage (Eden).
 *        Usado quando o driver do Eden precisa ler o NCA do Strato.
 */
class BackingVfsFile : public FileSys::IReadOnlyStorage {
  public:
    explicit BackingVfsFile(std::shared_ptr<skyline::vfs::Backing> backing)
        : backing_(std::move(backing)) {}

    std::size_t GetSize() const override {
        return backing_->size;
    }

    std::size_t Read(u8 *data, std::size_t length, std::size_t offset) const override {
        if (offset >= backing_->size)
            return 0;
        if (length > backing_->size - offset)
            length = backing_->size - offset;
        if (length == 0)
            return 0;
        return backing_->ReadUnchecked(span<u8>{data, length}, offset);
    }

  private:
    std::shared_ptr<skyline::vfs::Backing> backing_;
};

/**
 * @brief Adapta um FileSys::VirtualFile (Eden) para skyline::vfs::Backing (Strato).
 *        Usado quando o driver do Eden devolve o RomFS decriptado para o Strato ler.
 *
 * @note Le em chunks de ate 256 KB usando um buffer reutilizavel (thread_local) para
 *       evitar o churn de malloc/free com blocos de varios MB que fazia o RSS crescer
 *       ate estourar (scudo do Android nao devolve grandes alocacoes pro OS a tempo).
 */
class VfsFileBacking : public skyline::vfs::Backing {
  public:
    explicit VfsFileBacking(FileSys::VirtualFile file)
        : skyline::vfs::Backing({true, false, false}, file ? file->GetSize() : 0),
          file_(std::move(file)) {}

  protected:
    std::size_t ReadImpl(span<u8> output, std::size_t offset) override {
        if (!file_ || output.empty())
            return 0;

        constexpr std::size_t SectorSize = 0x200;
        constexpr std::size_t MaxChunk = 0x40000; // 256 KB

        std::size_t totalCopied = 0;
        std::size_t remaining = output.size();
        std::size_t cursor = offset;

        while (remaining > 0) {
            const std::size_t chunk = std::min(remaining, MaxChunk);

            const std::size_t alignedStart = cursor & ~(SectorSize - 1);
            const std::size_t headBytes = cursor - alignedStart;

            std::size_t tailBytes = (headBytes + chunk) % SectorSize;
            if (tailBytes != 0)
                tailBytes = SectorSize - tailBytes;

            const std::size_t alignedSize = headBytes + chunk + tailBytes;

            // Buffer reutilizavel por thread. Cresce sob demanda e nunca e liberado,
            // entao o alocador nao precisa mmap/munmap a cada leitura.
            thread_local std::vector<u8> scratch;
            if (scratch.size() < alignedSize)
                scratch.resize(alignedSize);

            const std::size_t readBytes = file_->Read(scratch.data(), alignedSize, alignedStart);
            if (readBytes == 0 || readBytes <= headBytes)
                break;

            std::size_t effective = std::min(readBytes, alignedSize);
            std::size_t copyBytes = effective - headBytes;
            if (copyBytes > chunk)
                copyBytes = chunk;

            std::memcpy(output.data() + totalCopied, scratch.data() + headBytes, copyBytes);
            totalCopied += copyBytes;
            cursor += copyBytes;
            remaining -= copyBytes;

            if (copyBytes < chunk)
                break; // leitura curta
        }

        static std::atomic<std::uint64_t> totalReads{0};
        static std::atomic<std::uint64_t> totalBytes{0};
        auto r = totalReads.fetch_add(1) + 1;
        auto b = totalBytes.fetch_add(totalCopied) + totalCopied;
        if ((r & 0x3FF) == 0)
            LOGI("VFB-STAT reads={} bytes={} ({} MB)", r, b, b / 0x100000);

        return totalCopied;
    }

  private:
    FileSys::VirtualFile file_;
};

} // namespace skyline::vfs::eden_port