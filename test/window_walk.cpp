// clang++ -std=c++17 -O2 test/window_walk.cpp -o /tmp/window_walk && /tmp/window_walk
// One occupied-house walk. Move and open doors using player controls only.
// The three stage values stand in for the separate DM/argument test.
#include "../Unreal/RainMuseum/Source/RainMuseum/Observations.h"
#include <cstdio>
#include <cstdlib>

using namespace RainWalk;
using Spot=Observations::Place;
using Step=Observations::Step;
static constexpr int Trace=11; // 0..4 doors, 5..10 original objects
static constexpr Spot original[]={
    {.827f,2,3.32f},{1.94f,2.049f,-.091f},{-5,.087f,-1.675f},
    {-5.125f,1.276f,3.612f},{-4.721f,1.37945f,-5.958f},{-3.387f,.321f,-2.11f}
};
static_assert(Observations::Count==16);

struct Tour {
    Walk s;
    Instrument book;
    Observations note;
    unsigned doors=0,items=0,traces=0;
    int hints=0;
    bool enteredPanel=false,leftPanel=false;
    Tour(){s.occupied=true;book.beginTriptych();}
    int hit() const {
        int extra=Observations::find(s);
        return extra>=0?Trace+extra:s.interaction();
    }
    void check(bool ok,const char* reason,int expected=-1) const {
        if(ok)return;
        std::fprintf(stderr,"FAIL %s, expected %d, selected %d at (%.3f, %.3f), guide (%.3f, %.3f), seen %x\n",
                     reason,expected,hit(),s.x,s.z,s.guideX,s.guideZ,s.seen);
        std::exit(1);
    }
    void frame(float dt=1.f/60){
        s.update(dt);note.tick(s,book,dt);book.tick(s,dt);
        check(s.valid(s.x,s.z),"crossed a collision boundary");
        if(s.z>-.670f&&s.z<.77f&&s.x>-5.91f&&s.x< -4.50f)enteredPanel=true;
        if(enteredPanel&&s.x> -5.9f&&s.x< -4.3f&&s.z>2.1f)leftPanel=true;
    }
    void rest(int frames){
        s.stop();
        while(frames-->0)frame();
    }
    void aim(Spot p){
        const float x=p.x-s.x,z=p.z-s.z;
        const float pitch=std::atan2(p.h-(1.693f+s.bob),distance(x,z));
        s.turn((std::atan2(x,-z)-s.yaw)/.0041f,(pitch-s.pitch)/.0036f);
    }
    void step(Step p){
        float before=distance(p.x-s.x,p.z-s.z);
        check(before>.002f,"waypoint did not advance");
        for(int i=0;i<900&&before>.001f;i++){
            aim({p.x,1.24f,p.z});
            s.w=true;
            frame(std::min(1.f/60,before/2.11f));
            float after=distance(p.x-s.x,p.z-s.z);
            check(after<before,"walking into an obstacle");
            before=after;
        }
        check(before<.003f,"walk timed out");rest(12);
    }
    void walk(float x,float z){
        check(s.valid(x,z),"inspection stand blocked");
        for(int leg=0;leg<18&&distance(s.x-x,s.z-z)>.003f;leg++)
            step(Observations::nextStep(s,{x,z}));
        check(distance(s.x-x,s.z-z)<.004f,"inspection stand unreachable");
    }
    void door(int id){
        check(hit()==id,"door prompt",id);
        s.action();rest(216);
        check(s.held<0&&s.door[id].opening&&s.door[id].t>=.999f,"hinge stalled",id);
        doors|=1u<<id;
    }
    void enter(int id){
        float x=s.door[id].x;
        walk(x,-5.04f);
        aim({x+.444f,1.294f,-4.222f});door(id);
        walk(x,-3.03f);
    }
    void inspect(int id){
        check(hit()==id,"wrong object took focus",id);
        std::printf("E %2d  (%6.2f,%6.2f)  %s\n",id,s.x,s.z,id>=Trace?Observations::title(id-Trace):"original");
        if(id>=Trace){
            int i=id-Trace;
            note.start(s,i);rest(120);
            check(note.noted&&book.unlocked(s,Observations::page(i)),"observation not recorded",id);
            note.release();rest(70);
            check(note.at<0,"inspection did not return",id);
            traces|=1u<<i;
        }else{
            int i=id-5;
            s.action();rest(235);
            check(s.reading==i,"reading did not open",id);
            s.action();rest(85);
            if(i==Walk::Caddy){
                check(s.notes&&book.keepsake&&book.index==9,"keepsake not filed");
                book.book(s);
            }else check((s.seen&(1<<i))!=0,"evidence not filed",id);
            check(s.target<0&&s.reading<0&&!s.notes,"reading did not return",id);
            items|=1u<<i;
        }
    }
    void look(int id,float x,float z){
        walk(x,z);
        aim(id>=Trace?Observations::location(id-Trace):original[id-5]);
        inspect(id);
    }
    void follow(int id,bool collect=true){
        for(int i=0;i<22;i++){
            float x=s.x,z=s.z;
            Observations::guide(s,book);++hints;
            check(s.guideTime>0,"no route hint",id);
            rest(114);
            check(x==s.x&&z==s.z,"hint teleported the player",id);
            int selected=hit();
            if(selected==id&&s.guideY!=1.21f){if(collect)inspect(id);return;}
            if(selected>=0&&selected<5&&s.guideY!=1.21f){door(selected);continue;}
            if(!s.door[0].opening){
                // Stop at the front door as soon as the prompt appears.
                s.w=true;
                for(int j=0;j<120&&hit()!=0;j++)frame();
                s.stop();door(0);continue;
            }
            step({s.guideX,s.guideZ});
        }
        check(false,"guide loop",id);
    }
};

int main(){
    Tour t;
    t.follow(Trace+12); // from outside to the pass, through both doors
    t.look(Trace+13,-5.57f,-.21f);
    t.look(Trace+14,-5.22f,.03f);
    t.follow(8); // cross the occupied board to the report
    t.check(t.enteredPanel&&t.leftPanel,"never crossed the board");
    t.follow(Trace+1,false); // reach the corridor, detour, then return from study III
    t.enter(3);
    t.look(Trace+6,5.56f,2.03f);t.look(Trace+7,4.55f,2.21f);
    t.follow(Trace+1);
    t.enter(1);
    t.look(Trace+5,-10.67f,-.75f);t.look(Trace+4,-10.35f,2.31f);t.look(Trace+3,-9.53f,2.27f);
    t.book.stage=Inquiry::Triptych::Doorway;
    t.follow(5);
    t.look(Trace,-1.24f,1.38f);t.look(6,.84f,0);
    t.book.stage=Inquiry::Triptych::Window;
    t.follow(7);
    t.look(Trace+15,-4.78f,-2.35f);t.look(10,-4.29f,-2.52f);t.look(9,-4.78f,-5.06f);
    t.follow(Trace+8);
    t.look(Trace+2,3.10f,-5.04f);
    t.enter(4);
    t.look(Trace+9,10.67f,-.75f);t.look(Trace+10,9.41f,1.90f);t.look(Trace+11,10.52f,2.43f);
    t.check(t.doors==31&&t.items==63&&t.traces==65535&&t.s.seen==255,"incomplete route");
    std::printf("PASS  5 doors, 6 original objects, 16 observations, 8 evidence cards, %d non-moving hints\n",t.hints);
}
