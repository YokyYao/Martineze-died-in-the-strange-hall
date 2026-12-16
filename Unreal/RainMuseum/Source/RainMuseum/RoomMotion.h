// Shared navigation and evidence state machine copied from native/Walk.hpp.
#pragma once
#include <cmath>
#include <algorithm>
#include <cassert>
namespace RainWalk {
using std::abs;
constexpr float circleHalf=3.14159265359f;
constexpr float rooms[]={-10,-5,5,10};
inline float sat(float v){return std::min(std::max(v,0.f),1.f);}
inline float fade(float v){v=sat(v);return v*v*(3-2*v);}
inline float distance(float x,float z){return sqrtf(x*x+z*z);}
struct Door {
    float x=0,z=4,t=0;
    bool opening=false;
    float travel=0;
    float thetaAt(float v)const{return fade((v-.418f)/.582f)*1.63f;}
    float theta()const{return thetaAt(t);}
    float pressAt(float v)const{
        return fade((v-.328f)/.104f)*(1.f-fade((v-.558f)/.179f));
    }
    float press()const{return pressAt(t);}
    float seconds()const{return (z>0?1.796f:1.48f)+travel;}
    bool blocks(float px,float pz)const{
        float dx=px-x,dz=pz-z;
        if(abs(dx)>2.05f||abs(dz)>2.05f)return false;
        float c=cosf(theta()),s=sinf(theta());
        auto hit=[&](float x0,float w,float h){
            float q=sat(((dx-x0)*w+dz*h)/(w*w+h*h));
            return distance(dx-x0-q*w,dz-q*h)<.245f;
        };
        if(z<0)return hit(-.8f,1.6f*c,1.6f*s);
        dz-=.06f*(1-c);return hit(-1.012f-.06f*s,1.012f*c,-1.012f*s)||hit(1.012f+.06f*s,-1.012f*c,-1.012f*s);
    }
};
struct Walk {
    // The early camera reels deliberately use the empty room from the night before.
    bool occupied=false,catwalk=false;
    Door door[5];
    int held=-1;
    float stepX=0,stepZ=0,facing=0,level=0;
    bool grasping()const{return held>=0&&door[held].t<.705f;}
    float standX(int j)const{return j?door[j].x+.061f:0.f;}
    float standZ(int j)const{return j?-4.746f:4.786f;}
    void approachDoor(int j){
        held=j;stepX=x;stepZ=z;facing=yaw;level=pitch;
        Door& g=door[j];g.opening=true;
        float dist=distance(stepX-standX(j),stepZ-standZ(j));
        g.travel=std::min(1.42f,std::max(0.f,dist-.896f)*.783f);
        stop();guideTime=0;
    }
    int show=0,viewMode=0;float shot=0,viewX=0,viewY=0,viewZoom=1;bool hold=false;
    float angle()const{return circleHalf*.5f*(fade((shot-7.35f)/4.11f)+fade((shot-14.04f)/3.89f));}
    bool inside()const{return show==1&&(viewMode==1||(!viewMode&&shot>=7.15f&&shot<9.87f));}
    void perspective(){if(show==1){viewMode=inside()?2:1;viewX=viewY=0;viewZoom=1;}}
    float duration()const{return show==1?23:show==2?15:16;}
    void play(int n){show=n;viewMode=0;shot=0;viewZoom=1;viewX=viewY=0;hold=false;survey=notes=false;stop();}

