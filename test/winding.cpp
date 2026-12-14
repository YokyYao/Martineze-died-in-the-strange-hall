#include "../Unreal/RainMuseum/Source/RainMuseum/Winding.h"
#include <cstdio>
using namespace RainWalk;
int main(){
    Winding m;
    bool views[7]={};
    constexpr float dt=1.f/300;
    int samples=0;
    for(int i=0;i<=int(Winding::Duration*300);++i){
        float t=i*dt;
        ++samples;
        auto v=m.train(t);
        assert(std::abs(120*v.main+32*v.pinion-3.141592653589793)<1.e-9);
        views[m.view(t)]=true;
        if(i&&t<25.72f)assert(m.incline(t)+1e-6f>=m.incline(t-dt));
        if(t>25.74f)assert(m.incline(t)<=m.incline(t-dt)+1e-6f);
        assert(std::abs(m.board(t))<=11.68002f);
        assert(m.chapter(t)>=0&&m.chapter(t)<=10);
        if((t>14.94f&&t<20.34f)||(t>28.72f&&t<31.71f)){
            assert(m.view(t)==Winding::Section);
            float slide=m.board(t)-m.board(t-dt);
            assert(slide*cosf(m.incline(t))<1e-6f);
        }
    }
    assert(m.incline(0)==0&&m.incline(23)==circleHalf&&m.incline(36)==0);
    assert(m.board(0)<-11.6f&&m.board(23)>11.6f&&m.board(34)<-11.6f);
    assert(m.view(23)==Winding::Sash&&m.view(34)==Winding::Sash);
    for(int i=1;i<=6;i++){
        assert(views[i]);m.select(i);m.drag(.4,-.72,.66);
        assert(m.view(0)==i&&m.view(7.93)==i&&m.view(16)==i);
        m.select(0);assert(!m.pan&&!m.tilt&&!m.zoom);
    }
    printf("PASS · %d replay samples, six camera overrides, fixed window, gravity and both stops\n",samples);
}
