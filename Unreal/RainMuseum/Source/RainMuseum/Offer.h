#pragma once

#include "CoreMinimal.h"
#include "Animation/MorphTarget.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "OfferArrival.h"
#include "GatheringTake.h"

// Shared reference positions are in centimetres, X from the keeper to
// Tower, Y to the keeper's right. Both actors remain on the 1.068 m sill.
namespace Archive {
namespace OfferData {
// The coat and cap share an atlas with many narrow UV islands. The first
// low mips blend unrelated swatches across seams. Request the cooked atlas
// while the ship is still in long shot, before the hidden rig has screen area.
// Never stall the camera, take over an in-flight read, or pin textures forever.
inline void PrimeCostume(UMeshComponent* Mesh,float Seconds){
    if(!IsValid(Mesh))return;
    Mesh->PrecachePSOs();
    TArray<UTexture*> Used;
    Mesh->GetUsedTextures(Used,GetCurrentMaterialQualityLevelChecked());
    for(auto* Resource:Used){
        auto* Atlas=Cast<UTexture2D>(Resource);
        if(!Atlas||!Atlas->RenderResourceSupportsStreaming())continue;
        Atlas->SetForceMipLevelsToBeResident(Seconds);
        if(!Atlas->IsStreamable()||Atlas->HasPendingInitOrStreaming())continue;
        const auto State=Atlas->GetStreamableResourceState();
        // Let the regular streamer handle small maps, optional packs and VT.
        const int32 Goal=FMath::Min<int32>(13,State.NumNonOptionalLODs);
        if(!State.bSupportsVirtualStreaming&&Goal>=11&&Goal>State.NumRequestedLODs)
            Atlas->StreamIn(Goal,true);
    }
}
#include "OfferTake.inl"
static_assert(UE_ARRAY_COUNT(Take)==145);
static_assert(UE_ARRAY_COUNT(Take[0])==22*7+4*3+5);

inline constexpr const TCHAR* Joints[]={
    TEXT("Chest"),TEXT("Head"),TEXT("UpperR"),TEXT("ForeR"),TEXT("WristR"),
    TEXT("UpperL"),TEXT("ForeL"),TEXT("WristL")
};
inline constexpr const TCHAR* Fingers[]={TEXT("Loose"),TEXT("Open"),TEXT("Touch")};
inline constexpr const TCHAR* Eyes[]={TEXT("Blink"),TEXT("Concern"),TEXT("TightenLids"),TEXT("Refocus"),TEXT("Sightline")};

struct FSample {
    const int16* P;
    const int16* A;
    const int16* B;
    const int16* N;
    double T;

