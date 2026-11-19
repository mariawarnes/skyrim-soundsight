#pragma once
#include "Indicator.h"
#include <d3d11.h>
#include <dxgi.h>
namespace dsi {
// No window procedure or input hooks: the overlay never consumes game controls.
void renderHud(IDXGISwapChain* swapChain,const Frame& frame,const Settings& settings,bool demo=false);
void shutdownHud();
// True once a fault inside the D3D11 draw path switched the HUD off for the session.
bool hudDisabledByFault(unsigned long* code=nullptr);
unsigned loadedIconTextureCount();
bool hasIconTexture(Category category);
const char* nativeIconLoadStatus();
}
