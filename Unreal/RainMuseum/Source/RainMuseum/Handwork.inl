#pragma once
#include "TraceScene.h"

// The door hand is fitted around a 70 mm spindle. Fine work uses the same
// leather and sleeve, with a separate slot between index finger and thumb.
// Both sets of keys pivot at a stationary wrist. Units below are centimetres.
namespace Archive {
struct FHandwork {
    static float Ease(float Time,float A,float B){return RainWalk::fade((Time-A)/(B-A));}
    static FName Tag(){
        static const FName Name(TEXT("ArchivePinchHand"));
        return Name;
    }
    static UPoseableMeshComponent* Fine(UPoseableMeshComponent* Regular){
        return Regular->GetOwner()->FindComponentByTag<UPoseableMeshComponent>(Tag());
    }
    static void Install(UPoseableMeshComponent* Regular){
        if(Fine(Regular))return;
        auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Archive/Actors/SK_Finesse.SK_Finesse"));
        if(!Mesh||!Mesh->GetSkeleton())return;
        auto* Owner=Regular->GetOwner();
        auto* Hand=NewObject<UPoseableMeshComponent>(Owner);
        Hand->ComponentTags.Add(Tag());
        Hand->SetupAttachment(Owner->GetRootComponent());
        Hand->SetAbsolute(true,true,true);
        Hand->SetMobility(EComponentMobility::Movable);
        Hand->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Hand->SetCanEverAffectNavigation(false);
        Hand->SetGenerateOverlapEvents(false);
        Hand->SetCastShadow(true);
        Hand->SetVisibility(false);
        Hand->SetSkinnedAssetAndUpdate(Mesh,true);
        Hand->MorphTargetWeights.Init(0,Mesh->GetMorphTargets().Num());
        Hand->SetBoundsScale(1.65f);
        Hand->RegisterComponent();
        UE_LOG(LogTemp,Display,TEXT("RAIN_FINESSE %d shapes"),Mesh->GetMorphTargets().Num());
    }
    static void Bend(UPoseableMeshComponent* Hand,float Open){
        const auto* Mesh=Cast<USkeletalMesh>(Hand->GetSkinnedAsset());
        if(!Mesh)return;
        Open=RainWalk::sat(Open);
        const auto& Shapes=Mesh->GetMorphTargets();
        if(Hand->MorphTargetWeights.Num()!=Shapes.Num())Hand->MorphTargetWeights.Init(0,Shapes.Num());
        Hand->ActiveMorphTargets.Reset();
        for(int32 I=0;I<Shapes.Num();++I){
            const FString Name=Shapes[I]->GetName();
            const bool Mid=Name.EndsWith(TEXT("Uncurl"))||Name.EndsWith(TEXT("Lift"));
            const float Weight=Mid?1.f-FMath::Abs(2.f*Open-1.f):FMath::Max(0.f,2.f*Open-1.f);
            Hand->MorphTargetWeights[I]=Weight;
            if(Weight>.0001f)Hand->ActiveMorphTargets.Add(Shapes[I],I);
        }
    }
    static void Cuff(UStaticMeshComponent* Sleeve,FVector Wrist,FVector Elbow,FVector SeamUp,
                     double Scale=1.,int Side=1,double Length=1.08){
        const FVector Axis=(Elbow-Wrist).GetSafeNormal();
        if(Axis.IsNearlyZero())return;
        if(FMath::Abs(Axis|SeamUp)>.973)SeamUp=FVector::UpVector;
        const FQuat Q=FRotationMatrix::MakeFromYZ(Axis,SeamUp).ToQuat();
        // SM_Cuff ends at 54.6 cm. Keep its open end below the crop even
        // when leaning across the chair, without widening the wrist.
        const double Tail=FMath::Max(Length,((Elbow-Wrist).Size()+10.5)/54.6);
        Sleeve->SetVisibility(true);
        Sleeve->SetWorldTransform(FTransform(Q,Wrist,FVector(Scale*Side,Tail,Scale)));
    }
    static void Pinch(UPoseableMeshComponent* Regular,UStaticMeshComponent* Sleeve,FVector Target,
                      FQuat Pose,FVector Elbow,float Spread,float Scale=1.f){
        auto* Hand=Fine(Regular);
        const bool bPinch=Hand!=nullptr;
        if(!Hand)Hand=Regular;
        if(!Hand->GetSkinnedAsset())return;
        // The legacy rig can still touch the item in an uncooked development map.
        if(!bPinch)Target-=Pose.RotateVector(FVector(8.64,-2.87,-.36)*Scale);
        Bend(Hand,bPinch?Spread:.96f);
        Hand->SetVisibility(true);
        Hand->SetWorldTransform(FTransform(Pose,Target,FVector(Scale)));
        Hand->MarkRefreshTransformDirty();
        const FVector Heel=bPinch?FVector(-13.58,3.04,2.76):FVector(-9.83,1.14,1.22);
        const FVector Wrist=Target+Pose.RotateVector(Heel*Scale);
        const FVector Seam=(Pose.GetUpVector()*.63+FVector::UpVector*.37).GetSafeNormal();
        Cuff(Sleeve,Wrist,Elbow,Seam,Scale);
    }
    static FVector Arc(const FVector& Source,const FVector& Control,const FVector& Dest,float T){
        return FMath::Lerp(FMath::Lerp(Source,Control,T),FMath::Lerp(Control,Dest,T),T);
    }
    static void Trace(int32 Index,float Progress,UPoseableMeshComponent* Regular,UStaticMeshComponent* Sleeve,
                      const FVector& Eye,const FRotator& Look){
        FVector Point,R,U,N;
        if(!FTraceScene::Surface(Index,Progress,Point,R,U,N))return;
        const bool bPanel=Index==9,bBook=Index==10;
        const bool bSide=bPanel||bBook;
        const float Reach=Ease(Progress,.208f,.45f);
        // Release a side hinge as it carries on past the fingers. Let a box
        // lid come to rest on its stops before the thumb unwinds.
        const float Slip=bSide?Ease(Progress,.624f,.849f):Ease(Progress,.769f,.976f);
        const float Weight=Reach*(1.f-Slip);
        if(Weight<.001f)return;
        const FQuat View=Look.Quaternion();
        const FVector Forward=View.GetForwardVector(),Right=View.GetRightVector(),Up=View.GetUpVector();
        const float Curl=Ease(Progress,.37f,.463f)*(1.f-Ease(Slip,0.f,.43f));
        const double Rest=bPanel?.756:bBook?.044:Index==11?.012:.048;
        const double Cant=bSide?.21+(bPanel?.49:.96)*Ease(Progress,.454f,.697f):.315;
        const FVector Aim=-N*FMath::Cos(Cant)-R*FMath::Sin(Cant);
        const FQuat Hold=FRotationMatrix::MakeFromXZ(Aim,U).ToQuat();
        const FVector Approach=(Forward*.49-Right*.27+Up*.31).GetSafeNormal();
        const FQuat Relax=FRotationMatrix::MakeFromXZ(Approach,Right).ToQuat();
        const FQuat Pose=FQuat::Slerp(Relax,Hold,Ease(Weight,.0f,.87f)).GetNormalized();
        const FVector Start=Eye+Forward*14.+Right*(bBook?25.:32.)-Up*22.;
        // Preserve a pad's thickness above each moving surface. In particular
        // the optical case has a much shallower pull than the survey box.
        Point+=N*(bPanel?.52:bBook?.76:Index==11?.65:.06);
        if(bBook)Point+=R*.43;
        const FVector Clear=bSide?(N*5.4+R*(bBook?7.3:13.4)):(N*9.6-U*3.);
        const FVector Mid=FMath::Lerp(Eye,Point,.76)+Clear+Right*5.3-Up*6.8;
        const FVector Goal=Arc(Start,Mid,Point,Weight);
        const FVector Elbow=Eye+Right*(bBook?26.:39.)-Up*(bPanel?37.:34.)-Forward*6.;
        Pinch(Regular,Sleeve,Goal,Pose,Elbow,static_cast<float>(.89+(Rest-.89)*Curl),bBook?.925f:.948f);
    }
    static void Paper(FRainRuntime& D,UPoseableMeshComponent* Regular,UStaticMeshComponent* Sleeve,
                      FVector& Eye,FRotator& Look,float& Field){
        const auto& S=D.Room;
        const int32 Id=S.target;
        if(Id!=3&&Id!=4)return;
        const bool bLog=Id==4;
        const float T=S.approach;
        const float Back=S.withdrawing?RainWalk::fade(S.back):0.f;
        const float Lift=Ease(T,.438f,.666f);
        const float Turn=Ease(T,.545f,.941f);
        const float Take=Ease(T,.482f,.91f);
        const float Close=Ease(T,.493f,.667f);
        const double Breath=Ease(T,.902f,1.f)*(1.-Back);
        const double Rock=FMath::Sin(S.time*1.63)*Breath;
        // Step back from the sill before standing the page up. Keep its lower
        // corners and the joined cuff in front of the furniture.
        Eye+=FVector(bLog?-12.7:15.1,bLog?-.7:1.2,bLog?1.1:5.4)*(Take*(1.f-Back));
        const FQuat View=Look.Quaternion();
        const FVector Forward=View.GetForwardVector(),Right=View.GetRightVector(),Up=View.GetUpVector();
        Field+=.92f*Turn*(1.f-Back);
        const FQuat Flat=Orient(bLog?-1.224:PI,-PI/2.,bLog?0.:-.115);
        const FQuat Read=View*FRotator(-1.15+.24*Rock,bLog?-1.84:1.16,-.87+.22*Rock).Quaternion();
        const FQuat Sheet=FQuat::Slerp(Flat,Read,Turn).GetNormalized()*FRotator(-19.*Back,6.2*Back,14.1*Back).Quaternion();
        const FVector Raised=Evidence[Id]+(bLog?FVector(-19.3,2.83,10.4):FVector(17.8,.57,13.3))*Lift;
        const FVector Held=Eye+Forward*(56.6+.18*Rock)+Right*(-.92+.09*Rock)+Up*(3.16+.11*Rock);
        FVector Center=FMath::Lerp(Raised,Held,Take);
        Center+=Up*(2.16*FMath::Sin(PI*Turn)-56.6*Back)+Right*(11.3*Back)-Forward*(14.5*Back);
        D.Place(bLog?TEXT("SM_Seal"):TEXT("SM_Logbook"),Center,Sheet*Flat.Inverse());
        if(T>.314f&&Back<.381f){
            D.FocusPlane=FVector::Distance(Eye,Center);
            D.BlurFraction=.0033f*Ease(T,.314f,.624f)*(1.f-Ease(Back,0.f,.32f));
        }
        const float Reach=Ease(T,.188f,.433f);
        if(Reach<.001f||Back>.928f)return;
        const FVector Entry=Eye+Forward*14.5+Right*32.7-Up*42.;
        const FVector Elbow=Eye+Right*28.8-Up*37.1-Forward*4.6;
        if(!Fine(Regular)){
            const FVector Grip=Site(.151,-.171,-.027);
            const FVector At=Arc(Entry,Center+Right*22.+Up*4.,Center+Sheet.RotateVector(Grip),Reach);
            D.Visible(TEXT("SM_Glove"),true);
            D.Place(TEXT("SM_Glove"),At-Sheet.RotateVector(Grip),Sheet);
            Cuff(Sleeve,At,Elbow,Up);
            return;
        }
        // Roll the knuckles up clear of the glass before the sheet lifts.
        // The lower right grip lands beyond the outermost quill stroke.
        constexpr double Angle=.946;
        const double Raise=1.-Ease(T,.439f,.634f);
        const double Tilt=1.174*Raise;
        const FVector Finger(FMath::Sin(Tilt),-FMath::Cos(Tilt)*FMath::Sin(Angle),FMath::Cos(Tilt)*FMath::Cos(Angle));
        const FVector Across(0.,-FMath::Cos(Angle),-FMath::Sin(Angle));
        const FQuat Grip=Sheet*FRotationMatrix::MakeFromXY(Finger,Across).ToQuat();
        const FQuat EntryPose=FRotationMatrix::MakeFromXZ(Forward-.24*Right+.13*Up,Up).ToQuat();
        const FQuat Pose=FQuat::Slerp(EntryPose,Grip,Ease(Reach,0.f,.85f)).GetNormalized();
        // Catch the curled corner from outside the paper silhouette. Only
        // slide in once the index pad is safely behind the moving page.
        const double Outside=1.-Ease(T,.500f,.671f);
        const double Clearance=(bLog?.343:.401)+.16*(1.-Ease(T,.439f,.500f))
                             -.28*Ease(T,.442f,.537f)*(1.-Ease(T,.541f,.646f));
        const FVector Offset(-Clearance,10.1+1.60*Outside,-11.4-2.10*Outside);
        const FVector Touch=Center+Sheet.RotateVector(Offset);
        const FVector Mid=FMath::Lerp(Entry,Touch,.49)+Right*6.3+FVector::UpVector*20.1;
        const FVector Goal=Arc(Entry,Mid,Touch,Reach);
        Pinch(Regular,Sleeve,Goal,Pose,Elbow,.372f*(1.f-Close)+.43f*(1.f-Ease(T,.28f,.43f)));
    }
};
}