    explicit FSample(double Progress){
        constexpr int32 Last=int32(UE_ARRAY_COUNT(Take))-1;
        const double Time=FMath::Clamp(Progress,0.,1.)*Last;
        const int32 I=FMath::Min(int32(Time),Last-1);
        P=Take[FMath::Max(0,I-1)];
        A=Take[I];
        B=Take[I+1];
        N=Take[FMath::Min(Last,I+2)];
        T=Time-double(I);
    }
    // Sign-continuous quaternion tracks from the same solve as the prop.
    // Interpolating four samples lets shots run slowly or backwards.
    double At(int32 I) const {
        const double Left=double(P[I]),Start=double(A[I]),End=double(B[I]),Next=double(N[I]);
        const double C=.5*(End-Left);
        const double D=.5*(Next-Start);
        return Start+(End-Start)*(3.-2.*T)*T*T+T*(1.-T)*((1.-T)*C-T*D);
    }
    FTransform Part(int32 Number) const {
        const int32 X=Number*7;
        const FVector Position(At(X)*.01,At(X+1)*.01,At(X+2)*.01);
        const FQuat Rotation=FQuat(At(X+3),At(X+4),At(X+5),At(X+6)).GetNormalized();
        return FTransform(Rotation,Position);
    }
    float Blend(int32 I) const {
        return FMath::Clamp(float(At(22*7+I)/30000.),-1.f,1.f);
    }
};

struct FFace {
    TArray<int32,TInlineAllocator<5>> Index;
    template<SIZE_T Count>
    bool Bind(UPoseableMeshComponent* Rig,const TCHAR* const (&Labels)[Count]){
        auto* Model=Cast<USkeletalMesh>(Rig->GetSkinnedAsset());
        if(!Model)return false;
        const auto& Shapes=Model->GetMorphTargets();
        Rig->MorphTargetWeights.Init(0.f,Shapes.Num());
        Index.Reset();
        for(const auto* Label:Labels){
            int32 Found=INDEX_NONE;
            for(int32 I=0;I<Shapes.Num();++I){
                if(Shapes[I]&&Shapes[I]->GetName().EndsWith(Label)){
                    Found=I;
                    break;
                }
            }
            if(Found<0){
                UE_LOG(LogTemp,Error,TEXT("RAIN_OFFER Missing shape %s on %s"),Label,*Model->GetName());
                return false;
            }
            Index.Add(Found);
        }
        return true;
    }
    void Apply(UPoseableMeshComponent* Rig,const FSample& Pose,int32 Offset,float Thought=0.f,float Lids=0.f,float ReadMark=0.f) const {
        auto* Model=Cast<USkeletalMesh>(Rig->GetSkinnedAsset());
        if(!Model)return;
        const auto& Shapes=Model->GetMorphTargets();
        Rig->ActiveMorphTargets.Reset();
        for(int32 I=0;I<Index.Num();++I){
            const int32 Slot=Index[I];
            if(!Shapes.IsValidIndex(Slot)||!Rig->MorphTargetWeights.IsValidIndex(Slot))continue;
            float Value=Pose.Blend(Offset+I);
            if(Offset<12)Value=FMath::Max(0.f,Value);
            else if(I==0)Value=FMath::Max3(Value,Lids,.252f*ReadMark);
            else if(I==1)Value=FMath::Max(Value,.38f*Thought);
            else if(I==2)Value=FMath::Max(Value,.23f*Thought);
            else if(I==3&&ReadMark>0.f)Value=FMath::Lerp(Value,.982f,ReadMark);
            Rig->MorphTargetWeights[Slot]=Value;
            if(FMath::Abs(Value)>.0001f)Rig->ActiveMorphTargets.Add(Shapes[Slot],Slot);
        }
    }
};

struct FSuit {
    UPoseableMeshComponent* Rig=nullptr;
    TArray<FTransform> BindPose;
    TArray<int32> Parent;
    TArray<int32> Channel;
    FQuat Fix=FQuat::Identity;
    bool Calibrate(bool Visitor){
        const auto* Model=Cast<USkeletalMesh>(Rig->GetSkinnedAsset());
        if(!Model)return false;
        const auto& Skeleton=Model->GetRefSkeleton();
        const int32 Count=Skeleton.GetNum();
        if(Count<9||Count>24)return false;
        BindPose.Reset(Count);
        Parent.Reset(Count);
        Channel.Init(INDEX_NONE,Count);
        int32 Id[8];
        for(int32 I=0;I<Count;++I){
            const int32 P=Skeleton.GetParentIndex(I);
            if(P>=I)return false;
            Parent.Add(P);
            const auto& Local=Skeleton.GetRefBonePose()[I];
            BindPose.Add(P==INDEX_NONE?Local:Local*BindPose[P]);
        }
        for(int32 J=0;J<8;++J){
            Id[J]=Skeleton.FindBoneIndex(FName(Joints[J]));
            if(!BindPose.IsValidIndex(Id[J])){
                UE_LOG(LogTemp,Error,TEXT("RAIN_OFFER Missing joint %s"),Joints[J]);
                return false;
            }
            Channel[Id[J]]=J;
        }
        const FVector ExpectedUp=Visitor?FVector(1.38,0.,155.39):FVector(1.89,0.,151.13);
        const FVector ExpectedRight=Visitor?FVector(.01,39.7,-.01):FVector(-4.7,36.16,.07);
        const FVector ActualUp=BindPose[Id[1]].GetLocation()-BindPose[0].GetLocation();
        const FVector ActualRight=BindPose[Id[2]].GetLocation()-BindPose[Id[5]].GetLocation();
        if(FMath::Abs(ActualUp.Size()-ExpectedUp.Size())>.32||
           FMath::Abs(ActualRight.Size()-ExpectedRight.Size())>.32)return false;
        Fix=(FRotationMatrix::MakeFromZY(ExpectedUp,ExpectedRight).ToQuat()*
             FRotationMatrix::MakeFromZY(ActualUp,ActualRight).ToQuat().Inverse()).GetNormalized();
        const FVector Wrist=Fix.RotateVector(BindPose[Id[4]].GetLocation()-BindPose[0].GetLocation());
        const FVector ExpectedWrist=Visitor?FVector(.84,24.45,90.37):FVector(7.24,25.25,89.21);
        const double Error=FVector::Distance(Wrist,ExpectedWrist);
        UE_LOG(LogTemp,Display,TEXT("RAIN_OFFER %s %d joints, calibration %.4f cm"),*Model->GetName(),Count,Error);
        return Error<.24;
    }
    bool Apply(const FSample& Pose,int32 Offset,const FTransform& Anchor,const FQuat& Glance=FQuat::Identity){
        if(!IsValid(Rig)||Rig->BoneSpaceTransforms.Num()!=BindPose.Num())return false;
        TArray<FTransform,TInlineAllocator<24>> Space;
        for(int32 J=0;J<BindPose.Num();++J){
            const int32 P=Parent[J];
            FTransform Result=BindPose[J];
            if(Channel[J]>=0){
                const FTransform Part=Pose.Part(Offset+Channel[J]);
                Result.SetLocation(Part.GetLocation());
                FQuat act=Part.GetRotation();
                if(Channel[J]==1)act=Glance*act;
                Result.SetRotation((act*Fix*Result.GetRotation()).GetNormalized());
            }else{
                Result.SetLocation(Fix.RotateVector(Result.GetLocation()-BindPose[0].GetLocation()));
                Result.SetRotation((Fix*Result.GetRotation()).GetNormalized());
            }
            Space.Add(Result);
            Rig->BoneSpaceTransforms[J]=P<0?Result:Result.GetRelativeTransform(Space[P]);
            Rig->BoneSpaceTransforms[J].NormalizeRotation();
        }
        Rig->SetWorldTransform(Anchor);
        if(!Rig->IsVisible())Rig->SetVisibility(true);
        Rig->MarkRefreshTransformDirty();
        return true;
    }
};
// Use the gallery's own clock, including negative times in the reverse angle.
// The floor anchors remain fixed. Only the upper body and gloves are sampled.
inline FSample GalleryAt(double Seconds){
    constexpr int32 Last=UE_ARRAY_COUNT(GatheringTake)-1;
    static_assert(UE_ARRAY_COUNT(GatheringTake[0])==171);
    const double Frame=FMath::Clamp((Seconds-GatheringStart)*GatheringRate,0.,double(Last));
    const int32 I=FMath::Min(int32(Frame),Last-1);
    FSample Pose(0.);
    Pose.P=GatheringTake[FMath::Max(0,I-1)];
    Pose.A=GatheringTake[I];
    Pose.B=GatheringTake[I+1];
    Pose.N=GatheringTake[FMath::Min(Last,I+2)];
    Pose.T=Frame-double(I);
    return Pose;
}

// Each actor owns the visitor's two glove meshes (slots 2 and 3), irrespective
// of which set of eight joint channels his performance occupies in the take.
inline bool Listen(FSuit& Actor,FFace* Shapes,UPoseableMeshComponent** Palms,const FSample& Pose,
                   const FTransform& Anchor,const FRotator& Look,int32 JointBase=8){
    if(!Actor.Apply(Pose,JointBase,Anchor,Look.Quaternion()))return false;
    for(int i=2;i<4;++i){
        auto* Palm=Palms[i];
        const int32 Slot=(JointBase==8?2:0)+(i-2);
        Shapes[i].Apply(Palm,Pose,Slot*3);
        const auto Hand=Pose.Part(16+Slot);
        Palm->SetWorldTransform(FTransform(Anchor.GetRotation()*Hand.GetRotation(),Anchor.TransformPosition(Hand.GetLocation()),
                                  FVector(.952,i%2?-.952:.952,.952)));
        if(!Palm->IsVisible())Palm->SetVisibility(true);
        Palm->MarkRefreshTransformDirty();
    }
    return true;
}
} // namespace OfferData

struct FOffer {
    FVector Mark=FVector::ZeroVector;
    FVector Ember=FVector::ZeroVector;
    FVector HostEyes=FVector::ZeroVector;
    FVector TowerEyes=FVector::ZeroVector;
    FTransform Bookmark=FTransform::Identity;
    FTransform Axis=FTransform::Identity;

private:
    OfferData::FSuit Suit[2];
    OfferData::FFace Face;
    OfferData::FFace Grip[4];
    UPoseableMeshComponent* Hand[4]={};
    UStaticMeshComponent* Item[2]={};
    bool Installed=false;
    bool Started=false;
    bool Shown=false;

