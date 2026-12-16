#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Math/RotationMatrix.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/MorphTarget.h"
#include "LipMotion.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// The working captain uses the passage's existing rendered SM_PLWheel transform.
// All joint deltas are in component centimetres, relative to the planted boots.
// No player movement, camera controller or passage state is owned by this rig.
struct FHelmHand {
private:
    enum EJoint : int32 {
        JAnchor,JBelt,JBack,JRibs,JThroat,JHead,
        JClavL,JArmL,JFoldL,JElbowL,JCuffL,JHandL,
        JClavR,JArmR,JFoldR,JElbowR,JHandR,JEndsR,JCount
    };
    enum EShape : int32 { SJaw,SFunnel,SSpread,SSeal,SBlink,SStudy,SBrow,SLook,SCount };
    TWeakObjectPtr<UPoseableMeshComponent> ActorMesh;
    TArray<FTransform> Reference;
    int32 Joint[JCount]={},Shape[SCount]={};
    FVector Centre=FVector::ZeroVector;
    bool Starting=true;
    double Attend=0.,TargetYaw=142.1,Tell=0.,Aside=0.,Dip=0.;
    static double Ease(double A,double B,double V){
        const double U=FMath::Clamp((V-A)/(B-A),0.,1.);
        return U*U*(3.-2.*U);
    }
    static double Bell(double T,double Mid,double Radius){
        return FMath::Exp(-FMath::Square((T-Mid)/Radius));
    }
    static FQuat Yaw(double Deg){return FQuat(FVector::UpVector,FMath::DegreesToRadians(Deg));}
    static FQuat Tilt(double Deg){return FQuat(FVector::RightVector,FMath::DegreesToRadians(Deg));}
    static FQuat Bank(double Deg){return FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Deg));}
    static FQuat Blend(const FQuat& A,const FQuat& B,double T){
        return FQuat::Slerp(A,B,T).GetNormalized();
    }
    static FQuat Fit(const FQuat& Base,const FVector& Before,const FVector& After){
        const FVector Current=Base.RotateVector(Before.GetSafeNormal());
        return (FQuat::FindBetweenNormals(Current,After.GetSafeNormal())*Base).GetNormalized();
    }
    static double Shut(double Time,double Start){
        // Fast closing, softer recovery.
        return Ease(Start,Start+.074,Time)*Ease(Start+.224,Start+.093,Time);
    }
    void Expression(UPoseableMeshComponent* Body,USkeletalMesh* Model,FRainArticulation Voice,
                    double Time,int32 Line,double Read,double Attention,double BlinkOnTurn){
        const bool Answer=Line==34||Line==36||Line==38;
        const double Rhythm=FMath::Fmod(Time,13.951);
        double Blink=FMath::Max(Shut(Rhythm,2.16),Shut(Rhythm,5.941));
        Blink=FMath::Max(Blink,FMath::Max(.761*Shut(Rhythm,6.283),Shut(Rhythm,10.81)));
        Blink=FMath::Max(Blink,BlinkOnTurn);
        const double Engage=Answer?Ease(.015,.131,Read)*Attention:0.;
        const double Seal=FMath::Clamp(double(Voice.Seal),0.,1.)*Engage;
        const double Think=Line==35?.69*Bell(Read,2.07,.91):
                           Line==36?.62*Bell(Read,.57,.66):.17+.117*FMath::Sin(Time*1.437);
        const double Lift=Line==38?.86*Bell(Read,.79,.526):Line==34?.48*Bell(Read,1.93,.664):.14;
        const double Values[SCount]={
            Voice.Jaw*Engage*(1.-.88*Seal),
            Voice.Funnel*Engage,Voice.Spread*Engage,Seal,
            Blink,Think,Lift,
            (1.-Blink)*(.21*FMath::Sin(Time*1.765)-.224*FMath::Cos(Time*.64)-.44*Aside)
        };
        const auto& Morphs=Model->GetMorphTargets();
        if(Body->MorphTargetWeights.Num()!=Morphs.Num())Body->MorphTargetWeights.Init(0.f,Morphs.Num());
        Body->ActiveMorphTargets.Reset();
        for(int32 K=0;K<SCount;++K){
            const int32 I=Shape[K];
            if(!Morphs.IsValidIndex(I))continue;
            const float Weight=float(FMath::Clamp(Values[K],K==SLook?-1.:0.,1.));
            Body->MorphTargetWeights[I]=Weight;
            if(FMath::Abs(Weight)>.0001f)Body->ActiveMorphTargets.Add(Morphs[I],I);
        }
    }
