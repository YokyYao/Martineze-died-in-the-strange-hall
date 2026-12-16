#pragma once
#include "CoreMinimal.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "RainWitness.h"
#include "Transit.h"

namespace Voyage {
// Passage owns the clock. A stop, skip, repeat visit or paused frame never
// integrates distance a second time. All transforms use EastIsland centimetres.
struct FCrossingRide {
    static constexpr float NightLead=7.35f;
    static constexpr float Duration(bool Night){return Night?NightLead+8.f:18.2f;}
    static constexpr float Arrival(bool Night){return Night?NightLead+4.54f:14.74f;}
    static constexpr float DoorOpen(bool Night){return Night?NightLead+4.78f:14.98f;}
    static constexpr float DoorClear(bool Night){return Night?NightLead+6.06f:16.26f;}
    static constexpr float DoorClose=2.30f,Departure=3.72f;
    static constexpr float ExitSouth=5.13f,ExitPitch=.068f;

private:
    UStaticMeshComponent* Berth=nullptr;
    UStaticMeshComponent* Sill=nullptr;
    TWeakObjectPtr<AStaticMeshActor> OldRail;
    bool WasHidden=false,Mounted=false;
    bool Manual=false;
    float Heading=0,Tilt=0,ZoomFrom=0,ZoomTo=0,ZoomAt=0;
    using Car=RainWalk::Transit;
    static float Phase(float T,bool Night){
        return FMath::Clamp(T,0.f,Duration(Night))+(Night?10.2f-NightLead:0.f);
    }
    static float Ease(float U,float A,float B){return Car::blend(U,A,B);}
    // Integrate a smooth acceleration, constant speed and matching deceleration.
    // Unlike a single cubic over the entire trip this gives a long steady glide.
    static float Travel(float U,float Begin,float End,float Ramp){
        const float T=FMath::Clamp(U-Begin,0.f,End-Begin);
        const float Span=End-Begin,Run=Span-Ramp;
        const auto start=[Ramp,Run](float P){
            const float Q=P/Ramp;
            return Ramp*Q*Q*Q*(1.f-.5f*Q)/Run;
        };
        if(T<Ramp)return start(T);
        if(Span-T<Ramp)return 1.f-start(Span-T);
        return (T-.5f*Ramp)/Run;
    }
    static float ScreenYaw(float U,bool Night){
        // Walk in facing seaward. Turn past the closing doors and our fellow
        // traveller, then follow the track through the clear front window.
        // Compose through panes, never hold on the centre stile or a corner post.
        const float End=-18.5f+18.5f*Ease(U,14.62f,17.95f);
        // On the second ride it is her question that pulls us away from
        // the windows. Hold on her through the hesitation before turning out.
        if(Night)return -34.f+94.f*Ease(U,10.41f,13.54f)-52.f*Ease(U,15.08f,16.88f);
        return End-157.5f+209.f*Travel(U,1.03f,3.67f,.48f)-111.f*Ease(U,3.98f,7.12f)
               +14.f*Ease(U,8.14f,11.32f)+45.5f*Ease(U,11.79f,14.20f);
    }
    static float ScreenPitch(float U,bool Night){
        const float Ahead=FMath::RadiansToDegrees(ExitPitch);
        if(Night)return -.53f-6.4f*Ease(U,11.f,13.29f)+(Ahead+6.93f)*Ease(U,15.15f,17.16f);
        return -7.f+5.8f*Ease(U,1.02f,2.71f)-5.8f*Ease(U,3.91f,6.46f)
              +11.1f*Ease(U,6.71f,8.96f)-1.7f*Ease(U,10.29f,11.87f)
              +(Ahead-2.4f)*Ease(U,14.89f,17.95f);
    }
    float Zoom(float U) const{return FMath::Lerp(ZoomFrom,ZoomTo,Ease(U,ZoomAt,ZoomAt+.22f));}
    static UStaticMeshComponent* Part(AActor* Owner,const TCHAR* Path){
        auto* Asset=LoadObject<UStaticMesh>(nullptr,Path);
        if(!Asset)return nullptr;
        auto* M=NewObject<UStaticMeshComponent>(Owner);
        M->SetAbsolute(true,true,true);M->SetMobility(EComponentMobility::Movable);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);M->SetCanEverAffectNavigation(false);
        M->SetVisibility(false);M->SetStaticMesh(Asset);M->RegisterComponent();
        return M;
    }
    void Dismount(){
        if(IsValid(Berth)&&Berth->IsVisible())Berth->SetVisibility(false);
        if(IsValid(Sill)&&Sill->IsVisible())Sill->SetVisibility(false);
        if(auto* Rail=OldRail.Get())Rail->SetActorHiddenInGame(WasHidden);
        OldRail.Reset();Mounted=false;
    }

public:
    bool Load(AActor* Owner){
        if(!IsValid(Owner))return false;
        if(!IsValid(Berth))Berth=Part(Owner,TEXT("/Game/Archive/Meshes/SM_RideBerth.SM_RideBerth"));
        if(!IsValid(Sill))Sill=Part(Owner,TEXT("/Game/Archive/Meshes/SM_RideSill.SM_RideSill"));
        return Berth&&Sill;
    }
    void Reset(){
        Dismount();Manual=false;
        Heading=Tilt=ZoomFrom=ZoomTo=ZoomAt=0;
    }
    bool InUse()const{return Mounted;}
    template<class TRuntime>
    bool Station(TRuntime& D,bool Show){
        // Hide only the legacy spectator balcony and its track. The two new
        // decks and the matching ropes form one non-colliding static model.
        if(!Show||!IsValid(Berth)||!IsValid(Sill)){
            if(Mounted)Dismount();
            return false;
        }
        if(!Mounted){
            if(auto* Rail=D.Get(TEXT("SM_Rail"))){
                OldRail=Rail;WasHidden=Rail->IsHidden();Rail->SetActorHiddenInGame(true);
            }
            Berth->SetWorldTransform(FTransform::Identity);
            Berth->SetVisibility(true);Mounted=true;
        }
        return true;
    }
    static FVector Centre(float T,bool Night){
        float East=41.f*(1.f-Travel(Phase(T,Night),Departure,Arrival(false),2.56f));
        return FVector(-746.,100.*East,100.*Car::height(East));
    }
    static float Slide(float T,bool Night,int Right){
        const float U=Phase(T,Night);
        const float Delay=Right?.067f:0.f;
        const float Close=1.f-Ease(U,DoorClose+Delay,3.513f+Delay);
        const float Open=Ease(U,DoorOpen(false)+Delay,16.193f+Delay);
        // Millimetres of spring take-up in the open stop, never across centre.
        const float Tail=FMath::Max(0.f,U-16.193f-Delay);
        return 73.2f*(Close+Open)-.47f*FMath::Exp(-13.f*Tail)*FMath::Sin(31.f*Tail);
    }
    void Look(float MX,float MY,float Wheel,float T,bool Night){
        const float U=Phase(T,Night);
        if(U>=15.31f||(Night&&T<NightLead))return;
        if(FMath::Abs(MX)+FMath::Abs(MY)>.001f){
            if(!Manual){Heading=ScreenYaw(U,Night);Tilt=ScreenPitch(U,Night);Manual=true;}
            const float Sensitivity=FMath::Pow(.66f,Zoom(U));
            Heading=FMath::UnwindDegrees(Heading+MX*.21f*Sensitivity);
            Tilt=FMath::Clamp(Tilt+MY*.189f*Sensitivity,-74.f,73.f);
        }
        if(Wheel!=0.f){
            ZoomFrom=Zoom(U);ZoomAt=U;
            ZoomTo=FMath::Clamp(ZoomTo+Wheel*.155f,-.31f,1.f);
        }
    }
    template<class TRuntime>
    void Frame(TRuntime& D,ARainWitness* Guest,UPointLightComponent* Key,UPointLightComponent* Rim,
               float Dt,FVector& Eye,FRotator& Aim,float& Lens,bool Night){
        auto& V=D.Route;
        const float U=Phase(V.T,Night);
        const float Exit=Travel(U,15.79f,18.20f,.42f);
        const float Enter=Travel(U,0.f,2.51f,.35f);
        const float Release=Ease(U,15.31f,18.09f);
        const float Rest=1.f-Ease(U,15.52f,17.65f);
        const float Move=Ease(U,Departure,5.14f)*Rest;
        // Reuse the original damped straps and car response, with the braking
        // pulse centred on this trip's actual standstill.
        const float Wind=14.11f+U-Arrival(false);
        const float Sway=(.68f-.44f*Ease(U,12.38f,14.67f))*Car::sway(Wind)*Move;
        const float Strap=Car::grip(Wind)*Move;
        const auto Swing=FRotator(Sway,0.,.115f*Strap).Quaternion();
        const FVector Anchor=Centre(V.T,Night);
        const auto point=[&](const FVector& P){return Anchor+Swing.RotateVector(P);};
        D.Place(TEXT("SM_CabinSaloon"),Anchor,Swing);
        D.Place(TEXT("SM_CabinGlassFilm"),Anchor,Swing);
        for(int J=0;J<2;++J){
            const FVector P=point(FVector(0.,(J?1.:-1.)*Slide(V.T,Night,J),0.));
            D.Place(J?TEXT("SM_CabinPaneR"):TEXT("SM_CabinPaneL"),P,Swing);
            D.Place(J?TEXT("SM_CabinDoorR"):TEXT("SM_CabinDoorL"),P,Swing);
        }
        D.Place(TEXT("SM_CabinGrip"),point(FVector(0.,0.,38.1)),Swing*FRotator(0.,0.,Strap).Quaternion());
        if(Mounted&&IsValid(Sill)){
            const float Out=1.f-Ease(U,2.34f,2.99f)+Ease(U,14.83f,15.54f);
            Sill->SetWorldLocationAndRotation(point(FVector(91.4+27.1*Out,0.,-195.34)),Swing);
            if(!Sill->IsVisible())Sill->SetVisibility(true);
        }
        // Reuse the saloon lights. Fade before stepping off so no light is
        // left hanging on the gallery once the existing cabin is withdrawn.
        const float Light=1.f-Ease(U,16.67f,18.17f);
        if(IsValid(Key)){
            Key->SetWorldLocation(point(FVector(-16.,-70.,21.)));
            Key->SetIntensity((Night?43.f:32.f)*Light);
        }
        if(IsValid(Rim)){
            Rim->SetWorldLocation(point(FVector(61.,84.,-12.)));
            Rim->SetIntensity((Night?22.f:16.f)*Light);
        }
        // Both thresholds are traversed on the clear half of the doorway.
        // Standing height is 169.3 cm here and in RainWalk::Walk.
        const float Weight=Ease(Enter,0.f,.13f)*(1.f-Ease(Enter,.83f,1.f))
                          +Ease(Exit,0.f,.13f)*(1.f-Ease(Exit,.83f,1.f));
        const float Step=2.f*PI*(6.f*Enter+3.f*Exit);
        const float Lift=.81f*Weight*FMath::Sin(Step);
        const float Floor=2.75f*(1.f-Ease(Enter,.536f,.744f))+5.05f*Ease(Exit,.454f,.719f);
        const FVector Local(380.-402.*Enter+177.*Exit+.55*Move*FMath::Sin(1.079f*U),
            -8.-44.*Ease(Enter,.46f,1.f)+52.*Ease(Exit,.014f,.862f)+1.09*Weight*FMath::Sin(Step*.5f),
            -25.65-Floor+Lift+.41*Move*FMath::Sin(2.138f*U));
        Eye=point(Local);
        // Guest::Perform outputs a local standing pose. Her recorded voice,
        // expression and attention come from the current dialogue, never the
        // older recollection's audio track.
        FVector Face=point(FVector(33.,47.,-36.53));
        if(IsValid(Guest)&&Guest->Ready()){
            if(Guest->IsHidden())Guest->SetActorHiddenInGame(false);
            const bool Her=V.actressSpeaking();
            const auto Mouth=Her?FRainArticulation::At(V.Keys.GetData(),V.Keys.Num()/4,V.Read):FRainArticulation{};
            const int Topic=Her?(Night?43:41):(V.speaking()?-3:-1);
            const float Delta=V.Holding?0.f:FMath::Clamp(Dt,0.f,.075f);
            Guest->Perform(Delta,Local,V.speaking(),Mouth,U*.95726f,Topic,V.Read,true);
            const FVector Feet=point(Guest->GetActorLocation());
            const FQuat Pose=Swing*Guest->GetActorQuat();
            Guest->SetActorLocationAndRotation(Feet,Pose);
            Face=Guest->LookAt();
        }
        const float Yaw=Manual?Heading*(1.f-Release):ScreenYaw(U,Night);
        const float Pitch=Manual?FMath::Lerp(Tilt,FMath::RadiansToDegrees(ExitPitch),Release):ScreenPitch(U,Night);
        const float Roll=-.21f*Move*FMath::Sin(1.25f*U)+.26f*Weight*FMath::Sin(Step*.5f);
        Aim=(Swing*FRotator(Pitch,Yaw,Roll).Quaternion()).Rotator();
        const float Base=Night?81.f-24.f*Ease(U,11.96f,13.73f)+25.f*Ease(U,15.02f,16.97f):
                         89.f-2.f*Ease(U,.79f,2.6f)-7.f*Ease(U,4.51f,7.04f)+6.f*Ease(U,11.84f,14.24f);
        Lens=FMath::Lerp(Base,90.f,Release)*FMath::Pow(.66f,Zoom(U)*(1.f-Release));
        // At the open threshold, follow the voice to the guard on the right.
        // The same look on the return lands on his deserted post. Stay clear
        // of the brass handles until after the count and the gesture.
        const float Check=Ease(U,16.23f,18.01f);
        const FVector Post(-517.,153.,148.);
        if(Check>0.f){
            Aim=FQuat::Slerp(Aim.Quaternion(),(Post-Eye).Rotation().Quaternion(),Check).Rotator();
            Lens=FMath::Lerp(Lens,66.f,Check);
        }
        const float Sight=float(FVector::DotProduct(Aim.Vector(),(Face-Eye).GetSafeNormal()));
        const float LookAtHer=Ease(Sight,.939f,.989f)*(1.f-Release);
        D.FocusPlane=FMath::Lerp(585.f,FMath::Max(40.f,float(FVector::Distance(Face,Eye))-2.1f),LookAtHer);
        D.FocusPlane=FMath::Lerp(D.FocusPlane,float(FVector::Distance(Post,Eye)),Check);
        D.BlurFraction=.0048f*LookAtHer+.0017f*Check;
    }
};
}