    template<typename T>
    static T* Create(AActor* Owner){
        auto* Part=NewObject<T>(Owner);
        Part->SetupAttachment(Owner->GetRootComponent());
        Part->SetAbsolute(true,true,true);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCastShadow(true);
        Part->SetVisibility(false);
        return Part;
    }
    static UPoseableMeshComponent* Skin(AActor* Owner,USkeletalMesh* Asset,float Radius){
        auto* Body=Create<UPoseableMeshComponent>(Owner);
        Body->SetSkinnedAssetAndUpdate(Asset,true);
        Body->SetBoundsScale(Radius);
        Body->RegisterComponent();
        return Body;
    }

public:
    bool Ready() const{return Installed;}

    void PrepareEntry() const{
        if(!Installed)return;
        for(const auto& Performer:Suit)OfferData::PrimeCostume(Performer.Rig,46.f);
        for(int32 i:{0,2})Hand[i]->PrestreamTextures(34.f,false);
        Item[0]->PrestreamTextures(45.f,false);
    }

    bool Load(AActor* Owner){
        if(Started)return Installed;
        Started=true;
        auto* Host=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Archive/Actors/SK_OfferHost.SK_OfferHost"));
        auto* Tower=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Archive/Actors/SK_OfferTower.SK_OfferTower"));
        auto* Palm=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Archive/Actors/SK_OfferPalm.SK_OfferPalm"));
        auto* Red=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Archive/Materials/M_OfferCordovan.M_OfferCordovan"));
        UStaticMesh* Props[]={
            LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Archive/Meshes/SM_OfferMark.SM_OfferMark")),
            LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Archive/Meshes/SM_OfferSmoke.SM_OfferSmoke"))
        };
        if(!IsValid(Owner)||!Host||!Tower||!Palm||!Red||!Props[0]||!Props[1]){
            UE_LOG(LogTemp,Warning,TEXT("RAIN_OFFER Performance assets unavailable"));
            return false;
        }
        Suit[0].Rig=Skin(Owner,Host,2.24f);
        Suit[1].Rig=Skin(Owner,Tower,2.24f);
        if(!Suit[0].Calibrate(false)||!Suit[1].Calibrate(true)||
           !Face.Bind(Suit[1].Rig,OfferData::Eyes)){
            UE_LOG(LogTemp,Error,TEXT("RAIN_OFFER Check the skeleton and expressions"));
            return false;
        }
        for(int32 I=0;I<4;++I){
            Hand[I]=Skin(Owner,Palm,1.52f);
            if(I<2){
                for(int32 K=0;K<Hand[I]->GetNumMaterials();++K){
                    auto* Base=Hand[I]->GetMaterial(K);
                    if(Base&&Base->GetName()==TEXT("M_OfferChestnut"))Hand[I]->SetMaterial(K,Red);
                }
            }
            if(!Grip[I].Bind(Hand[I],OfferData::Fingers))return false;
        }
        for(int32 I=0;I<2;++I){
            Item[I]=Create<UStaticMeshComponent>(Owner);
            Item[I]->SetStaticMesh(Props[I]);
            Item[I]->RegisterComponent();
        }
        Installed=true;
        UE_LOG(LogTemp,Display,TEXT("RAIN_OFFER READY 2 guests, 4 hands, 2 props"));
        return true;
    }

