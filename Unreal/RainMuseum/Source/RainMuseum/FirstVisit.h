#pragma once

#include "Offer.h"

// The same keeper, glove controls and centimetre reference frames as the
// reception. The pass has one uninterrupted track from the keeper to Temperance.
namespace Archive {
namespace FirstVisitData {
#include "FirstVisitTake.inl"
static_assert(UE_ARRAY_COUNT(Keys)==193 && UE_ARRAY_COUNT(Keys[0])==22*7+4*3+5);
static_assert(UE_ARRAY_COUNT(WatchKeys)==3 && UE_ARRAY_COUNT(WatchKeys[0][0])==8*7);

template<SIZE_T Frames,SIZE_T Channels>
inline OfferData::FSample Sample(const int16 (&Source)[Frames][Channels],double Phase){
    constexpr int32 Last=int32(Frames)-1;
    const double Cursor=FMath::Clamp(Phase,0.,1.)*double(Last);
    const int32 Index=FMath::Min(int32(Cursor),Last-1);
    OfferData::FSample Pose(0.);
    Pose.P=Source[FMath::Max(0,Index-1)];
    Pose.A=Source[Index];
    Pose.B=Source[Index+1];
    Pose.N=Source[FMath::Min(Last,Index+2)];
    Pose.T=Cursor-double(Index);
    return Pose;
}

// The keeper and visitor sample the same card position at the shot boundary.
// Fraction is linear within one spoken line.
inline double Exchange(int32 LineIndex,double Fraction,bool bReceived,bool bSpeaking,double Seconds){
    if(bSpeaking&&LineIndex>=43&&LineIndex<=46){
        constexpr double Cuts[]={0.,.156,.550,.904,1.};
        const int32 Step=LineIndex-43;
        const double T=FMath::Clamp(Fraction,0.,1.);
        // Let the keeper lead the reach. As the camera comes in, take the
        // near edge, release the other grip, then slow down to read the face.
        double U=T;
        if(Step==1)U=.67*T+.33*T*T*T*T;
        if(Step==2)U=T+.335*(1.-FMath::Exp(-7.*T))*(1.-T);
        return FMath::Lerp(Cuts[Step],Cuts[Step+1],U);
    }
    const double Breath=.5+.5*FMath::Sin(Seconds*1.36+.317);
    return bReceived?1.-.0135*Breath:.034*Breath;
}
} // namespace FirstVisitData

struct FFirstVisit {
    FVector Card=FVector::ZeroVector;
    FVector HostEyes=FVector::ZeroVector;
    FVector TemperanceEyes=FVector::ZeroVector;
    FTransform Axis=FTransform::Identity;
    FTransform PassPose=FTransform::Identity;
    FVector Gate[3]={FVector(-484.,-144.,.03),FVector(-513.,157.,.03),FVector(-567.,-227.,.03)};

private:
    OfferData::FSuit DoorStaff[3];
    OfferData::FSuit Suits[2];
    OfferData::FFace Grips[4];
    UPoseableMeshComponent* Palms[4]={};
    UStaticMeshComponent* PassMesh=nullptr;
    FTransform Receiver=FTransform::Identity;
    bool bAttempted=false;
    bool bInstalled=false;
    bool bGateVisible=false;
    bool bRoomVisible=false;
    bool bLastLanding=false;
    bool bWasSpeaking=false;
    double ArrivedAt=0.;
    double LandedAt=0.;

