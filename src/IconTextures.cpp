#include "IconTextures.h"
#include "GeneratedIcons.h"
#include "IconOutline.h"
#include "../third_party/lodepng/lodepng.h"
#include <wrl/client.h>
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <vector>
#include <sstream>

namespace dsi {
namespace {
using Microsoft::WRL::ComPtr;
struct Icon { ComPtr<ID3D11ShaderResourceView> view; float width{},height{}; };
std::array<Icon,static_cast<size_t>(Category::Count)> icons;
std::string nativeStatus;
bool load(ID3D11Device* device,const unsigned char* bytes,size_t size,Category category) {
    unsigned w{},h{};lodepng::State state;
    if(lodepng_inspect(&w,&h,&state,bytes,size)||!w||!h||w>4096||h>4096) return false;
    std::vector<unsigned char> rgba;
    if(lodepng::decode(rgba,w,h,bytes,size)) return false;
    // Trim transparent export canvas, preserving the native glyph's proportions and details.
    UINT left=w,top=h,right=0,bottom=0;
    for(UINT y=0;y<h;++y) for(UINT x=0;x<w;++x) if(rgba[(size_t(y)*w+x)*4+3]) {
        left=std::min(left,x);top=std::min(top,y);right=std::max(right,x+1);bottom=std::max(bottom,y+1);
    }
    if(left>=right||top>=bottom) return false;
    const UINT cw=right-left,ch=bottom-top;
    std::vector<unsigned char> cropped(size_t(cw)*ch*4);
    for(unsigned y=0;y<ch;++y) std::copy_n(rgba.data()+(size_t(top+y)*w+left)*4,cw*4,cropped.data()+size_t(y)*cw*4);
    const unsigned padding=std::max(1u,static_cast<unsigned>(std::ceil(std::max(cw,ch)/28.f)));
    auto composite=outlinedIcon(cropped,cw,ch,padding);
    const unsigned tw=cw+2*padding,th=ch+2*padding;
    D3D11_TEXTURE2D_DESC desc{};desc.Width=tw;desc.Height=th;desc.MipLevels=0;desc.ArraySize=1;
    desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_DEFAULT;
    desc.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;desc.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
    ComPtr<ID3D11Texture2D> texture;
    if(FAILED(device->CreateTexture2D(&desc,nullptr,&texture))) return false;
    auto& icon=icons[static_cast<size_t>(category)];
    if(SUCCEEDED(device->CreateShaderResourceView(texture.Get(),nullptr,&icon.view))) {
        ComPtr<ID3D11DeviceContext> context;device->GetImmediateContext(&context);
        context->UpdateSubresource(texture.Get(),0,nullptr,composite.data(),tw*4,0);
        context->GenerateMips(icon.view.Get());
        const float largest=static_cast<float>(std::max(cw,ch));icon.width=28.f*tw/largest;icon.height=28.f*th/largest;
        return true;
    }
    return false;
}
}
void releaseIconTextures() { for(auto& icon:icons) icon=Icon{}; }
unsigned loadedIconTextureCount() {
    return static_cast<unsigned>(std::count_if(icons.begin(),icons.end(),[](const Icon& icon){return icon.view.Get()!=nullptr;}));
}
bool hasIconTexture(Category category) {
    const auto index=static_cast<size_t>(category);
    return index<icons.size()&&icons[index].view.Get()!=nullptr;
}
const char* nativeIconLoadStatus() { return nativeStatus.c_str(); }
void initializeIconTextures(ID3D11Device* device) {
    releaseIconTextures();
    for(const auto& source:embeddedIcons) load(device,source.bytes,source.size,source.category);
    std::array<wchar_t,32768> local{};
    const auto length=GetEnvironmentVariableW(L"LOCALAPPDATA",local.data(),static_cast<DWORD>(local.size()));
    std::vector<std::filesystem::path> caches{std::filesystem::path(L"Data/SKSE/Plugins/DirectionalSoundIndicator/icons")};
    if(length&&length<local.size()) caches.push_back(std::filesystem::path(local.data())/L"DirectionalSoundIndicator"/L"icons");
    std::ostringstream status;
    for(const auto& source:std::array{std::pair{Category::Dragon,L"dragon.png"},std::pair{Category::Hoof,L"hoof.png"},std::pair{Category::Giant,L"giant.png"},std::pair{Category::Nature,L"nature.png"}}) {
      for(const auto& cache:caches) {
        status<<"["<<(cache/source.second).string()<<": ";
        std::ifstream input(cache/source.second,std::ios::binary|std::ios::ate);
        if(!input) { status<<"open failed] ";continue; }
        const auto size=input.tellg();if(size<=0||size>4*1024*1024) {status<<"invalid size] ";continue;}
        std::vector<unsigned char> png(static_cast<size_t>(size));input.seekg(0);
        const bool loaded=input.read(reinterpret_cast<char*>(png.data()),size)&&load(device,png.data(),png.size(),source.first);
        status<<(loaded?"loaded] ":"decode/texture failed] ");
        if(loaded) break;
      }
    }
    nativeStatus=status.str();
}
bool drawTextureIcon(ImDrawList* draw,ImVec2 at,float scale,SoundKind kind,float opacity) {
    const auto index=static_cast<size_t>(kind.category);if(index>=icons.size()) return false;
    const auto& icon=icons[index];if(!icon.view) return false;
    const int alpha=static_cast<int>(255*std::clamp(opacity,0.f,1.f));
    const ImU32 tint=kind.urgent?IM_COL32(221,74,90,alpha):IM_COL32(239,248,255,alpha);
    const ImVec2 a{at.x-icon.width*scale/2,at.y-icon.height*scale/2},b{at.x+icon.width*scale/2,at.y+icon.height*scale/2};
    const auto id=static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(icon.view.Get()));
    // Outline is precomposited; one draw applies the cue opacity exactly once.
    draw->AddImage(id,a,b,{0,0},{1,1},tint);return true;
}
}



