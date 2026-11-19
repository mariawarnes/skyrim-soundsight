#include "Hud.h"
#include <imgui.h>
#include <backends/imgui_impl_dx11.h>
#include <chrono>
#include <wrl/client.h>
#include "CategoryIcons.h"
#include "DirectionalArc.h"

namespace dsi {
namespace {
using Microsoft::WRL::ComPtr;
ImGuiContext* hudContext{};
ID3D11Device* device{};
ID3D11DeviceContext* context{};
bool hudFaulted{};
unsigned long faultCode{};
auto lastFrame=std::chrono::steady_clock::now();
ImU32 ink(float opacity) { return IM_COL32(239,248,255,static_cast<int>(255*std::clamp(opacity,0.f,1.f))); }
void draw(const Frame& frame,const Settings& settings,bool demo) {
    auto* list=ImGui::GetForegroundDrawList();
    const auto display=ImGui::GetIO().DisplaySize;
    const float scale=settings.scale*display.y/1080.f;
    const ImVec2 center{display.x*settings.centerX,display.y*settings.centerY};
    const float radius=settings.radius*scale;
    if(demo&&settings.previewFades) {
        constexpr float fades[]{1.f,0.5f,0.2f,0.05f};
        for(int row=0;row<2;++row) for(int col=0;col<4;++col) {
            const ImVec2 origin{display.x*(col+0.5f)/4,240.f+row*340.f};
            const auto color=row?IM_COL32(221,74,90,static_cast<int>(255*fades[col])):ink(fades[col]);
            drawDirectionalArc(list,origin,130.f,0,4.f,1.f,color);
            drawCategoryIcon(list,{origin.x,origin.y-190.f},1.7f,{row?Category::Dragon:Category::Hoof,row!=0},fades[col]);
        }
        return;
    }
    if(demo&&settings.previewLegend) {
        constexpr SoundKind legend[]{
            {Category::Speech,true},{Category::Creature,true},{Category::Dragon,true},
            {Category::Weapon,true},{Category::Bow,true},{Category::Spell,true},
            {Category::Shout,true},{Category::Trap,true},{Category::Fire,true},
            {Category::Footstep,false},{Category::Speech,false},{Category::Creature,false},
            {Category::Hoof,false},{Category::Cart,false},{Category::Door,false},
            {Category::Machinery,false},{Category::Fire,false},{Category::Water,false},{Category::Splash,false},
            {Category::Undead,true},{Category::Daedra,true},{Category::Humanoid,true},
            {Category::Giant,true},{Category::Nature,true},{Category::Spirit,true},{Category::Construct,true}};
        for(unsigned i=0;i<std::size(legend);++i) {
            const ImVec2 pos{display.x*(0.1f+0.2f*(i%5)),65.f+(i/5)*110.f};
            drawCategoryIcon(list,pos,1.6f,legend[i]);
        }
        return;
    }
    for (unsigned i=0;i<frame.count;++i) {
        const auto& cue=frame.cues[i];
        if(!hasIndicatorIcon(cue.kind.category)) continue;
        const float arcAlpha=arcOpacity(cue,settings);
        if(!cue.directional) {
            drawCategoryIcon(list,{center.x,center.y+(cue.kind.category==Category::Dragon?72:36)*scale},scale,cue.kind,arcAlpha);
            continue;
        }
        const ImVec2 radial{std::sin(cue.angle),-std::cos(cue.angle)};
        const ImVec2 point{center.x+(radius+18*scale)*radial.x,center.y+(radius+18*scale)*radial.y};
        if(cue.kind.category!=Category::Unknown) drawCategoryIcon(list,point,scale,cue.kind,arcAlpha);
        const float thickness=(settings.arcThicknessScaling?3+5*cue.intensity:4)*scale;
        const auto arcColor=cue.kind.urgent?IM_COL32(221,74,90,static_cast<int>(255*arcAlpha)):ink(arcAlpha);
        drawDirectionalArc(list,center,radius-16*scale,cue.angle,thickness,scale,arcColor);
    }
}
}
void shutdownHud() {
    if (!hudContext) return;
    auto* previous=ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(hudContext);
    releaseIconTextures();
    ImGui_ImplDX11_Shutdown();
    ImGui::DestroyContext(hudContext);
    ImGui::SetCurrentContext(previous==hudContext?nullptr:previous);
    hudContext=nullptr;
    if (context) context->Release();
    if (device) device->Release();
    context=nullptr; device=nullptr;
}
namespace {
void renderHudUnguarded(IDXGISwapChain* swapChain,const Frame& frame,const Settings& settings,bool demo) {
    // Take the device from the back buffer itself. Wrappers around the game's swap chain
    // (frame generation, upscalers) can hand out a different device or context than the one
    // we cached, and drawing through a mismatched pair crashes inside d3d11.
    ComPtr<ID3D11Texture2D> buffer;
    if (FAILED(swapChain->GetBuffer(0,__uuidof(ID3D11Texture2D),reinterpret_cast<void**>(buffer.GetAddressOf())))) return;
    ComPtr<ID3D11Device> currentDevice;
    buffer->GetDevice(&currentDevice);
    if (!currentDevice) return;
    ComPtr<ID3D11DeviceContext> currentContext;
    currentDevice->GetImmediateContext(&currentContext);
    if (!currentContext) return;
    if (hudContext&&(device!=currentDevice.Get()||context!=currentContext.Get())) shutdownHud();
    auto* previous=ImGui::GetCurrentContext();
    if (!hudContext) {
        device=currentDevice.Detach(); context=currentContext.Detach();
        hudContext=ImGui::CreateContext();
        auto& io=ImGui::GetIO();
        io.IniFilename=nullptr; io.LogFilename=nullptr;
        if (!ImGui_ImplDX11_Init(device,context)) { shutdownHud(); ImGui::SetCurrentContext(previous); return; }
        initializeIconTextures(device);
    } else ImGui::SetCurrentContext(hudContext);
    D3D11_TEXTURE2D_DESC desc{}; buffer->GetDesc(&desc);
    ComPtr<ID3D11RenderTargetView> target;
    if (FAILED(device->CreateRenderTargetView(buffer.Get(),nullptr,&target))) { ImGui::SetCurrentContext(previous); return; }
    buffer.Reset(); // Do not retain a backbuffer reference across ResizeBuffers.
    const auto now=std::chrono::steady_clock::now();
    auto& io=ImGui::GetIO(); io.DisplaySize={static_cast<float>(desc.Width),static_cast<float>(desc.Height)};
    io.DeltaTime=std::clamp(std::chrono::duration<float>(now-lastFrame).count(),0.001f,0.1f); lastFrame=now;
    ImGui_ImplDX11_NewFrame(); ImGui::NewFrame();
    if (settings.enabled||demo) draw(frame,settings,demo);
    ImGui::Render();
    ID3D11RenderTargetView* oldTargets[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]{};
    ID3D11DepthStencilView* oldDepth{};
    context->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT,oldTargets,&oldDepth);
    auto* targetView=target.Get();
    context->OMSetRenderTargets(1,&targetView,nullptr);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    context->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT,oldTargets,oldDepth);
    for (auto* old:oldTargets) if (old) old->Release();
    if (oldDepth) oldDepth->Release();
    ImGui::SetCurrentContext(previous);
}
#ifdef _MSC_VER
// No C++ objects with destructors may live in a function that uses __try.
bool renderHudGuarded(IDXGISwapChain* swapChain,const Frame& frame,const Settings& settings,bool demo) {
    __try { renderHudUnguarded(swapChain,frame,settings,demo); return true; }
    __except(EXCEPTION_EXECUTE_HANDLER) { faultCode=GetExceptionCode(); return false; }
}
#else
bool renderHudGuarded(IDXGISwapChain* swapChain,const Frame& frame,const Settings& settings,bool demo) {
    renderHudUnguarded(swapChain,frame,settings,demo); return true;
}
#endif
}
void renderHud(IDXGISwapChain* swapChain,const Frame& frame,const Settings& settings,bool demo) {
    if (hudFaulted) return;
    // A fault inside the graphics driver or a wrapper layer would otherwise take the game down.
    // Abandon the HUD for this session instead; the D3D objects are in an unknown state, so
    // they are deliberately leaked rather than released.
    if (!renderHudGuarded(swapChain,frame,settings,demo)) hudFaulted=true;
}
bool hudDisabledByFault(unsigned long* code) {
    if (code) *code=faultCode;
    return hudFaulted;
}
}



