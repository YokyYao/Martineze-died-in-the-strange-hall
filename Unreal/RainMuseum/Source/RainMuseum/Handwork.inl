#pragma once
#include "TraceScene.h"
#include "PageTurn.h"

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
    static void Bend(UPoseableMeshComponent* Hand,float Open,float Pressure=0.f){
        const auto* Mesh=Cast<USkeletalMesh>(Hand->GetSkinnedAsset());
        if(!Mesh)return;
        Open=RainWalk::sat(Open);
        const auto& Shapes=Mesh->GetMorphTargets();
        if(Hand->MorphTargetWeights.Num()!=Shapes.Num())Hand->MorphTargetWeights.Init(0,Shapes.Num());
        Hand->ActiveMorphTargets.Reset();
        for(int32 I=0;I<Shapes.Num();++I){
            const FString Name=Shapes[I]->GetName();
            const bool Mid=Name.EndsWith(TEXT("Uncurl"))||Name.EndsWith(TEXT("Lift"));
            const float Weight=Name.EndsWith(TEXT("Paper"))?RainWalk::sat(Pressure)*(1.f-RainWalk::sat(2.f*Open)):
                               Mid?1.f-FMath::Abs(2.f*Open-1.f):FMath::Max(0.f,2.f*Open-1.f);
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
                      FQuat Pose,FVector Elbow,float Spread,float Scale=1.f,int Side=1,float Pressure=0.f){
        auto* Hand=Fine(Regular);
        const bool bPinch=Hand!=nullptr;
        if(!Hand)Hand=Regular;
        if(!Hand->GetSkinnedAsset())return;
        // The legacy rig can still touch the item in an uncooked development map.
        if(!bPinch)Target-=Pose.RotateVector(FVector(8.64,-2.87,-.36)*Scale);
        Bend(Hand,bPinch?Spread:.96f,Pressure);
        Hand->SetVisibility(true);
        Hand->SetWorldTransform(FTransform(Pose,Target,FVector(Scale,Side*Scale,Scale)));
        Hand->MarkRefreshTransformDirty();
        const FVector Heel=bPinch?FVector(-13.58,3.04*Side,2.76):FVector(-9.83,1.14*Side,1.22);
        const FVector Wrist=Target+Pose.RotateVector(Heel*Scale);
        const FVector Seam=(Pose.GetUpVector()*.63+FVector::UpVector*.37).GetSafeNormal();
        Cuff(Sleeve,Wrist,Elbow,Seam,Scale,Side);
    }
    static FVector Arc(const FVector& Source,const FVector& Control,const FVector& Dest,float T){
        return FMath::Lerp(FMath::Lerp(Source,Control,T),FMath::Lerp(Control,Dest,T),T);
    }
    static void Leaf(const RainWalk::PageTurn& Page,FVector Spine,UPoseableMeshComponent* Regular,
                     UStaticMeshComponent* Sleeve){
        const float T=Page.t;
        if(T<.012f||T>.654f||!Fine(Regular))return;
        const int Side=Page.side;
        // The lower corner comes off the stack first. The pads meet either
        // side, then release as the leading edge passes through the wrist arc.
        const float Reach=Ease(T,.019f,.211f);
        const float Seat=Ease(T,.162f,.272f);
        const float Press=Ease(T,.214f,.291f)*(1.f-Ease(T,.415f,.474f));
        const float Release=Ease(T,.431f,.504f);
        const float Retreat=Ease(T,.452f,.653f);
        const float Spread=.732f*(1.f-Ease(T,.094f,.239f))+.714f*Release;
        const float Take=Reach*(1.f-Retreat);
        // Roll off the underside before the sheet stands upright. The
        // page carries on over the stitch while the wrist drops to the edge.
        const RainWalk::PageTurn Follow(FMath::Min(T,.458f),Side>0);
        auto Point=[&](double X,double U){
            const auto P=Follow.at(X,U);
            return FVector(P.x,P.y,P.z);
        };
        constexpr double X=-15.02,U=.974;
        const FVector Top=(Point(X+.03,U)-Point(X-.03,U)).GetSafeNormal();
        const FVector Outer=(Point(X,U+.001)-Point(X,U-.001)).GetSafeNormal();
        const FVector Normal=((Top^Outer)*double(Side)).GetSafeNormal();
        const FVector Finger=(Top*.624-Outer*.781).GetSafeNormal();
        const FQuat Grip=FRotationMatrix::MakeFromXZ(Finger,Normal).ToQuat();
        const FQuat Rest=FRotationMatrix::MakeFromXZ(FVector(.95,-.346*Side,-.22),FVector::UpVector).ToQuat();
        const FQuat Pose=FQuat::Slerp(Rest,Grip,Ease(Take,.17f,.944f)).GetNormalized();
        // Clear the pen first, align the underside of the thumb with the
        // leaf, and only then slide the last few millimetres onto the sheet.
        FVector Touch=Point(X,U)+Outer*(4.44*(1.-Seat)+2.95*Release);
        Touch+=Normal*(2.9*(1.-Ease(T,.182f,.243f))+1.67*Release)-Top*(2.9*Release);
        const FVector Outside(-39.8,46.4*Side,12.4);
        const FVector Via(-21.84-4.2*Retreat,Side*(35.9+2.4*Retreat),10.6+1.6*Retreat);
        const FVector Target=Arc(Outside,Via,Touch,Take);
        const FVector Loose(-43.9,Side*(47.5-4.1*Release),12.6+4.6*Release);
        const FVector Wrist=Target+Pose.RotateVector(FVector(-13.58,Side*3.04,2.76)*.962);
        const FVector Elbow=Wrist+((Loose-Wrist).GetSafeNormal()*.403-Pose.GetForwardVector()*.597).GetSafeNormal()*34.;
        Pinch(Regular,Sleeve,Spine+Target,Pose,Spine+Elbow,Spread,.962f,Side,Press);
    }
    static void Trace(int32 Index,float Progress,UPoseableMeshComponent* Regular,UStaticMeshComponent* Sleeve,
                      const FVector& Eye,const FRotator& Look){
        FVector Point,R,U,N;
        const bool bPanel=Index==9,bBook=Index==10;
        const bool bSide=bPanel||bBook;
        // The brass slides against the finger pads on the way up. Separate
        // fingers first, then let the lid swing through to its own stop.
        const float Follow=FMath::Min(Progress,bPanel?.599f:.607f);
        if(!FTraceScene::Surface(Index,Follow,Point,R,U,N))return;
        const float Reach=Ease(Progress,.208f,.435f);
        const float Release=bBook?Ease(Progress,.56f,.628f):bPanel?Ease(Progress,.545f,.623f):Ease(Progress,.554f,.649f);
        const float Slip=bBook?Ease(Progress,.58f,.785f):bPanel?Ease(Progress,.582f,.814f):Ease(Progress,.593f,.856f);
        const float Weight=Reach*(1.f-Slip);
        if(Weight<.001f)return;
        const FQuat View=Look.Quaternion();
        const FVector Forward=View.GetForwardVector(),Right=View.GetRightVector(),Up=View.GetUpVector();
        const float Curl=Ease(Progress,.369f,.45f)*(1.f-Release);
        const float Rest=bPanel?.84f:bBook?0.f:.051f;
        FQuat Hold;
        if(bBook){
            // The leather pull projects beyond the book block. Index on
            // the face, thumb beneath. Stay out of the inscription.
            Hold=FRotationMatrix::MakeFromXZ(U*.542-R*.84,N).ToQuat();
            Point+=R*(3.67*(1.-Reach)+5.4*Release)+N*(-.0216+2.5*Release);
        }else if(bPanel){
            const double Cant=.20+.34*Ease(Progress,.454f,.646f);
            Hold=FRotationMatrix::MakeFromXZ(-N*FMath::Cos(Cant)-R*FMath::Sin(Cant),U).ToQuat();
            Point+=N*(.189+4.7*Release)+R*(3.2*Release);
        }else{
            // Keep the elbow on the player's side of the hinge by rolling
            // the pinch around the small brass crossbar as the lid opens.
            const double Roll=.64*Ease(Progress,.454f,.618f);
            const double C=FMath::Cos(Roll),S=FMath::Sin(Roll);
            Hold=FRotationMatrix::MakeFromXZ(-N*C+U*S+R*.076,U*C+N*S).ToQuat();
            Point+=N*(.05+2.45*Release)-U*(.003+4.65*Release)+R*(2.1*Release);
        }
        const FVector Approach=(Forward*.49-Right*.27+Up*.31).GetSafeNormal();
        const FQuat Relax=FRotationMatrix::MakeFromXZ(Approach,bBook?Up:Right).ToQuat();
        const FQuat Pose=FQuat::Slerp(Relax,Hold,Ease(Weight,.0f,.87f)).GetNormalized();
        const FVector Start=Eye+Forward*14.+Right*(bBook?25.:32.)-Up*22.;
        const FVector Clear=bSide?(N*5.4+R*(bBook?7.3:13.4)):(N*9.6-U*3.);
        const FVector Mid=FMath::Lerp(Eye,Point,.76)+Clear+Right*5.3-Up*6.8;
        const FVector Goal=Arc(Start,Mid,Point,Weight);
        const float Scale=bBook?.925f:.948f;
        const FVector Loose=Eye+Right*(bBook?33.:39.)-Up*(bSide?32.:16.)-Forward*6.;
        const FVector Wrist=Goal+Pose.RotateVector(FVector(-13.58,3.04,2.76)*Scale);
        const FVector Elbow=Wrist+((Loose-Wrist).GetSafeNormal()*.606-Pose.GetForwardVector()*.394).GetSafeNormal()*36.;
        Pinch(Regular,Sleeve,Goal,Pose,Elbow,.773f+(Rest-.773f)*Curl,Scale,1,bBook?.448f*Curl:0.f);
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
        // The sealed sheet lies across its shelf. Reach in from the left
        // and lean with that shoulder, leaving the seal visible on the right.
        const int Side=bLog?-1:1;
        const FVector Out=Right*Side;
        if(bLog)Eye+=(17.3*Forward-1.2*Right-2.1*Up)*(Ease(T,.189f,.462f)*(1.f-Ease(T,.493f,.833f)));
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
        const FVector Entry=Eye+Forward*14.5+Out*32.7-Up*42.;
        const FVector Loose=Eye+Out*(57.-14.2*Turn)-Up*(17.+18.*Turn)-Forward*4.6;
        if(!Fine(Regular)){
            const FVector Grip=Site(.151,-.171,-.027);
            const FVector At=Arc(Entry,Center+Right*22.+Up*4.,Center+Sheet.RotateVector(Grip),Reach);
            D.Visible(TEXT("SM_Glove"),true);
            D.Place(TEXT("SM_Glove"),At-Sheet.RotateVector(Grip),Sheet);
            Cuff(Sleeve,At,Loose,Up);
            return;
        }
        // Roll the knuckles up clear of the glass before the sheet lifts.
        // Each page has a different curl. Fit the two pads to the slope of
        // the paper along both axes without straightening the wrist abruptly.
        constexpr double Angle=.946;
        const double Raise=1.-Ease(T,.443f,.634f);
        const double Tilt=bLog?.267+.9*Raise:.342+Raise;
        const double Roll=(bLog?.239:.338)*(1.-Raise)*Side;
        const FVector Finger(FMath::Sin(Tilt),-Side*FMath::Cos(Tilt)*FMath::Sin(Angle),FMath::Cos(Tilt)*FMath::Cos(Angle));
        const FVector Across(0.,-FMath::Cos(Angle),-Side*FMath::Sin(Angle));
        const FQuat Grip=Sheet*FRotationMatrix::MakeFromXY(Finger,Across).ToQuat()*FQuat(FVector::ForwardVector,Roll);
        const FQuat EntryPose=FRotationMatrix::MakeFromXZ(Forward-.24*Out+.13*Up,Up).ToQuat();
        const FQuat Pose=FQuat::Slerp(EntryPose,Grip,Ease(Reach,0.f,.85f)).GetNormalized();
        // Catch the curled corner from outside the paper silhouette. Only
        // slide in once the index pad is safely behind the moving page.
        const double Outside=1.-Ease(T,.500f,.671f);
        const double Glide=Ease(T,.444f,.584f),Seat=Ease(T,.582f,.681f);
        const double Clearance=bLog?1.277-.634*Glide+.194*Seat:.834-.909*Glide+.171*Seat;
        const FVector Offset(-Clearance,Side*(10.1+1.60*Outside),-11.4-2.10*Outside);
        const FVector Touch=Center+Sheet.RotateVector(Offset);
        const FVector Mid=FMath::Lerp(Entry,Touch,.49)+Out*6.3+FVector::UpVector*20.1;
        const FVector Goal=Arc(Entry,Mid,Touch,Reach);
        const FVector Wrist=Goal+Pose.RotateVector(FVector(-13.58,Side*3.04,2.76));
        const double Settle=Ease(T,.471f,.67f);
        const double Bias=bLog?.325+.092*Settle:.233+.134*Settle;
        const FVector Elbow=Wrist+((Loose-Wrist).GetSafeNormal()*(1.-Bias)-Pose.GetForwardVector()*Bias).GetSafeNormal()*36.;
        const float Spread=.213f*(1.f-Close)+.43f*(1.f-Ease(T,.28f,.43f));
        Pinch(Regular,Sleeve,Goal,Pose,Elbow,Spread,1.f,Side,.899f*Ease(T,.573f,.681f));
    }
};
}