public:
    // Call once from LoadPassage. Absence of the optional rig leaves the
    // former static captain available as a fallback.
    void Install(AActor* Owner,bool OnLand=false){
        if(!Owner||ActorMesh.IsValid())return;
        auto* Model=LoadObject<USkeletalMesh>(nullptr,OnLand?TEXT("/Game/Archive/Actors/SK_PierCaller.SK_PierCaller"):
                         TEXT("/Game/Archive/Actors/SK_HelmMaster.SK_HelmMaster"));
        if(!Model||!Model->GetSkeleton())return;
        const auto& Ref=Model->GetRefSkeleton();
        Reference.Reset();
        for(int32 I=0;I<Ref.GetNum();++I){
            const int32 Parent=Ref.GetParentIndex(I);
            FTransform T=Ref.GetRefBonePose()[I];
            if(Parent>=0)T=T*Reference[Parent];
            Reference.Add(T);
        }
        static const TCHAR* const Labels[JCount]={
            TEXT("Anchor"),TEXT("Belt"),TEXT("Back"),TEXT("Ribs"),TEXT("Throat"),TEXT("Head"),
            TEXT("ClavL"),TEXT("ArmL"),TEXT("FoldL"),TEXT("ElbowL"),TEXT("CuffL"),TEXT("HandL"),
            TEXT("ClavR"),TEXT("ArmR"),TEXT("FoldR"),TEXT("ElbowR"),TEXT("HandR"),TEXT("EndsR")
        };
        for(int32 J=0;J<JCount;++J){
            Joint[J]=Ref.FindBoneIndex(FName(Labels[J]));
            if(Joint[J]==INDEX_NONE){
                UE_LOG(LogTemp,Warning,TEXT("HELM missing joint %s"),Labels[J]);
                Reference.Reset();return;
            }
        }
        const FVector HeadBind=Reference[Joint[JHead]].GetLocation();
        const FVector LeftBind=Reference[Joint[JHandL]].GetLocation();
        if(!HeadBind.Equals(FVector(.36,.05,158.6),.29)||!LeftBind.Equals(FVector(3.36,-24.7,89.3),.29)){
            UE_LOG(LogTemp,Warning,TEXT("HELM check import axis or units. Head %s hand %s"),*HeadBind.ToString(),*LeftBind.ToString());
            Reference.Reset();return;
        }
        static const TCHAR* const Features[SCount]={
            TEXT("Jaw"),TEXT("Funnel"),TEXT("Spread"),TEXT("Seal"),
            TEXT("Blink"),TEXT("Study"),TEXT("Brow"),TEXT("Look")
        };
        const auto& Morphs=Model->GetMorphTargets();
        int32 Found=0;
        for(int32 N=0;N<SCount;++N){
            Shape[N]=INDEX_NONE;
            for(int32 I=0;I<Morphs.Num();++I){
                if(Morphs[I]->GetName().EndsWith(Features[N])){Shape[N]=I;++Found;break;}
            }
        }
        auto* Body=NewObject<UPoseableMeshComponent>(Owner);
        Body->SetupAttachment(Owner->GetRootComponent());
        Body->SetAbsolute(true,true,true);
        Body->SetMobility(EComponentMobility::Movable);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetCanEverAffectNavigation(false);
        Body->SetGenerateOverlapEvents(false);
        Body->SetCastShadow(true);
        Body->SetVisibility(false);
        Body->SetSkinnedAssetAndUpdate(Model,true);
        Body->SetBoundsScale(1.67f);
        Body->MorphTargetWeights.Init(0.f,Morphs.Num());
        Body->RegisterComponent();
        ActorMesh=Body;
        if(OnLand)LoadCaller(Model);
        UE_LOG(LogTemp,Display,TEXT("HELM captain %d bones, %d facial shapes"),Reference.Num(),Found);
    }
    void Hide(){
        if(auto* Body=ActorMesh.Get())if(Body->IsVisible())Body->SetVisibility(false);
        Starting=true;
    }
    FVector Frame() const {return Centre;}
