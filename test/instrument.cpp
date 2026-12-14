#include "../Unreal/RainMuseum/Source/RainMuseum/StudyRig.h"
#include <cstdio>
using namespace RainWalk;
int main(){
    for(float fps:{14.f,24.f,30.f,60.f,120.f,144.f}){
        Walk s;Instrument q;
        auto advance=[&](float seconds){for(int i=0;i<int(fps*seconds);i++){s.update(1/fps);q.tick(s,1/fps);}};
        q.model(s);assert(s.survey);q.step(s,1);advance(1.6);assert(q.body==0);
        q.book(s);q.change(s,3);assert(!q.index&&s.notes&&!s.survey);
        s.seen=9;advance(.4);assert(q.index==4);
        q.turnPage(s,1);assert(!q.index);
        q.turnPage(s,1);assert(q.index==1);
        q.turnPage(s,-1);assert(!q.index);q.turnPage(s,-1);assert(q.index==4);
        s.seen=31;q.book(s);advance(.4);assert(s.survey&&!s.notes);
        q.mark(s,0);q.mark(s,1);q.submitCase(s);
        assert(q.feedback==Instrument::Check::Explain&&!q.solved);
        q.explain(s,"我用这两件证明它朝向不对。");assert(q.feedback==Instrument::Check::Evidence&&!q.solved);
        q.mark(s,2);q.mark(s,3);q.submitCase(s);
        assert(q.picked==12&&q.feedback==Instrument::Check::Explain);
        const char* reason="法医推算的死亡早于夜访。房间上下颠倒，活动板遮住了人。";
        q.explain(s,reason);assert(q.feedback==Instrument::Check::Inconsistent&&!q.solved);
        q.step(s,-1);q.step(s,-1);advance(.69);assert(q.assess(s)==Instrument::Check::Busy);
        advance(1.34);assert(q.dial(s)==3&&q.board<0);q.step(s,-1);advance(2.1);q.submitCase(s);
        assert(!q.solved&&q.argument.known==0);
        q.explain(s,reason);assert(!q.solved&&q.assess(s)==Instrument::Check::Review);
        q.submitCase(s);assert(q.solved&&q.feedback==Instrument::Check::Proven);
        assert(q.body==s.goal&&q.dial(s)==2&&q.board>11.5f);
        q.step(s,1);advance(1.93);q.step(s,1);advance(2.14);
        assert(q.dial(s)==0&&q.board<-11.5f);
        q.close(s);assert(!s.notes&&!s.survey&&q.solved);
        printf("Physical evidence, orientation, stops, notebook and replay verified at %.0f fps\n",fps);
    }
}