    void Hide(){
        if(!Shown)return;
        for(auto& Body:Suit)if(IsValid(Body.Rig))Body.Rig->SetVisibility(false);
        for(auto* Palm:Hand)if(IsValid(Palm))Palm->SetVisibility(false);
        for(auto* Prop:Item)if(IsValid(Prop))Prop->SetVisibility(false);
        Shown=false;
    }

    UPoseableMeshComponent* GuestBody()const{return Installed?Suit[1].Rig:nullptr;}

    bool InLibrary(const FVector& At,float Phase,double Heading=-154.){
        if(!Installed)return false;
        if(!Shown)Suit[1].Rig->PrestreamTextures(12.f,true);
        Shown=true;
        const auto Pose=OfferData::FSample(.043+.281*Phase);
        // In the close-up Tower weighs the cost before making up his mind.
        // His eyes close as he lowers his chin and break contact before the cut.
        const float t=RainWalk::sat((Phase-.74f)/.26f);
        const float thought=RainWalk::fade((t-.096f)/.296f)-RainWalk::fade((t-.612f)/.351f);
        const float blink=RainWalk::fade((t-.276f)/.0215f)-RainWalk::fade((t-.301f)/.034f);
        const float down=RainWalk::fade((t-.81f)/.19f);
        Face.Apply(Suit[1].Rig,Pose,12,thought,blink*.954f);
        const float aside=RainWalk::fade((Phase-.052f)/.261f)-RainWalk::fade((Phase-.437f)/.456f);
        const FTransform Seat(FRotator(0.,Heading,0.),At);
        return OfferData::Listen(Suit[1],Grip,Hand,Pose,Seat,FRotator(-2.6*aside-5.2*thought-4.6*down,10.8*aside-5.1*thought-5.4*down,-1.2*aside+1.32*thought));
    }

