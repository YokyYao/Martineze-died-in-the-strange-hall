#pragma once
#include "Companion.h"
#include "RainWitness.h"
#include "RoomMotion.h"

inline void Voyage::FCompanion::Tick(ARainWitness* Guest,float Delta,float East,float South,
                                    int Exam,bool IsMorning,float Clock,bool Speaking,const FRainArticulation& Mouth){
    if(!Guest||!Guest->Ready())return;
    const float Dt=FMath::Clamp(Delta,0.f,.075f);
    const bool Inspect=Exam>=0&&Exam<4;
    const double TowerY=100.*East;
    const double WindowY=Inspect?100.*RainWalk::rooms[Exam]:TowerY;
    // Facing inland, screen left is west. Leave the centre of each window
    // free, passing along the opposite edge of the 1.65 m timber walk.
    const double Y=FMath::Clamp(WindowY-85.,-1276.,1256.);
    if(South<5.09f)Outer=true;
    if(South>5.39f)Outer=false;
    double Depth=Inspect?487.:Outer?563.:486.;
    if(!Inspect&&FMath::Abs(Y)<112.&&South>6.f)
        Depth=FMath::Clamp(100.*South-61.,486.,778.);
    // The landing narrows at the two rail returns. Stay inside the
    // through lane until the boots have cleared either return.
    if(Placed&&Feet.X<-574.&&FMath::Abs(Y)>135.)Depth=537.;
    const FVector Mark(-Depth,Y,0.);
    const FVector PaneAim(-301.,WindowY,IsMorning?127.:149.);
    if(!Placed){
        Placed=true;Feet=Mark;Heading=float((PaneAim-Feet).Rotation().Yaw);
    }
    FVector Gap=Mark-Feet;
    if(Feet.X<-578.&&FMath::Abs(Y)>135.)Gap.Y=FMath::Clamp(Gap.Y,-14.,14.);
    const float Remaining=float(Gap.Size2D());
    const bool Move=Remaining>(Speed>1.f?1.8f:8.f);
    const float Desired=Move&&Remaining>14.f?float(Gap.Rotation().Yaw):float((PaneAim-Feet).Rotation().Yaw);
    const float OldHeading=Heading;
    Heading=FMath::FixedTurn(Heading,Desired,Dt*245.f);
    const float Pivot=FMath::Abs(FMath::UnwindDegrees(Heading-OldHeading));
    const float Facing=FMath::Abs(FMath::UnwindDegrees(Desired-Heading));
    const float Cruise=FMath::Min(212.f,FMath::Sqrt(2.f*560.f*Remaining));
    const float Drive=Move?Cruise*(1.f-RainWalk::fade((Facing-19.f)/59.f)):0.f;
    Speed=FMath::FInterpConstantTo(Speed,Drive,Dt,665.f);
    const float Step=Move?FMath::Min(Remaining,Speed*Dt):0.f;
    Feet+=Gap.GetSafeNormal()*Step;
    Distance+=Step+Pivot*.18f;
    const float Load=FMath::Max(RainWalk::fade(Speed/92.f),.46f*RainWalk::fade(Pivot/FMath::Max(.01f,Dt*183.f)));
    Weight=FMath::FInterpConstantTo(Weight,Load,Dt,6.3f);
    // No blocking collider. Keep the near plane clear if the player cuts
    // straight through her path while changing sides.
    const double Dist=(Feet-FVector(-South*100.,TowerY,0.)).Size2D();
    Guest->SetActorHiddenInGame(!Inspect&&Dist<39.);
    Guest->Perform(Dt,PaneAim,Speaking,Mouth,Clock,Speaking?54:-1,Clock,false,this);
}
