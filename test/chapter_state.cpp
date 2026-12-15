#include "../Unreal/RainMuseum/Source/RainMuseum/StudyRig.h"
#include <cstdio>
using namespace RainWalk;
int main(){
    for(int fps:{14,24,30,60,120,144}){
        Walk s;Instrument q;
        auto step=[&](float span){
            for(int i=0;i<int(span*fps);i++){s.update(1.f/fps);q.tick(s,1.f/fps);}
        };
        s.door[0].opening=s.door[2].opening=true;s.door[0].t=s.door[2].t=1;
        s.x=-4.201f;s.z=-2.661f;s.yaw=2.063f;s.pitch=.009f;s.seen=3;
        step(.3);assert(s.valid(s.x,s.z)&&s.interaction()!=10);
        s.pitch=-.948f;s.yaw=-1.32f;assert(s.interaction()!=10);
        s.yaw=2.063f;assert(s.interaction()==10);
        assert(!q.unlocked(s,9)&&!q.unlocked(s,6));
        s.action();step(2);
        assert(s.target==5&&!s.collectedLetter&&!s.notes&&!q.keepsake);
        step(2);
        assert(s.reading==5&&s.collectedLetter&&q.keepsake&&!s.searchAgain);
        assert(s.seen==3&&s.count()==2);
        // Escape stows the sheet without opening it. It remains available in N.
        auto stow=s;auto closed=q;
        stow.finishRead();
        for(int i=0;i<fps*2;++i){stow.update(1.f/fps);closed.tick(stow,1.f/fps);}
        assert(!stow.notes&&!stow.openLetter&&closed.unlocked(stow,9)&&stow.seen==3&&stow.target<0);
        s.action();
        bool passed=false;
        float pocket=0,rise=0;
        for(int i=0;i<fps*2&&s.target>=0;i++){
            assert(s.pocketing()&&!s.searchAgain);
            float here=s.putAway(),up=s.standUp();
            assert(here>=pocket&&up>=rise);
            if(here<.9f)assert(up==0.f);
            if(up>.04f)assert(here==1.f);
            if(here==1.f&&up<.32f)passed=true;
            pocket=here;rise=up;
            s.update(1.f/fps);q.tick(s,1.f/fps);
        }
        assert(passed&&!s.pocketing()&&s.putAway()==0.f);
        assert(q.index==9&&s.notes&&q.keepsake);
        for(int i=0;i<6;i++){q.change(s,6+i);assert(q.index==9);}
        q.turnPage(s,1);assert(q.index==0);q.turnPage(s,-1);assert(q.index==9);
        q.book(s);s.action();step(4);
        assert(s.searchAgain&&s.reading==5);s.action();step(1);
        assert(s.reading==-1&&!s.notes&&s.seen==3&&s.count()==2);
        q.model(s);q.mark(s,0);q.mark(s,5);q.mark(s,9);assert(q.picked==1);
        q.beginSummary(s);assert(!s.notes&&!q.afterword);
        s.seen|=4;step(.5);q.mark(s,2);
        q.explain(s,"房间上下颠倒，地板遮住了人，门把手应该上提。");
        assert(q.argument.connected(q.picked)&&q.feedback==Instrument::Check::Inconsistent);
        q.step(s,1);step(1.87);q.submitCase(s);assert(!q.solved);
        q.step(s,1);step(2.17);
        assert(!q.solved&&q.feedback==Instrument::Check::Review);
        q.submitCase(s);assert(!q.afterword&&q.solved&&q.offer);
        q.beginSummary(s);assert(s.notes&&q.index==6&&q.autoRead);
        q.turnPage(s,1);assert(q.index==7);q.turnPage(s,1);assert(q.index==8);
        q.turnPage(s,1);assert(q.index==9);
        q.book(s);assert(!q.autoRead&&s.survey);
        assert(s.seen==7&&q.picked==5&&q.argument.turns==1);
    }
    printf("PASS · caddy, revisits, no extra evidence, journal gates, progress and return at six frame rates\n");
}
