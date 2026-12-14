#pragma once
#include "RoomMotion.h"
namespace RainWalk {
// One replay clock owns both shafts and the witness views. No angular state survives a seek.
struct Winding {
    enum View {Automatic,Elevation,Drive,Gallery,Miniature};
    int picked=Automatic;
    float pan=0,tilt=0,zoom=0;
    void select(int n){
        picked=std::clamp(n,0,4);
        zoom=pan=tilt=0.f;
    }
    void drag(float x,float y,float z){
        pan=std::clamp(pan+x,-1.f,1.f);
        tilt=std::clamp(tilt+y,-1.f,1.f);
        zoom=std::clamp(zoom+z,0.f,1.2f);
    }
    int view(float t)const{
        if(picked)return picked;
        if((t>=5.73f&&t<8.44f)||(t>=13.93f&&t<15.40f))return Drive;
        if(t>=8.44f&&t<10.93f)return Gallery;
        if(t>=15.40f&&t<17.717f)return Miniature;
        return Elevation;
    }
    static float incline(float t){
        return circleHalf*.5f*(fade((t-7.35f)/4.11f)+fade((t-14.04f)/3.89f));
    }
    struct Pair {double main,pinion,counter;};
    static Pair train(float t){
        const double pi=3.141592653589793;
        // Spring take-up before engagement. A reduction stage isolates the loaded axis.
        double phi=incline(t)*5.+fade((t-5.89f)/1.46f)*pi*.625;
        return {-phi,(120.*phi+pi)/32.,.093+phi*1.947};
    }
};
}
