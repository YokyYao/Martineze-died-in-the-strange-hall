#include "../Unreal/RainMuseum/Source/RainMuseum/Transit.h"
#include <cstdio>
using namespace RainWalk;
int main(){
    int n=0;
    for(int hz:{14,20,24,30,48,60,90,120,144,240}){
        Transit q;
        q.available=true;q.begin(false);
        assert(!q.memory&&!q.seated);
        float last=41,l=0,r=0;
        int mask=0;
        bool close=false;
        q.select(true);
        for(int i=0;i<=hz*19;i++){
            float t=float(i)/hz;
            float y=q.position(t);
            float z=q.height(y);
            assert(y>=0&&y<=last&&last-y<4.47f/hz);
            assert(z>=-.42f&&z<=2);
            if(y==0)close=true;
            float a=q.door(t,0),b=q.door(t,1);
            assert(a>=0&&a<=.739f&&b>=0&&b<=.739f);
            assert(std::abs(l-a)<.94f/hz&&std::abs(r-b)<.94f/hz);
            if(a+b>.0001f)assert(close&&y==0);
            assert(std::abs(q.grip(t))<6&&std::abs(q.sway(t))<1);
            auto k=q.line(t);
            if(k>=0){assert(k<=43&&k>=40);mask|=1<<(k-40);}
            l=a;r=b;last=y;++n;
        }
        assert(mask==15&&l>.723f&&r>.723f);
        q.look(2,-4,.33f,3.1f);assert(q.dragging&&std::abs(q.yaw-q.bearing(3.1f)-2)<.001f);
        q.look(31,250,5,4.1f);assert(q.tilt<=72&&q.zoom==1.f);
        q.select(false);assert(q.memory&&!q.seated&&!q.dragging&&!q.zoom);
        q.begin(false);assert(!q.memory);
    }
    std::printf("PASS · %d cable positions · doors interlocked with stop · two views, four dialogue cues\n",n);
}
