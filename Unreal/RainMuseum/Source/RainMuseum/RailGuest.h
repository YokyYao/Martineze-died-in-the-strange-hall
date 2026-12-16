#pragma once

#include "CoreMinimal.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"
#include "RailGuestPoses.inl"

// Port bow only. One rig plays the continuous take on both hulls.
// SM_LivingGuest remains available for the hall and as a load fallback.
namespace Voyage {
struct FRailGuest {
private:
    UPoseableMeshComponent* Rig=nullptr;
    TArray<FTransform> Bind;
    TArray<int32> Parents;
    TArray<int32> Drivers;
    FQuat ToRail=FQuat::Identity;
    FVector StandAt=FVector::ZeroVector;
    FVector Observer=FVector::ZeroVector;
    FVector MaskAt=FVector::ZeroVector;
    float HandTime=-2.f;
    float TurnTime=0.f;
    float SeaTime=0.f;
    float ListenTime=0.f;
    float WaitTime=0.f;
    float EyeBias=0.f;
    bool Entered=false;
    bool Seen=false;
    bool GoingBack=false;
    bool ReturnTake=false;
    bool InConversation=false;
    bool IntroTake=false;

    static constexpr double Facing=-68.19859051365;
    static constexpr float TurnLength=2.25f;
    static double Ease(double t){
        t=FMath::Clamp(t,0.,1.);
        return t*t*(3.-2.*t);
    }
    struct FRailKey {
        FVector Position;
        FQuat Rotation;
        static FRailKey Read(const int16* v){
            return {FVector(v[0],v[1],v[2])*(1./128.),
                    FQuat(double(v[3]),double(v[4]),double(v[5]),double(v[6])).GetNormalized()};
        }
        static FRailKey Mix(const FRailKey& a,const FRailKey& b,double amount){
            return {FMath::Lerp(a.Position,b.Position,amount),
                    FQuat::Slerp(a.Rotation,b.Rotation,amount).GetNormalized()};
        }
    };
    struct FRailSample {
        const int16* A=nullptr;
        const int16* B=nullptr;
        double Fraction=0.;
        FRailKey At(int32 index)const{
            return FRailKey::Mix(FRailKey::Read(A+index*7),FRailKey::Read(B+index*7),Fraction);
        }
    };
    template<SIZE_T N>
    static FRailSample Frame(const int16 (&keys)[N][ERailData::Joints*7],double u){
        const double tick=FMath::Clamp(u,0.,1.)*double(N-1);
        const int32 k=FMath::Min(int32(tick),int32(N)-2);
        return {keys[k],keys[k+1],tick-double(k)};
    }
    // Load the bind-space axes rather than assuming a particular order of
    // sibling nodes or the armature node orientation of a given FBX loader.
    bool Calibrate(USkeletalMesh* asset){
        const auto& sk=asset->GetRefSkeleton();
        const auto& rest=sk.GetRefBonePose();
        const int32 count=sk.GetNum();
        if(count<ERailData::Joints||count>48)return false;
        Bind.Reset(count);Parents.Reset(count);
        Drivers.Init(INDEX_NONE,count);
        for(int32 i=0;i<count;++i){
            const int32 parent=sk.GetParentIndex(i);
            if(parent>=i)return false;
            Parents.Add(parent);
            Bind.Add(parent<0?rest[i]:rest[i]*Bind[parent]);
        }
        int32 map[ERailData::Joints];
        for(int32 i=0;i<ERailData::Joints;++i){
            const int32 id=sk.FindBoneIndex(FName(ERailData::Labels[i]));
            if(!Bind.IsValidIndex(id))return false;
            map[i]=id;
            Drivers[id]=i;
        }
        const int32 left=sk.FindBoneIndex(FName(TEXT("HipL")));
        const int32 right=sk.FindBoneIndex(FName(TEXT("HipR")));
        if(left<0||right<0)return false;
        const FVector across=Bind[right].GetLocation()-Bind[left].GetLocation();
        const FVector up=Bind[map[0]].GetLocation()-Bind[0].GetLocation();
        if(across.Size()<15.||up.Size()<90.)return false;
        ToRail=FRotationMatrix::MakeFromZY(up,across).ToQuat().Inverse().GetNormalized();
        double error=0.;
        for(int32 i=0;i<ERailData::Joints;++i){
            const int16* p=ERailData::Rest[i];
            const FVector expected=FVector(p[0],p[1],p[2])*(1./128.);
            const FVector actual=ToRail.RotateVector(Bind[map[i]].GetLocation()-Bind[0].GetLocation());
            error=FMath::Max(error,FVector::Distance(expected,actual));
        }
        UE_LOG(LogTemp,Display,TEXT("RAIN_RAIL %d bones, bind delta %.4f cm"),count,error);
        return error<.19;
    }
    void Advance(float delta,double distance,bool speaking){
        if(!Entered){
            Entered=true;
            if(distance<279.)HandTime=0.f;
        }
        if((distance<585.&&FMath::Abs(Observer.Z-StandAt.Z)<67.)||speaking)Seen=true;
        if(!Seen)return;
        if(HandTime<0.f){
            HandTime=FMath::Min(0.f,HandTime+delta*(speaking?2.13f:1.f));
            return;
        }
        if(speaking){
            WaitTime=.89f;
            InConversation=true;
            GoingBack=false;
        }else if(InConversation&&TurnTime>=TurnLength){
            WaitTime=FMath::Max(0.f,WaitTime-delta);
            if(WaitTime<=0.f){
                GoingBack=true;ReturnTake=true;
                SeaTime=0.f;
            }
        }
        if(GoingBack){
            TurnTime=FMath::Max(0.f,TurnTime-delta*.852f);
            if(TurnTime<=0.f){
                InConversation=false;GoingBack=false;ReturnTake=false;ListenTime=0.f;
            }
        }else if(InConversation){
            TurnTime=FMath::Min(TurnLength,TurnTime+delta*.945f);
            if(TurnTime>=TurnLength)ReturnTake=false;
        }
        if(TurnTime<.41f)SeaTime=FMath::Fmod(SeaTime+delta,9.5f);
        if(TurnTime>=TurnLength||GoingBack)ListenTime=FMath::Fmod(ListenTime+delta,7.25f);
    }

public:
    void Load(AActor* owner){
        if(!owner||IsValid(Rig))return;
        USkeletalMesh* actor=LoadObject<USkeletalMesh>(nullptr,
            TEXT("/Game/Archive/Actors/SK_RailGuest.SK_RailGuest"));
        if(!actor||!Calibrate(actor))return;
        auto* outfit=NewObject<UPoseableMeshComponent>(owner);
        outfit->SetAbsolute(true,true,true);
        outfit->SetMobility(EComponentMobility::Movable);
        outfit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        outfit->SetGenerateOverlapEvents(false);
        outfit->SetCanEverAffectNavigation(false);
        outfit->SetVisibility(false);
        outfit->SetCastShadow(true);
        outfit->SetBoundsScale(1.72f);
        outfit->SetSkinnedAssetAndUpdate(actor,true);
        outfit->RegisterComponent();
        Rig=outfit;
    }
    void Hide(){
        if(!IsValid(Rig)||!Rig->IsVisible())return;
        Rig->SetVisibility(false);
        Rig->SetWorldScale3D(FVector::OneVector);
    }
    bool Broadside(float elapsed,const FVector& shipAt,const FRotator& heel,float sceneSeconds,
                   float closeupAt){
        // At x=1151 cm, between the life buoy and the deck lamp, the planks
        // rise 1.311 degrees. The measured cap and deck heights are 133.05
        // and 29.95 cm. Fit the performer uniformly to their separation so
        // the pose, glove curl and face stay intact across the camera cut.
        constexpr double scaleOnDeck=.9179;
        const FQuat vessel=heel.Quaternion();
        const FVector soles=shipAt+vessel.RotateVector(FVector(1155.153,-243.19,30.042));
        const FQuat slope=FRotator(1.31107,0.,0.).Quaternion();
        const FQuat railHeading=FRotator(0.,-69.27941,0.).Quaternion();
        const FQuat placement=(vessel*slope*railHeading).GetNormalized();
        return SampleTake(elapsed,soles,shipAt,false,sceneSeconds,closeupAt,placement,scaleOnDeck);
    }
    bool Tick(float elapsed,const FVector& stand,const FVector& player,bool speaking,float sceneSeconds,
              float closeupAt=-1.f){
        return SampleTake(elapsed,stand,player,speaking,sceneSeconds,closeupAt,
                          FRotator(0.,Facing,0.).Quaternion(),1.);
    }
private:
    bool SampleTake(float elapsed,const FVector& stand,const FVector& player,bool speaking,
                    float sceneSeconds,float closeupAt,const FQuat& placement,double uniformScale){
        if(!IsValid(Rig)||Rig->BoneSpaceTransforms.Num()!=Bind.Num()){
            Hide();return false;
        }
        StandAt=stand;Observer=player;
        const double distance=FVector::Dist2D(stand,player);
        const float delta=FMath::Clamp(elapsed,0.f,.139f);
        if(closeupAt>=0.f){
            // During the insert the playable camera is still in the saloon.
            // Use the edit clock, including when seeking to a single frame.
            IntroTake=true;InConversation=GoingBack=ReturnTake=false;
            HandTime=TurnTime=ListenTime=WaitTime=EyeBias=0.f;
            SeaTime=FMath::Fmod(.162f+closeupAt*1.144f,9.5f);
        }else{
            if(IntroTake){
                IntroTake=false;Seen=false;Entered=false;
                HandTime=-2.f;SeaTime=0.f;
            }
            Advance(delta,distance,speaking);
        }
        const FRailSample travel=HandTime<0.f?Frame(ERailData::Reach,(HandTime+2.)*.5):
            ReturnTake?Frame(ERailData::Return,TurnTime/TurnLength):
                      Frame(ERailData::Answer,TurnTime/TurnLength);
        const bool answered=TurnTime>1.72f;
        const FRailSample ambience=answered?Frame(ERailData::Listen,ListenTime/7.25):
                                             Frame(ERailData::Horizon,SeaTime/9.5);
        const double strength=HandTime<0.f?0.:
            answered?Ease((double(TurnTime)-1.72)/.53):1.-Ease(TurnTime/.41);
        FRailKey local[ERailData::Joints];
        for(int32 i=0;i<ERailData::Joints;++i){
            if(strength>=.99999)local[i]=ambience.At(i);
            else if(strength<=.00001)local[i]=travel.At(i);
            else local[i]=FRailKey::Mix(travel.At(i),ambience.At(i),strength);
        }
        // A passing footfall catches his eye but doesn't unplant the glove.
        // The upper neck, mask and locks turn together. During conversation
        // his head settles on the lens while his shoes stay on their marks.
        const FVector relative=placement.UnrotateVector(player-stand).GetSafeNormal2D();
        const double glance=closeupAt>=0.f?0.:Ease((261.-distance)/143.)*relative.Y*16.3;
        const double target=glance*(1.-Ease(TurnTime/.33))+
            Ease((TurnTime-1.01)/.81)*(-8.31+1.36*FMath::Sin(double(sceneSeconds)*.672));
        EyeBias=float(FMath::Lerp(double(EyeBias),target,1.-FMath::Exp(-7.34*delta)));
        const FVector hinge=local[ERailData::NeckIndex].Position;
        for(int32 key:{ERailData::NeckIndex,ERailData::MaskIndex,ERailData::WispIndex}){
            const double amount=key==ERailData::NeckIndex?.429:1.;
            const FQuat look(FVector::UpVector,FMath::DegreesToRadians(double(EyeBias)*amount));
            auto& part=local[key];
            part.Position=hinge+look.RotateVector(part.Position-hinge);
            part.Rotation=(look*part.Rotation).GetNormalized();
        }
        const auto& mask=local[ERailData::MaskIndex];
        MaskAt=stand+placement.RotateVector(mask.Position+mask.Rotation.RotateVector(FVector(9.,0.,0.)))*uniformScale;
        TArray<FTransform,TInlineAllocator<48>> space;
        for(int32 j=0;j<Bind.Num();++j){
            const int32 driver=Drivers[j];
            const int32 parent=Parents[j];
            FTransform dest=Bind[j];
            if(driver>=0){
                const auto& part=local[driver];
                dest.SetLocation(part.Position);
                dest.SetRotation((part.Rotation*ToRail*dest.GetRotation()).GetNormalized());
            }else if(parent==INDEX_NONE){
                dest.SetLocation(FVector::ZeroVector);
                dest.SetRotation((ToRail*dest.GetRotation()).GetNormalized());
            }
            space.Add(dest);
            Rig->BoneSpaceTransforms[j]=parent<0?dest:dest.GetRelativeTransform(space[parent]);
            Rig->BoneSpaceTransforms[j].NormalizeRotation();
        }
        // One atomic transform on either side of the edit. A seek into
        // the close-up always restores unit scale, even without Hide().
        Rig->SetWorldTransform(FTransform(placement,stand,FVector(uniformScale)));
        if(!Rig->IsVisible())Rig->SetVisibility(true);
        Rig->MarkRefreshTransformDirty();
        return true;
    }
public:
    // PassageScene applies its own position blend after this call. Project
    // a polar path into that blend to keep the lens outside the actor even
    // when the interaction starts on the opposite side of the bow.
    void Portrait(FVector& lens,FVector& subject,double mixIn=1.)const{
        if(!IsValid(Rig)||!Rig->IsVisible())return;
        const FVector from=Observer-StandAt;
        const double blend=FMath::Clamp(mixIn,0.,1.);
        const double finish=Ease((TurnTime-.23)/1.44);
        constexpr double resting=141.455;
        const double start=resting+FMath::UnwindDegrees(from.Rotation().Yaw-resting);
        const double side=FMath::Clamp(start,84.,191.);
        const double desired=FMath::Lerp(side,resting,finish);
        const double angle=FMath::DegreesToRadians(FMath::Lerp(start,desired,blend));
        const double radius=FMath::Lerp(from.Size2D(),165.-7.76*finish,blend);
        const FVector out(FMath::Cos(angle),FMath::Sin(angle),0.);
        const FVector across(out.Y,-out.X,0.);
        const FVector arc=out*radius;
        const FVector xy=FVector(from.X,from.Y,0.);
        lens=StandAt+xy+(arc-xy)/FMath::Max(.00001,blend);
        lens.Z=StandAt.Z+153.8-3.2*(1.-finish);
        subject=MaskAt+across*(21.5+2.8*finish);
        subject.Z=StandAt.Z+FMath::Lerp(140.,151.1,finish);
    }
};
}
