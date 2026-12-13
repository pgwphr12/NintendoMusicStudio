#pragma once
// Corrscope 0.11.1 renderer.py: gen_circular_cmap/freq_to_color;
// generate/__init__.py: spectral_colors. Copyright 2018-2020+, nyanpasu64.
// BSD-2-Clause; original source and license: third_party/corrscope.
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace ngmv {
// Return Windows COLORREF byte order. Reproduce Matplotlib's N=256,
// gamma=1 circular LUT instead of introducing an unrelated HSV rainbow.
inline uint32_t corrscopePitchColor(double hz,uint32_t fallback) {
    if(!std::isfinite(hz)||hz<=0)return fallback;
    const double key=12*std::log2(hz/440.)+69;
    if(!std::isfinite(key))return fallback;
    const double phase=std::fmod(key,12.)/12.;
    const int index=phase<0?0:std::min(255,int(phase*256));
    static constexpr std::array<uint32_t,13> palette={
        0xff8189,0xff9155,0xffba37,0xf7ff52,0x95ff85,0x16ffc1,
        0x00ffff,0x4dccff,0x86acff,0xb599ff,0xed96ff,0xff87ca,0xff8189};
    const double at=index*12./255.;
    const int a=std::min(11,int(at));const double mix=at-a;
    uint32_t color=0;
    for(int channel=0;channel<3;++channel){
        const int shift=16-channel*8;
        const int first=(palette[size_t(a)]>>shift)&255,last=(palette[size_t(a+1)]>>shift)&255;
        color|=uint32_t(std::lround(first+(last-first)*mix))<<(channel*8);
    }
    return color;
}
}
