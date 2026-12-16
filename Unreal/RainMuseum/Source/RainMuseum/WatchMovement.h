#pragma once
#include <cmath>

namespace Voyage {
// Only the time inside the current scene is persisted. Keep wall-time anchors
// transient so loading a bookmark can never add the time spent away from it.
struct WatchMovement {
    double Last=-1.;
    double advance(double now,bool running,bool offline){
        if(!running){Last=-1.;return 0.;}
        // A take is evaluated frame by frame. Its wall time includes disk I/O.
        if(offline){Last=-1.;return 1./30.;}
        const double delta=Last>=0.&&now>Last?now-Last:0.;
        Last=now;
        return delta;
    }
    struct Hands{ double Hour,Minute,Second; };
    static Hands read(double stamp){
        const double whole=std::floor(stamp+1.e-8);
        return {std::fmod(stamp,43200.)/120.,std::fmod(stamp,3600.)*.1,std::fmod(whole,60.)*6.};
    }
};
}
