#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace dsi {
// Skyrim uses hundredths of a decibel: 2000 units = -20 dB = 0.1 amplitude.
// Inputs exclude master/category slider multipliers; spatial gain is applied later.
inline float visualSourceGain(float sourceVolume,std::uint32_t attenuation,bool suppressed) {
    if(suppressed||!std::isfinite(sourceVolume)||sourceVolume<=0) return 0;
    return std::clamp(sourceVolume,0.f,1.f)*std::pow(10.f,-static_cast<float>(attenuation)/2000.f);
}
}
