#pragma once
#include <algorithm>
namespace RainWalk {
struct Options {
    // Only the current local simulation is affected. Do not modify macOS settings.
    static constexpr int Count=6;
    bool open=false,actor=false;
    int focus=0,resolution=2,brightness=0,dialogue=10,coast=10,score=10;
    float previousX=-1,previousY=-1;
    float percent()const{return resolution==2?100.f:resolution==1?83.f:67.f;}
    void adjust(int dir){
        if(focus==0)resolution=std::clamp(resolution+dir,0,2);
        if(focus==1)brightness=std::clamp(brightness+dir,-4,4);
        if(focus==2)dialogue=std::clamp(dialogue+dir,0,10);
        if(focus==3)coast=std::clamp(coast+dir,0,10);
        if(focus==4)score=std::clamp(score+dir,0,10);
        if(focus==5&&dir)actor=dir>0;
    }
    int bars(int i)const{return i==0?resolution:i==1?brightness+4:i==2?dialogue:i==3?coast:i==4?score:int(actor);}
    int ticks(int i)const{return i==0?2:i==1?8:i==5?1:10;}
    struct Layout {
        float width,height,scale,x,y,row;
        Layout(float w,float h):width(w),height(h){
            scale=std::min(w/1170.f,h/720.f);x=w*.077f;y=h*.328f;row=56.f*scale;
        }
        int hit(float u,float v)const{
            if(u<x-21*scale||u>x+521*scale||v<y-17*scale||v>y-17*scale+row*Count)return -1;
            return std::min(Count-1,int((v-y+17*scale)/row));
        }
    };
};
}
