#pragma once
#include "TraceScene.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"

namespace RainTraceDetail {
struct FLocal { double R,U,N; };
struct FMount {
    // Screen-facing axes are right, up and toward the eye, in metres.
    double Facing;
    int Desk,Axis; // 0 static, 1 lid, 2 door, 3 rotating dial
    FLocal Pivot;
    double Degrees;
    FLocal Pull,Eye,Look;
    double Lens;
};
// This is also the geometry input to Unreal/archive_traces.py. The FBX pivots,
// fingertips and cameras therefore agree even on oblique or horizontal props.
inline constexpr FMount Mounts[]={
// BEGIN TRACE POSES
    { 90,0,0,{0,0,0},0,{0,0,0},{-.075,.080,.742},{0,-.012,.026},50},
    {180,0,0,{0,0,0},0,{0,0,0},{ .025,.057,.924},{0,-.011,.022},54},
    {180,0,3,{-.179,0,.028},-62,{0,0,0},{-.085,.096,.824},{0,-.013,.021},51},
    {  0,1,1,{0,.108,0},103,{.067,-.112,.020},{-.061,-.285,.743},{0,-.010,.025},52},
    {48.918,0,3,{0,0,.028},-33.75,{0,0,0},{.092,.112,.603},{0,-.012,.018},51},
    { 90,0,0,{0,0,0},0,{0,0,0},{-.107,.042,.643},{0,-.014,.018},49},
    {-50,0,3,{0,0,.024},103,{0,0,0},{.094,.196,.539},{0,-.007,.016},53},
    {  0,1,0,{0,0,0},0,{0,0,0},{-.134,-.236,.278},{0,-.008,.035},55},
    {  0,0,0,{0,0,0},0,{0,0,0},{-.102,.073,.455},{0,-.011,.004},51},
    {-90,0,2,{-.202,0,.015},108,{.181,-.015,.049},{.185,.083,.706},{-.017,-.012,.015},53},
    {-13.178,1,2,{-.050,0,.001},115,{.044,-.046,.009},{.033,-.253,.266},{-.006,-.026,.001},49},
    {-7.907,1,1,{0,.074,0},104,{.056,-.076,.013},{.054,-.223,.615},{0,.010,.022},51}
// END TRACE POSES
};
static_assert(UE_ARRAY_COUNT(Mounts)==RainWalk::Traces::Count);

inline bool Valid(int32 Id){return Id>=0&&Id<RainWalk::Traces::Count;}
struct FPlacement {
    const FMount& M;
    FVector At,R,U,N;
    explicit FPlacement(int32 Id):M(Mounts[Id]){
        const auto& Item=RainWalk::Traces::Items[Id];
        At=FVector(-Item.z*100.,Item.x*100.,Item.h*100.);
        const double Angle=FMath::DegreesToRadians(M.Facing);
        const FVector Out(FMath::Cos(Angle),FMath::Sin(Angle),0.);
        R=FVector(Out.Y,-Out.X,0.);
        U=M.Desk?-Out:FVector::UpVector;
        N=M.Desk?FVector::UpVector:Out;
    }
    FVector Location(FLocal Local) const{return At+100.*(R*Local.R+U*Local.U+N*Local.N);}
    FQuat Motion(float Progress) const{
        const float Phase=RainWalk::fade((Progress-.45f)/.33f);
        const float Sweep=M.Axis==3?RainWalk::fade((Progress-.26f)/.65f):Phase;
        const FVector Axis=M.Axis==1?R:M.Axis==2?U:N;
        return FQuat(Axis,FMath::DegreesToRadians(M.Degrees*Sweep));
    }
};
}

inline bool FTraceScene::Contact(int32 Index,float Progress,FVector& Point){
    FVector Right,Up,Normal;
    return Surface(Index,Progress,Point,Right,Up,Normal);
}

inline bool FTraceScene::Surface(int32 Index,float Progress,FVector& Point,FVector& Right,FVector& Up,FVector& Normal){
    if(!RainTraceDetail::Valid(Index))return false;
    const RainTraceDetail::FPlacement P(Index);
    if(P.M.Axis!=1&&P.M.Axis!=2)return false;
    const FVector Pivot=P.Location(P.M.Pivot);
    const FQuat Spin=P.Motion(Progress);
    Point=Pivot+Spin.RotateVector(P.Location(P.M.Pull)-Pivot);
    Right=Spin.RotateVector(P.R);
    Up=Spin.RotateVector(P.U);
    Normal=Spin.RotateVector(P.N);
    return true;
}

