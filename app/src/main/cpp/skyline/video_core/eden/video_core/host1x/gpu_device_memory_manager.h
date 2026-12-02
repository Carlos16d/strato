// SPDX-License-Identifier: GPL-2.0-or-later
// Adapter: MaxwellDeviceMemoryManager é só um alias de Tegra::MemoryManager.
#pragma once

#include "video_core/memory_manager.h"

namespace Tegra {

struct MaxwellDeviceTraits {
    static constexpr std::size_t device_virtual_bits = 34;
};

} // namespace Tegra
