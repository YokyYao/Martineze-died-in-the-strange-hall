#pragma once
#include "RoomMotion.h"

// The turned leaf in cabinet.py is a 16 x 54 grid in a 41.7 by 62.2 cm
// spread. Its spine is parallel to X. Both the page shader and the fingertips
// measure distance from the stitched edge, even when the left hand leads.
namespace RainWalk {
struct PageTurn {
    static constexpr float Duration=1.086f;
    struct Point {double x,y,z;};
    const float t;
    const int side;
    const double phase,angle,bend,lift;
    static double curve(double t,double a,double b){
        double u=std::clamp((t-a)/(b-a),0.,1.);
        return u*u*(3.-2.*u);
    }
    PageTurn(float progress,bool forward)
        :t(progress),side(forward?1:-1),phase(curve(t,.268,.864)),
         angle(phase*circleHalf),bend(.937*std::sin(angle)),
         lift(.314*curve(t,.127,.278)*(1.-curve(t,.319,.523))){}
    double rotation()const{return side>0?angle:circleHalf-angle;}
    // The varying tangent integrates to a circular arc. The corner nearest
    // the hand starts to lift before the rest of the page rolls over.
    Point at(double x,double u)const{
        double corner=.13+.87*(1.-curve(x,-16.7,14.));
        double span=.5*u*(lift*corner-bend);
        double alpha=angle+.233*bend+span;
        double span2=span*span;
        double radius=.20+30.88*u*(1.-span2/6.+span2*span2/120.);
        double stock=.20+1.30*std::sin(std::pow(u,.45)*circleHalf)+.59*u*u+
                     .12*std::sin((x/41.7+.5)*6.9+u*2.3);
        return {x,side*radius*std::cos(alpha),.073+stock*(1.-.72*std::sin(angle))+radius*std::sin(alpha)};
    }
};
}
