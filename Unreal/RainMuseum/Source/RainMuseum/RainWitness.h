#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LipMotion.h"
#include "Acting.h"
#include "RainWitness.generated.h"

class UPoseableMeshComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UAudioComponent;
class USoundBase;
class UMaterialInstanceDynamic;
namespace Voyage { struct FCompanion; }

UCLASS()
class RAINMUSEUM_API ARainWitness : public AActor {
    GENERATED_BODY()
public:
    ARainWitness();
    virtual void BeginPlay() override;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPoseableMeshComponent> Body;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Fill;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Edge;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UAudioComponent> Voice;
    void Perform(float dt,const FVector& Eye,bool bTalking,FRainArticulation Mouth,float SampleTime=-1,int Topic=-1,float At=0,bool Passenger=false,
                 const Voyage::FCompanion* Companion=nullptr);
    void Sketch(float dt,const FVector& Feet,const FVector& Eye,bool bDialogue,FRainArticulation Mouth,
                float Clock,int32 Line,float LineTime,bool Opening,float UntilQuestion=-1.f);
    bool Ready() const {return Reference.Num()>0;}
    FVector LookAt() const;
    float Distance(const FVector& Eye)const;
    bool WithinReach(const FVector& Eye,const FVector& Forward) const;
    float Patrol=0,Life=0,Speed=1,Gaze=0,VoiceLevel=0,Settle=0;
    int LastStep=-1;
    FVector Footfall=FVector::ZeroVector;
    // 0 looking at the compass, 1 reaching, 2 walking, 3 hand at the chin.
    int RecentGesture=0;
private:
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> DrawingPencil;
    float SketchTime=0.f,SketchLook=0.f,SketchTurn=0.f,SketchClock=-1.f;
    float CostumeRefresh=0.f;
    int32 WritingGrip=INDEX_NONE;
    void KeepCostumeSharp();
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Eyes;
    TArray<FTransform> Reference;
    float Aside=0,Attend=0,Tell=0;
    float Overlap=0,Velocity=0,LastYaw=0,FocusX=0,FocusY=0;
    bool Starting=true;
    TArray<int32> Joint;
    TArray<int32> Expression,Cloth;
    RainWalk::Acting Feeling;
    void Express(FRainArticulation Lips,float Blink,float Think,float Warmth,float Right,float Left,int Key,float Part,float Walking);
};
