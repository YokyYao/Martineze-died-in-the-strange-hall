#pragma once
#include <cmath>
#include <algorithm>

// UE centimetres. +X forward, +Y starboard. Local zero is the amidships
// centreline on the weather deck. No character or camera transform is baked in.
namespace PacketHull {
struct Point { float x,y,z; };
struct Mark { Point position; float yaw; };
inline constexpr float Water=-190.f,Bridge=162.f;
inline constexpr float DoorSlide=-135.f;
// The pencil insert cuts back to Tower's playable eye. The player stands
// clear of the bench, with their eyes opposite hers across the sketchbook.
inline constexpr Mark PassengerStart={{-306,55,0},172.7f};
inline constexpr float FirstPitch=-6.66f,FirstLens=61.f;
inline constexpr Mark Lover={{-427,74,0},68};
inline constexpr Mark Temperance={{1180,-255,0},-68.1986};
inline constexpr Mark Captain={{836,-49,162},56};

// Movable FBX pivots. Paper is authored face-up, with local +X towards its top.
inline constexpr Mark Door={{-655,0,0},0};
inline constexpr Mark Wheel={{889,14,273},0};
inline constexpr Mark Scope={{1336,12,145},0};
inline constexpr Mark Lid={{-899,165,59},0}; // rotate -102 deg around X
inline constexpr Mark News={{-219,-135,79},-90};
inline constexpr Mark Letter={{-448,136,79},90};
inline constexpr Mark Chart={{865,140,250},0};

struct Shot { Point eye,look; float fov; };
// End frames only. Interpolate from the live view and reverse on exit.
inline constexpr Shot ReadNews={{-215,-74,158},{-219,-135,79},43};
inline constexpr Shot ReadLetter={{-451,110,151},{-448,136,79},47};
// A direct blend to the page crosses the guest's shoulder. Arc around
// her standing mark, with a little height over the lamp, in either direction.
// The same parameter runs backwards while putting the invitation down.
inline Point LetterEye(Point from,float q){
    const Point head=Lover.position, goal=ReadLetter.eye;
    const float side=from.x>=head.x?1.f:-1.f;
    const float reach=std::clamp((113.f-from.y)/110.f,0.f,1.f);
    const float x1=head.x+side*std::max(87.f,std::abs(from.x-head.x)*.75f);
    const float y1=from.y+(113.f-from.y)*.682f;
    const float x2=head.x+side*53.f;
    const float s=1.f-q;
    auto curve=[=](float a,float b,float c,float d){return s*s*s*a+3.f*q*s*s*b+3.f*s*q*q*c+q*q*q*d;};
    Point eye={curve(from.x,x1,x2,goal.x),curve(from.y,y1,157.f,goal.y),
               curve(from.z,172.f+4.f*reach,169.f,goal.z)};
    const float dx=eye.x-head.x,dy=eye.y-head.y;
    const float clearance=52.f-9.f*std::clamp((q-.7f)/.3f,0.f,1.f);
    const float scale=clearance/std::max(.001f,std::sqrt(dx*dx+dy*dy));
    if(scale>1.f){eye.x=head.x+dx*scale;eye.y=head.y+dy*scale;}
    return eye;
}
inline constexpr Shot ReadChart={{789,135,326},{865,140,250},43};
inline constexpr Shot TurnWheel={{739,20,317},{889,14,273},59};
inline constexpr float OcularCut=.59f;
// Centre of the fitted exit pupil on the machined collar (local cm).
inline constexpr Shot LookScope={{1258.15f,12.067f,149.117f},{1274.48f,12.067f,149.117f},35.8f};
inline Point ScopeEye(Point start,float s){
    // From the forward deck or either side, rise above the objective first.
    // A ray starting behind it never needs to go over the brass.
    const float crossover=std::clamp((start.x-1247.f)/24.f,0.f,1.f);
    const auto end=LookScope.eye;
    const float a=1.f-s;
    auto axis=[=](float p,float q,float r,float t){
        return a*a*a*p+3.f*s*a*a*q+3.f*a*s*s*r+s*s*s*t;
    };
    const float back=1241.f;
    return {axis(start.x,start.x+(back-start.x)*crossover,1250.8f,end.x),
            axis(start.y,start.y,end.y,end.y),
            axis(start.z,start.z+17.f*crossover,end.z+11.7f*crossover,end.z)};
}
inline constexpr Shot InspectCase={{-873,30,121},{-899,128,51},61};
inline constexpr Shot ApproachIsland={{-5990,-1920,648},{80,40,1490},55};
inline constexpr Shot Saloon={{-556,-56,154},{-18,5,136},68};
inline constexpr Shot PortBow={{2320,-1390,404},{198,0,136},64};
inline constexpr Point Quay={-4800,0,0};
inline constexpr Point Octagon={150,0,1670};
inline constexpr Point Lamps[]={
    {-458,-8,222},{-106,22,222},{-831,-5,217},
    {737,15,383},{153,-140,197},{153,140,197},
    {-1042,-146,203},{-1042,146,203},{1310,-143,78},{1310,143,78}
};

struct Station { float x,w; };
// These stations are read by Unreal/packet_ship.py as well.
inline constexpr Station Stations[]={
    {-1620,0},{-1616,62},{-1598,153},{-1550,236},{-1490,296},
    {-1380,352},{-1210,390},{-1040,400},{-690,410},{300,410},
    {670,400},{990,369},{1120,340},{1270,280},{1410,198},
    {1510,122},{1580,47},{1620,0}
};
inline float beam(float x){
    if(x<Stations[0].x)return 0.f;
    for(unsigned i=1;i<sizeof(Stations)/sizeof(Stations[0]);++i){
        const Station a=Stations[i-1],b=Stations[i];
        if(x<=b.x)return a.w+(b.w-a.w)*(x-a.x)/(b.x-a.x);
    }
    return 0.f;
}

struct Box {float x0,x1,y0,y1;};
// Physical footprints only. Radius is added once by valid().
inline constexpr Box Solid[]={
    {-1019,125,-250,-237},{-1019,125,237,250}, // broadside walls
    {-1022,-1007,-246,246},                    // aft bulkhead
    {114,126,-246,-86},{114,126,86,246},      // saloon entrance
    {-663,-647,-246,-64},{-663,-647,64,246},  // luggage pocket door
    {-319,-119,-239,-97},{-548,-348,97,239},  // table and banquette pairs
    {-604,-389,-239,-167},{-232,54,178,239},  // sofa and service sideboard
    {-979,-719,-236,-121},{-1007,-957,-105,56},
    {-966,-832,92,165},{-815,-703,155,233},    // trunk and hatboxes
    {-1390,-1191,-279,-204},{-1390,-1191,204,279},
    {-1478,-1375,-52,52},                     // stern windlass
    {275,611,-99,-91},{275,611,91,99},         // stair rails
    {598,612,-220,-91},{598,612,91,220},
    {601,1001,-221,-207},{601,1001,207,221},
    {990,1002,-216,216},
    {876,994,-202,202},                       // bridge console
    {819,956,86,202},{869,900,-50,78},
    {1303,1319,-151,-134},{1303,1319,134,151},
    {1380,1455,-143,-95},{1380,1455,95,143}
};
inline float height(float x,float y){
    const float v=std::abs(y);
    if(x>=604.f&&x<=996.f&&v<=216.f)return Bridge;
    if(x>280.f&&x<604.f&&v<95.f)return .5f*(x-280.f);
    return 0.f;
}
inline bool valid(float x,float y,float door01){
    constexpr float r=25.f;
    if(x< -1555.f||x>1538.f||std::abs(y)>beam(x)-39.f)return false;
    auto overlaps=[&](const Box& b){
        const float dx=std::max(0.f,std::max(b.x0-x,x-b.x1));
        const float dy=std::max(0.f,std::max(b.y0-y,y-b.y1));
        return dx*dx+dy*dy<r*r;
    };
    for(const auto& b:Solid)if(overlaps(b))return false;
    const float door=DoorSlide*std::clamp(door01,0.f,1.f);
    if(overlaps({-660,-650,door-66.f,door+66.f}))return false;
    const float dx=x-Scope.position.x,dy=y-Scope.position.y;
    return dx*dx+dy*dy>=60.f*60.f;
}
}
