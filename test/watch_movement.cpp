// c++ -std=c++17 test/watch_movement.cpp -o /tmp/test-watch && /tmp/test-watch
#include "../Unreal/RainMuseum/Source/RainMuseum/WatchMovement.h"
#include <cassert>
#include <cstdio>
#include <chrono>
#include <thread>

int main(){
    using Watch=Voyage::WatchMovement;
    Watch watch;
    auto close=[](double a,double b){assert(std::abs(a-b)<1.e-6);};
    double seconds=0;
    for(const double t:{.0,.02,.035,.054,.77,2.46,6.00,8.5,31.2,60.}){
        seconds+=watch.advance(2454.+t,true,false);
        close(seconds,t);
    }
    close(watch.advance(2514.,false,false),0.);
    close(watch.advance(2814.,false,false),0.);
    close(watch.advance(2814.,true,false),0.);
    close(watch.advance(2814.56,true,false),.56);
    close(watch.advance(2815.56,true,false),1.);
    auto noon=Watch::read(12.*3600.);
    close(noon.Hour,0.);close(noon.Minute,0.);close(noon.Second,0.);
    auto stamp=Watch::read(13.*3600.+12.*60.);
    close(stamp.Hour,36.);close(stamp.Minute,72.);close(stamp.Second,0.);
    auto late=Watch::read(13.*3600.+12.*60.+59.552);
    close(late.Hour,36.+59.552/120.);close(late.Minute,72.+5.9552);close(late.Second,354.);
    auto next=Watch::read(24.*3600.+.01);
    close(next.Second,0.);close(next.Minute,.001);
    double elapsed=0.;
    for(int n=1;n<=1800;++n){
        elapsed+=watch.advance(2900.+n*.128,true,true);
        close(Watch::read(elapsed).Second,(n/30%60)*6.);
    }
    close(elapsed,60.);
    auto now=[](){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();};
    double start=now(), wall=start, measured=0;
    watch.advance(start,true,false);
    for(int n:{17,78,90,1220,32,1105,47}){
        std::this_thread::sleep_for(std::chrono::milliseconds(n));
        wall=now();measured+=watch.advance(wall,true,false);
    }
    close(measured,wall-start);
    std::printf("Elapsed %.6f s, watch %.6f s. Minute rollover, paused time and 1800 captured frames OK.\n",wall-start,measured);
}
