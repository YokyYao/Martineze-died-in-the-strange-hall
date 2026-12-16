// Generated from Unreal/swell.py. Ship-frame rest coordinates and output
// in metres, t in seconds. The ship's extra pressure wave is applied later.
#pragma once
#include <cmath>
namespace Voyage { namespace Swell {
namespace Detail {
inline float Smooth(float a,float b,float v){
    const float u=v<=a ? 0.f : (v>=b ? 1.f : (v-a)/(b-a));
    return u*u*(3.f-2.f*u);
}
inline float Hull(float x,float y){
    const float v=std::abs(x), u=v>=16.20f?1.f:v/16.20f;
    const float p=u*u,p4=p*p,p8=p4*p4,p16=p8*p8,p32=p16*p16;
    const float beam=3.669f+(x>=0.f ?
       .06662f*p-4.57495f*p4-11.94845f*p8-1.13990f*p16+7.48356f*p4*p+6.45036f*p8*p4 :
       -.31377f*p-.30002f*p4-1.67170f*p8+.11816f*p16-1.59136f*p32+.15497f*p32*p16);
    const float gx=x>=0.f?.76f*Smooth(7.7f,15.3f,v):-1.10f*Smooth(11.2f,16.2f,v);
    const float dy=(std::abs(y)-beam)/std::sqrt(1.f+gx*gx), end=v-16.18f;
    if(end<=0.f)return dy;
    return dy+Smooth(0.f,.18f,end)*(std::sqrt((dy>0.f?dy*dy:0.f)+end*end)-dy);
}
}
inline float Height(float x,float y,float t,float travel,float edge){
    const float r=std::sqrt(x*x+y*y), p=x+travel;
    float z=0.f;
    z+=(1.f-Detail::Smooth(230.f,540.f,r))*(
        0.136000000f*std::cos(p*(-0.132698918f)+y*(0.123743743f)-t*1.334149392f+4.762000000f)+
        0.208000000f*std::cos(p*(-0.247077158f)+y*(0.094844035f)-t*1.611294534f+1.214000000f)+
        0.127000000f*std::cos(p*(-0.181156840f)+y*(0.340706463f)-t*1.945616436f+3.881000000f)+
        0.096000000f*std::cos(p*(0.052765137f)+y*(-0.429737555f)-t*2.060918430f+2.400000000f));
    z+=(1.f-Detail::Smooth(83.f,215.f,r))*(
        0.075000000f*std::cos(p*(0.284169837f)+y*(0.198977862f)-t*1.844765776f+1.025000000f)+
        0.079000000f*std::cos(p*(-0.534246701f)+y*(0.321007803f)-t*2.472706842f+3.086000000f)+
        0.058000000f*std::cos(p*(-0.546921070f)+y*(-0.510012149f)-t*2.708526564f+5.097000000f)+
        0.072000000f*std::cos(p*(-0.365278394f)+y*(0.860541969f)-t*3.028359923f+5.937000000f));
    z+=(1.f-Detail::Smooth(40.f,86.f,r))*(
        0.068000000f*std::cos(p*(-1.204465181f)+y*(0.126594392f)-t*3.446866429f+3.381000000f)+
        0.045000000f*std::cos(p*(-0.913594958f)+y*(1.050970777f)-t*3.696067486f+2.256000000f)+
        0.045000000f*std::cos(p*(0.117567825f)+y*(1.681298225f)-t*4.066178934f+5.741000000f)+
        0.035000000f*std::cos(p*(-1.090636836f)+y*(-1.967560936f)-t*4.697739927f+3.716000000f));
    z+=(1.f-Detail::Smooth(20.f,48.f,r))*(
        0.028000000f*std::cos(p*(-2.542842771f)+y*(1.527894082f)-t*5.394627476f+4.658000000f)+
        0.019000000f*std::cos(p*(-3.907109112f)+y*(0.830481679f)-t*6.259794505f+2.819000000f)+
        0.014000000f*std::cos(p*(-1.588879737f)+y*(4.890069009f)-t*7.102133555f+5.443000000f)+
        0.010000000f*std::cos(p*(-5.997810653f)+y*(-2.302343799f)-t*7.938802732f+1.677000000f));
    return z*(.363f+.637f*Detail::Smooth(.25f,7.5f,edge));
}
inline float Height(float x,float y,float t,float travel){return Height(x,y,t,travel,Detail::Hull(x,y));}
inline float Height(float x,float y,float t){return Height(x,y,t,4.65f*t);}
// +X points forward and +Y to starboard. Positive UE pitch raises the
// stem, positive UE roll lowers the starboard rail. Use voyage age in seconds.
struct Attitude { float HeaveCm,PitchDeg,RollDeg; };
inline Attitude Buoyancy(float t){
    static constexpr float bands[][8]={
        {-1.951199361f, 4.762000000f, 0.277665974f, -4.528885404f, 0.423029339f, -0.030859713f, 0.225542299f, -0.134639768f},
        {-2.760203321f, 1.214000000f, 0.545783573f, 0.413188662f, 0.158917897f, -0.118219017f, 0.007263009f, -0.010565910f},
        {-2.787995742f, 3.881000000f, -0.217283191f, -0.675141392f, 0.138496117f, -0.090075314f, 0.086295425f, -0.127834456f},
        {-1.815560543f, 2.400000000f, 0.510580254f, -3.553732307f, -0.113699228f, -0.019657686f, -0.727947204f, 0.194415954f},
        {-0.523376034f, 1.025000000f, -0.899223929f, 0.092803625f, -0.006366277f, -0.055040766f, -0.006508814f, -0.043535724f},
        {-4.956954000f, 3.086000000f, -0.060959045f, -0.017281739f, 0.001230345f, -0.001244798f, -0.000103707f, -0.002913716f},
        {-5.251709540f, 5.097000000f, -0.028718481f, -0.008876619f, 0.000780947f, -0.002114415f, 0.000367884f, 0.003232732f},
        {-4.726904455f, 5.937000000f, -0.009781417f, 0.011786929f, -0.002367599f, 0.004823716f, -0.000805707f, 0.010604978f},
    };
    Attitude a{};
    for(const auto& b:bands){
        const float p=b[0]*t+b[1],c=std::cos(p),s=std::sin(p);
        a.HeaveCm+=b[2]*c+b[3]*s;
        a.PitchDeg+=b[4]*c+b[5]*s;
        a.RollDeg+=b[6]*c+b[7]*s;
    }
    return a;
}
}}