    template<typename ComponentType>
    static ComponentType* Create(AActor* Owner){
        auto* Part=NewObject<ComponentType>(Owner);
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

    static UPoseableMeshComponent* Dressed(AActor* Owner,USkeletalMesh* Asset,float Bounds){
        auto* Part=Create<UPoseableMeshComponent>(Owner);
        Part->SetSkinnedAssetAndUpdate(Asset,true);
        Part->SetBoundsScale(Bounds);
        Part->RegisterComponent();
        return Part;
    }

    void HideRoom(){
        if(!bRoomVisible)return;
        for(auto& Suit:Suits)if(IsValid(Suit.Rig))Suit.Rig->SetVisibility(false);
        for(auto* Palm:Palms)if(IsValid(Palm))Palm->SetVisibility(false);
        if(IsValid(PassMesh))PassMesh->SetVisibility(false);
        bRoomVisible=false;
        bWasSpeaking=false;
    }

    // No moving roots or teleport on disembarkation. The first man
    // indicates the door once, the second straightens his gloves, and
    // the outboard man looks down the line. Their feet remain planted.
    bool Attendants(bool bAtLanding,double Seconds,const FVector& Observer,double LandingSeconds){
        if(!bGateVisible){
            DoorStaff[0].Rig->PrestreamTextures(27.f,true);
            ArrivedAt=Seconds;
            // A resumed room save must not replay the arrival greeting.
            LandedAt=bAtLanding?Seconds:Seconds-5.;
        }
        if(bLastLanding&&!bAtLanding)LandedAt=Seconds;
        bLastLanding=bAtLanding;
        bGateVisible=true;
        const double visit=LandingSeconds>=0.?LandingSeconds:Seconds-ArrivedAt;
        const double settled=.767+.094*FMath::Sin(Seconds*.77);
        const double wave=FMath::Clamp((visit-16.12)/10.,0.,.482);
        const double First=bAtLanding?FMath::Lerp(wave,settled,FMath::SmoothStep(22.9,25.83,visit)):
            FMath::Lerp(.761,settled,FMath::SmoothStep(0.,1.87,Seconds-LandedAt));
        const double LocalTime=Seconds-ArrivedAt;
        const double Phase[]={First,FMath::Frac(LocalTime/11.37+.356),FMath::Frac(LocalTime/9.29+.077)};
        constexpr double Facing[]={128.,-135.,117.};
        constexpr double Scale[]={1.017,.983,1.};
        for(int32 I=0;I<3;++I){
            const FTransform At(FQuat(FVector::UpVector,FMath::DegreesToRadians(Facing[I])),Gate[I],FVector(Scale[I]));
            auto Pose=FirstVisitData::Sample(FirstVisitData::WatchKeys[I],Phase[I]);
            // Track a nearby guest only when he is in front, without
            // pulling either man out of his glance towards the cable.
            constexpr int32 Width=56;
            int16 Row[Width];
            if(!bAtLanding&&I<2){
                const FVector Offset=At.InverseTransformPosition(Observer)-FVector(1.38,0.,161.);
                const double Awareness=FMath::SmoothStep(-.16,.56,Offset.GetSafeNormal().X)*
                    (1.-FMath::SmoothStep(164.,371.,Offset.Size()))*FMath::SmoothStep(.25,1.68,Seconds-LandedAt);
                if(Awareness>.002){
                    const auto Direction=Offset.Rotation();
                    const FQuat Look=FRotator(FMath::Clamp(Direction.Pitch,-18.,12.),FMath::Clamp(Direction.Yaw,-47.,47.),0.).Quaternion();
                    const FQuat Result=FQuat::Slerp(Pose.Part(1).GetRotation(),Look,Awareness*(I==0?.86:.54)).GetNormalized();
                    for(int32 J=0;J<Width;++J)Row[J]=int16(FMath::RoundToInt(FMath::Clamp(Pose.At(J),-32767.,32767.)));
                    Row[10]=int16(FMath::RoundToInt(Result.X*32760.));
                    Row[11]=int16(FMath::RoundToInt(Result.Y*32760.));
                    Row[12]=int16(FMath::RoundToInt(Result.Z*32760.));
                    Row[13]=int16(FMath::RoundToInt(Result.W*32760.));
                    Pose.P=Pose.A=Pose.B=Pose.N=Row;
                    Pose.T=0.;
                }
            }
            if(!DoorStaff[I].Apply(Pose,0,At))return false;
        }
        return true;
    }

public:
    bool InLibrary(const FVector& At,float Seconds,double Heading=158.){
        if(!bInstalled)return false;
        if(!bRoomVisible)Suits[1].Rig->PrestreamTextures(12.f,true);
        bRoomVisible=true;
        // The door latch draws his attention before his shoulders follow.
        // Do not replay the reaching pose from the later key-card exchange.
        const auto Pose=OfferData::GalleryAt(Seconds);
        const FTransform Seat(FRotator(0.,Heading,0.),At);
        TemperanceEyes=Seat.TransformPosition(Pose.Part(1).TransformPosition(FVector(13.25,0.,10.31)));
        return OfferData::Listen(Suits[1],Grips,Palms,Pose,Seat,FRotator::ZeroRotator,0);
    }

    bool Ready() const{return bInstalled;}

    void PrepareReader() const{
        if(bInstalled)OfferData::PrimeCostume(Suits[1].Rig,45.f);
    }

    bool Load(AActor* Owner){
        if(bAttempted)return bInstalled;
        bAttempted=true;
        const FVector Keeper(-95.,-628.,7.8),Guest(-171.,-558.,7.8);
        const FVector Across=Guest-Keeper;
        const FQuat Bearing(FVector::UpVector,FMath::Atan2(Across.Y,Across.X));
        Axis=FTransform(Bearing,Keeper);
        Receiver=FTransform(Bearing*FQuat(FVector::UpVector,UE_DOUBLE_PI),Guest);
        auto* Watch=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Archive/Actors/SK_OfferWatch.SK_OfferWatch"));
        auto* Host=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Archive/Actors/SK_OfferHost.SK_OfferHost"));
        auto* Visitor=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Archive/Actors/SK_OfferTemperance.SK_OfferTemperance"));
        auto* Glove=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Archive/Actors/SK_OfferPalm.SK_OfferPalm"));
        auto* Leather=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Archive/Materials/M_OfferCordovan.M_OfferCordovan"));
        auto* Stock=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Archive/Meshes/SM_OfferPass.SM_OfferPass"));
        if(!IsValid(Owner)||!Watch||!Host||!Visitor||!Glove||!Leather||!Stock){
            UE_LOG(LogTemp,Warning,TEXT("RAIN_FIRST_VISIT Missing cast or pass"));
            return false;
        }
        for(auto& Attendant:DoorStaff){
            Attendant.Rig=Dressed(Owner,Watch,1.48f);
            if(!Attendant.Calibrate(true))return false;
        }
        Suits[0].Rig=Dressed(Owner,Host,1.91f);
        Suits[1].Rig=Dressed(Owner,Visitor,1.91f);
        if(!Suits[0].Calibrate(false)||!Suits[1].Calibrate(true))return false;
        for(int32 I=0;I<4;++I){
            auto* Palm=Dressed(Owner,Glove,1.52f);
            Palms[I]=Palm;
            if(I<2){
                for(int32 J=0;J<Palm->GetNumMaterials();++J){
                    auto* Surface=Palm->GetMaterial(J);
                    if(Surface&&Surface->GetName()==TEXT("M_OfferChestnut"))Palm->SetMaterial(J,Leather);
                }
            }
            if(!Grips[I].Bind(Palm,OfferData::Fingers))return false;
        }
        PassMesh=Create<UStaticMeshComponent>(Owner);
        PassMesh->SetStaticMesh(Stock);
        PassMesh->RegisterComponent();
        bInstalled=true;
        UE_LOG(LogTemp,Display,TEXT("RAIN_FIRST_VISIT READY gate 3, keeper, Temperance and one pass"));
        return true;
    }

    void Hide(){
        HideRoom();
        if(bGateVisible)for(auto& Attendant:DoorStaff)if(IsValid(Attendant.Rig))Attendant.Rig->SetVisibility(false);
        bGateVisible=false;
        bLastLanding=false;
    }

    // Only call during the free daytime walk. Coordinates match S.x/S.z,
    // in metres. Include the narrow space occupied by the extended arms.
    bool Blocks(float East,float South) const {
        if(!bInstalled)return false;
        const FVector Player(-100.*South,100.*East,0.);
        for(const auto& At:Gate)if(FVector::DistSquared2D(Player,At)<48.*48.)return true;
        const FVector Local=Axis.InverseTransformPosition(Player);
        return FMath::Square(Local.Y)+FMath::Square(Local.X-FMath::Clamp(Local.X,0.,103.33))<52.*52.;
    }

    // Use V.World for Seconds. LandingSeconds is optional elapsed time
    // since the departure shot; supplying it also permits scrubbing.
    bool Draw(bool bAtLanding,bool bInVisit,bool bReceived,bool bSpeaking,int32 LineIndex,
              double Fraction,double Seconds,const FVector& Observer,double LandingSeconds=-1.){
        if(!bInstalled)return false;
        if(!bAtLanding&&!bInVisit){Hide();return false;}
        if(!Attendants(bAtLanding,Seconds,Observer,LandingSeconds)){
            Hide();return false;
        }
        if(!bInVisit){HideRoom();return true;}
        if(!bRoomVisible||(bSpeaking&&!bWasSpeaking)){
            for(auto& Suit:Suits)Suit.Rig->PrestreamTextures(31.f,true);
            Palms[0]->PrestreamTextures(23.f,true);
            Palms[2]->PrestreamTextures(23.f,true);
            PassMesh->PrestreamTextures(23.f,true);
        }
        bRoomVisible=true;
        bWasSpeaking=bSpeaking;
        const double Phase=FirstVisitData::Exchange(LineIndex,Fraction,bReceived,bSpeaking,Seconds);
        const auto Pose=FirstVisitData::Sample(FirstVisitData::Keys,Phase);
        if(!Suits[0].Apply(Pose,0,Axis)||!Suits[1].Apply(Pose,8,Receiver)){
            Hide();return false;
        }
        for(int32 I=0;I<4;++I){
            auto* Palm=Palms[I];
            const FTransform Local=Pose.Part(16+I);
            const auto& Base=I<2?Axis:Receiver;
            const FVector Scale(.952,I%2?-.952:.952,.952);
            Grips[I].Apply(Palm,Pose,I*3);
            Palm->SetWorldTransform(FTransform(Base.GetRotation()*Local.GetRotation(),
                                               Base.TransformPosition(Local.GetLocation()),Scale));
            if(!Palm->IsVisible())Palm->SetVisibility(true);
            Palm->MarkRefreshTransformDirty();
        }
        PassPose=Pose.Part(20)*Axis;
        Card=PassPose.GetLocation();
        PassMesh->SetWorldTransform(PassPose);
        if(!PassMesh->IsVisible())PassMesh->SetVisibility(true);
        HostEyes=Axis.TransformPosition(Pose.Part(1).TransformPosition(FVector(12.58,0.,14.42)));
        TemperanceEyes=Receiver.TransformPosition(Pose.Part(9).TransformPosition(FVector(13.25,0.,10.31)));
        return true;
    }
};
} // namespace Archive
