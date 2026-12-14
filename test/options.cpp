#include "../Unreal/RainMuseum/Source/RainMuseum/IslandSettings.h"
#include <cassert>
#include <cstdio>
int main(){
    using RainWalk::Options;
    for(int width:{800,1024,1280,1366,1440,1600,1920,2560,3024,3840})for(float ratio:{1.25f,1.6f,16.f/9,2.39f,3.42f}){
        Options opt;Options::Layout L(width,width/ratio);
        assert(opt.percent()==100.f&&opt.coast==10&&opt.dialogue==10&&opt.score==10);
        for(int i=0;i<Options::Count;i++){
            assert(L.hit(L.x+211*L.scale,L.y+L.row*i)==i);
            opt.focus=i;
            opt.adjust(100);assert(opt.bars(i)==opt.ticks(i));
            opt.adjust(-50);assert(opt.bars(i)==0);
            opt.adjust(1);assert(opt.bars(i)==1);
        }
        assert(opt.percent()==83.f&&opt.actor);
        assert(L.y+L.row*5+30*L.scale<width/ratio*.825f);
        assert(L.x+521*L.scale<width);
        assert(L.hit(L.x+541*L.scale,L.y)==-1);
    }
    puts("PASS · 50 aspect/size pairs · click regions, scale, gamma controls and voice/ambience limits");
}
