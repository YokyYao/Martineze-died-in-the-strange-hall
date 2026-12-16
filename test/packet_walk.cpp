// clang++ -std=c++17 -O2 test/packet_walk.cpp -o /tmp/packet_walk && /tmp/packet_walk
// No renderer or UE runtime. Walk the deck, the day tour and both visits to the
// outdoor gallery. All travel is sampled at normal walking speed or less.
#include "../Unreal/RainMuseum/Source/RainMuseum/PacketLayout.h"
#include "../Unreal/RainMuseum/Source/RainMuseum/Swell.h"
#include "../Unreal/RainMuseum/Source/RainMuseum/RoomMotion.h"
#include <cstdio>
#include <cstdlib>

namespace {
using PacketHull::Point;
constexpr float frame=1.f/60.f;
constexpr float pi=3.14159265359f;
void check(bool ok,const char* message,float x=0,float y=0,int expected=-1,int got=-1){
    if(ok)return;
    std::fprintf(stderr,"FAIL %s at (%.2f, %.2f), expected %d, got %d\n",message,x,y,expected,got);
    std::exit(1);
}

enum Target { Woman,Man,Helm,Invitation,Gazette,Hatch,Case,Map,Spyglass,Wheel,Count };
constexpr const char* names[Count]={"Lover","Temperance","Captain","Invitation","Newspaper","Hatch","Case","Chart","Telescope","Wheel"};
constexpr Point offset(Point p,float dy,float dz){return {p.x,p.y+dy,p.z+dz};}
// Same eye-height and hand targets as Voyage::mark in Passage.h. Only the
// offsets are local to this test. All three NPCs and seven props read the layout.
constexpr Point marks[Count]={
    offset(PacketHull::Lover.position,0,149),offset(PacketHull::Temperance.position,0,147),
    offset(PacketHull::Captain.position,0,151),PacketHull::Letter.position,PacketHull::News.position,
    offset(PacketHull::Door.position,0,111),offset(PacketHull::Lid.position,-40,0),
    PacketHull::Chart.position,PacketHull::Scope.position,PacketHull::Wheel.position
};
struct Deck {
    float x=PacketHull::PassengerStart.position.x,y=PacketHull::PassengerStart.position.y,door=0.f,metres=0.f;
    unsigned seen=0;
    bool fits(float xx,float yy)const{
        // Includes the swept leaf and the 25 cm player clearance around the
        // railing, furniture, stairs and wheel console. Do not expand twice.
        if(!PacketHull::valid(xx,yy,door))return false;
        for(int j=0;j<3;j++)
            if(std::hypot(marks[j].x-xx,marks[j].y-yy)<52.f)return false;
        return true;
    }
    void step(float tx,float ty){
        const float dx=tx-x,dy=ty-y;
        const float length=std::hypot(dx,dy);
        const int steps=std::max(1,int(std::ceil(length/(179.f*frame))));
        const float startX=x,startY=y;
        for(int i=1;i<=steps;++i){
            const float f=float(i)/steps;
            const float xx=startX+dx*f,yy=startY+dy*f;
            const float z=PacketHull::height(x,y);
            check(fits(xx,y),"X blocked",xx,y);
            x=xx;
            check(fits(x,yy),"Y blocked",x,yy);
            y=yy;
            check(std::abs(PacketHull::height(x,y)-z)<=1.51f,"left stair over an edge",x,y);
        }
        metres+=length*.01f;
    }
    int focus(Target requested)const{
        // Reproduce the pitch clamp, level gates and competing nearest-look
        // score from PassageFlow.inl. Being merely in range is insufficient.
        const auto p=marks[requested];
        const Point eye{x,y,PacketHull::height(x,y)+165};
        const float yaw=std::atan2(p.y-y,p.x-x);
        const float limit=79.f*pi/180.f;
        const float pitch=std::clamp(std::atan2(p.z-eye.z,std::hypot(p.x-x,p.y-y)),-limit,limit);
        const Point look{std::cos(pitch)*std::cos(yaw),std::cos(pitch)*std::sin(yaw),std::sin(pitch)};
        int id=-1;float score=.39f;
        for(int j=0;j<Count;j++){
            if((j==Hatch&&door>.15f)||(j==Case&&x> -650)||
               ((j==Map||j==Helm||j==Wheel)&&eye.z<253)||
               (j==Woman&&(x< -638||std::abs(y)>248))||
               ((j==Invitation||j==Gazette)&&std::abs(y)>248))continue;
            const float dx=marks[j].x-x,dy=marks[j].y-y,dz=marks[j].z-eye.z;
            const float distance=std::sqrt(dx*dx+dy*dy+dz*dz);
            const bool document=j==Invitation||j==Gazette;
            if(distance>(j<3?241.f:document?223.f:193.f)||distance<=.001f)continue;
            const float alignment=(dx*look.x+dy*look.y+dz*look.z)/distance;
            if(alignment<.73f)continue;
            float weight=alignment-distance*.00032f;
            if(document&&pitch< -17.f*pi/180.f&&alignment>.943f)weight+=.092f;
            if(weight>score){score=weight;id=j;}
        }
        return id;
    }
    void use(Target wanted,float xx,float yy){
        step(xx,yy);const int selected=focus(wanted);
        check(selected==wanted,names[wanted],x,y,wanted,selected);
        const float z=PacketHull::height(x,y);
        const bool onBridge=wanted==Helm||wanted==Wheel||wanted==Map;
        check(z==(onBridge?PacketHull::Bridge:0.f),"wrong interaction level",x,y);
        seen|=1u<<wanted;
        std::printf("%-12s  (%5.0f, %5.0f, %3.0f) cm\n",names[wanted],x,y,z);
    }
    void run(){
        check(fits(x,y),"spawn",x,y);
        for(int i=0;i<3;i++)check(!fits(marks[i].x,marks[i].y),"NPC is penetrable",marks[i].x,marks[i].y);
        check(!fits(852,14)&&!fits(897,14),"wheel and console clearance",852,14);
        check(!fits(417,82)&&!fits(421,-88),"missing stair rail",417,82);
        check(!fits(1321,12),"telescope base",1321,12);
        use(Gazette,-308,-21);
        use(Woman,-401,-35);
        use(Invitation,-352,15);
        use(Hatch,-548,-20);
        for(int yy=-235;yy<=235;++yy)check(!fits(-655,float(yy)),"closed hold accessible",-655,float(yy));
        for(int i=0;i<=60;++i){
            door=float(i)/60.f;
            check(fits(x,y),"leaf sweeps through observer",x,y);
            if(door<=.5f)check(!fits(-655,0),"crossed a partial opening",-655,0);
        }
        check(fits(-655,0)&&!fits(-655,45),"open door or jamb clearance",-655,0);
        step(-595,0);step(-723,0);use(Case,-847,27);
        step(-723,0);step(-595,0);step(207,0);
        // Port and starboard walks must meet again at the stern.
        step(207,-322);step(-1123,-322);step(-1123,0);step(-1258,-89);
        step(-1123,0);step(-1123,322);step(207,322);step(207,0);
        step(280,0);step(442,0);
        check(PacketHull::height(x,y)==81.f,"missing half landing",x,y);
        step(604,0);step(674,0);
        use(Helm,692,-29);use(Wheel,755,6);use(Map,752,122);
        step(706,0);step(207,0);
        step(207,301);step(1069,282);step(1073,0);
        // Temperance is leaning over the port rail, away from the walkway.
        check(focus(Man)!=Man,"heard Temperance from midships",x,y);
        use(Man,1069,-282);step(1069,-22);use(Spyglass,1211,22);
        check(seen==((1u<<Count)-1u)&&x>1050,"missing interaction or bow departure",x,y);
        std::printf("All ten interactions reached on foot in %.1f m. Bow departure available.\n",metres);
    }
};

struct Gallery {
    RainWalk::Walk s;
    bool day=false;
    Gallery(){s.catwalk=true;s.z=6.15f;s.pitch=.096f;}
    void tick(float dt){
        s.update(dt);
        if(day)check(RainWalk::distance(s.x+5.58f,s.z-1.71f)>=.54f,"met host collision",s.x,s.z);
        else s.z=std::max(s.z,4.664f);
        check(s.valid(s.x,s.z),"left walking area",s.x,s.z);
    }
    void move(float x,float z){
        for(int i=0;i<850;++i){
            const float d=RainWalk::distance(x-s.x,z-s.z);
            if(d<.001f){s.stop();return;}
            s.yaw=std::atan2(x-s.x,s.z-z);s.w=true;
            tick(std::min(frame,d/2.11f));
            check(RainWalk::distance(x-s.x,z-s.z)<d,"blocked in hall or gallery",s.x,s.z);
        }
        check(false,"walk timeout",s.x,s.z);
    }
    void enter(int id){
        s.yaw=id?pi:0;
        check(s.interaction()==id,"wrong door",s.x,s.z,id,s.interaction());
        s.approachDoor(id);
        for(int i=0;i<240&&s.held>=0;++i)tick(frame);
        check(s.held<0&&s.door[id].t==1.f,"door did not open",s.x,s.z);
    }
    void tour(){
        day=true;
        enter(0);move(0,-5.12f);
        for(int id:{1,4,3,2}){
            const float x=RainWalk::rooms[id-1];
            move(x,-5.12f);enter(id);move(x,-2.99f);
            if(id!=2)move(x,-5.12f);
        }
        move(-5.f,.32f);
        s.yaw=std::atan2(-5.58f-s.x,s.z-1.71f);
        check(s.x< -2.8f&&s.z> -2.f&&s.ahead(-5.58f,1.71f,2.84f),"host not selectable",s.x,s.z);
        std::puts("Day tour: five doors and the host reached.");
    }
    void lockedDoor(){
        check(s.ahead(0,4.08f,2.34f),"closed gate not selectable",s.x,s.z);
        s.approachDoor(0);
        auto& g=s.door[0];g.opening=false;
        for(float t=frame;t<1.784f;t+=frame){
            g.t=t<.81f?.401f*t/.81f:.401f*(1.f-RainWalk::fade((t-1.024f)/.76f));
            tick(frame);
        }
        s.held=-1;g.t=0;
        check(!g.opening&&s.z>=4.664f,"gate released into hall",s.x,s.z);
    }
    void window(int id){
        const float x=RainWalk::rooms[id];
        move(x,5.12f);s.yaw=0;
        int chosen=-1;
        for(int i=0;i<4;i++)if(s.ahead(RainWalk::rooms[i],4.13f,2.156f))chosen=i;
        check(chosen==id,"wrong window",s.x,s.z,id,chosen);
        check(!s.valid(x,5.82f)&&!s.valid(x,4.6f),"outer rail or inner curb missing",x,5.12f);
        std::printf("Window %d     (%5.2f, %4.2f) m\n",id+1,s.x,s.z);
    }
};
}
int main(){
    // The eye must remain outside the solid scope. Its metal tube runs
    // X=1274.25..1390.2 cm including the optical collar. Radius <= 8.7 cm.
    for(const Point p:{Point{1244,-31,165},Point{1227,81,165},Point{1426,8,165},Point{1358,-64,165}}){
        check(Deck{}.fits(p.x,p.y),"scope approach obstructed",p.x,p.y);
        for(int i=0;i<=120;i++){
            const auto eye=PacketHull::ScopeEye(p,i/120.f);
            const float axial=std::max(1274.25f-eye.x,eye.x-1390.2f);
            const float radial=std::hypot(eye.y-12.067f,eye.z-149.117f)-8.7f;
            check(axial>9.f||radial>5.f,"scope eye through barrel",eye.x,eye.y);
            if(i==120){
                check(axial>16.f&&axial<16.3f,"eye relief",eye.x,eye.z);
                check(std::hypot(eye.y-12.067f,eye.z-149.117f)<.01f,"pupil alignment",eye.y,eye.z);
                const auto centre=PacketHull::LookScope.look;
                check(std::hypot(centre.y-eye.y,centre.z-eye.z)<.001f,"scope axis",centre.y,centre.z);
            }
        }
    }
    float low=1.e6f,high=-1.e6f;
    for(int f=0;f<128;f++){
        const float t=50.445f+f/30.f;
        const auto deck=Voyage::Swell::Buoyancy(t);
        const float h=Voyage::Swell::Height(5.f,-6.f,t);
        check(std::isfinite(h)&&std::abs(h)<1.5f,"swell height",t,h);
        check(std::abs(deck.PitchDeg)<3.f&&std::abs(deck.RollDeg)<3.f,"hull attitude",deck.PitchDeg,deck.RollDeg);
        low=std::min(low,deck.HeaveCm); high=std::max(high,deck.HeaveCm);
    }
    check(high-low>5.f&&high-low<55.f,"swell response",low,high);
    // The close-up takes the same path both ways. The head and camera
    // never share the same space even when approaching from the aisle.
    for(const Point start: {offset(PacketHull::PassengerStart.position,0,165),Point{-315,-2,165},Point{-326,17,165},
                            Point{-352,15,165},Point{-521,-3,165},Point{-430,7,165}}){
        check(Deck{}.fits(start.x,start.y),"letter start obstructed",start.x,start.y);
        Point previous=start;
        for(int j=0;j<=100;++j){
            const auto now=PacketHull::LetterEye(start,j*.01f);
            const auto person=PacketHull::Lover.position;
            check(std::hypot(now.x-person.x,now.y-person.y)>42.9f,"camera in hat",now.x,now.y);
            check(std::hypot(now.x-previous.x,now.y-previous.y)<6.0f,"letter discontinuity",now.x,now.y);
            previous=now;
        }
        const auto end=PacketHull::ReadLetter.eye;
        check(std::hypot(previous.x-end.x,previous.y-end.y)<.01f,"letter framing");
    }
    Deck{}.run();
    Gallery{}.tour();
    Gallery night;
    night.lockedDoor();night.move(0,5.12f);
    for(int room:{0,1,2,3,1})night.window(room);
    Gallery dawn;
    dawn.move(0,5.12f);dawn.window(1);
    std::puts("Night patrol and dawn return passed.");
}
