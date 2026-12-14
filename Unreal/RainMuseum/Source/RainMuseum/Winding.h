#pragma once
#include "RoomMotion.h"
namespace RainWalk {
// One deterministic clock for the shafts, cutaway, slide, and both sightings.
// Seeking or changing the camera never advances the state of the puzzle.
struct Winding {
    enum View {Automatic,Elevation,Drive,Gallery,Miniature,Section,Sash};
    static constexpr float Duration=36.5f;
    static constexpr float FirstImpact=20.34f,SecondImpact=31.72f;
    int picked=Automatic;
    float pan=0,tilt=0,zoom=0;
    void select(int n){
        picked=std::clamp(n,0,6);
        zoom=pan=tilt=0.f;
    }
    void drag(float x,float y,float z){
        pan=std::clamp(pan+x,-1.f,1.f);
        tilt=std::clamp(tilt+y,-1.f,1.f);
        zoom=std::clamp(zoom+z,0.f,1.2f);
    }
    int view(float t)const{
        if(picked)return picked;
        if(t<5.73f)return Elevation;
        if(t<8.44f)return Drive;
        if(t<10.93f)return Gallery;
        if(t<13.6f)return Miniature;
        if(t<21.66f)return Section;
        if(t<25.36f)return Sash;
        if(t<32.70f)return Section;
        return Sash;
    }
    static float incline(float t){
        // A longer look at the second quarter-turn, then the return to daylight.
        return circleHalf*(.5f*fade((t-7.35f)/4.11f)+.5f*fade((t-14.f)/5.28f)
                           -fade((t-25.73f)/5.56f));
    }
    static float drop(float t,float begin,float end){
        // The view is slowed near the stops. Small damped rebounds do not take
        // the plate through the rails. At both stops gravity still points down.
        float u=sat((t-begin)/(end-begin));
        float bounce=t-end;
        if(bounce>0&&bounce<.54f)
            return 1.f-.030f*std::abs(sinf(bounce*16.4f))*expf(-bounce*6.62f)*fade((.54f-bounce)/.19f);
        return u*u*(1.42f-.42f*u);
    }
    static float board(float t){
        return -11.68f+23.36f*(drop(t,14.92f,FirstImpact)-drop(t,28.69f,SecondImpact));
    }
    static int chapter(float t){
        const float Start[]={0,5.73f,8.44f,10.93f,13.60f,16.83f,20.34f,21.66f,25.36f,28.69f,32.7f};
        int i=0;for(float a:Start)if(t>=a)++i;return std::max(0,i-1);
    }
    struct Pair {double main,pinion,counter;};
    static Pair train(float t){
        const double pi=3.141592653589793;
        double phi=incline(t)*5.+(fade((t-5.89f)/1.46f)-fade((t-31.29f)/1.46f))*pi*.625;
        return {-phi,(120.*phi+pi)/32.,.093+phi*1.947};
    }
};
}
