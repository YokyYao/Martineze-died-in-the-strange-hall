#pragma once
#include "RoomMotion.h"
#include "PageTurn.h"
#include "Triptych.h"
// Pure logic, shared with the headless walkthrough test. No language model can mark a case solved.
namespace RainWalk {
struct Instrument {
    enum class Check { Neutral, Busy, Missing, Explain, Evidence, Inconsistent, Review, Proven };
    // Bind statements to evidence, independently of the moving exhibit.
    // An old verdict never bypasses the physical stop or confirmation.
    // There are only 28 unordered pairs even though the mask is eight bits.
    // Slot zero is always the empty, unpaired selection.
    static constexpr int Clues=8, Slots=1+Clues*(Clues-1)/2;
    static int slot(int pair){
        if(pair<=0||pair>=(1<<Clues)||Pop(pair)!=2)return 0;
        const int lo=__builtin_ctz(unsigned(pair)),hi=__builtin_ctz(unsigned(pair&(pair-1)));
        return 1+hi*(hi-1)/2+lo;
    }
    Inquiry::Exchange argument,records[Slots]{};
    bool triptych=false;
    int stage=0,accepted[3]{};
    unsigned scraps=0;
    bool poseDirty=false;
    Check feedback=Check::Neutral;
    uint32_t revision=0;
    int picked=0,first=-1,lastSeen=0,index=0,previous=0;
    float leaf=1,heading=-.169f,lift=.678f,zoom=1,goalZoom=1;
    float body=0,source=0,stroke=1,board=-11.68f,dz=0;
    float entered=0;
    bool window=false,afterword=false,keepsake=false,autoRead=false;
    static constexpr int TotalPages=28;
    static constexpr int pageFor(int clue){return clue>=0&&clue<Clues?clue+1+(clue>=5?4:0):0;}
    int clueCount()const{return triptych?Clues:5;}
    int needed(const Walk& a)const{return triptych?Inquiry::Triptych::required(stage)&~a.seen:0;}
    void beginTriptych(){triptych=true;}
    bool unlocked(const Walk& a,int page)const{
        if(page==0)return true;
        if(page>=1&&page<=5)return (a.seen&(1<<(page-1)))!=0;
        if(page==9)return keepsake;
        if(page>=10&&page<=12)return (a.seen&(1<<(page-5)))!=0;
        if(page==14||page==21)return false; // Their observations already fill pages 11 and 12.
        if(page>=13&&page<TotalPages)return (scraps&(1u<<(page-13)))!=0;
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
            if(triptych)poseDirty=true;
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
        if(!a.survey||clue<0||clue>=clueCount()||a.count()<2||!(a.seen&(1<<clue))||(triptych&&solved))return;
        if(int i=slot(picked))records[i]=argument;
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
        argument=records[slot(picked)];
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
        if(triptych){
            if(stage==Inquiry::Triptych::Height)return (dial(a)&1)&&std::abs(std::cos(body))<.012f;
            if(stage>=Inquiry::Triptych::Window)
                return dial(a)==0&&std::cos(body)>.999f&&std::abs(board+stopAt)<.065f;
        }
        return dial(a)==2&&std::cos(body)<-.999f&&std::abs(board-stopAt)<.065f;
    }
    bool usable(const Walk& a)const{
        return triptych?(!needed(a)&&Inquiry::Triptych::usable(stage,picked)):Inquiry::Exchange::usable(picked);
    }
    bool connected()const{
        return triptych?Inquiry::Triptych::connected(stage,picked,argument):argument.connected(picked);
    }
    void checkPosition(const Walk& a){
        if(!poseDirty||prepared(a)!=Check::Explain)return;
        poseDirty=false;
        using Issue=Inquiry::Issue;
        if((argument.issue==Issue::Review||argument.issue==Issue::Position)&&connected()&&usable(a)){
            argument.guide(agrees(a)?Issue::Review:Issue::Position);
        }
        if(argument.turns)feedback=assess(a);
    }
    Check assess(const Walk& a)const{
        if(triptych&&solved)return Check::Proven;
        Check start=prepared(a);
        if(start!=Check::Explain||!argument.turns)return start;
        if(!usable(a))return Check::Evidence;
        if(!connected())return Check::Explain;
        if(!agrees(a))return Check::Inconsistent;
        if(argument.issue==Inquiry::Issue::Complete&&solved)return Check::Proven;
        return argument.issue==Inquiry::Issue::Review?Check::Review:Check::Explain;
    }
    void explain(const Walk& a,std::string_view line,Inquiry::Reading assist={}){
        if(triptych&&solved)return;
        feedback=prepared(a);
        if(feedback!=Check::Explain)return;
        if(triptych){
            using Puzzle=Inquiry::Triptych;
            auto facts=Puzzle::interpret(line,stage,argument.focus,argument.known);
            // Keep a valid alternative argument pending while the player
            // visits the outstanding site. Never certify it before that visit.
            argument.record(facts,Puzzle::need(stage,picked),Puzzle::usable(stage,picked),
                            !needed(a)&&agrees(a),assist);
        }else argument.explain(line,picked,agrees(a),assist);
        feedback=assess(a);soundTick=true;
    }
    void submitCase(Walk& a){
        feedback=assess(a);
        if(feedback==Check::Review){
            argument.issue=Inquiry::Issue::Complete;
            if(triptych){
                accepted[stage++]=picked;
                ++revision;
                if(stage<Inquiry::Triptych::Finished){
                    // Retain the last physical pose. Each inference starts at
                    // the point reached in the preceding reconstruction.
                    for(auto& item:records)item={};
                    argument={};picked=0;first=-1;feedback=Check::Neutral;
                    window=false;poseDirty=false;soundTick=true;
                    return;
                }
            }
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
            for(int i=0;i<clueCount();i++)if(added&(1<<i))index=pageFor(i);
            if(triptych)poseDirty=true;
            lastSeen=a.seen;
        }
        if(!(a.survey||a.notes))return;
        entered+=dt;leaf=sat(leaf+dt/PageTurn::Duration);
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
