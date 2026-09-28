#pragma once
#include "SoundCategory.h"
#include <d3d11.h>
#include <imgui.h>
namespace dsi {
void initializeIconTextures(ID3D11Device* device);
void releaseIconTextures();
bool drawTextureIcon(ImDrawList* draw, ImVec2 at, float scale, SoundKind kind, float opacity);
}
