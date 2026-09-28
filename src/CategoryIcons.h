#pragma once
#include "SoundCategory.h"
#include "IconTextures.h"
#include <imgui.h>
#include <cmath>
namespace dsi {
// Vector pictograms avoid font/emoji dependencies and stay crisp at HUD scale.
inline void drawCategoryIcon(ImDrawList* d, ImVec2 at, float scale, SoundKind kind,float opacity=1.f) {
    if(drawTextureIcon(d,at,scale,kind,opacity)) return;
    const int alpha=static_cast<int>(255*std::clamp(opacity,0.f,1.f));
    const ImU32 color=kind.urgent?IM_COL32(221,74,90,alpha):IM_COL32(239,248,255,alpha);
    auto p=[&](float x,float y){return ImVec2{at.x+x*scale,at.y+y*scale};};
    // Draw the complete outline first so adjoining strokes cannot erase each other.
    for(int pass=0;pass<2;++pass) {
    const auto stroke=pass?color:IM_COL32(0,0,0,alpha);
    const float thickness=(pass?2.5f:5.f)*scale;
    auto line=[&](float x,float y,float a,float b){d->AddLine(p(x,y),p(a,b),stroke,thickness);};
    auto circle=[&](float x,float y,float r){d->AddCircleFilled(p(x,y),(r+(pass?0.f:1.4f))*scale,stroke,16);};
    switch(kind.category) {
    case Category::Speech:
        line(-10,-8,10,-8);line(10,-8,10,5);line(10,5,-1,5);line(-1,5,-7,11);line(-7,11,-7,5);line(-7,5,-10,5);line(-10,5,-10,-8);break;
    case Category::Creature:
        circle(0,4,6);circle(-8,-3,3);circle(-3,-8,3);circle(4,-8,3);circle(9,-2,3);break;
    case Category::Dragon:
        line(-11,8,-7,-10);line(-7,-10,11,-3);line(11,-3,5,0);line(5,0,5,7);line(5,7,-1,3);line(-1,3,-5,10);line(-5,10,-11,8);line(-7,-10,-1,3);line(-7,-10,5,0);break;
    case Category::Weapon:
        for(float rotation : {-0.785398f,0.785398f}) {
            auto swordPoint=[&](float x,float y){return p(x*std::cos(rotation)-y*std::sin(rotation),x*std::sin(rotation)+y*std::cos(rotation));};
            const ImVec2 blade[]{swordPoint(0,-14),swordPoint(2,-10),swordPoint(2,3),swordPoint(-2,3),swordPoint(-2,-10)};
            d->AddConvexPolyFilled(blade,5,stroke);
            if(!pass) d->AddPolyline(blade,5,stroke,ImDrawFlags_Closed,2.5f*scale);
            d->AddLine(swordPoint(-5,4),swordPoint(5,4),stroke,thickness);
            d->AddLine(swordPoint(0,4),swordPoint(0,11),stroke,thickness);
        }break;
    case Category::Bow:
        line(-12,0,12,0);line(12,0,5,-6);line(12,0,5,6);line(-10,0,-14,-5);line(-10,0,-14,5);break;
    case Category::Spell:
        line(-5,10,-10,1);line(-10,1,-6,-1);line(-6,-1,-3,3);line(-3,3,-3,-9);line(1,2,1,-11);line(5,2,5,-8);line(9,2,9,-5);line(9,2,7,10);line(7,10,-5,10);circle(-9,-9,2);circle(11,-12,2);break;
    case Category::Shout:
        for(int i=-2;i<=2;++i) line(i*5.f,-(12-std::abs(i)*4.f),i*5.f,12-std::abs(i)*4.f);break;
    case Category::Trap:
        line(-12,4,0,-2);line(0,-2,12,4);line(12,4,0,10);line(0,10,-12,4);line(0,-12,0,-6);line(-8,-10,-5,-5);line(8,-10,5,-5);break;
    case Category::Fire:
        line(0,-12,-8,0);line(-8,0,-9,7);line(-9,7,-3,12);line(-3,12,5,11);line(5,11,10,4);line(10,4,5,-5);line(5,-5,3,1);line(3,1,0,-12);line(-3,7,0,2);line(0,2,3,8);break;
    case Category::Footstep:
        for(int foot=0;foot<2;++foot) {
            float x=foot?5.f:-5.f, y=foot?2.f:-5.f, edge=pass?0.f:1.4f;
            d->AddEllipseFilled(p(x,y),{(3+edge)*scale,(5+edge)*scale},stroke,foot?0.2f:-0.2f,16);
            d->AddEllipseFilled(p(x,y+7),{(2.5f+edge)*scale,(2+edge)*scale},stroke,0,16);
        }break;
    case Category::Hoof:
        line(-9,8,-10,-3);line(-10,-3,-6,-10);line(-6,-10,6,-10);line(6,-10,10,-3);line(10,-3,9,8);line(9,8,5,8);line(-9,8,-5,8);break;
    case Category::Cart:
        d->AddCircle(at,11*scale,stroke,24,thickness);
        line(-10,0,10,0);line(0,-10,0,10);line(-7,-7,7,7);line(-7,7,7,-7);break;
    case Category::Door:
        line(-8,11,-8,-11);line(-8,-11,8,-11);line(8,-11,8,11);line(8,11,-8,11);circle(4,1,1.5f);break;
    case Category::Machinery: {
        ImVec2 teeth[32];
        for(int i=0;i<32;++i) {
            const float angle=(i/4)*0.785398f+(i%4-1.5f)*0.196350f;
            const float radius=(i%4==1||i%4==2)?12.f:8.5f;
            teeth[i]=p(std::sin(angle)*radius,std::cos(angle)*radius);
        }
        d->AddPolyline(teeth,32,stroke,ImDrawFlags_Closed,thickness);
        d->AddCircle(at,3.5f*scale,stroke,20,thickness);
        break;
    }
    case Category::Water:
        line(0,-12,-9,3);line(-9,3,-7,9);line(-7,9,0,12);line(0,12,7,9);line(7,9,9,3);line(9,3,0,-12);break;
    case Category::Splash:
        // Falling droplets and shallow elliptical ripples, without a crown outline.
        d->AddEllipse(p(0,7),{11*scale,3.5f*scale},stroke,0,24,thickness);
        d->AddEllipse(p(0,7),{4*scale,1.2f*scale},stroke,0,20,thickness);
        circle(0,-4,2.5f);line(0,-10,0,-5);
        circle(-8,-1,1.8f);circle(8,-5,1.8f);break;
    default:
        break; // Unknown sounds use the pointed directional arc without an icon.
    }
    }
}
}



