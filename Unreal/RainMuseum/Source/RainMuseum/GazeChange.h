#pragma once
#include "CoreMinimal.h"
#include "RoomMotion.h"

// A book lives on the model table across the set, far outside the play volume.
// Never interpolate through the walls. On the table a single crane move is
// possible; leaving the room uses a short downward glance across a dark cut.
struct FGazeChange {
    static constexpr int Room=0, Book=1, Model=2, Boat=3, Air=4, Replay=5;
    int Mode=-1;
    FVector Source=FVector::ZeroVector;
    FQuat Facing=FQuat::Identity;
    float Lens=90,Time=1,Shade=0;
    bool Table=false,Swapped=true;
    bool step(int next,float dt,FVector& pos,FRotator& aim,float& fov){
        if(Mode<0)Mode=next;
        if(next!=Mode&&next>=Replay&&Mode>=Replay){
            // These are intentional film cuts. Restart temporal history
            // without blacking out the very motion the player is following.
            Mode=next;Source=pos;Facing=aim.Quaternion();Lens=fov;Time=1;Shade=0;Table=false;Swapped=true;
            return true;
        }
        if(next!=Mode){
            Table=(Mode==Book&&next==Model)||(Mode==Model&&next==Book);
            // If the user cancels a glance early, return from the currently
            // visible pose instead of jumping to either endpoint.
            Mode=next;Time=0;Swapped=false;
        }
        bool cut=false;
        if(Time<1){
            Time=RainWalk::sat(Time+dt/(Table?.762f:.531f));
            if(Table){
                float a=RainWalk::fade(Time);
                pos=FMath::Lerp(Source,pos,a);
                pos.Z+=44.*FMath::Sin(PI*a);
                aim=FQuat::Slerp(Facing,aim.Quaternion(),a).Rotator();
                fov=FMath::Lerp(Lens,fov,a)+5.4f*FMath::Sin(PI*a);
                Shade=0;
            }else if(Time<.403f){
                float a=RainWalk::fade(Time/.403f);
                Shade=RainWalk::fade((a-.03f)/.781f);
                pos=Source;pos.Z-=2.46*a;
                aim=Facing.Rotator();aim.Pitch=FMath::Max(-88.,aim.Pitch-6.73*a);
                fov=Lens-1.7f*a;
            }else{
                if(!Swapped){Swapped=true;cut=true;}
                const float a=1.f-RainWalk::fade((Time-.459f)/.541f);
                Shade=a;
                aim.Pitch=FMath::Max(-88.,aim.Pitch-(next==Room?5.07:2.26)*a);
                fov+=2.21f*a;
            }
        }
        // Preserve a trace of real light through the blink. Keep the
        // silhouettes moving across the change of focus, even at 24 Hz.
        Shade*=.967f;
        if(Time>=1){Source=pos;Facing=aim.Quaternion();Lens=fov;Shade=0;}
        return cut;
    }
};
