#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <SKSE/IAT.h>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef GetObject
#include "Hud.h"
#include "RuntimeProfile.h"
#include "SoundGeometry.h"
#include "AudioIntensity.h"
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <mutex>
#include <fstream>
#include <map>
#include <sstream>

namespace {
using Clock=std::chrono::steady_clock;
double now() { return std::chrono::duration<double>(Clock::now().time_since_epoch()).count(); }
dsi::Settings settings;
dsi::Tracker tracker;
std::mutex stateMutex;
std::atomic_bool accepting=false;
std::atomic_bool dialogueOpen=false;
using Geometry=dsi::SoundGeometry;
std::array<Geometry,dsi::Tracker::capacity> geometry;
using Calculate=void (*)(const RE::X3DAUDIO_HANDLE,const RE::X3DAUDIO_LISTENER*,const RE::X3DAUDIO_EMITTER*,std::uint32_t,RE::X3DAUDIO_DSP_SETTINGS*);
using Update=bool (*)(RE::BSXAudio2GameSound*);
using Present=HRESULT (STDMETHODCALLTYPE *)(IDXGISwapChain*,UINT,UINT);
Calculate originalCalculate{};
Update originalUpdate{};
Present originalPresent{};
IDXGISwapChain* gameSwap{};
bool installed=false;
std::atomic_uint64_t spatialCalls{};
std::atomic_uint64_t matchedUpdates{};
std::atomic_uint64_t categorizedUpdates{};
std::atomic_uint64_t speechUpdates{};
std::atomic_uint64_t resetEpoch{};
using ResourceKey=std::array<std::uint32_t,3>;
std::map<ResourceKey,dsi::SoundKind> soundKinds;
std::map<ResourceKey,std::string> speechPaths;
struct TracedSound { ResourceKey key{}; unsigned status{}; };
std::array<TracedSound,512> tracedSpeech{};
unsigned tracedSpeechNext{};
struct SpeechTrace { const std::string* path{}; bool positional{}; dsi::Category category{}; float gain{}; unsigned status{}; };
std::array<SpeechTrace,8> pendingSpeech{};
unsigned pendingSpeechCount{};
ResourceKey resourceKey(const RE::BSResource::ID& id) {
    ResourceKey key{};
    static_assert(sizeof(key)==sizeof(id));
    std::memcpy(key.data(),&id,sizeof(id));
    return key;
}
void loadSoundKinds() {
    // Prepared once on DataLoaded, then immutable while the audio hooks run.
    std::ifstream input("Data/SKSE/Plugins/DirectionalSoundIndicator.categories.tsv");
    std::string line;
    while(std::getline(input,line)) {
        if(line.empty()||line[0]=='#') continue;
        std::istringstream row(line);
        unsigned category{},urgent{}; std::string path;
        if(!(row>>category>>urgent)||!std::getline(row>>std::ws,path)||category>=static_cast<unsigned>(dsi::Category::Count)||urgent>1) continue;
        if(!path.empty()&&path.back()=='\r') path.pop_back();
        if(path.empty()||path.size()>1024) continue;
        dsi::SoundKind kind{static_cast<dsi::Category>(category),urgent!=0};
        // Also enforce this with an older TSV retained by a mod-manager upgrade.
        std::string normalized=path;
        std::transform(normalized.begin(),normalized.end(),normalized.begin(),[](unsigned char c){return c=='/'?'\\':static_cast<char>(std::tolower(c));});
        if((normalized.find("\\fst\\")!=std::string::npos||normalized.find("footstep")!=std::string::npos)&&
           (normalized.find("\\player\\")!=std::string::npos||normalized.find("fst_player_")!=std::string::npos||normalized.find("footstep_player")!=std::string::npos)) kind={dsi::Category::Ignored,false};
        auto add=[&](const std::string& filename) {
            RE::BSResource::ID id{}; id.GenerateFromPath(filename.c_str());
            auto [entry,inserted]=soundKinds.emplace(resourceKey(id),kind);
            if(dsi::hasIndicatorIcon(kind.category)) speechPaths.emplace(resourceKey(id),filename);
            if(!inserted&&(entry->second.category!=kind.category||entry->second.urgent!=kind.urgent)) entry->second={};
        };
        add(path);
        // Voice archives contain FUZ containers; runtime requests can name the
        // WAV/XWM audio payload. Match all three without guessing a bearing.
        if(normalized.find("\\voice\\")!=std::string::npos&&path.size()>4) {
            const auto stem=path.substr(0,path.size()-4);
            add(stem+".wav"); add(stem+".xwm"); add(stem+".fuz");
        }
    }
    SKSE::log::info("Loaded {} filename-based category mappings; live actor search/combat state is not classified",soundKinds.size());
}

bool validateSoundLayout(std::uintptr_t table) {
    if (REL::Module::get().version()!=REL::Version{1,7,104,0}) return true;
    const auto base=REL::Module::get().base();
    if (table!=base+dsi::soundVtableRva104) {
        SKSE::log::error("1.7.104 sound vtable does not match the inspected executable; no hooks installed");
        return false;
    }
    const auto* slots=reinterpret_cast<const std::uintptr_t*>(table);
    if (slots[dsi::soundUpdateSlot]!=base+dsi::soundUpdateRva104 ||
        slots[dsi::spatialUpdateSlot]!=base+dsi::spatialUpdateRva104) {
        SKSE::log::error("1.7.104 audio vtable differs or another plugin has replaced its update hooks; no hooks installed");
        return false;
    }
    // Verify the inspected Update entry rather than trusting the runtime number alone.
    constexpr std::array<std::uint8_t,15> updateEntry{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x40};
    if (std::memcmp(reinterpret_cast<const void*>(slots[dsi::soundUpdateSlot]),updateEntry.data(),updateEntry.size())!=0) {
        SKSE::log::error("1.7.104 audio Update entry has changed; no hooks installed");
        return false;
    }
    return true;
}

dsi::Vec3 vec(const RE::X3DAUDIO_VECTOR& value) { return {value.x,value.y,value.z}; }
void calculateHook(const RE::X3DAUDIO_HANDLE handle,const RE::X3DAUDIO_LISTENER* listener,const RE::X3DAUDIO_EMITTER* emitter,std::uint32_t flags,RE::X3DAUDIO_DSP_SETTINGS* dsp) {
    originalCalculate(handle,listener,emitter,flags,dsp);
    if (!listener||!emitter||!dsp||!(flags&1)||!dsp->pMatrixCoefficients) return;
    const auto sources=dsp->SrcChannelCount, destinations=dsp->DstChannelCount;
    if (!sources||sources>8||!destinations||destinations>8) return;
    const auto id=reinterpret_cast<std::uintptr_t>(emitter);
    const auto gain=dsi::matrixGain({dsp->pMatrixCoefficients,static_cast<std::size_t>(sources*destinations)},sources,destinations);
    std::unique_lock lock(stateMutex,std::try_to_lock);
    if (!lock.owns_lock()) return;
    tracker.listener({vec(listener->Position),vec(listener->OrientFront),vec(listener->OrientTop)});
    Geometry* cached=nullptr;
    for (auto& item:geometry) if (item.id==id) { cached=&item; break; }
    if (!cached) cached=&*std::min_element(geometry.begin(),geometry.end(),[](auto& a,auto& b){return a.seen<b.seen;});
    if(cached->id!=id) *cached={};
    cached->id=id; cached->position=vec(emitter->Position); cached->matrix=gain; cached->seen=now();
    spatialCalls.fetch_add(1,std::memory_order_relaxed);
}
bool updateHook(RE::BSXAudio2GameSound* sound) {
    const double updateStarted=now();
    const bool result=originalUpdate(sound);
    if (!accepting.load(std::memory_order_relaxed)) return result;
    const auto id=reinterpret_cast<std::uintptr_t>(&sound->emitter);
    // These accesses run inside the engine's own sound Update, never on the render thread.
    bool playing=sound->IsPlaying()&&!sound->IsPaused()&&!sound->IsSoundFinished()&&!sound->IsMusic()&&sound->sourceVoice;
    if(playing) {
        RE::XAUDIO2_VOICE_STATE voiceState{};
        sound->sourceVoice->GetState(&voiceState);
        playing=voiceState.BuffersQueued>0;
    }
    const auto key=resourceKey(sound->resourceID);
    const auto entry=soundKinds.find(key);
    auto kind=entry==soundKinds.end()?dsi::SoundKind{}:entry->second;
    kind=dsi::displayKind(kind);
    float volume=0, master=1;
    if (playing) {
        sound->sourceVoice->GetVolume(&volume);
        if (auto* audio=RE::BSXAudio2GameSound::GetAudioImplementation();audio&&audio->masteringVoice) audio->masteringVoice->GetVolume(&master);
        if(!settings.followAudioVolume) {
            // Match the native source attenuation branch, omitting global/category
            // mixer multipliers. Reading the final voice gain cannot undo a mute.
            const auto* model=sound->outputModel;
            const bool extraDistance=model?
                model->DoGetAttenuatesWithDistance()&&(model->DoGetUsesHRTF()||model->DoGetHasSpeakerBias()):
                sound->soundType.any(static_cast<RE::BSGameSound::SoundType>(5));
            const std::uint32_t attenuation=static_cast<std::uint32_t>(sound->staticAttenuation)+
                sound->systemAttenuation+sound->unk6C+(extraDistance?sound->unk6A:0);
            volume=dsi::visualSourceGain(sound->volume,attenuation,
                sound->flags.any(static_cast<RE::BSGameSound::Flags>(1<<10)));
            master=1;
        }
    }
    std::unique_lock lock(stateMutex,std::try_to_lock);
    if (!lock.owns_lock()||!accepting.load(std::memory_order_relaxed)) return result;
    const double time=now();
    Geometry* cached=nullptr;
    for (auto& item:geometry) if (item.id==id) { cached=&item; break; }
    if(cached&&!cached->bind(key,updateStarted)) cached=nullptr;
    if (!playing || !dsi::hasIndicatorIcon(kind.category)) {
        tracker.stop(id,time,settings);
        // Prepared/paused sounds can have valid geometry before playback begins.
        // Clearing it here loses brief footsteps unless the engine recalculates.
        if(cached&&(sound->IsSoundFinished()||!dsi::hasIndicatorIcon(kind.category))) *cached={};
        return result;
    }
    const bool positional=sound->QPositionSet()&&cached;
    const bool allowed=positional||dsi::permitsNonDirectionalCue(kind.category,dialogueOpen.load(std::memory_order_relaxed));
    const float gain=(positional?cached->matrix:1.f)*volume*master;
    const unsigned status=!allowed?1:(gain*settings.sensitivity<settings.threshold?2:3);
    // Bounded diagnostics: queue on the audio thread, format/write on render.
    // Distinguish missing geometry from quiet sounds and accepted cues.
    if(pendingSpeechCount<pendingSpeech.size()&&
       std::none_of(tracedSpeech.begin(),tracedSpeech.end(),[&](const auto& trace){return trace.key==key&&trace.status==status;})) {
        if(auto path=speechPaths.find(key);path!=speechPaths.end()) {
            tracedSpeech[tracedSpeechNext++%tracedSpeech.size()]={key,status};
            pendingSpeech[pendingSpeechCount++]={&path->second,positional,kind.category,gain,status};
        }
    }
    if(!allowed) { tracker.stop(id,time,settings); return result; }
    if(allowed) {
        if(cached) { cached->bound=true; cached->resource=key; }
        if(kind.category!=dsi::Category::Unknown) categorizedUpdates.fetch_add(1,std::memory_order_relaxed);
        if(kind.category==dsi::Category::Speech) speechUpdates.fetch_add(1,std::memory_order_relaxed);
        tracker.update(id,positional?cached->position:dsi::Vec3{},(positional?cached->matrix:1.f)*volume*master,time,kind,positional);
        matchedUpdates.fetch_add(1,std::memory_order_relaxed);
    }
    return result;
}
void clear(bool resetGeometry=true) {
    accepting.store(false,std::memory_order_relaxed);
    resetEpoch.fetch_add(1,std::memory_order_relaxed);
    std::lock_guard lock(stateMutex);
    if (resetGeometry) { tracker.clear(); geometry={}; } else tracker.clearSounds();
}
float readFloat(const wchar_t* section,const wchar_t* key,float fallback,float minimum,float maximum,const std::wstring& path) {
    wchar_t buffer[64]{};
    GetPrivateProfileStringW(section,key,L"",buffer,64,path.c_str());
    if (!buffer[0]) return fallback;
    wchar_t* end{}; const float value=std::wcstof(buffer,&end);
    while (*end==L' '||*end==L'\t') ++end;
    return end==buffer||*end||!std::isfinite(value)?fallback:std::clamp(value,minimum,maximum);
}
void loadSettings() {
    const auto path=std::filesystem::absolute(L"Data/SKSE/Plugins/DirectionalSoundIndicator.ini").wstring();
    auto read=[&](const wchar_t* section,const wchar_t* key,float fallback,float lo,float hi){return readFloat(section,key,fallback,lo,hi,path);};
    settings.enabled=read(L"Display",L"Enabled",1,0,1)!=0;
    settings.radius=read(L"Display",L"Radius",160,70,400);
    settings.scale=read(L"Display",L"Scale",1,0.5f,2);
    settings.opacity=read(L"Display",L"Opacity",0.95f,0.2f,1);
    settings.centerX=read(L"Display",L"CenterX",0.5f,0.1f,0.9f);
    settings.centerY=read(L"Display",L"CenterY",0.5f,0.1f,0.9f);
    settings.arcMinOpacity=read(L"Display",L"ArcMinOpacity",0.25f,0.2f,1);
    settings.arcThicknessScaling=read(L"Display",L"ArcThicknessScaling",0,0,1)!=0;
    settings.hideInDialogue=read(L"Display",L"HideInDialogue",0,0,1)!=0;
    settings.toggleKey=static_cast<unsigned>(read(L"Display",L"ToggleKey",118,0,255));
    settings.threshold=read(L"Audio",L"Threshold",0.025f,0.001f,1);
    settings.followAudioVolume=read(L"Audio",L"FollowAudioVolume",0,0,1)!=0;
    settings.sensitivity=read(L"Audio",L"Sensitivity",1,0.1f,8);
    settings.hold=read(L"Audio",L"HoldSeconds",0.15f,0,2);
    settings.smoothing=read(L"Display",L"SmoothingSeconds",0.12f,0,0.5f);
    settings.fade=read(L"Audio",L"FadeSeconds",0.65f,0.05f,3);
}
HRESULT STDMETHODCALLTYPE presentHook(IDXGISwapChain* swap,UINT interval,UINT flags) {
    if (swap!=gameSwap||(flags&DXGI_PRESENT_TEST)) return originalPresent(swap,interval,flags);
    auto* ui=RE::UI::GetSingleton();
    dialogueOpen.store(ui&&ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME),std::memory_order_relaxed);
    DXGI_SWAP_CHAIN_DESC desc{}; const bool foreground=SUCCEEDED(swap->GetDesc(&desc))&&GetForegroundWindow()==desc.OutputWindow;
    static bool previousKey=false;
    const bool key=foreground&&settings.toggleKey&&(GetAsyncKeyState(settings.toggleKey)&0x8000);
    if (key&&!previousKey) settings.enabled=!settings.enabled;
    previousKey=key;
    const bool visible=settings.enabled&&foreground&&ui&&!ui->GameIsPaused()&&!ui->IsMenuOpen("Main Menu")&&!ui->IsMenuOpen("Loading Menu")&&!ui->IsMenuOpen("Console")
        &&!(settings.hideInDialogue&&dialogueOpen.load(std::memory_order_relaxed));
    if (!visible) { if (accepting.load()) clear(false); return originalPresent(swap,interval,flags); }
    accepting.store(true,std::memory_order_relaxed);
    static dsi::Frame snapshot;
    static double snapshotTime=-100;
    static std::uint64_t epoch=0;
    const auto currentEpoch=resetEpoch.load(std::memory_order_relaxed);
    if(epoch!=currentEpoch) { snapshot={}; snapshotTime=-100; epoch=currentEpoch; }
    const double time=now();
    std::array<SpeechTrace,8> speechTrace{};
    unsigned speechTraceCount=0;
    {
        std::unique_lock lock(stateMutex,std::try_to_lock);
        if (lock.owns_lock()) {
            snapshot=tracker.frame(time,settings); snapshotTime=time;
            speechTrace=pendingSpeech;speechTraceCount=pendingSpeechCount;pendingSpeechCount=0;
        }
    }
    for(unsigned i=0;i<speechTraceCount;++i)
        SKSE::log::info("{} sound: {} (directional={}, gain={}, status={})",dsi::categoryName(speechTrace[i].category),*speechTrace[i].path,speechTrace[i].positional,speechTrace[i].gain,speechTrace[i].status==1?"no-direction":speechTrace[i].status==2?"below-threshold":"tracked");
    auto frame=time-snapshotTime<=0.1?snapshot:dsi::Frame{};
    if(!dialogueOpen.load(std::memory_order_relaxed)) {
        unsigned visibleCount=0;
        for(unsigned i=0;i<frame.count;++i) if(frame.cues[i].directional||dsi::permitsNonDirectionalCue(frame.cues[i].kind.category,false)) frame.cues[visibleCount++]=frame.cues[i];
        frame.count=visibleCount;
    }
    dsi::renderHud(swap,frame,settings);
    static bool reportedFault=false;
    if(unsigned long code{};!reportedFault&&dsi::hudDisabledByFault(&code)) {
        SKSE::log::error("HUD disabled for this session: exception 0x{:08X} while drawing through the swap chain (likely a swap-chain/frame-generation wrapper). The game was not stopped.",code);
        reportedFault=true;
    }
    static bool reportedIcons=false;
    if(!reportedIcons&&dsi::loadedIconTextureCount()) {
        SKSE::log::info("HUD icons: {} textures, native dragon={}, native hoof={}",dsi::loadedIconTextureCount(),dsi::hasIconTexture(dsi::Category::Dragon),dsi::hasIconTexture(dsi::Category::Hoof));
        SKSE::log::info("Native icon paths: {}",dsi::nativeIconLoadStatus());
        if(!dsi::hasIconTexture(dsi::Category::Dragon)) SKSE::log::error("Native dragon icon failed to load from LOCALAPPDATA/DirectionalSoundIndicator/icons/dragon.png; rerun Prepare-NativeIcons.ps1");
        reportedIcons=true;
    }
    static double lastReport=now();
    static bool reported=false;
    if (!reported&&now()-lastReport>30) {
        const auto count=spatialCalls.load(std::memory_order_relaxed);
        const auto matches=matchedUpdates.load(std::memory_order_relaxed);
        const auto categories=categorizedUpdates.load(std::memory_order_relaxed);
        SKSE::log::info("Audio diagnostic: {} positional calculations, {} matched sound updates, {} categorized updates. Zero positional/matched counts require hook investigation; zero categorized counts mean no resource mappings have matched yet.",count,matches,categories);
        SKSE::log::info("Speech diagnostic: {} verified voice-file updates; broad dialogue-category fallback disabled",speechUpdates.load());
        reported=count>0&&matches>0&&categories>0&&speechUpdates.load()>0; lastReport=now();
    }
    return originalPresent(swap,interval,flags);
}
void install() {
    if (installed) return;
    auto* renderer=RE::BSGraphics::Renderer::GetSingleton();
    if (!renderer) { SKSE::log::error("No renderer; HUD not installed"); return; }
    gameSwap=reinterpret_cast<IDXGISwapChain*>(renderer->GetRuntimeData().renderWindows[0].swapChain);
    const auto import=SKSE::GetIATAddr("X3DAudio1_7.dll","X3DAudioCalculate");
    if (!gameSwap||!import) { SKSE::log::error("Required swap chain or X3DAudioCalculate import absent; hooks not installed"); return; }
    // Resolve and validate every site before making the first change.
    REL::Relocation<std::uintptr_t> soundTable{RE::BSXAudio2GameSound::VTABLE[0]};
    if (!validateSoundLayout(soundTable.address())) return;
    auto* updateSlot=reinterpret_cast<std::uintptr_t*>(soundTable.address())+dsi::soundUpdateSlot;
    auto* presentSlot=*reinterpret_cast<std::uintptr_t**>(gameSwap)+dsi::presentSlotIndex;
    originalCalculate=*reinterpret_cast<Calculate*>(import);
    originalUpdate=reinterpret_cast<Update>(*updateSlot);
    originalPresent=reinterpret_cast<Present>(*presentSlot);
    if (!originalCalculate||!originalUpdate||!originalPresent) { SKSE::log::error("Null hook target; no hooks installed"); return; }
    // Save each original BEFORE writing the hook so concurrent calls always have a valid target.
    REL::safe_write(import,reinterpret_cast<std::uintptr_t>(&calculateHook));
    REL::safe_write(reinterpret_cast<std::uintptr_t>(updateSlot),reinterpret_cast<std::uintptr_t>(&updateHook));
    REL::safe_write(reinterpret_cast<std::uintptr_t>(presentSlot),reinterpret_cast<std::uintptr_t>(&presentHook));
    installed=true;
    SKSE::log::info("Sound and HUD hooks installed. Intensity is an engine gain estimate, not waveform loudness.");
}
}
SKSEPluginLoad(const SKSE::LoadInterface* skse) {
    SKSE::Init(skse);
    // Only the explicitly targeted desktop layouts are accepted; VR and unknown updates fail closed.
    const auto version=REL::Module::get().version();
    if (REL::Module::IsVR()||!dsi::supportsRuntime({version[0],version[1],version[2],version[3]})) {
        SKSE::log::error("Supported Steam runtimes: 1.5.97, 1.6.1170, and 1.7.104"); return false;
    }
    // SKSE packs major/minor/build into the same version integer as the game.
    constexpr std::uint32_t skse231=(2u<<24)|(3u<<16)|(1u<<4);
    if (version==REL::Version{1,7,104,0}&&skse->SKSEVersion()<skse231) {
        SKSE::log::error("Skyrim 1.7.104 requires SKSE64 2.3.1 or later"); return false;
    }
    SKSE::log::info("Directional Sound Indicator loading on Skyrim {}",version.string());
    loadSettings();
    return SKSE::GetMessagingInterface()->RegisterListener([](SKSE::MessagingInterface::Message* message){
        switch (message->type) {
        case SKSE::MessagingInterface::kDataLoaded: loadSoundKinds(); install(); break;
        case SKSE::MessagingInterface::kPreLoadGame:
        case SKSE::MessagingInterface::kNewGame:
        case SKSE::MessagingInterface::kPostLoadGame: clear(); break;
        default: break;
        }
    });
}