    bool StudyBookmark(const FVector& At,float Seconds,double Heading){
        if(!Installed)return false;
        if(!Shown)Suit[1].Rig->PrestreamTextures(12.f,true);
        // His right glove carries the short end throughout the turn. The
        // other arm rests at his side, independent of the porch exchange.
        Shown=true;
        const auto Pose=OfferData::GalleryAt(Seconds);
        const FTransform Seat(FRotator(0.,Heading,0.),At);
        Face.Apply(Suit[1].Rig,Pose,12);
        if(!OfferData::Listen(Suit[1],Grip,Hand,Pose,Seat,FRotator::ZeroRotator))return false;
        Bookmark=Pose.Part(20)*Seat;Mark=Bookmark.GetLocation();
        TowerEyes=Seat.TransformPosition(Pose.Part(9).TransformPosition(FVector(13.25,0.,13.65)));
        Item[0]->SetWorldTransform(Bookmark);Item[0]->SetVisibility(true);
        return true;
    }

    // Call once per visible frame. The caller owns the clock and camera.
    // Returns false if a missing asset requires the existing static doubles.
    bool Draw(const FVector& Host,const FVector& Tower,double Progress){
        return Play(Host,Tower,Progress,false);
    }

    // Use a linear 0..1 for the last two steps. Keep the camera above
    // the knees: these shared rigs have only upper-body joint channels.
    // Arrive(1) has the exact anchors, pose and morphs of Draw(0).
    bool Arrive(const FVector& Host,const FVector& Tower,double Progress){
        return Play(Host,Tower,Progress,true);
    }

private:
    bool Play(const FVector& Host,const FVector& Tower,double Progress,bool bArrival){
        if(!Installed)return false;
        const FVector Across=Tower-Host;
        if(Across.SizeSquared2D()<1.){Hide();return false;}
        const FQuat Turn(FVector::UpVector,FMath::Atan2(Across.Y,Across.X));
        FTransform Anchors[]={FTransform(Turn,Host),
            FTransform(Turn*FQuat(FVector::UpVector,UE_DOUBLE_PI),Tower)};
        OfferData::FSample Pose(bArrival?0.:Progress);
        if(bArrival&&Progress<1.){
            constexpr int32 Last=int32(UE_ARRAY_COUNT(OfferData::Approach))-1;
            const double Cursor=FMath::Clamp(Progress,0.,1.)*double(Last);
            const int32 Frame=FMath::Min(int32(Cursor),Last-1);
            Pose.P=OfferData::Approach[FMath::Max(0,Frame-1)];
            Pose.A=OfferData::Approach[Frame];
            Pose.B=OfferData::Approach[Frame+1];
            Pose.N=OfferData::Approach[FMath::Min(Last,Frame+2)];
            Pose.T=Cursor-double(Frame);
            const FVector Offset(.01*Pose.At(171),.01*Pose.At(172),0.);
            const FQuat Pivot(FVector::UpVector,FMath::DegreesToRadians(.01*Pose.At(173)));
            Anchors[1].SetLocation(Tower+Turn.RotateVector(Offset));
            Anchors[1].SetRotation(Anchors[1].GetRotation()*Pivot);
        }
        Axis=Anchors[0];
        if(!Shown||(Progress>0.&&Progress<.006)||(Progress>.482&&Progress<.49)){
            for(auto& Performer:Suit)Performer.Rig->PrestreamTextures(32.f,true);
            Hand[0]->PrestreamTextures(16.f,true);
            Hand[2]->PrestreamTextures(16.f,true);
        }
        Shown=true;
        // After the pinch the card is lower than his mask. Lower the iris
        // and the upper lid together. Break fixation before lifting the chin.
        const float glance=bArrival?0.f:RainWalk::fade(float((Progress-.61)/.102))*
            (1.f-RainWalk::fade(float((Progress-.816)/.079)));
        Face.Apply(Suit[1].Rig,Pose,12,0.f,0.f,glance);
        if(!Suit[0].Apply(Pose,0,Anchors[0])||!Suit[1].Apply(Pose,8,Anchors[1])){
            Hide();
            return false;
        }
        for(int32 I=0;I<4;++I){
            auto* Palm=Hand[I];
            const FTransform Local=Pose.Part(16+I);
            const auto& Base=Anchors[I/2];
            const FQuat Q=Base.GetRotation()*Local.GetRotation();
            const FVector Here=Base.TransformPosition(Local.GetLocation());
            const FVector Scale(.952,I%2?-.952:.952,.952);
            Grip[I].Apply(Palm,Pose,I*3);
            Palm->SetWorldTransform(FTransform(Q,Here,Scale));
            if(!Palm->IsVisible())Palm->SetVisibility(true);
            Palm->MarkRefreshTransformDirty();
        }
        for(int32 I=0;I<2;++I){
            const FTransform Placement=Pose.Part(20+I)*Axis;
            if(I==0){
                Bookmark=Placement;
                Mark=Placement.GetLocation();
            }else{
                Ember=Placement.TransformPosition(FVector(0.,5.667,0.));
            }
            Item[I]->SetWorldTransform(Placement);
            if(!Item[I]->IsVisible())Item[I]->SetVisibility(true);
        }
        HostEyes=Axis.TransformPosition(Pose.Part(1).TransformPosition(FVector(12.58,0.,14.42)));
        TowerEyes=Anchors[1].TransformPosition(Pose.Part(9).TransformPosition(FVector(13.25,0.,13.65)));
        return true;
    }
};
} // namespace Archive
