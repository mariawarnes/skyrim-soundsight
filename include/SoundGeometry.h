#pragma once
#include "Indicator.h"
namespace dsi {
// Cached engine calculation may precede playback. Bind it before testing IsPlaying.
struct SoundGeometry {
    std::uintptr_t id{};
    Vec3 position{};
    float matrix{};
    double seen=-100;
    std::array<std::uint32_t,3> resource{};
    bool bound=false;
    bool bind(std::array<std::uint32_t,3> key,double updateStarted) {
        if(bound&&resource!=key&&seen<updateStarted) { *this={}; return false; }
        // A reused emitter can already have a NEW calculation from this Update.
        // Do not discard that one-shot sound's only positional calculation.
        resource=key;bound=true;return true;
    }
};
}
