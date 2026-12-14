#include "../Unreal/RainMuseum/Source/RainMuseum/Arrival.h"
#include "../Unreal/RainMuseum/Source/RainMuseum/RoomMotion.h"
#include <cstdio>
#include <cassert>
using namespace RainWalk;

int main(){
    int cases=0;
    for(int hz:{14,20,24,30,50,60,90,144}){
        for(float interrupt:{-1.f,.31f,.95f,1.52f}){
            Walk a;
            Arrival ac;
            double onset=-1,stop=-1;
            int times=0;
            a.z=5.50;
            assert(a.interaction()==0);
            a.action();
            for(int i=0;i<hz*7;i++){
                float dt=1.f/hz;
                a.update(dt);
                bool other=interrupt>0&&ac.active()&&ac.time+dt>=interrupt;
                auto e=ac.step(dt,a.door[0].t,2.25954f,other);
                if(e==Arrival::Change::Start){onset=double(i+1)/hz;times++;}
                if(e==Arrival::Change::End)stop=double(i+1)/hz;
            }
            float cue=.606f*a.door[0].seconds();
            assert(onset>=cue-.00001f&&onset<cue+1.01f/hz&&times==1&&ac.played&&!ac.active());
            const float span=interrupt>0?interrupt:2.25954f+.126f;
            assert(stop>=onset+span-1.e-5&&stop<onset+span+1.1/hz);
            assert(abs(a.z-a.standZ(0))<.0001f&&!a.seen&&a.target==-1&&a.door[0].t==1.);
            ++cases;
        }
    }
    Arrival inRoom;
    assert(inRoom.step(.01f,1,2,false)==Arrival::Change::Silent);
    Arrival close;
    assert(close.step(.01f,.76f,2,true)==Arrival::Change::Silent);
    assert(close.step(.01f,.82f,2,false)==Arrival::Change::Silent);
    printf("Door greeting · %d frame-rate and interruption paths, arrival after lever press, no evidence change, no repeats.\n",cases+2);
}
