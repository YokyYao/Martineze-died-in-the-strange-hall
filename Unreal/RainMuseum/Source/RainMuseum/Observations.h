#pragma once
#include "TraceList.h"
#include "StudyRig.h"

namespace RainWalk {
// Indices 0..11 are independent furnishings. The four observations around
// the same panel are 12..15. The bare floor is still a separate close-up.
struct Observations {
    static constexpr int Count=Traces::Count+4;
    struct Place {float x,h,z;};
    static constexpr Place marks[4]={
        {-5.592f,.312f,1.244f},{-6.19f,.270f,-.783f},
        {-4.515f,.18f,.487f},{-4.490f,.276f,-1.056f}};
    static constexpr const char* people[4]={
        "金面具的来客","西侧的守卫","守卫肩边的胶带","门边的守卫"};
    static constexpr int clue(int i){return i==12?5:i==1?6:i==8?7:-1;}
    static constexpr int page(int i){
        return clue(i)>=0?Instrument::pageFor(clue(i)):i<12?13+i:12+i;
    }
    static constexpr int audio(int i){return i==12?14:i<12?17+i:16+i;}
    static const char* title(int i){return i>=12?people[i-12]:Traces::Items[i].title;}
    static Place location(int i){
        if(i>=12)return marks[i-12];
        const auto& m=Traces::Items[i];return {m.x,m.h,m.z};
    }
    static bool inStudy(const Walk& w){
        return w.x> -7.3f&&w.x< -2.7f&&w.z> -3.84f&&w.z<3.69f;
    }
    static int find(const Walk& w){
        if(!w.occupied||w.held>=0||w.notes||w.survey||w.reading>=0||w.target>=0||w.show)return -1;
        const int old=w.interaction();
        if(!inStudy(w))return old<0?Traces::Find(w):-1;
        if(old>=0&&old!=7)return -1;
        if(w.pitch>-.075f)return -1;
        // Use the actual sight-line, including pitch. A body behind the cursor
        // must not steal the view of the scuffed lip immediately in front.
        auto score=[&](Place p){
            float dx=p.x-w.x,dz=p.z-w.z,dy=p.h-(1.693f+w.bob);
            float r=distance(dx,dz);
            if(r>1.88f)return -1.f;
            float d=std::sqrt(r*r+dy*dy);
            float dot=(cosf(w.pitch)*(dx*sinf(w.yaw)-dz*cosf(w.yaw))+sinf(w.pitch)*dy)/d;
            return dot-.035f*r;
        };
        float best=old==7?std::max(.635f,score({-5,.087f,-1.675f})+.014f):.642f;
        int id=-1;
        for(int i=0;i<4;i++){
            float k=score(marks[i]);
            if(k>best){best=k;id=i+12;}
        }
        return id;
    }
    int at=-1;
    float progress=0;
    bool returning=false,noted=false,openBook=false;
    void start(Walk& s,int i){
        if(i<0||i>=Count||at>=0)return;
        s.stop();s.guideTime=0;s.focus=0;
        at=i;progress=0;returning=noted=openBook=false;
    }
    void release(bool book=false){
        if(at<0||returning)return;
        openBook=book&&noted;returning=true;
    }
    void tick(Walk& s,Instrument& q,float dt){
        if(at<0)return;
        s.stop();
        if(returning){
            progress=std::max(0.f,progress-dt/(at>=12?1.04f:.82f));
            if(progress<=0){
                int leaf=page(at);at=-1;
                if(openBook){q.book(s);q.previous=q.index=leaf;q.leaf=1;}
                returning=noted=openBook=false;
            }
            return;
        }
        auto last=progress;
        progress=std::min(1.f,progress+dt/(at>=12?1.62f:at==3||at>=9?1.88f:1.26f));
        if(last<.47f&&progress>=.47f&&(at==3||at==9||at==10||at==11))s.paperSound=true;
        if(!noted&&progress>=.795f){
            noted=true;
            if(clue(at)>=0)s.seen|=1<<clue(at);
            else q.scraps|=1u<<(page(at)-13);
            q.index=page(at);
        }
    }
    struct Step {float x,z;};
    // Only evaluated on G. Find the first walkable leg, in either direction,
    // through the same doors, people and furniture used by Walk::update.
    static Step nextStep(const Walk& w,Step stand){
        const Step stops[]={
            {w.x,w.z},stand,
            {0,3.02f},{0,-3.12f},{0,-5.04f},
            {-10,-5.04f},{-10,-3.05f},{-10,1.37f},{-10,2.76f},
            {5,-5.04f},{5,-3.05f},{5,1.37f},{5,2.76f},
            {10,-5.04f},{10,-3.05f},{10,1.37f},{10,2.76f},
            {-5,-5.04f},{-5,-3.05f},{-5,-2.16f},
            {-5.75f,-1.66f},{-5.75f,-.49f},{-5.46f,.42f},
            {-4.61f,.76f},{-4.39f,1.88f},{-5.12f,2.54f},
            {-6.43f,.78f},{-6.66f,2.12f},{-3.65f,-1.56f},{-3.65f,1.22f}
        };
        auto clear=[&](Step a,Step b,float d){
            int steps=1+int(d/.055f);
            for(int j=0;j<=steps;j++){
                float t=float(j)/steps;
                if(!w.valid(a.x+(b.x-a.x)*t,a.z+(b.z-a.z)*t))return false;
            }
            return true;
        };
        constexpr int n=int(sizeof(stops)/sizeof(stops[0]));
        int next[n]={};bool done[n]={};float cost[n];
        std::fill_n(cost,n,1000.f);cost[1]=0;
        // Start at the inspection stand. A small turn cost keeps straight
        // corridors to one hint, even when several doors are already open.
        for(int pass=0;pass<n;++pass){
            int i=-1;
            for(int j=0;j<n;++j)
                if(!done[j]&&cost[j]<1000.f&&(i<0||cost[j]<cost[i]))i=j;
            if(i<=0)break;
            done[i]=true;
            for(int j=0;j<n;++j){
                if(done[j])continue;
                float d=distance(stops[i].x-stops[j].x,stops[i].z-stops[j].z);
                if(cost[j]<=cost[i]+d+.23f||!clear(stops[i],stops[j],d))continue;
                cost[j]=cost[i]+d+.23f;next[j]=i;
            }
        }
        return stops[next[0]];
    }
    // Pressing G turns only the view. Point at the physical object once it
    // can win the same aiming test used by E, otherwise point along the path.
    static void guide(Walk& w,const Instrument& q){
        if(!q.triptych){w.point();return;}
        if(w.target>=0||w.held>=0||w.survey||w.notes||w.reading>=0||w.show)return;
        w.stop();w.guideTime=0;
        auto mark=[&](float x,float h,float z){w.guideX=x;w.guideY=h;w.guideZ=z;w.guideTime=3.65f;};
        if(!w.door[0].opening||w.z>4.33f){mark(0,1.94f,w.door[0].opening?3.1f:4.19f);return;}
        int wanted=q.needed(w);
        // The first visit belongs to the people in the study. Afterward follow
        // the current question, even if the player has investigated out of order.
        if((w.seen&32)==0&&(wanted==0||q.stage==0))wanted=32;
        if(!wanted)return;
        const int id=(wanted&32)?5:(wanted&8)?3:(wanted&64)?6:(wanted&1)?0:(wanted&4)?2:7;
        int door=id==7?3:(id==2||id==3||id==5)?2:-1;
        int trace=-1,original=-1;Place target{};Step stand{};
        if(door>=0&&!w.door[door].opening){
            const float bay=w.door[door].x;
            original=door;target={bay+.444f,1.294f,-4.222f};stand={bay,-5.04f};
        }else if(id==5){
            trace=12;target=location(trace);stand={-5.46f,.42f};
        }else if(id==3){
            original=8;target={-5.125f,1.276f,3.612f};stand={-5.12f,2.54f};
        }else if(id==6){
            trace=1;target=location(trace);stand={-10.5f,-5.04f};
        }else if(id==0){
            original=5;target={.827f,2.f,3.32f};stand={0,2.71f};
        }else if(id==2){
            original=7;target={-5,.087f,-1.675f};stand={-5,-2.92f};
        }else{
            trace=8;target=location(trace);stand={5,2.65f};
        }
        Walk aim=w;
        const float dx=target.x-w.x,dz=target.z-w.z;
        aim.yaw=atan2f(dx,-dz);
        aim.pitch=atan2f(target.h-1.693f,distance(dx,dz));
        if(find(aim)==trace&&(trace>=0||aim.interaction()==original)){
            mark(target.x,target.h,target.z);return;
        }
        Step via=nextStep(w,stand);
        if(distance(via.x-w.x,via.z-w.z)>.001f)mark(via.x,1.21f,via.z);
    }
};
}
