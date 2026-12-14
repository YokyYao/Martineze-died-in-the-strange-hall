#include "../Unreal/RainMuseum/Source/RainMuseum/Shore.h"
#include <cstdio>
using namespace RainWalk;
int main(){
    for(int rate: {14,30,60,90,144}){
        Shore m;Walk w;
        auto wait=[&](bool speak=false,bool exterior=false,bool replay=false){
           for(int j=0;j<rate*3;j++){
               Shore prev=m;
               m.advance(w,1.f/rate,exterior,replay,speak);
               for(int i=0;i<3;i++){
                   assert(m.track[i]>.00001f&&m.track[i]<.4f);
                   assert(abs(m.track[i]-prev.track[i])<1.50f/rate);
               }
           }
           return m;
        };
        auto start=wait();assert(start.track[0]>.25);
        w.z=0;w.x=-1.61;auto hall=wait();
        w.x=-5;w.z=3.21;auto glass=wait();
        assert(glass.track[1]>4.8f*hall.track[1]);
        assert(glass.track[0]<start.track[0]*.6f);
        assert(hall.track[2]>hall.track[1]);
        auto thought=wait(true);
        for(int i=0;i<3;i++)assert(thought.track[i]<glass.track[i]*.54f);
        w.survey=true;assert(wait().track[1]<glass.track[1]*.46f);
        w.survey=false;assert(wait(false,true,true).track[0]<start.track[0]*.51f);
        printf("%d Hz · surf at gate %.3f · hall %.3f · rain by glass %.3f · dialogue %.3f\n",rate,start.track[0],hall.track[0],glass.track[1],thought.track[1]);
    }
}