#include "PierCaller.inl"
    // Returns true when the caller should suppress both static doubles.
    // Captain = (836,-49,162), Wheel = (889,14,273). Checked roll range
    // -18 to +50 degrees, including the passage's inspection correction.
    bool Tick(bool Visible,float Dt,float World,const FVector& Master,const FVector& Feet,
              const FTransform& Wheel,float Interview,int32 Line,float Seconds,FRainArticulation Lips={}){
        auto* Body=ActorMesh.Get();
        if(!Body||Reference.IsEmpty())return false;
        if(!Visible){Hide();return true;}
        auto* Model=Cast<USkeletalMesh>(Body->GetSkinnedAsset());
        const FVector Hub=Wheel.GetLocation()-Master;
        if(!Model||Body->BoneSpaceTransforms.Num()!=Reference.Num()||
           !Hub.Equals(FVector(53.,63.,111.),4.)){
            Hide();return false;
        }
        if(!Body->IsVisible())Body->SetVisibility(true);
        Body->SetWorldLocationAndRotation(Master,FQuat::Identity);
        const double Time=World,Read=Seconds;
        const FVector Visitor=Feet-Master;
        const double Mix=FMath::Clamp(double(Interview),0.,1.);
        double Bearing=Visitor.Rotation().Yaw;
        // A passer-by can cross the port quarter behind the captain.
        // Resolve the bearing through the bow before looking over his
        // other shoulder, avoiding a 146-degree target jump at -90.
        if(Bearing< -92.)Bearing=FMath::Lerp(-4.,142.1,Ease(-92.,-170.,Bearing));
        const double Near=Ease(203.,85.,Visitor.Size2D())*Ease(64.,7.,FMath::Abs(Visitor.Z));
        const double Attention=FMath::Max(Mix,Near*.718);
        auto Approach=[&](double Now,double Goal,double Rate){
            return Starting?Goal:Goal+(Now-Goal)*FMath::Exp(-Rate*FMath::Max(0.,double(Dt)));
        };
        const double GoalYaw=FMath::Lerp(FMath::Clamp(Bearing,-4.,142.1),142.1,Mix);
        TargetYaw=Approach(TargetYaw,GoalYaw,6.43);
        Attend=Approach(Attend,Attention,6.24);
        // Acknowledge a question with a small nod. Each answer points out
        // something different. The eyes lead the shoulder and the hand.
        double Gesture=0.,Outside=0.,Nod=0.,Lids=0.;
        if(Line==33||Line==35||Line==37){
            const double Beat=Line==33?1.14:Line==35?2.41:.917;
            Nod=3.6*Bell(Read,Beat,.274)-.94*Bell(Read,Beat+.39,.26);
            Lids=Shut(Read,Beat-.121);
        }else if(Line==34){
            // Distance: indicate the direction of travel once, then return.
            Outside=.763*Bell(Read,3.397,1.14);
            Gesture=.599*Bell(Read,3.93,1.036);
            Nod=4.78*Bell(Read,.413,.218)-1.17*Bell(Read,.802,.24);
            Lids=Shut(Read,2.294);
        }else if(Line==36){
            // The former fortress: a reflective dip, no emphatic pointing.
            Outside=.513*Bell(Read,2.291,.872);
            Gesture=.382*Bell(Read,3.12,.97);
            Nod=5.14*Bell(Read,.969,.314)+2.04*Bell(Read,3.697,.384);
            Lids=Shut(Read,1.403);
        }else if(Line==38){
            // The iron walk below the windows: a single wider, lower sweep.
            Outside=.991*Bell(Read,1.569,1.097)+.371*Bell(Read,4.421,.895);
            Gesture=.965*Bell(Read,2.104,1.153);
            Nod=4.51*Bell(Read,1.891,.615)+2.44*Bell(Read,4.603,.321);
            Lids=Shut(Read,.432);
        }
        Tell=Approach(Tell,Gesture*Mix,6.26);
        Aside=Approach(Aside,Outside*Mix,9.08);
        Dip=Approach(Dip,Nod*Mix,13.92);
        Starting=false;
        const FQuat Helm=Wheel.GetRotation().GetNormalized();
        const FVector Axis=Helm.RotateVector(FVector::RightVector);
        const double Steer=FMath::RadiansToDegrees(FMath::Atan2(-Axis.Z,Axis.Y));
        const double Breath=FMath::Sin(1.631*Time+.32);
        const double Lean=FMath::Sin(.721*Time-.87);
        const double Look=Ease(0.,1.,Attend);
        const double Turn=Look*(1.-.67*Aside)*Ease(0.,93.,TargetYaw);
        const double Sag=Ease(-7.,-21.,Steer);
        const double Stretch=2.2*Sag;
        const double Watch=FMath::Fmod(Time,15.17);
        FQuat Q[JCount];
        FVector P[JCount];
        auto Bind=[&](int32 I){return Reference[Joint[I]].GetLocation();};
        auto At=[&](int32 J,int32 Parent){
            return P[Parent]+Q[Parent].RotateVector(Bind(J)-Bind(Parent));
        };
        auto Set=[&](int32 J,int32 Parent,const FQuat& R){
            Q[J]=R.GetNormalized();P[J]=At(J,Parent);
        };
        Q[JAnchor]=Yaw(56.);P[JAnchor]=FVector::ZeroVector;
        Q[JBelt]=Yaw(56.+6.7*Turn+.87*Lean)*Tilt(2.11+.54*Lean+Stretch);
        P[JBelt]=Bind(JBelt)+FVector(.37+.26*Lean,.52+.38*Lean,.06*Breath-.53*Sag);
        Set(JBack,JBelt,Yaw(56.+14.5*Turn+.98*Lean)*Tilt(4.85+.48*Breath+Stretch)*Bank(-.67*Lean));
        const FQuat Torso=Yaw(56.+22.4*Turn+1.19*Lean)*Tilt(4.72+.52*Breath+Stretch)*Bank(-1.07*Lean+.62*Turn);
        Set(JRibs,JBack,Torso);
        const double Scan=18.+9.3*FMath::Sin(.813*Time)+6.35*FMath::Sin(.371*Time+1.67)-12.*Bell(Watch,8.11,1.34);
        double FaceYaw=FMath::Lerp(Scan,TargetYaw+1.74*FMath::Sin(1.08*Time),Look);
        FaceYaw=FMath::Clamp(FMath::Lerp(FaceYaw,25.,Aside),56.+22.4*Turn-62.,56.+22.4*Turn+66.);
        const double Lower=3.48+2.34*FMath::Sin(.731*Time+1.57)+4.37*Bell(Watch,7.901,.78);
        const FQuat Face=Yaw(FaceYaw)*Tilt((1.-Look)*Lower+Look*(1.7+.733*Breath)+Dip+Aside*1.76)*Bank(1.62*Turn+.87*Lean);
        Set(JThroat,JRibs,Blend(Torso,Face,.319));
        Set(JHead,JThroat,Face);
        // The left glove is modelled around SM_PLWheel's variable radius,
        // including the two ferrules. Rotation around the spoke is free.
        Set(JClavL,JRibs,Torso);
        const FVector Touch=Hub+Helm.RotateVector(FVector(0.,-59.4,0.));
        const FQuat Palm=Helm*Tilt(1.3-.946*Steer);
        const FVector Wrist=Touch+Palm.RotateVector(FVector(-9.43,-.64,1.43));
        FVector Pivot=At(JArmL,JClavL);
        const FVector Along=(Wrist-Pivot).GetSafeNormal();
        const FVector Upper=Bind(JElbowL)-Bind(JArmL);
        const FVector LowerArm=Bind(JHandL)-Bind(JElbowL);
        const double Gap=(Wrist-Pivot).Size()-(Upper.Size()+LowerArm.Size()-2.45);
        Pivot+=Along*(.5*(Gap+FMath::Sqrt(Gap*Gap+.821)));
        const double Span=FMath::Max(.01,(Wrist-Pivot).Size());
        const FVector Pole(-.34+.428*Turn,-.322-.03*Turn,-1.);
        const FVector Normal=FVector::VectorPlaneProject(Pole,Along).GetSafeNormal();
        const double AlongArm=(Span*Span+Upper.SizeSquared()-LowerArm.SizeSquared())/(2.*Span);
        const FVector Elbow=Pivot+Along*AlongArm+Normal*FMath::Sqrt(FMath::Max(0.,Upper.SizeSquared()-AlongArm*AlongArm));
        const FQuat UpperQ=Fit(Torso,Upper,Elbow-Pivot);
        const FQuat Fore=Fit(UpperQ,LowerArm,Wrist-Elbow);
        const FQuat BindHand=FRotationMatrix::MakeFromXY(LowerArm,FVector::ForwardVector).ToQuat();
        const FQuat Grip=(Palm*BindHand.Inverse()).GetNormalized();
        P[JArmL]=Pivot;Q[JArmL]=UpperQ;
        P[JFoldL]=Elbow;Q[JFoldL]=Blend(UpperQ,Fore,.466);
        P[JElbowL]=Elbow;Q[JElbowL]=Fore;
        Q[JCuffL]=Blend(Fore,Grip,.394);P[JCuffL]=Wrist+Q[JCuffL].RotateVector(Bind(JCuffL)-Bind(JHandL));
        P[JHandL]=Wrist;Q[JHandL]=Grip;
        // The free right hand never crosses the operating hand.
        Set(JClavR,JRibs,Torso*Bank(2.3*Tell));
        const FQuat Sleeve=Torso*Bank(4.15+4.1*Tell+.65*Lean)*Tilt(-4.7-13.*Tell);
        const FQuat ForeR=Torso*Yaw(-7.4-26.3*Tell)*Tilt(-5.9-87.1*Tell-.91*Breath)*Bank(3.36-11.4*Tell);
        const FQuat HandR=ForeR*Bank(-2.6-36.*Tell)*Tilt(3.91-3.66*Tell);
        Set(JArmR,JClavR,Sleeve);
        Set(JFoldR,JArmR,Blend(Sleeve,ForeR,.447));
        Set(JElbowR,JArmR,ForeR);
        Set(JHandR,JElbowR,HandR);
        Set(JEndsR,JHandR,HandR*Bank(-3.47-7.4*Tell));
        // Convert component-space solutions back through the imported axes.
        // The reference copy also accommodates an FBX importer wrapper root.
        TArray<FTransform,TInlineAllocator<24>> Posed;
        Posed.Append(Reference.GetData(),Reference.Num());
        for(int32 J=0;J<JCount;++J){
            auto& Transform=Posed[Joint[J]];
            Transform.SetLocation(P[J]);
            Transform.SetRotation((Q[J]*Transform.GetRotation()).GetNormalized());
        }
        const auto& Ref=Model->GetRefSkeleton();
        for(int32 I=0;I<Posed.Num();++I){
            const int32 Parent=Ref.GetParentIndex(I);
            auto& Bone=Body->BoneSpaceTransforms[I];
            Bone=Parent<0?Posed[I]:Posed[I].GetRelativeTransform(Posed[Parent]);
            Bone.NormalizeRotation();
        }
        Expression(Body,Model,Lips,Time,Line,Read,Mix,Lids*Mix);
        Body->MarkRefreshTransformDirty();
        // Framing is independent of the moving face, with the wheel in view
        // and the right third left clear for the three dialogue choices.
        Centre=Master+FVector(19.,26.,151.);
        return true;
    }
};