    float x=0,z=7.55f,yaw=0,pitch=.073f,time=0,bob=0,pace=0,bank=0;
    float focus=0;bool inspect=false;
    float guideTime=0,guideX=0,guideY=0,guideZ=0;
    void point(){
        if(grasping()||show||reading>=0||target>=0||notes||survey||count()==5)return;
        stop();
        auto mark=[&](float u,float h,float v){
            guideX=u;guideY=h;guideZ=v;guideTime=3.65f;
        };
        // The route crosses the threshold, goes through the central aisle, then the transverse corridor.
        if(z>4.06f){mark(0,1.94f,door[0].opening?3.49f:4.28f);return;}
        bool hall=(seen&3)!=3;
        float bay=hall?0.f:-5.f,room=std::round(x/5.f)*5.f;
        if(z> -4.39f&&room!=bay){
            if(room==0&&abs(x)>1.28f&&z>1.3f)mark(0,.76f,.74f);
            else if(abs(x-room)>.54f&&z> -3.66f)mark(room,.77f,-3.22f);
            else mark(room,1.02f,-5.09f);
            return;
        }
        if(z<= -4.39f&&abs(x-bay)>.51f){mark(bay,1.12f,-5.08f);return;}
        if(hall){
            if((seen&1)==0)mark(.822f,2,door[0].opening?3.3f:4);
            else mark(1.918f,2.03f,-.095f);
        }else if((seen&12)!=12&&z<=-3.94f&&!door[2].opening)mark(-4.57f,1.31f,-4.24f);
        else if(!(seen&4))mark(-5,.111f,-1.684f);
        else if(!(seen&8))mark(-5.125f,1.32f,3.61f);
        else if(z> -3.57f&&abs(x+5)>.44f)mark(-5,.76f,-3.21f);
        else mark(-4.721f,1.37945f,-5.958f);
    }
    bool torch=false,survey=false,notes=false,fast=false;
    bool w=false,a=false,s=false,d=false,left=false,right=false,up=false,down=false;
    float heading=-.14f,elev=.96f,swing=0,goal=0,zoom=1;
    int seen=0,reading=-1,page=0,beat=0,stepSound=0,doorSound=0;
    // A keepsake has a physical location and a reading, but no case bit.
    static constexpr int Caddy=5;
    bool collectedLetter=false,searchAgain=false,openLetter=false;
    bool pocketing()const{return target==Caddy&&withdrawing&&!searchAgain;}
    // Keep the point of view low until the fingers and page pass the lap.
    // Only then may the standing camera see back into the box.
    float putAway()const{return pocketing()?fade(back/.445f):0.f;}
    float standUp()const{return withdrawing?(pocketing()?fade((back-.376f)/.624f):fade(back)):0.f;}
    int target=-1,thought=-1;float approach=0,back=0;bool withdrawing=false,paperSound=false;
    void finishRead(){
        reading=-1;
        if(target>=0){withdrawing=true;back=0;}
        stop();
    }
    Walk(){for(int i=1;i<=4;i++){door[i].x=rooms[i-1];door[i].z=-4;}}
    void stop(){w=a=s=d=left=right=up=down=fast=inspect=false;}
    // The camera has a horizontal radius. Check each projection from the panelling
    // with a rounded rectangle so diagonally crossing a bay doesn't catch its corner.
    static bool nearTrim(float x,float z){
        const float u=abs(x);
        auto contact=[](float dx,float dz,float halfX,float halfZ){
            float a=std::max(0.f,abs(dx)-halfX),b=std::max(0.f,abs(dz)-halfZ);
            return a*a+b*b<.205f*.205f;
        };
        if(x> -7.36f&&x< -2.64f&&z> -3.93f&&z<3.72f){
            // Desk, angled chair, travelling case, cleaning box and pail.
            if(contact(x+3.668f,z-2.968f,.759f,.412f))return true;
            if(contact(x+3.561f,z-2.032f,.329f,.321f))return true;
            if(contact(x+6.607f,z-2.858f,.478f,.359f))return true;
            if(contact(x+6.655f,z-3.398f,.493f,.154f))return true;
            // Include the side handles and the skirting board on the far side.
            if(contact(x+3.372f,z+2.224f,.401f,.365f))return true;
            if(distance(x+2.975f,z+1.468f)<.393f)return true;
        }
        if(z>1.45f&&z<=3.34f){
            // Study furnishings share the same radius as the chamber trim.
            if(x<-7.5f){
                if(contact(x+8.686f,z-3.026f,.567f,.351f))return true;
                if(x> -7.962f&&z>3.134f)return true; // gap behind the instruments
                if(contact(x+8.711f,z-2.003f,.312f,.322f))return true;
                if(distance(x+11.381f,z-2.753f)<.545f)return true;
            }
            if(x>2.5f&&x<7.5f){
                if(distance(x-6.442f,z-2.949f)<.663f)return true;
                if(x>7.012f&&z>3.124f)return true; // gap between stand and wall
                if(contact(x-3.431f,z-2.938f,.451f,.28f))return true;
                if(contact(x-3.793f,z-2.123f,.353f,.358f))return true;
            }
            if(x>7.5f){
                if(contact(x-8.729f,z-2.802f,.39f,.394f))return true;
                if(distance(x-8.32f,z-2.14f)<.512f)return true;
                if(contact(x-11.44f,z-2.947f,.553f,.407f))return true;
            }
        }
        if(z< -3.72f){
            // Portal pairs beside the archive rather than across a door opening.
            for(float station:{2.462f,3.743f,6.238f,8.733f,11.228f}){
                if(abs(u-station)>.32f)continue;
                if(contact(u-station,z+4.116f,.104f,.111f)||
                   contact(u-station,z+5.881f,.104f,.111f))return true;
            }
        }
        if(u<2.5f){
            return contact(u-2.311f,abs(z)-2.338f,.104f,.145f)||
                contact(u-2.23f,abs(z)-1.924f,.106f,.153f);
        }
        float offset=abs(u-(u>7.5f?10.f:5.f));
        // Both ends of each room have columns. The window reveal projects
        // another 12 cm at the brass stops on its sides.
        return contact(offset-2.306f,z+2.784f,.083f,.112f)||
               contact(offset-2.306f,z-2.861f,.083f,.112f)||
               contact(offset-1.226f,z-3.616f,.116f,.115f);
    }
    bool valid(float newX,float newZ)const{
        if(abs(newX)>12.09||newZ< -5.61||newZ>8.69)return false;
        if(catwalk&&newZ>4.53f&&abs(newX)>1.91f)return newZ>4.63f&&newZ<5.796f;
        if(newZ>4.53&&abs(newX)>1.91)return false;
        if(!(seen&16)&&abs(newX+4.721f)<.357f&&newZ< -5.553f)return false;
        if(newZ>3.34&&newZ<=4.53&&abs(newX)>.716)return false;
        if(newZ<=3.34&&newZ> -4.24){
            if(abs(abs(newX)-2.5)<.276||abs(abs(newX)-7.5)<.276)return false;
            if(newX>1.66&&newX<2.51&&abs(newZ)<1.46)return false;
            if(abs(newX)>2.5){
                float center=abs(newX)>7.5?10:5;
                if(newZ< -3.67&&abs(abs(newX)-center)>.535)return false;
                if(abs(newZ)<2&&abs(newX)>center+1.52)return false;
            }
        }
        if(nearTrim(newX,newZ))return false;
        if(occupied&&newZ> -1.62f&&newZ<1.92f&&newX> -7.0f&&newX< -3.51f){
            auto across=[&](float l,float r,float z0){
                return distance(newX-std::clamp(newX,l,r),newZ-z0)<.354f;
            };
            auto along=[&](float x0,float l,float r){
                return distance(newX-x0,newZ-std::clamp(newZ,l,r))<.346f;
            };
            // End the capsules by the hips and head. Their rounded ends
            // already extend another 35 cm, leaving a step past the boots.
            if(across(-6.04f,-4.98f,1.34f)||across(-5.28f,-4.17f,-1.035f)||
               along(-6.25f,-.92f,.18f)||along(-4.17f,-.19f,.78f))return false;
        }
        for(const Door&g:door)if(g.blocks(newX,newZ))return false;
        return true;
    }
    bool ahead(float X,float Z,float r)const{
        float dx=X-x,dz=Z-z,dist=distance(dx,dz);
        return dist<r&&(dist<.62||dx*sinf(yaw)-dz*cosf(yaw)>dist*.44);
    }
    int interaction()const{
        if(held>=0||notes||survey||reading>=0||target>=0)return -1;
        for(int i=0;i<5;i++){
            const Door&g=door[i];
            if(!g.opening&&ahead(g.x,g.z,i?1.88:2.25))return i;
        }
        if(abs(x)<1.94&&abs(z-4)<1.52&&door[0].t>=.995&&
           (ahead(.84f,3.32f,2.34)||ahead(-.84f,3.32f,2.34)))return 5;
        if(abs(x)<2.48&&ahead(2.04,-.08,2.27))return 6;
        if(x< -2.70f&&z> -3.82f&&pitch<-.293f&&ahead(-3.372f,-2.224f,1.55f)){
            float dx=-3.372f-x,dz=-2.224f-z;
            if(dx*sinf(yaw)-dz*cosf(yaw)>.66f*distance(dx,dz))return 5+Caddy;
        }
        if(abs(x+5)<2.19&&z> -3.94&&pitch<-.188f&&ahead(-5,-1.69f,1.935f))return 7;
        if(!(seen&8)&&(!occupied||z>1.90f)&&ahead(-5.125,3.61,1.616f))return 8;
        if(!(seen&16)&&z< -4&&ahead(-4.721,-5.958,1.689f))return 9;
        return -1;
    }
    int count()const{return __builtin_popcount((unsigned int)seen);}
    void action(){
        guideTime=0;
        if(reading>=0){
            if(reading==Caddy&&!searchAgain)openLetter=true;
            finishRead();return;
        }
        if(target>=0)return;
        if(notes||survey){notes=survey=false;return;}
        int j=interaction();
        if(j<0)return;
        if(j<5){approachDoor(j);return;}
        int item=j-5;
        if(item<Caddy&&(seen&(1<<item))&&item>=3){notes=true;stop();return;}
        if(item==Caddy){searchAgain=collectedLetter;openLetter=false;}
        target=item;stop();approach=back=0;withdrawing=false;
    }
    void turn(float dx,float dy){
        if(grasping())return;
        guideTime=0;
        if(show){viewX-=dx*.004;viewY=std::clamp(viewY+dy*.003f,-.54f,.54f);return;}
        if(survey){heading-=dx*.005f;elev=std::clamp(elev+dy*.005f,-.035f,1.53f);}
        else if(reading<0&&!notes&&target<0){yaw+=dx*.0041f*(1-.58f*focus);pitch=std::clamp(pitch+dy*.0036f*(1-.58f*focus),-1.39f,1.39f);}
    }
    void update(float dt){
        if(w||a||s||d||left||right||up||down||show||target>=0||survey||notes)guideTime=0;
        if(guideTime>0){
            float dx=guideX-x,dz=z-guideZ;
            float delta=atan2f(dx,dz)-yaw;
            float amt=1.f-expf(-dt*6.1f*fade((3.68f-guideTime)/.355f));
            yaw+=atan2f(sinf(delta),cosf(delta))*amt;
            pitch+=(atan2f(guideY-1.693f,distance(dx,dz))-pitch)*amt;
            guideTime-=dt;
        }
        time+=dt;focus+=((inspect&&!notes&&!survey&&reading<0?1.f:0.f)-focus)*(1-expf(-7.8f*dt));
        if(show){if(!hold)shot+=dt;if(shot>duration()){if(show==3)play(0);else play(show+1);}return;}
        swing+=(goal-swing)*(1-expf(-6*dt));
        if(target>=0){
            if(withdrawing){
                const float prevBack=back;
                back=sat(back+dt/(pocketing()?1.12f:target==2?1.03f:.664f));
                if(pocketing()&&prevBack<.204f&&back>=.204f)paperSound=true;
                if(back>=1){target=-1;back=approach=0;withdrawing=false;stop();}
            }else if(approach<1){
                float prev=approach;
                approach=sat(approach+dt/(target==Caddy?3.69f:target>=3?2.43f:target==2?1.59f:1.13f));
                if(target==Caddy&&prev<.752f&&approach>=.752f)paperSound=true;
                if(prev<.532&&approach>=.532&&target>=3)paperSound=true;
                if(prev<.714&&approach>=.714&&target<3)thought=target;
                if(approach==1){
                    reading=target;
                    if(target==Caddy)collectedLetter=true;
                    else seen|=1<<target;
                    stop();
                }
            }
            return;
        }
        if(notes||survey||reading>=0)return;
        float u=x,v=z;
        for(int i=0;i<5;i++){
            Door&g=door[i];
            if(g.opening&&g.t<1){
                float prev=g.t;g.t=sat(prev+dt/g.seconds());
                if(g.blocks(x,z))g.t=prev;
                if(prev<.364f&&g.t>=.364f)doorSound=1;
                if(g.t>=1){doorSound=2;if(held==i)held=-1;}
            }
        }
        if(grasping()){
            // Step within reach first. This is continuous travel, with
            // normal collision and footfall checks at every update.
            float t=door[held].t;
            float q=fade(t/.314f);
            float nx=stepX+q*(standX(held)-stepX);
            float nz=stepZ+q*(standZ(held)-stepZ);
            if(valid(nx,nz)){x=nx;z=nz;}
            else if(valid(nx,z)){x=nx;}
            float angle=(held?circleHalf:0.f)-facing;
            yaw=facing+atan2f(sinf(angle),cosf(angle))*fade(t/.354f);
            pitch=level+((held?-.185f:.061f)-level)*fade(t/.416f);
            stop();
        }
        yaw+=(right-left)*dt*1.89f;
        pitch=std::clamp(pitch+(up-down)*dt*1.38f,-1.39f,1.39f);
        const float f=w-s,l=d-a,rate=dt*(fast?3.86f:2.11f)/std::max(1.f,distance(f,l));
        float X=x+rate*(sinf(yaw)*f+cosf(yaw)*l),Z=z+rate*(-cosf(yaw)*f+sinf(yaw)*l);
        if(valid(X,z))x=X;
        if(valid(x,Z))z=Z;
        float move=distance(x-u,z-v);
        pace+=move*(fast?3.7f:4.1f);
        if(int(pace/circleHalf)!=beat){beat=int(pace/circleHalf);stepSound=1;}
        float melt=1-expf(-dt*13);
        bob+=((move>0?.013f*sinf(2*pace):0)-bob)*melt;
        bank+=((move>0?.0041f*cosf(pace):0)-bank)*melt;
    }
};


}
