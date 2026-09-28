#include "Indicator.h"
#include "RuntimeProfile.h"
#include "IconOutline.h"
#include "SoundGeometry.h"
#include "AudioIntensity.h"
#include <cstdlib>
#include <iostream>
#include <limits>
int checks=0;
void check(bool ok,const char* name) { ++checks; if (!ok) { std::cerr<<"FAIL: "<<name<<'\n'; std::exit(1); } }
bool near(float a,float b) { return std::abs(a-b)<0.001f; }
int main() {
    using namespace dsi;
    check(near(visualSourceGain(1,0,false),1),"pre-mix visual gain remains full without mixer input");
    check(near(visualSourceGain(1,2000,false),0.1f),"authored attenuation remains in muted-mode intensity");
    check(near(visualSourceGain(0.5f,2000,false),0.05f),"per-sound volume is preserved");
    check(visualSourceGain(1,0,true)==0&&visualSourceGain(0,0,false)==0,"engine-suppressed and zero-volume sources stay hidden");
    check(visualSourceGain(std::numeric_limits<float>::quiet_NaN(),0,false)==0,"invalid source volume cannot create a cue");
    Settings muteSettings;
    check(!muteSettings.followAudioVolume,"accessibility default does not follow muted audio sliders");
    Tracker mutedCreature;
    mutedCreature.update(1,{0,0,10},0.8f*visualSourceGain(1,0,false),0,{Category::Creature,true});
    check(mutedCreature.frame(0,muteSettings).count==1,"creature with normal pre-mix level passes visual threshold");
    mutedCreature.update(1,{0,0,10000},0.00001f*visualSourceGain(1,0,false),0.1,{Category::Creature,true});
    check(mutedCreature.frame(0.1,muteSettings).count==0,"distance falloff still suppresses far-away muted sounds");
    SoundGeometry prepared{1,{10,0,0},0.5f,1.0};
    check(prepared.bind({1,2,3},1.1),"geometry prepared before playback binds on first update");
    check(prepared.bind({1,2,3},1.2)&&prepared.matrix==0.5f,"unchanged sound retains its prepared attenuation and bearing");
    prepared.seen=2.1;
    check(prepared.bind({4,5,6},2.0)&&prepared.id==1,"fresh calculation on reused emitter survives resource change");
    check(!prepared.bind({7,8,9},3.0)&&prepared.id==0,"reused emitter cannot inherit old sound geometry");
    for(auto category:{Category::Undead,Category::Daedra,Category::Humanoid,Category::Giant,Category::Nature,Category::Spirit,Category::Construct}) {
        check(hasIndicatorIcon(category),"new creature category is visible despite stable Ignored ID");
        Tracker family;family.update(1,{0,0,10},1,0,{category,true});
        check(family.frame(0,Settings{}).cues[0].kind.category==category,"new creature category survives HUD tracker");
    }
    const auto outlined=outlinedIcon(std::vector<unsigned char>{255,255,255,255},1,1,1);
    check(outlined[4*4]==255&&outlined[4*4+3]==255,"precomposited outline does not darken opaque glyph");
    check(outlined[0]==0&&outlined[3]==140,"outline alpha is 55 percent without repeated shadow accumulation");
    check(near((outlined[3]/255.f)*0.1f,0.054902f),"outline opacity scales linearly with icon fade");
    check(!hasIndicatorIcon(Category::Unknown)&&!hasIndicatorIcon(Category::Ignored),"unclassified and ignored sounds have no HUD cue");
    check(hasIndicatorIcon(Category::Creature)&&hasIndicatorIcon(Category::Weapon),"important mapped sounds retain cues");
    check(displayKind({Category::Weapon,false}).urgent,"all active weapon sounds are red, regardless of owner");
    check(displayKind({Category::Creature,true}).urgent,"creature attack/search urgency survives runtime policy");
    check(!displayKind({Category::Creature,false}).urgent,"idle creature sounds remain white");
    check(displayKind({Category::Bow,false}).urgent,"archery is a combat warning regardless of owner");
    check(displayKind({Category::Spell,false}).urgent&&displayKind({Category::Shout,false}).urgent&&displayKind({Category::Dragon,false}).urgent,"magic shouts and dragons are combat warnings");
    check(displayKind({Category::Speech,true}).urgent&&!displayKind({Category::Speech,false}).urgent,"combat speech preserves urgency while idle speech stays neutral");
    check(permitsNonDirectionalCue(Category::Dragon,false),"scripted dragon cries do not require a directional emitter or dialogue menu");
    check(!permitsNonDirectionalCue(Category::Speech,false)&&permitsNonDirectionalCue(Category::Speech,true),"running speech-bubble suppression is preserved");
    check(displayKind({Category::Trap,true}).urgent&&!displayKind({Category::Fire,false}).urgent,"trap and campfire colours preserved");
    check(supportsRuntime({1,7,104,0}),"installed Steam runtime accepted");
    check(supportsRuntime({1,6,1170,0})&&supportsRuntime({1,5,97,0}),"legacy targets retained");
    check(!supportsRuntime({1,7,105,0}),"unknown patch rejected");
    check(!supportsRuntime({1,4,15,0})&&!supportsRuntime({1,6,1179,0}),"VR and GOG rejected");
    Listener listener;
    check(near(direction({0,0,1},listener).angle,0),"front");
    check(near(direction({1,0,0},listener).angle,pi/2),"right");
    check(near(direction({-1,0,0},listener).angle,-pi/2),"left");
    check(near(std::abs(direction({0,0,-1},listener).angle),pi),"behind");
    check(near(direction({0,1,0},listener).elevation,pi/2),"above");
    check(!direction({},listener).valid,"coincident source has no direction");
    listener.front={1,0,0};
    check(near(direction({0,0,1},listener).angle,-pi/2),"turning right moves front sound to left");
    check(!direction({std::numeric_limits<float>::quiet_NaN(),0,0},listener).valid,"NaN position rejected");
    const float stereo[]{0.70710678f,0.70710678f};
    check(near(matrixGain(stereo,1,2),1),"constant-power stereo pan");
    check(matrixGain(stereo,8,8)==0,"invalid matrix rejected");
    Tracker tracker; Settings settings; settings.smoothing=0;
    tracker.update(1,{0,0,10},1,10);
    auto frame=tracker.frame(10,settings);
    check(frame.count==1&&near(frame.cues[0].intensity,1),"full-gain cue");
    tracker.update(2,{0,0,11},0.25f,10);
    frame=tracker.frame(10,settings);
    check(frame.count==1&&frame.cues[0].count==2,"nearby bearings merge");
    check(near(frame.cues[0].intensity,1),"strongest source represents sector");
    check(tracker.frame(10.5,settings).cues[0].opacity<1,"cue fades");
    check(tracker.frame(11,settings).count==0,"stale sources expire");
    tracker.clear(); tracker.update(1,{0,0,10},0,10);
    check(tracker.frame(10,settings).count==0,"muted source hidden");
    tracker.update(1,{0,0,10},0.25f,10);
    check(near(tracker.frame(10,settings).cues[0].intensity,0.511883f),"gain has logarithmic scale");
    check(near(intensityFromGain(0),0)&&near(intensityFromGain(1),1)&&near(intensityFromGain(4),1),"intensity endpoints and saturation");
    check(intensityFromGain(0.1f)>0.1f&&intensityFromGain(0.1f)<intensityFromGain(0.5f),"quiet gain boosted monotonically");
    check(near(arcOpacity({0,0,0,1,1},settings),0.25f*settings.opacity),"active arc opacity floor");
    check(near(arcOpacity({0,0,1,1,1},settings),settings.opacity),"full intensity arc opacity");
    check(near(arcOpacity({0,0,1,0,1},settings),0),"expiry can fade below active opacity floor");
    tracker.update(1,{0,0,10},settings.threshold/2,10);
    check(tracker.frame(10,settings).count==0,"below cutoff removes entire cue");
    tracker.update(1,{0,0,10},1,10,{Category::Fire,true});
    check(tracker.frame(10,settings).cues[0].kind.category==Category::Fire&&tracker.frame(10,settings).cues[0].kind.urgent,"category and urgency follow source");
    tracker.update(1,{0,0,10},1,10);
    check(tracker.frame(10,settings).cues[0].kind.category==Category::Unknown&&!tracker.frame(10,settings).cues[0].kind.urgent,"unmatched source has neutral fallback");
    settings.enabled=false;
    check(tracker.frame(10,settings).count==0,"toggle hides cues");
    settings.enabled=true;
    tracker.clear();
    check(tracker.frame(10,settings).count==0,"load/reset clears cues");
    for (unsigned i=1;i<=300;++i) tracker.update(i,{1,0,10},1,10+i*0.001);
    check(tracker.frame(10.4,settings).cues[0].count==Tracker::capacity,"bounded source storage");
    Settings smooth; Tracker moving;
    moving.update(1,{0,0,10},1,0); moving.frame(0,smooth);
    moving.update(1,{10,0,0},0.1f,0.016);
    auto eased=moving.frame(0.016,smooth).cues[0];
    check(eased.angle>0&&eased.angle<pi/4,"bearing changes are smoothed");
    check(eased.intensity>intensityFromGain(0.1f),"intensity changes are smoothed");
    moving.clear(); moving.update(1,{0.01f,0,-10},1,0);moving.frame(0,smooth);
    moving.update(1,{-0.01f,0,-10},1,0.016);
    check(std::abs(moving.frame(0.016,smooth).cues[0].angle)>3,"bearing smoothing crosses rear seam via shortest path");
    Tracker speech; speech.update(1,{0,0,10},1,0,{Category::Weapon,false});
    speech.update(2,{0,0,10},0.1f,0,{Category::Speech,false});
    check(speech.frame(0,smooth).count==2,"speech is not masked by stronger sound in same direction");
    speech.update(3,{},0.5f,0,{Category::Speech,false},false);
    auto mixed=speech.frame(0,smooth);
    check(mixed.count==3&&!mixed.cues[2].directional,"2D speech has no fabricated direction");
    Tracker stopped; stopped.update(1,{0,0,10},1,0); stopped.stop(1,0.02,smooth);
    stopped.stop(1,0.5,smooth);
    check(stopped.frame(0.7,smooth).count==0,"repeated stopped callbacks cannot keep cue alive");
    moving.clear(); moving.update(1,{10,0,0},1,2);
    check(near(moving.frame(2,smooth).cues[0].angle,pi/2),"clear resets smoothing history");
    Tracker stable; stable.update(1,{0,0,10},1,0);stable.update(2,{1,0,10},0.9f,0);
    stable.frame(0,settings);stable.update(1,{0,0,10},0.9f,0.016);stable.update(2,{1,0,10},1,0.016);
    check(near(stable.frame(0.016,settings).cues[0].angle,0),"near equal sounds retain their representative");
    auto motionAtRate=[&](int rate) {
        Tracker t;t.update(1,{0,0,10},1,0);t.frame(0,smooth);
        Frame f;
        for(int i=1;i<=rate;++i) { const double time=static_cast<double>(i)/rate; t.update(1,{10,0,0},0.25f,time); f=t.frame(time,smooth); }
        return f.cues[0];
    };
    check(near(motionAtRate(30).angle,motionAtRate(120).angle),"direction smoothing is frame-rate independent");
    check(near(motionAtRate(30).intensity,motionAtRate(120).intensity),"intensity smoothing is frame-rate independent");
    Tracker steps;
    steps.update(100,{8,0,10},1,0,{Category::Footstep,false});
    steps.update(101,{2,0,10},0.6f,0.1,{Category::Footstep,false});
    auto stepFrame=steps.frame(0.1,settings);
    check(stepFrame.count==1,"successive footsteps across sectors share one cue");
    check(near(stepFrame.cues[0].angle,std::atan2(2.f,10.f)),"footstep cue uses newest event position");
    steps.update(100,{8,0,10},1,0.2,{Category::Footstep,false});
    check(steps.frame(0.2,settings).count==1,"older voice callbacks cannot restore footstep trail");
    steps.update(102,{-10,0,-10},1,0.2,{Category::Footstep,false});
    check(steps.frame(0.2,settings).count==2,"distant bearing preserves a separate walker");
    steps.update(103,{2,0,10},1,0.2,{Category::Speech,false});
    check(steps.frame(0.2,settings).count==3,"footsteps do not suppress speech");
    check(steps.frame(1.1,settings).count==0,"grouped footsteps still expire");
    Tracker scripted;
    scripted.update(1,{},1,0,displayKind({Category::Dragon,true}),false);
    scripted.update(2,{},0.5f,0,{Category::Speech,false},false);
    auto scene=scripted.frame(0,settings);
    check(scene.count==2,"non-directional dragon roar cannot replace dialogue cue");
    check(!scene.cues[1].directional&&scene.cues[1].kind.category==Category::Dragon&&scene.cues[1].kind.urgent,"scripted dragon roar has a warning icon without invented direction");
    std::cout<<checks<<" checks passed\n";
}
