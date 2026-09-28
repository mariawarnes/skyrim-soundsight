#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "Hud.h"
#include <chrono>
#include <iostream>
#include <fstream>
#include <vector>
#include <string_view>

bool saveFrame(IDXGISwapChain* swap,ID3D11Device* device,ID3D11DeviceContext* context) {
    ID3D11Texture2D* back{};
    if (FAILED(swap->GetBuffer(0,__uuidof(ID3D11Texture2D),reinterpret_cast<void**>(&back)))) return false;
    D3D11_TEXTURE2D_DESC desc{}; back->GetDesc(&desc);
    desc.Usage=D3D11_USAGE_STAGING; desc.BindFlags=0; desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ; desc.MiscFlags=0;
    ID3D11Texture2D* staging{};
    if (FAILED(device->CreateTexture2D(&desc,nullptr,&staging))) { back->Release(); return false; }
    context->CopyResource(staging,back); back->Release();
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (FAILED(context->Map(staging,0,D3D11_MAP_READ,0,&mapped))) { staging->Release(); return false; }
    BITMAPFILEHEADER file{}; BITMAPINFOHEADER info{};
    file.bfType=0x4d42; file.bfOffBits=sizeof(file)+sizeof(info); file.bfSize=file.bfOffBits+desc.Width*desc.Height*4;
    info.biSize=sizeof(info); info.biWidth=desc.Width; info.biHeight=-static_cast<LONG>(desc.Height);
    info.biPlanes=1; info.biBitCount=32; info.biCompression=BI_RGB;
    std::ofstream out("IndicatorPreview.bmp",std::ios::binary);
    out.write(reinterpret_cast<const char*>(&file),sizeof(file)); out.write(reinterpret_cast<const char*>(&info),sizeof(info));
    std::vector<unsigned char> row(desc.Width*4);
    for (UINT y=0;y<desc.Height;++y) {
        const auto* pixels=static_cast<const unsigned char*>(mapped.pData)+y*mapped.RowPitch;
        for (UINT x=0;x<desc.Width;++x) { row[x*4]=pixels[x*4+2]; row[x*4+1]=pixels[x*4+1]; row[x*4+2]=pixels[x*4]; row[x*4+3]=255; }
        out.write(reinterpret_cast<const char*>(row.data()),static_cast<std::streamsize>(row.size()));
    }
    context->Unmap(staging,0); staging->Release();
    return out.good();
}

