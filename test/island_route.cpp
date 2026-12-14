// No spawns, direct poses, assignments to the observation mask or edits to hinge travel.
// Follow the hint that a human actually sees and start from the ordinary game entrance.
#include "../Unreal/RainMuseum/Source/RainMuseum/StudyRig.h"
#include "../Unreal/RainMuseum/Source/RainMuseum/Winding.h"
#include <cstdio>
using namespace RainWalk;
static bool play(int hz,bool alternate){
    Walk s;Instrument bench;
    float dt=1.f/hz;
    auto tick=[&](float seconds){
        int n=(int)std::ceil(seconds*hz);
        for(int j=0;j<n;j++){s.update(dt);bench.tick(s,dt);}
    };
    auto newItem=[&](){
        int i=s.interaction();
        return i>=0&&(i<5||!(s.seen&(1<<(i-5))));
    };
    auto inspect=[&](){
        int i=s.interaction();s.action();tick(2.8f);
        if(i<5){assert(s.door[i].opening&&s.door[i].t>.999f);}
        else{
            assert(s.reading==i-5);
            s.action();tick(1.3f);assert(s.target==-1&&s.reading==-1);
            bench.book(s);tick(.6f);
            assert(s.notes&&bench.index==i-4);
            bench.book(s);tick(.6f);assert(!s.notes);
        }
    };
    int steps=0;
    for(;steps<64&&s.count()<5;++steps){
        float x=s.x,z=s.z;
        s.point();tick(1.31);
        assert(s.x==x&&s.z==z);
        if(newItem()){inspect();continue;}
        float left=distance(x-s.guideX,z-s.guideZ);
        s.w=true;s.fast=alternate&&left>2.96f;
        for(int t=0;t<2*hz&&distance(s.x-s.guideX,s.z-s.guideZ)>.124f;t++){
            tick(dt);if(newItem())break;
        }
        s.stop();
    }
    if(s.count()!=5){
        printf("Stopped after %d hints (%d Hz). Found %d at (%f,%f) facing (%f,%f), mask %d\n",steps,hz,s.count(),s.x,s.z,s.guideX,s.guideZ,s.seen);
        return false;
    }
    assert(!bench.solved);
    bench.model(s);tick(1);
    bench.submitCase(s);assert(!bench.solved);
    bench.mark(s,0);bench.mark(s,4);bench.submitCase(s);assert(!bench.solved);
    bench.mark(s,4);bench.mark(s,2);bench.submitCase(s);assert(!bench.solved);
    for(int n=0;n<2;n++){
        bench.step(s,alternate?-1:1);
        bench.submitCase(s);assert(!bench.solved);
        tick(3.22f);
    }
    bench.submitCase(s);assert(!bench.solved);
    bench.explain(s,"巨人馆上下颠倒，地板遮住了人，但门锁坏了。");
    bench.submitCase(s);assert(!bench.solved);
    bench.explain(s,"不是锁坏了，门把手的用力方向反了。");
    assert(bench.assess(s)==Instrument::Check::Review);
    bench.submitCase(s);assert(bench.solved);
    float x=s.x,z=s.z;
    bench.close(s);s.point();tick(1);assert(s.x==x&&s.z==z&&s.guideTime<=0);
    printf("PASS · %d Hz · %d directions · walk%s · physical book · 5/5 observations · case proved\n",
           hz,steps,alternate?" + shift":"");
    return true;
}
int main(){
    bool ok=true;
    for(int hz:{14,24,30,45,60,90,120,144})for(bool fast:{false,true})ok=play(hz,fast)&&ok;
    return ok?0:1;
}
