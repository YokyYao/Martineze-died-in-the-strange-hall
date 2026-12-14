#pragma once
#include <cmath>
#include <cstdint>

// Shared by the catalogue, the streaming voice and the gondola. Frame 0 is the
// first sample of the corresponding recorded waveform, after its editing trims.
struct FRainArticulation {
    float Jaw,Funnel,Spread,Seal;
    constexpr FRainArticulation(float j=0.f,float r=0.f,float w=0.f,float b=0.f)
        :Jaw(j),Funnel(r),Spread(w),Seal(b){}
    static FRainArticulation At(const std::uint8_t* keys,int n,float seconds){
        if(!keys||n<1||!std::isfinite(seconds)||seconds<0.f||seconds*60.f>=float(n))return {};
        float sample=seconds*60.f;
        int i=int(sample);
        auto value=[&](int c){
            float a=keys[i*4+c];
            float b=i+1<n?keys[i*4+4+c]:0.f;
            return (a+(sample-i)*(b-a))/255.f;
        };
        return {value(0),value(1),value(2),value(3)};
    }
};