LRESULT CALLBACK windowProc(HWND window,UINT message,WPARAM wParam,LPARAM lParam) {
    if (message==WM_DESTROY) { PostQuitMessage(0); return 0; }
    if (message==WM_KEYDOWN&&wParam==VK_ESCAPE) { DestroyWindow(window); return 0; }
    return DefWindowProcW(window,message,wParam,lParam);
}
int main(int argc,char** argv) {
    const bool smoke=argc>1;
    auto instance=GetModuleHandleW(nullptr);
    WNDCLASSW klass{}; klass.lpfnWndProc=windowProc; klass.hInstance=instance;
    klass.lpszClassName=L"DirectionalSoundIndicatorDemo"; klass.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    RegisterClassW(&klass);
    auto window=CreateWindowExW(0,klass.lpszClassName,L"Skyrim sound indicator - simulated audio preview",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1280,800,nullptr,nullptr,instance,nullptr);
    if (!window) return 1;
    DXGI_SWAP_CHAIN_DESC swapDesc{};
    swapDesc.BufferCount=2; swapDesc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    swapDesc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT; swapDesc.OutputWindow=window;
    swapDesc.SampleDesc.Count=1; swapDesc.Windowed=TRUE; swapDesc.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
    IDXGISwapChain* swap{}; ID3D11Device* device{}; ID3D11DeviceContext* context{};
    auto result=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&swapDesc,&swap,&device,nullptr,&context);
    if (FAILED(result)) result=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&swapDesc,&swap,&device,nullptr,&context);
    if (FAILED(result)) { std::cerr<<"D3D11 initialization failed\n"; DestroyWindow(window); return 2; }
    if (!smoke) ShowWindow(window,SW_SHOW);
    dsi::Settings settings; dsi::Tracker tracker;
    const bool requireNative=argc>1&&std::string_view(argv[1])=="--native-icon-legend";
    settings.previewLegend=argc>1&&(std::string_view(argv[1])=="--icon-legend"||requireNative);
    settings.arcThicknessScaling=argc>1&&std::string_view(argv[1])=="--thick-arcs";
    settings.previewFades=argc>1&&std::string_view(argv[1])=="--fade-check";
    const auto start=std::chrono::steady_clock::now();
    bool running=true, previousKey=false; unsigned frames=0; UINT width=0,height=0;
    while (running) {
        MSG message{};
        while (PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) { if (message.message==WM_QUIT) running=false; TranslateMessage(&message); DispatchMessageW(&message); }
        if (!running) break;
        RECT rect{}; GetClientRect(window,&rect);
        if (rect.right==0||rect.bottom==0) { Sleep(20); continue; }
        if (width!=static_cast<UINT>(rect.right)||height!=static_cast<UINT>(rect.bottom)) {
            width=rect.right; height=rect.bottom;
            context->OMSetRenderTargets(0,nullptr,nullptr);
            if (FAILED(swap->ResizeBuffers(0,width,height,DXGI_FORMAT_UNKNOWN,0))) return 3;
        }
        bool key=(GetAsyncKeyState(VK_F7)&0x8000)!=0;
        if (key&&!previousKey) settings.enabled=!settings.enabled;
        previousKey=key;
        const double time=smoke?1.2:std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
        const float angle=static_cast<float>(time)*0.5f;
        tracker.update(1,{std::sin(angle)*10,0,std::cos(angle)*10},0.05f+0.8f*(0.5f+0.5f*std::sin(angle)),time);
        tracker.update(2,{-8,8,-5},0.25f,time,{dsi::Category::Water,false});
        if (smoke||std::fmod(time,3)<0.15) tracker.update(3,{8,-7,5},0.75f,time,{dsi::Category::Trap,true});
        tracker.update(4,{5,0,10},0.3f,time,{dsi::Category::Speech,false});
        tracker.update(5,{-9,0,2},0.8f,time,dsi::displayKind({dsi::Category::Weapon,false}));
        tracker.update(6,{4,0,-10},0.6f,time,dsi::displayKind({dsi::Category::Creature,true}));
        tracker.update(7,{},0.7f,time,dsi::displayKind({dsi::Category::Dragon,true}),false);
        ID3D11Texture2D* back{}; ID3D11RenderTargetView* target{};
        if (FAILED(swap->GetBuffer(0,__uuidof(ID3D11Texture2D),reinterpret_cast<void**>(&back)))) return 4;
        result=device->CreateRenderTargetView(back,nullptr,&target); back->Release(); if (FAILED(result)) return 5;
        const float dark[]{0.035f,0.055f,0.07f,1},grey[]{0.65f,0.65f,0.65f,1};
        context->ClearRenderTargetView(target,settings.previewFades?grey:dark); target->Release();
        dsi::renderHud(swap,tracker.frame(time,settings),settings,true);
        if(smoke&&dsi::loadedIconTextureCount()<(requireNative?23u:21u)) {
            std::cerr<<"Icon texture loading failed: "<<dsi::loadedIconTextureCount()<<" loaded\n";return 7;
        }
        if (smoke&&frames==4&&!saveFrame(swap,device,context)) return 6;
        swap->Present(smoke?0:1,0);
        if (smoke&&++frames>=5) running=false;
    }
    dsi::shutdownHud(); context->Release(); device->Release(); swap->Release();
    if (IsWindow(window)) DestroyWindow(window);
    std::cout<<"HUD demo completed successfully\n";
}
