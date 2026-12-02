// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <cstddef>

using u8  = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
using s8  = std::int8_t;
using s16 = std::int16_t;
using s32 = std::int32_t;
using s64 = std::int64_t;
using f32 = float;
using f64 = double;

namespace Tegra {
    using u8  = ::u8;
    using u16 = ::u16;
    using u32 = ::u32;
    using u64 = ::u64;
    using s8  = ::s8;
    using s16 = ::s16;
    using s32 = ::s32;
    using s64 = ::s64;
    using f32 = ::f32;
    using f64 = ::f64;
}

// ─── Tipos Yuzu/Eden que faltavam (adicionado no port) ───

using VAddr    = u64;
using PAddr    = u64;
using DAddr    = u64;
using GPUVAddr = u64;

#ifndef SHADER_U128_DEFINED
#define SHADER_U128_DEFINED

struct u128 {
    union {
        __uint128_t native_u128;
        std::array<u64, 2> data_array;
    };

    u128() : native_u128(0) {}
    u128(u64 high, u64 low) {
        data_array[0] = low;
        data_array[1] = high;
    }
    u128(__uint128_t val) : native_u128(val) {}
    
    operator __uint128_t() const { return native_u128; }

    u64* data() { return data_array.data(); }
    const u64* data() const { return data_array.data(); }
    size_t size() const { return 2; }
    
    u64& operator[](size_t i) { return data_array[i]; }
    const u64& operator[](size_t i) const { return data_array[i]; }

    bool operator==(const u128& other) const { return native_u128 == other.native_u128; }
    bool operator!=(const u128& other) const { return native_u128 != other.native_u128; }
    bool operator<(const u128& other) const { return native_u128 < other.native_u128; }
    
    u128 operator<<(int shift) const { return u128(native_u128 << shift); }
    u128 operator>>(int shift) const { return u128(native_u128 >> shift); }
    u128 operator|(const u128& other) const { return u128(native_u128 | other.native_u128); }
    u128 operator&(const u128& other) const { return u128(native_u128 & other.native_u128); }
    u128 operator^(const u128& other) const { return u128(native_u128 ^ other.native_u128); }
};
#endif