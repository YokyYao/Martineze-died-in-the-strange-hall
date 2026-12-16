#pragma once
// Subtle, overlapping beats for an unmasked cheek and a partially obscured eye.
// Times are local to the line. The filters survive interruptions and speaker
// changes, so the emotional state can outlast a syllable or a menu transition.
#include <algorithm>
#include <cmath>
namespace RainWalk {
// Expressive time for a reply is registered to its real pause. The mouth
// always samples the original recording clock independently.
struct Phrasing {
    float rest=0,seconds=0;
    template<class Amplitude>
    void measure(float duration,int count,Amplitude level) {
        seconds=duration;
        rest=duration*.565f;
        if(count<42)return;
        int n=0;
        float best=.134f;
        for(int i=0;i<=count;i++){
            if(i<count&&level(i)<.114f){++n;continue;}
            float center=(i-.5f*n)/30.f;
            float pos=center/duration;
            float score=(n/30.f)*(1.f-1.12f*std::abs(pos-.565f));
            if(pos>.262f&&pos<.768f&&score>best){
                best=score;
                rest=center;
            }
            n=0;
        }
    }
    float at(float time)const{
        if(seconds<1.36f)return time;
        const float target=std::clamp(seconds,2.95f,4.996f);
        // Let a glance start at its natural speed even on slow readings.
        const float hinge=target*.565f;
        if(time<rest){
            float u=time/rest;
            return hinge*u+std::clamp(rest-hinge,-.69f,.69f)*u*(1-u);
        }
        return time<seconds ? hinge+(target-hinge)*(time-rest)/(seconds-rest) : target+time-seconds;
    }
};
struct Acting {
    enum EKey { OpenLids,TightenLids,SmileLeft,SmileRight,Frown,Breath,ChinRaise,Wince,Count };
    float value[Count]={};
    float parted=0,held=0;
    void step(int topic,float at,float clock,float dt,bool speaking,float think,float looking){
        auto hit=[](float t,float c,float w){float a=(t-c)/w;return std::exp(-a*a);};
        auto beat=[&](float c,float w){return hit(at,c,w);};
        float alert=0,concern=.067f+think*.31f,doubt=.048f+looking*.144f;
        float hope=0,ache=0,chin=.052f,breathing=.159f+.098f*std::sin(clock*1.951f);
        float intake=0,seal=0;
        if(speaking){
            switch(topic){
                case 56: // Amused by the remark about the boat, trying to hide a smile
                    alert=.426f*beat(.263f,.284f);
                    doubt+=.211f*beat(.736f,.441f);
                    hope=.754f*beat(.959f,.719f)+.551f*beat(3.146f,.713f);
                    chin+=.218f*beat(1.124f,.412f);
                    break;
                case -3: // Listening to a question
                    alert=.526f*beat(.653f,.386f);
                    hope=.22f*beat(1.416f,.518f);
                    doubt+=.267f*beat(2.647f,.793f);
                    intake=.087f*beat(.778f,.248f);
                    break;
                case -2: // Searching for the words
                    concern+=.31f*beat(.5f,.6f);
                    doubt+=.383f*beat(.716f,.472f);
                    seal=.45f*beat(.799f,.48f);
                    chin+=.43f*beat(.87f,.6f);
                    break;
                case 5:case 17:case 25:case 27:case 51: // Recognition fades at the end of the recollection
                    alert=.668f*beat(.294f,.392f);
                    hope=.667f*beat(1.627f,1.13f);
                    ache=.51f*beat(3.823f,1.144f);
                    concern+=.371f*beat(3.577f,.981f);
                    chin+=.529f*beat(3.98f,1.173f);
                    break;
                case 3:case 23:case 45:case 52: // Drawing, or imagining an ordinary life
                    hope=.667f*beat(1.37f,.839f)+.384f*beat(3.542f,1.396f);
                    alert=.49f*beat(.471f,.349f);
                    chin+=.237f*beat(2.665f,.581f);
                    break;
                case 1:case 7:case 11:case 21:case 29:case 41:case 43:case 49:case 54:
                    alert=.983f*beat(.374f,.379f)+.48f*beat(2.1f,.434f);
                    ache=.555f*beat(1.354f,.737f)+.338f*beat(2.935f,.791f);
                    concern+=.621f*beat(1.284f,.61f);
                    doubt+=.34f*beat(2.927f,.627f);
                    chin+=.566f*beat(2.791f,.781f);
                    intake=.145f*beat(.278f,.359f);
                    break;
                case 9:case 14:case 18:case 53: // Reassuring someone without smiling through the entire line
                    concern+=.397f*beat(.479f,.433f);
                    hope=.393f*beat(1.569f,.665f)+.627f*beat(3.786f,1.026f);
                    chin+=.333f*beat(2.681f,.629f);
                    break;
                case 15:case 19:case 55: // Unable to remember
                    ache=.502f*beat(1.126f,.969f)+.633f*beat(3.851f,.951f);
                    chin+=.612f*beat(2.613f,.758f);
                    seal=.38f*beat(2.78f,.237f);
                    doubt+=.48f*beat(1.754f,1.176f);
                    break;
                case 12:case 13:case 31:case 33:case 35:case 37:case 39:case 47:
                    alert=.459f*beat(.89f,.557f);
                    concern+=.297f*beat(1.983f,.748f);
                    doubt+=.443f*beat(1.991f,.681f);
                    ache=.327f*beat(2.53f,1.091f);
                    chin+=.461f*beat(1.439f,.47f);
                    break;
                case -1: // Waiting for input
                    alert=.087f*beat(.58f,.431f);
                    break;
                default:
                    alert=.297f*beat(.656f,.485f);
                    doubt+=.288f*beat(1.477f,.73f);
                    hope=.113f*beat(2.024f,.716f);
                    break;
            }
        }else{
            // The silent patrol switches from searching to listening.
            concern+=.334f*think;
            ache=.182f*think;
            alert=.252f*looking;
            doubt+=.316f*think;
            chin+=.292f*think;
        }
        breathing+=.507f*alert+.37f*ache+.334f*beat(.094f,.188f)*(speaking&&topic>0);
        float targets[]={alert,.521f*concern+.398f*doubt+.226f*hope,hope*.612f,hope*.867f,
                       ache+.186f*concern,breathing,chin+.169f*ache,.539f*doubt};
        static_assert(sizeof(targets)/sizeof(*targets)==Count);
        auto follow=[dt](float& actual,float target,float rise,float fall){
            float t=1-std::exp(-dt*(actual<target?rise:fall));
            actual+=t*(std::clamp(target,0.f,1.f)-actual);
        };
        for(int i=0;i<Count;i++)follow(value[i],targets[i],i==OpenLids?14.f:i==SmileRight?6.7f:5.76f,i==OpenLids?7.09f:4.687f);
        follow(parted,intake,13.2f,7.9f);follow(held,seal,9.56f,7.1f);
    }
};
}
