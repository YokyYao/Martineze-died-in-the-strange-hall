#pragma once
#include "RoomMotion.h"
#include "Reasoning.h"
// Pure logic, shared with the headless walkthrough test. No language model can mark a case solved.
namespace RainWalk {
struct Instrument {
    enum class Check { Neutral, Busy, Missing, Explain, Evidence, Inconsistent, Review, Proven };
    // Bind statements to evidence, independently of the moving exhibit.
    // An old verdict never bypasses the physical stop or confirmation.
    Inquiry::Exchange argument,records[32]{};
    bool poseDirty=false;
    Check feedback=Check::Neutral;
    uint32_t revision=0;
    int picked=0,first=-1,lastSeen=0,index=0,previous=0;
    float leaf=1,heading=-.169f,lift=.678f,zoom=1,goalZoom=1;
    float body=0,source=0,stroke=1,board=-11.68f,dz=0;
    float entered=0;
    bool window=false,afterword=false,keepsake=false,autoRead=false;
    // Entry 0 opens the book. Entries 1–5 alone can ever be evidence.
    static constexpr int TotalPages=10;
    bool unlocked(const Walk& a,int page)const{
        if(page==0)return true;
        if(page>=1&&page<=5)return (a.seen&(1<<(page-1)))!=0;
        if(page==9)return keepsake;
        return page>=6&&page<=8&&solved&&afterword;
    }
    void beginSummary(Walk& a){
        if(!solved)return;
        if(!a.notes)book(a);
        afterword=autoRead=true;
        index=previous=6;entered=0;leaf=1;
        lastSeen=a.seen;
    }
    float lean=0,aside=0,level=0;
    void sightline(const Walk& a){
        if(!a.survey||a.count()<2||!(a.seen&4))return;
        window=!window;soundTick=true;aside=level=0;
    }
    bool solved=false,offer=false,resume=false,playback=false,soundTick=false,soundBoard=false;
    static constexpr float stopAt=11.68f;
    static float ease(float q){return fade(q);}
    static int Pop(int value){return __builtin_popcount((unsigned int)value);}
    int dial(const Walk& a)const{
        int n=int(std::lround(a.goal*2/circleHalf));
        return (n%4+4)%4;
    }
    void close(Walk& a){
        a.stop();a.guideTime=0;entered=0;window=false;lean=aside=level=0;
        a.notes=false;a.survey=false;resume=false;autoRead=false;leaf=1;feedback=Check::Neutral;
    }
    void model(Walk& a){
        bool open=!a.survey;
        close(a);
        a.survey=open;
        if(open){
            heading=-.169f;lift=.678f;zoom=goalZoom=1;
            a.paperSound=true;
        }
    }
    void book(Walk& a){
        autoRead=false;
        if(a.notes){
            a.survey=resume;resume=false;a.notes=false;
        }else{
            resume=a.survey;a.survey=false;a.notes=true;
        }
        a.stop();entered=0;a.guideTime=0;a.paperSound=true;leaf=1;
    }
    void change(Walk& a,int page){
        if(!a.notes||!unlocked(a,page)||page==index)return;
        previous=index;index=page;leaf=0;a.paperSound=true;
    }
    void turnPage(Walk& a,int dir){
        for(int j=1;j<=TotalPages;j++){
            int next=(index+dir*j+TotalPages)%TotalPages;
            if(unlocked(a,next)){change(a,next);return;}
        }
    }
    void mark(Walk& a,int clue){
        if(!a.survey||clue<0||clue>=5||a.count()<2||!(a.seen&(1<<clue)))return;
        records[picked]=argument;
        ++revision;
        feedback=Check::Neutral;
        int bit=1<<clue;
        if(picked&bit){
            picked-=bit;
            first=picked?__builtin_ctz((unsigned int)picked):-1;
        }else{
            if(Pop(picked)==2){
                picked&=~(1<<first);
                first=__builtin_ctz((unsigned int)picked);
            }
            if(!picked)first=clue;
            picked|=bit;
        }
        argument=records[picked];
        poseDirty=true;
        checkPosition(a);
        soundTick=true;
    }
    void step(Walk& a,int dir){
        if(!a.survey||a.count()<2||stroke<1.f)return;
        ++revision;poseDirty=true;
        source=body;stroke=0;
        a.goal+=circleHalf*.5f*(dir>0?1.f:-1.f);
        feedback=Check::Neutral;soundTick=true;
    }
    Check prepared(const Walk& a)const{
        if(!a.survey||a.count()<2||Pop(picked)!=2||(picked&a.seen)!=picked)return Check::Missing;
        if(stroke<1.f||std::abs(dz)>1.1f||std::abs(a.goal-body)>.012f)return Check::Busy;
        return Check::Explain;
    }
    bool agrees(const Walk& a)const{
        return dial(a)==2&&std::cos(body)<-.999f&&std::abs(board-stopAt)<.065f;
    }
    void checkPosition(const Walk& a){
        if(!poseDirty||prepared(a)!=Check::Explain)return;
        poseDirty=false;
        using Issue=Inquiry::Issue;
        if((argument.issue==Issue::Review||argument.issue==Issue::Position)&&argument.connected(picked)){
            argument.guide(agrees(a)?Issue::Review:Issue::Position);
        }
        if(argument.turns)feedback=assess(a);
    }
    Check assess(const Walk& a)const{
        Check start=prepared(a);
        if(start!=Check::Explain||!argument.turns)return start;
        if(!Inquiry::Exchange::usable(picked))return Check::Evidence;
        if(!argument.connected(picked))return Check::Explain;
        if(!agrees(a))return Check::Inconsistent;
        if(argument.issue==Inquiry::Issue::Complete&&solved)return Check::Proven;
        return argument.issue==Inquiry::Issue::Review?Check::Review:Check::Explain;
    }
    void explain(const Walk& a,std::string_view line,Inquiry::Reading assist={}){
        feedback=prepared(a);
        if(feedback!=Check::Explain)return;
        argument.explain(line,picked,agrees(a),assist);
        feedback=assess(a);soundTick=true;
    }
    void submitCase(Walk& a){
        feedback=assess(a);
        if(feedback==Check::Review){
            argument.issue=Inquiry::Issue::Complete;
            feedback=Check::Proven;solved=true;offer=true;
        }
        soundTick=true;
    }
    void tick(Walk& a,float dt){
        if(a.collectedLetter)keepsake=true;
        if(a.openLetter&&a.target<0){
            a.openLetter=false;
            if(!a.notes)book(a);
            index=previous=9;leaf=1;lastSeen=a.seen;
        }
        if(a.seen!=lastSeen){
            int added=(a.seen&~lastSeen);
            for(int i=0;i<5;i++)if(added&(1<<i))index=i+1;
            lastSeen=a.seen;
        }
        if(!(a.survey||a.notes))return;
        entered+=dt;leaf=sat(leaf+dt/.497f);
        lean=sat(lean+dt*(window?1.39f:-1.65f));
        zoom+=(goalZoom-zoom)*(1-expf(-10.4f*dt));
        if(stroke<1.f){
            stroke=sat(stroke+dt/1.161f);
            body=source+(a.goal-source)*ease(stroke);
            if(stroke>=1.f)soundTick=true;
        }
        a.swing=body;
        // Gravity in the display's local frame. Dry friction retains the panel on its side.
        float normal=cosf(body);
        int n=std::max(1,int(std::ceil(dt*142.f)));
        for(int i=0;i<n;i++){
            float h=dt/n;
            if(std::abs(normal)>.186f)dz-=normal*296.f*h;
            else dz*=expf(-23.f*h);
            board+=dz*h;
            if(std::abs(board)>=stopAt){
                board=std::copysign(stopAt,board);
                if(std::abs(dz)>17.f){dz*=-.113f;soundBoard=true;}
                else dz=0;
            }
        }
        checkPosition(a);
    }
};
}
