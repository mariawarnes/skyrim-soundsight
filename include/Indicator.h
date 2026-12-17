#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include "SoundCategory.h"

namespace dsi {
constexpr float pi = 3.14159265358979323846f;
struct Vec3 { float x{}, y{}, z{}; };
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
inline float dot(Vec3 a, Vec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline bool finite(Vec3 a) { return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z); }
struct Listener { Vec3 position{}, front{0,0,1}, up{0,1,0}; };
struct Direction { float angle{}, elevation{}; bool valid{}; };
inline Direction direction(Vec3 source, const Listener& listener) {
    if (!finite(source)||!finite(listener.position)||!finite(listener.front)||!finite(listener.up)) return {};
    const auto delta = source-listener.position;
    if (dot(delta,delta)<0.000001f || dot(listener.front,listener.front)<0.5f || dot(listener.up,listener.up)<0.5f) return {};
    const float right=dot(delta,cross(listener.up,listener.front)); // X3DAudio is left handed.
    const float forward=dot(delta,listener.front), up=dot(delta,listener.up);
    return {std::atan2(right,forward), std::atan2(up,std::hypot(right,forward)), true};
}
// Maximum per-source-channel energy, so stereo files do not get twice the intensity.
inline float matrixGain(std::span<const float> matrix, unsigned sources, unsigned destinations) {
    if (!sources||sources>8||!destinations||destinations>8||matrix.size()!=sources*destinations) return 0;
    float best=0;
    for (unsigned s=0;s<sources;++s) {
        float energy=0;
        for (unsigned d=0;d<destinations;++d) {
            const float v=matrix[d*sources+s];
            if (!std::isfinite(v)) return 0;
            energy+=v*v;
        }
        best=(std::max)(best,std::sqrt(energy));
    }
    return best;
}
struct Settings {
    float radius=160, scale=1, opacity=0.95f, threshold=0.025f, sensitivity=1;
    float hold=0.15f, fade=0.65f, centerX=0.5f, centerY=0.5f;
    float smoothing=0.12f;
    bool enabled=true;
    bool followAudioVolume=false;
    float arcMinOpacity=0.25f;
    bool arcThicknessScaling=false;
    bool hideInDialogue=false;
    bool previewLegend=false; // Standalone preview only; not a game setting.
    bool previewFades=false;
    unsigned toggleKey=0x76; // F7
};
struct Sound { std::uintptr_t id{}; Vec3 position{}; float gain{}; double seen=-100; SoundKind kind{}; bool directional=true; double started=-100; };
struct Cue { float angle{}, elevation{}, intensity{}, opacity{}; unsigned count{}; SoundKind kind{}; bool directional=true; };
struct Frame { std::array<Cue,26> cues{}; unsigned count{}; };
inline float intensityFromGain(float gain) {
    return std::log1p(9.f*std::clamp(gain,0.f,1.f))/std::log(10.f);
}
inline float arcOpacity(const Cue& cue,const Settings& settings) {
    return (settings.arcMinOpacity+(1-settings.arcMinOpacity)*cue.intensity)*cue.opacity*settings.opacity;
}
// Fixed storage bounds memory even in crowded scenes. Callers supply synchronization.
class Tracker {
public:
    static constexpr std::size_t capacity=256;
    void clearSounds() { sounds_={}; motion_={}; winners_={}; }
    void clear() { clearSounds(); listener_={}; }
    void listener(Listener value) { listener_=value; }
    void update(std::uintptr_t id, Vec3 position, float gain, double now, SoundKind kind={},bool directional=true) {
        if (!id||!finite(position)||!std::isfinite(gain)||!std::isfinite(now)) return;
        Sound* slot=nullptr;
        for (auto& sound:sounds_) if (sound.id==id) { slot=&sound; break; }
        if (!slot) slot=&*std::min_element(sounds_.begin(),sounds_.end(),[](auto& a,auto& b){ return a.seen<b.seen; });
        const double started=slot->id==id&&now-slot->seen<0.8&&slot->kind.category==kind.category?slot->started:now;
        *slot={id,position,std::clamp(gain,0.f,16.f),now,kind,directional,started};
    }
    void stop(std::uintptr_t id,double now,const Settings& settings) {
        for(auto& sound:sounds_) if(sound.id==id&&sound.seen>now-settings.hold) sound.seen=now-settings.hold;
    }
    Frame frame(double now,const Settings& settings) {
        Frame out;
        if (!settings.enabled||!std::isfinite(now)) return out;
        std::array<Cue,26> sectors{};
        std::array<std::uintptr_t,26> chosen{};
        std::array<float,26> scores{};
        for (std::size_t index=0;index<sounds_.size();++index) {
            const auto& sound=sounds_[index];
            const double age=now-sound.seen;
            if (!sound.id||age<0||age>=settings.hold+settings.fade) continue;
            // Footstep voices are one-shot events, not actor identities. Keep the
            // newest audible event within a local bearing/range cluster, so old
            // steps do not leave a trail across neighbouring angular sectors.
            if(sound.kind.category==Category::Footstep||sound.kind.category==Category::Hoof) {
                bool replaced=false;
                const auto a=sound.position-listener_.position;const float aa=dot(a,a);
                for(const auto& other:sounds_) {
                    if(!other.id||other.id==sound.id||other.kind.category!=sound.kind.category||
                       other.started<sound.started||(other.started==sound.started&&other.id<sound.id)||
                       other.seen>now||now-other.seen>=settings.hold+settings.fade||other.gain*settings.sensitivity<settings.threshold) continue;
                    const auto b=other.position-listener_.position;const float bb=dot(b,b);
                    if(aa>0&&bb>0&&aa>=bb*0.25f&&bb>=aa*0.25f&&dot(a,b)>=0.70710678f*std::sqrt(aa*bb)) {replaced=true;break;}
                }
                if(replaced) continue;
            }
            const float gain=sound.gain*settings.sensitivity;
            if (!std::isfinite(gain)||gain<settings.threshold||gain<=0) continue;
            auto dir=sound.directional?direction(sound.position,listener_):Direction{0,0,true};
            if (!dir.valid) continue;
            auto& motion=motion_[index];
            const float targetIntensity=intensityFromGain(gain);
            const float delta=static_cast<float>(now-motion.time);
            if(motion.id!=sound.id||delta<0||delta>0.4f||motion.seen+settings.hold+settings.fade<now) {
                motion={sound.id,dir.angle,targetIntensity,now,sound.seen};
            } else {
                const float blend=settings.smoothing<=0?1.f:-std::expm1(-delta/settings.smoothing);
                motion.angle+=std::remainder(dir.angle-motion.angle,2*pi)*blend;
                motion.angle=std::remainder(motion.angle,2*pi);
                motion.intensity+=(targetIntensity-motion.intensity)*blend;
                motion.time=now; motion.seen=sound.seen;
            }
            dir.angle=motion.angle;
            const unsigned sector=static_cast<unsigned>(std::floor((dir.angle+2*pi+pi/12)/(2*pi/12)))%12;
            const unsigned group=!sound.directional?(sound.kind.category==Category::Speech?24:25):sector+(sound.kind.category==Category::Speech?12:0);
            const float alpha=age<=settings.hold?1.f:std::clamp(1.f-static_cast<float>(age-settings.hold)/(std::max)(settings.fade,0.001f),0.f,1.f);
            const float intensity=motion.intensity;
            auto& cue=sectors[group];
            ++cue.count;
            const float score=intensity*alpha*(winners_[group]==sound.id?1.25f:1.f);
            if (score>=scores[group]) { cue.angle=dir.angle; cue.elevation=dir.elevation; cue.intensity=intensity; cue.opacity=alpha; cue.kind=sound.kind; cue.directional=sound.directional; scores[group]=score; chosen[group]=sound.id; }
        }
        winners_=chosen;
        for (const auto& cue:sectors) if (cue.count) out.cues[out.count++]=cue;
        return out;
    }
private:
    std::array<Sound,capacity> sounds_{};
    struct Motion { std::uintptr_t id{}; float angle{},intensity{}; double time=-100,seen=-100; };
    std::array<Motion,capacity> motion_{};
    std::array<std::uintptr_t,26> winners_{};
    Listener listener_{};
};
}
