#pragma once
#include "RoomMotion.h"

// Stable indices for saves, first-person lines, prop manifests and notebook entries.
// Positions are RainWalk metres (x, height, z). East and west are screen directions
// when entering the building. Each prop belongs to just one side of the walls.
namespace RainWalk::Traces {
inline constexpr int Count=12;
struct Entry {
    float x,h,z;
    const char *title,*zh,*en;
};

inline constexpr Entry Items[Count]={
    {-2.310f,1.485f,1.350f,"夜班牌",
        "三个人值夜。三个挂钩都空了。",
        "Three men on night duty. All three hooks are empty."},
    {-10.500f,1.412f,-5.783f,"长廊测绘尺",
        "从东墙到西墙，整整二十五米。",
        "From the east wall to the west. Exactly twenty-five metres."},
    {3.100f,1.417f,-5.783f,"清洁时轮",
        "清洁记录上，四间书房的门各有一栏。",
        "The cleaning log has a separate column for each study door."},
    {-8.550f,.874f,2.850f,"修缮图匣",
        "这盏灯离地板和天花板一样远。",
        "The light is exactly halfway between the floor and the ceiling."},
    {-11.260f,1.288f,2.648f,"观测镜",
        "镜架上有八个数字。只有第四个没被划掉。",
        "Eight numbers on the stand. Only the fourth hasn't been crossed out."},
    {-11.743f,1.491f,-.75f,"藏书柜锁",
        "书都锁在厚玻璃后面。柜子嵌进了墙里。",
        "The books are locked behind thick glass. The case is built into the wall."},
    {6.065f,.790f,2.640f,"航路仪",
        "这几条航线都得在中心岛换船。",
        "Every one of these routes means changing boats at Central Island."},
    {3.6366f,.825f,2.8213f,"金缮茶杯",
        "有人用金子补过这只杯子。一定很珍惜它吧。",
        "Someone mended this cup with gold. It must have meant a lot to them."},
    {5.00f,1.365f,3.632f,"窗框刻痕",
        "第三扇窗上这道刻痕，我认得。昨晚和今早，我们都站在第二扇窗外。",
        "I know that nick on the third window. Last night and again this morning, we stood outside the second."},
    {11.743f,1.491f,-.75f,"旧灯号簿",
        "坐标泄露那一夜，八座馆各亮了一扇窗。",
        "The night the coordinates leaked, a single window lit up in each of the eight halls."},
    {8.129f,.751f,2.166f,"灯下的赠书",
        "扉页上写着，给诺拉，她总爱先读结局。",
        "For Nora, who always reads the ending first."},
    {11.425f,.639f,2.745f,"镜片匣",
        "镜片裂了。皮套上还结着一层海盐。",
        "The lens is cracked. There's still sea salt on the leather."}
};

inline int Find(const Walk& s){
    if(s.held>=0||s.reading>=0||s.target>=0||s.show||s.notes||s.survey)return -1;
    const float ax=sinf(s.yaw)*cosf(s.pitch), ah=sinf(s.pitch), az=-cosf(s.yaw)*cosf(s.pitch);
    float best=-1.f;
    int hit=-1;
    for(int i=0;i<Count;++i){
        const auto& p=Items[i];
        if(i==1||i==2){
            if(s.z> -4.08f)continue;
        }else{
            const float centre=i==0?0.f:i<=5?-10.f:i<=8?5.f:10.f;
            if(s.z< -3.95f||s.z>3.72f||abs(s.x-centre)>2.40f)continue;
        }
        const float x=p.x-s.x,h=p.h-(1.693f+s.bob),z=p.z-s.z;
        const float d2=x*x+z*z;
        if(d2>3.24f)continue;
        const float d=sqrtf(d2+h*h);
        const float along=(ax*x+ah*h+az*z)/std::max(.01f,d);
        // A desk below eye level should respond without looking straight down.
        if(along<(p.h<1.f?.732f:.800f))continue;
        const float score=along-.10f*d;
        if(score>best){hit=i;best=score;}
    }
    return hit;
}
}
