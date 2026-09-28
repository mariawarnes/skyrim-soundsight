#pragma once
#include <imgui.h>
#include <cmath>
#include <algorithm>
#include <array>
namespace dsi {
// Coloured centre, border and antialias fringe are adjacent mesh bands.
// No translucent black stroke sits underneath the coloured stroke.
inline void drawDirectionalArc(ImDrawList* draw,ImVec2 center,float radius,float bearing,
                               float thickness,float scale,ImU32 color) {
    constexpr int tailSegments=12;
    constexpr int count=2*(tailSegments+1)+1;
    constexpr float halfSpan=0.55f,shoulder=0.09f;
    std::array<ImVec2,count> points{};
    std::array<float,count> angles{};
    for(int i=0;i<count;++i) {
        float offset;
        if(i<=tailSegments) offset=-halfSpan+(halfSpan-shoulder)*i/tailSegments;
        else if(i==tailSegments+1) offset=0;
        else offset=shoulder+(halfSpan-shoulder)*(i-tailSegments-2)/tailSegments;
        const float r=radius+(i==tailSegments+1?14*scale:0);
        angles[i]=offset;
        points[i]={center.x+std::sin(bearing+offset)*r,center.y-std::cos(bearing+offset)*r};
    }
    auto normal=[](ImVec2 a,ImVec2 b) {
        const float dx=b.x-a.x,dy=b.y-a.y;
        const float length=std::max(std::hypot(dx,dy),0.0001f);
        return ImVec2{-dy/length,dx/length};
    };
    const float half=std::max(2.f*scale,thickness)/2;
    const float border=3.5f*scale,aa=std::min(0.75f,half*0.5f);
    const std::array<float,8> offsets{-half-border-aa,-half-border,-half-aa/2,-half+aa/2,
                                     half-aa/2,half+aa/2,half+border,half+border+aa};
    const unsigned alpha=(color>>IM_COL32_A_SHIFT)&255;
    const ImU32 black=IM_COL32(0,0,0,static_cast<int>(alpha*0.55f));
    const std::array<ImU32,8> colours{0,black,black,color,color,black,black,0};
    draw->PrimReserve((count-1)*7*6,count*8);
    const unsigned base=draw->_VtxCurrentIdx;
    const ImVec2 uv=ImGui::GetFontTexUvWhitePixel();
    for(int i=0;i<count;++i) {
        auto n1=normal(points[std::max(0,i-1)],points[i?i:1]);
        auto n2=normal(points[i==count-1?i-1:i],points[std::min(count-1,i+1)]);
        ImVec2 miter{n1.x+n2.x,n1.y+n2.y};
        const float length=std::max(std::hypot(miter.x,miter.y),0.0001f);
        miter.x/=length;miter.y/=length;
        const float factor=1/std::max(0.25f,miter.x*n2.x+miter.y*n2.y);
        const float t=std::clamp((1-std::abs(angles[i])/halfSpan)/0.7f,0.f,1.f);
        const float fade=t*t*(3-2*t);
        for(int j=0;j<8;++j) {
            const auto a=static_cast<ImU32>(((colours[j]>>IM_COL32_A_SHIFT)&255)*fade);
            const auto c=(colours[j]&~IM_COL32_A_MASK)|(a<<IM_COL32_A_SHIFT);
            draw->PrimWriteVtx({points[i].x+miter.x*offsets[j]*factor,points[i].y+miter.y*offsets[j]*factor},uv,c);
        }
    }
    for(int i=0;i<count-1;++i) for(int j=0;j<7;++j) {
        const auto a=static_cast<ImDrawIdx>(base+i*8+j),b=static_cast<ImDrawIdx>(base+(i+1)*8+j);
        draw->PrimWriteIdx(a);draw->PrimWriteIdx(b);draw->PrimWriteIdx(a+1);
        draw->PrimWriteIdx(a+1);draw->PrimWriteIdx(b);draw->PrimWriteIdx(b+1);
    }
}
}
