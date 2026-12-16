// clang++ -std=c++17 -O2 test/page_turn.cpp -o /tmp/page_turn && /tmp/page_turn
// Check the authored 16 x 54 leaf in both directions without the editor.
#include "../Unreal/RainMuseum/Source/RainMuseum/PageTurn.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using RainWalk::PageTurn;

static PageTurn::Point vertex(const PageTurn& p,int i,int j){
    return p.at(41.7*(i/15.-.5),j/53.);
}

int main(){
    constexpr double half=RainWalk::circleHalf;
    constexpr double fingerX=-15.02,fingerU=.974;
    double peak=0.,minSheet=100.,maxSheet=-100.,maxGap=0.;
    for(int frame=0;frame<=140;frame++){
        const float t=frame/140.f;
        const PageTurn forward(t,true),backward(t,false);
        assert(std::abs(forward.rotation()+backward.rotation()-half)<1.e-5);
        for(int i=0;i<16;i++){
            auto p=vertex(forward,i,0);
            double length=0.;
            for(int j=0;j<54;j++){
                auto a=vertex(forward,i,j),b=vertex(backward,i,j);
                assert(a.x==b.x&&a.y==-b.y&&a.z==b.z);
                assert(a.z>.1&&std::abs(a.y)<31.11);
                peak=std::max(peak,a.z);
                length+=std::hypot(a.y-p.y,a.z-p.z);
                p=a;
                if(frame==0||frame==140){
                    const double u=j/53.;
                    // Closed leaf rests just above the static writing surface in cabinet.py.
                    const double rest=.2+1.3*std::sin(std::pow(u,.45)*half)+.59*u*u+.12*std::sin(i*.46+u*2.3);
                    assert(std::abs(a.z-rest-.073)<1.e-5);
                }
            }
            minSheet=std::min(length,minSheet);
            maxSheet=std::max(length,maxSheet);
        }
        // Bound how far the finger's continuous path can stray from either
        // possible triangulation of the discrete mesh at the pinch point.
        const double s=fingerU*53.,v=(fingerX/41.7+.5)*15;
        const int i=int(v),j=int(s);
        const double a=v-i,b=s-j;
        const auto actual=forward.at(fingerX,fingerU);
        for(double diagonal:{std::min(a,b),std::max(0.,a+b-1.)}){
            double weights[]={1.-a-b+diagonal,a-diagonal,b-diagonal,diagonal};
            double y=0.,z=0.;
            for(int corner=0;corner<4;corner++){
                auto q=vertex(forward,i+corner%2,j+corner/2);
                y+=weights[corner]*q.y;
                z+=weights[corner]*q.z;
            }
            maxGap=std::max(maxGap,std::hypot(actual.y-y,actual.z-z));
        }
    }
    assert(peak<32.&&maxGap<.022&&maxSheet-minSheet<.54);
    std::printf("Leaf length %.2f..%.2f cm, peak %.2f cm, contact error <= %.3f mm\n",
                minSheet,maxSheet,peak,maxGap*10.);
}
