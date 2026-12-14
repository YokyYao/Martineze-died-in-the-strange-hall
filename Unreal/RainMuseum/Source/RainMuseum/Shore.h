#pragma once
#include "RoomMotion.h"
namespace RainWalk {
// Crossfade three independently looping stereo perspectives. The point nearest the listener can
// be an open door or a closed window. Only the window carries close rain impacts.
struct Shore {
    float track[3]={0,0,0};
    void advance(const Walk& w,float dt,bool exterior,bool replay,bool speaking,bool seated=false){
        float outside=exterior?1.f:fade((w.z-3.54f)/1.23f);
        float gap=(1.f-fade((distance(w.x,w.z-4)-.46f)/3.61f))*fade(w.door[0].t);
        float rain=0;
        for(float x:rooms){
            float near=distance(std::max(0.f,abs(w.x-x)-.912f),w.z-3.814f);
            rain=std::max(rain,1-fade((near-.24f)/4.09f));
        }
        // An open entrance also carries some outside sound across the threshold.
        float pane=rain*(1.f-outside);
        float cabinet=w.survey?.411f:w.notes?.532f:1.f;
        float gain=(speaking?.491f:1.f)*(replay?.43f:1.f)*cabinet;
        float targets[]={
            (.045f+.246f*outside+.104f*gap*(1-outside)+.076f*pane)*gain,
            (.037f+.149f*outside+.057f*gap*(1-outside)+.223f*pane)*gain,
            (.141f+.056f*outside-.013f*pane)*gain
        };
        if(seated){targets[0]=.088f*gain;targets[1]=.245f*gain;targets[2]=.126f*gain;}
        for(int i=0;i<3;i++){
            float tau=targets[i]<track[i]?.162f:.358f;
            track[i]+=(targets[i]-track[i])*(1-expf(-dt/tau));
        }
    }
};
}
