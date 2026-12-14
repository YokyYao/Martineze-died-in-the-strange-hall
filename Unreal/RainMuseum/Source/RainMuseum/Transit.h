#pragma once
#include "RoomMotion.h"
namespace RainWalk {
// The visitor and outside cameras are two views of one cabin, on the same length of track.
// All positions in this class are in metres, pitch and yaw in degrees.
struct Transit {
    static constexpr float Duration=18.2f;
    static constexpr float Start[4]={.81f,3.914f,9.106f,11.321f};
    static constexpr float End[4]={3.17f,7.39f,11.064f,14.803f};
    bool available=false,seated=false,memory=false;
    bool dragging=false;
    float yaw=0,tilt=0,zoom=0;
    int lastLine=-1;
    static float blend(float t,float a,float b){return fade((t-a)/(b-a));}
    static float storm(float t){
        // Broad swells of light behind the clouds. The reflected light and shadow casting
        // directional source peak together, before the filtered rumble reaches the car.
        auto cloud=[t](float mid,float rise,float fall){
            float x=(t-mid)/(t<mid?rise:fall);
            return expf(-x*x);
        };
        return cloud(.57f,.247f,.674f)+.62f*cloud(9.81f,.331f,.921f);
    }
    static float position(float t){return 41.f*(1.f-blend(t,.34f,14.16f));}
    static float height(float east){return 2.f-2.42f*sinf(circleHalf*east/88.f);}
    static float door(float t,int right){
        float u=t-(right?.073f:0.f);
        float x=blend(u,14.429f,15.657f);
        float tail=std::max(0.f,u-15.657f);
        return .732f*x-.006f*expf(-13.f*tail)*sinf(31.f*tail);
    }
    static float sway(float t){
        float after=std::max(0.f,t-14.11f);
        return (.344f*sinf(1.463f*t)+.156f*sinf(.592f*t))*(1.f-blend(t,13.248f,16.441f))
               +.576f*expf(-1.587f*after)*sinf(5.924f*after);
    }
    static float grip(float t){
        float after=std::max(0.f,t-14.11f);
        return (3.32f*sinf(2.33f*t)+1.1f*sinf(.92f*t))*(1.f-blend(t,13.36f,16.89f))
              -4.39f*expf(-1.24f*after)*sinf(6.21f*after);
    }
    static int line(float t){
        for(int j=0;j<4;++j)if(t>=Start[j]&&t<End[j])return j+40;
        return -1;
    }
    static float attention(float t){
        return blend(t,2.88f,4.11f)*(1.f-blend(t,7.157f,8.662f))
             +.71f*blend(t,11.31f,12.67f)*(1.f-blend(t,14.369f,15.136f));
    }
    static float frameGuest(float t){
        return blend(t,1.21f,4.36f)*(1.f-blend(t,6.76f,9.68f));
    }
    static float bearing(float t){
        float pan=frameGuest(t);
        float front=blend(t,8.92f,15.77f);
        return -74.73f+124.41f*pan+78.33f*front+1.231f*sinf(t*.947f);
    }
    static float elevation(float t){
        return 2.12f-7.66f*frameGuest(t)+4.369f*blend(t,11.82f,15.67f)+.517f*sinf(t*1.36f);
    }
    void resetView(){dragging=false;yaw=tilt=zoom=0;}
    void select(bool in){
        seated=available&&in;
        memory|=seated;
        resetView();
    }
    void begin(bool in){memory=false;lastLine=-1;select(in);}
    void look(float dx,float dy,float wheel,float t){
        // Take over from the moving composition at the very angle currently on screen.
        if(!dragging&&(dx!=0.f||dy!=0.f)){
            yaw=bearing(t);tilt=elevation(t);dragging=true;
        }
        if(dragging){
            yaw=std::remainder(yaw+dx,360.f);
            tilt=std::clamp(tilt+dy,-73.f,72.f);
        }
        zoom=std::clamp(zoom+wheel,-.36f,1.f);
    }
};
}