inline void FTraceScene::Load(AActor* Owner){
    if(!Owner||Bounce)return;
    int32 Count=0;
    for(int32 Id=0;Id<RainWalk::Traces::Count;++Id){
        RainTraceDetail::FPlacement P(Id);
        auto AddPart=[&](bool bMoving)->UStaticMeshComponent* {
            const FString Name=FString::Printf(TEXT("SM_Trace%02d%s"),Id,bMoving?TEXT("Moving"):TEXT("Base"));
            const FString Ref=FString::Printf(TEXT("/Game/Archive/Meshes/%s.%s"),*Name,*Name);
            UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*Ref);
            if(!Mesh){
                UE_LOG(LogTemp,Warning,TEXT("RAIN_TRACES missing %s"),*Ref);
                return nullptr;
            }
            auto* Part=NewObject<UStaticMeshComponent>(Owner);
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetGenerateOverlapEvents(false);
            Part->SetStaticMesh(Mesh);
            Part->SetAbsolute(true,true,true);
            Part->SetWorldLocation(bMoving?P.Location(P.M.Pivot):P.At);
            Part->RegisterComponent();
            ++Count;
            return Part;
        };
        Fittings[Id]=AddPart(false);
        if(P.M.Axis)Hinges[Id]=AddPart(true);
    }
    Bounce=NewObject<UPointLightComponent>(Owner);
    Bounce->SetAbsolute(true,true,true);
    Bounce->SetMobility(EComponentMobility::Movable);
    Bounce->SetIntensityUnits(ELightUnits::Lumens);
    Bounce->SetLightColor(FLinearColor(1.f,.809f,.582f));
    Bounce->SetIntensity(0.f);
    Bounce->SetCastShadows(false);
    Bounce->SetVisibility(false);
    Bounce->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("RAIN_TRACES loaded %d parts for %d stops"),Count,RainWalk::Traces::Count);
}

inline void FTraceScene::Frame(int32 Index,float Progress,bool bWalkVisible,FVector& ViewAt,FRotator& Aim,float& Fov){
    if(bWalkVisible!=bVisible){
        bVisible=bWalkVisible;
        for(auto* Mesh:Fittings)if(Mesh)Mesh->SetVisibility(bVisible);
        for(auto* Mesh:Hinges)if(Mesh)Mesh->SetVisibility(bVisible);
    }
    if(!bWalkVisible||!RainTraceDetail::Valid(Index))Index=INDEX_NONE;
    if(Last!=Index){
        if(Last>=0&&Hinges[Last])Hinges[Last]->SetWorldRotation(FQuat::Identity);
        Last=Index;
        if(Bounce)Bounce->SetVisibility(Index>=0);
    }
    if(Index<0)return;
    const RainTraceDetail::FPlacement P(Index);
    const float T=RainWalk::sat(Progress);
    if(Hinges[Index])Hinges[Index]->SetWorldRotation(P.Motion(T));
    const FVector Eye=P.Location(P.M.Eye), Target=P.Location(P.M.Look);
    // Pull focus towards the fitting first. Keep a little clearance as we lean
    // above the furniture; the reverse path is identical on early cancellation.
    const double Lean=RainWalk::fade(T/.96f);
    const bool bHandling=P.M.Axis==1||P.M.Axis==2;
    const double Move=bHandling?.85*RainWalk::fade(T/(Index==10?.605f:.715f))+.15*Lean:Lean;
    const double Turn=RainWalk::fade(T/.74f);
    const double Settle=RainWalk::fade((T-.34f)/.66f);
    const double Arc=4.*Move*(1.-Move);
    ViewAt=FMath::Lerp(ViewAt,Eye,Move)+FVector::UpVector*(P.M.Desk?7.:2.)*Arc+P.R*(Arc*3.);
    // The reading lamp overhangs the fourth desk. Approach its book from
    // the near lip, even when the player began beside the chair.
    if(Index==10)ViewAt-=P.U*(Arc*34.);
    const FRotator Desired=(Target-ViewAt).Rotation();
    Aim=FQuat::Slerp(Aim.Quaternion(),Desired.Quaternion(),Turn).Rotator();
    Fov=FMath::Lerp(Fov,static_cast<float>(P.M.Lens),static_cast<float>(Settle));
    if(Bounce){
        const double Range=(Eye-Target).Size();
        Bounce->SetWorldLocation(FMath::Lerp(Target,Eye,.65)-P.R*(Range*(Index==1?.43:.23))+P.U*(Range*(Index==1?.34:.19)));
        Bounce->SetAttenuationRadius(Range*1.45);
        Bounce->SetSourceRadius(Range*.108);
        Bounce->SetIntensity(static_cast<float>(Range*Range*.006*Turn));
    }
}
