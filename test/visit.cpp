#include "../Unreal/RainMuseum/Source/RainMuseum/Visit.h"
#include <cstdio>
using namespace RainWalk;
int main(){
    Walk s;Instrument q;int checks=0;
    for(int i=-60;i<Visit::Duration;i++){
        auto button=Visit::buttons(s,q,i);
        int a=button.interaction;
        if(a!=-100||button.chat||button.ask||button.leave){
            printf("Frame %4d   x%6.2f z%6.2f   %.3f    event %3d   selected %d  reading %d  seen %d\n",i,s.x,s.z,s.yaw,a,s.target,s.reading,s.seen);
            if(a>=0)checks++;
            if(button.chat)assert(s.seen==3&&s.target<0&&!s.notes&&!s.survey);
        }
        s.update(1.f/30.f);q.tick(s,1.f/30.f);
        if(s.thought>=0){printf("  thought %d at %d\n",s.thought,i);s.thought=-1;}
    }
    printf("Final shot %.2f %.2f / %d seen / desk open %d / doors %d\n",s.x,s.z,s.seen,s.survey,checks);
    fflush(stdout);assert(s.survey&&s.seen==23&&s.count()==4&&checks==6);
}
