#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
namespace dsi {
// Composite outline and glyph once in straight-alpha RGBA. Applying opacity to
// this single image fades every pixel equally, without repeated shadow draws.
inline std::vector<unsigned char> outlinedIcon(const std::vector<unsigned char>& pixels,unsigned width,unsigned height,unsigned radius) {
    const unsigned w=width+2*radius,h=height+2*radius;
    std::vector<unsigned char> out(size_t(w)*h*4),horizontal(size_t(w)*h),mask(size_t(w)*h);
    for(unsigned y=0;y<height;++y) for(unsigned x=0;x<width;++x)
        std::copy_n(&pixels[(size_t(y)*width+x)*4],4,&out[(size_t(y+radius)*w+x+radius)*4]);
    for(unsigned y=0;y<h;++y) for(unsigned x=0;x<w;++x) {
        unsigned char a=0;
        for(unsigned xx=x>radius?x-radius:0;xx<=std::min(w-1,x+radius);++xx) a=std::max(a,out[(size_t(y)*w+xx)*4+3]);
        horizontal[size_t(y)*w+x]=a;
    }
    for(unsigned y=0;y<h;++y) for(unsigned x=0;x<w;++x) {
        unsigned char a=0;
        for(unsigned yy=y>radius?y-radius:0;yy<=std::min(h-1,y+radius);++yy) a=std::max(a,horizontal[size_t(yy)*w+x]);
        mask[size_t(y)*w+x]=a;
    }
    for(size_t i=0;i<mask.size();++i) {
        const float original=out[i*4+3]/255.f;
        const float alpha=original+0.55f*(mask[i]/255.f)*(1-original);
        if(alpha>0) for(unsigned c=0;c<3;++c) out[i*4+c]=static_cast<unsigned char>(std::lround(out[i*4+c]*original/alpha));
        out[i*4+3]=static_cast<unsigned char>(std::lround(alpha*255));
    }
    return out;
}
}
