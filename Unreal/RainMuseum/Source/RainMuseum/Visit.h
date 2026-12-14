#pragma once
// A continuous first-person walkthrough. Inputs run at 30 Hz against the same walk, door, evidence,
// memory and notebook state machines as the game. No position or evidence state is assigned here.
#include "StudyRig.h"
namespace RainWalk {
namespace Visit {
static constexpr int Duration=2040;
struct Fields {bool chat=false,ask=false,leave=false;int interaction=-100;};
inline Fields buttons(Walk& s,Instrument& q,int n){
    Fields out;
    if(n<0||n>=Duration)return out;
    float pi=circleHalf;
    auto f=[n](int a,int b){return fade(float(n-a)/float(b-a));};
    auto pan=[&](int a,int b,float u,float v){return u+(v-u)*f(a,b);};
    auto action=[&](int frame){
        if(frame==n){out.interaction=s.interaction();s.action();}
    };
    s.stop();
    if(n<307){
        s.w=n<36||(n>=67&&n<93);
        s.pitch=.051f+.109f*f(0,37)-.099f*f(39,64)-.138f*f(66,94)+.282f*f(93,135)-.221f*f(274,306);
        s.yaw=2.05f*(f(93,133)-f(274,307));
        action(28);action(135);action(256);
    }else if(n<551){
        s.w=n>=307&&n<347;
        s.pitch=-.016f+.188f*f(331,379);
        s.yaw=1.49f*f(347,378);
        action(379);action(478);
        if(n==502)q.book(s);
        if(n==542)q.change(s,1);
    }else if(n<927){
        if(n==604)q.book(s);
        s.pitch=pan(604,649,.172f,-.045f);
        s.yaw=pan(610,654,1.49f,-1.016f);
        out.chat=n==657;
        out.ask=n==701;
        out.leave=n==917;
    }else if(n<1275){
        s.pitch=-.045f-.026f*f(930,959)+.113f*f(970,1020)-.071f*f(1031,1099)-.151f*f(1140,1168)-.005f*f(1185,1215)-.315f*f(1218,1257);
        s.yaw=-1.016f*(1-f(928,965))-.5f*pi*(f(1043,1076)+f(1149,1183));
        s.w=(n>=966&&n<1041)||(n>=1077&&n<1148)||(n>=1217&&n<1254);
        action(1186);action(1271);
    }else if(n<1720){
        s.pitch=-.499f+.548f*f(1475,1539)+.07f*f(1541,1564)-.272f*f(1566,1616)+.226f*f(1626,1675)-.061f*f(1684,1719);
        s.yaw=-pi-.122f*f(1540,1590)+.277f*f(1590,1634)-(pi+.155f)*f(1651,1717);
        s.w=n>=1480&&n<1551;
        s.inspect=n>=1588&&n<1621;
        action(1438);
    }else{
        s.yaw=-2*pi+.177f*f(1806,1844);
        s.pitch=.012f-.267f*f(1814,1841);
        s.w=n>=1720&&n<1833;
        action(1843);action(1944);
        if(n==1968)q.model(s);
        if(s.survey){
            q.heading=pan(1968,2045,-.222f,.391f);
            q.lift=pan(1968,2045,.678f,.922f);
        }
    }
    return out;
}
}
}
