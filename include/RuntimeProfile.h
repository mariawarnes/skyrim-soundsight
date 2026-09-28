#pragma once
#include <array>
#include <cstdint>

namespace dsi {
using RuntimeVersion = std::array<std::uint16_t, 4>;
inline constexpr RuntimeVersion currentRuntime{1, 7, 104, 0};
constexpr bool supportsRuntime(RuntimeVersion version) {
    return version == currentRuntime || version == RuntimeVersion{1, 6, 1170, 0} ||
           version == RuntimeVersion{1, 5, 97, 0};
}
// These are verification values from the installed Steam executable, NOT replacement
// relocation addresses. Hook installation still resolves through Address Library.
// Evidence and executable hash: docs/runtime-1.7.104.md.
inline constexpr std::uintptr_t soundVtableRva104 = 0x1A21110;
inline constexpr std::uintptr_t soundUpdateRva104 = 0xCDA120;
inline constexpr std::uintptr_t spatialUpdateRva104 = 0xCD9B60;
inline constexpr std::size_t soundUpdateSlot = 0x0E;
inline constexpr std::size_t spatialUpdateSlot = 0x0D;
inline constexpr std::size_t presentSlotIndex = 8;
}
