#include "../Unreal/RainMuseum/Source/RainMuseum/Winding.h"
#include <cstdio>
using namespace RainWalk;
int main(){
    Winding m;
    bool views[5]={};
    for(int i=0;i<=6900;++i){
        float t=i/300.f;
        auto v=m.train(t);
        assert(std::abs(120*v.main+32*v.pinion-3.141592653589793)<1.e-9);
        views[m.view(t)]=true;
        if(i)assert(m.incline(t)>=m.incline(t-1.f/300.f));
    }
    assert(m.incline(0)==0&&m.incline(23)==circleHalf);
    for(int i=1;i<5;i++){
        assert(views[i]);m.select(i);m.drag(.4,-.72,.66);
        assert(m.view(0)==i&&m.view(7.93)==i&&m.view(16)==i);
        m.select(0);assert(!m.pan&&!m.tilt&&!m.zoom);
    }
    printf("120/32 coupling, four camera overrides and non-linear motion verified at 6901 samples\n");
}
