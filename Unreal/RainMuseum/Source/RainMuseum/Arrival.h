#pragma once
// A voice is heard across the threshold while the player retains control.
// Cut it short on entering a closer conversation, memory or inspection.
namespace RainWalk {
struct Arrival {
    static constexpr int Line=52;
    bool played=false;
    float time=-1.f;
    bool active()const{return time>=0.f;}
    enum class Change {Silent,Start,End};
    Change step(float dt,float opening,float duration,bool interrupt){
        if(active()){
            time+=dt;
            if(interrupt||time>=duration+.126f){time=-1.f;return Change::End;}
        }else if(!played&&opening>=.606f){
            played=true;
            if(!interrupt&&opening<.94f){time=0;return Change::Start;}
        }
        return Change::Silent;
    }
};
}
