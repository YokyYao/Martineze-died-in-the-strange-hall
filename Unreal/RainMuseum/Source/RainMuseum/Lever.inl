// In grip space X points through the door, Y along the lever, Z up.
// The hand and the metal are evaluated from the same centre, hinge and latch.
namespace Archive {
struct FLever {
    FQuat Swing,Depress;
    FVector Hinge,Stem,Bar;
    FLever(const RainWalk::Door& g,int j,int side,float t){
        const double angle=g.thetaAt(t);
        const double force=g.pressAt(t);
        if(j==0){
            Hinge=Site(side*1.012,0,4.06);
            const auto hub=Site(side*.123,2.,4.);
            Swing=Orient(-side*angle,0,0);
            Depress=Orient(0,0,-side*.52*force);
            Stem=Hinge+Swing.RotateVector(hub-Hinge);
            Bar=Stem+rotation().RotateVector(FVector(-26.6,side*16.6,0.));
        }else{
            Hinge=Site(g.x-.8,0,-4.);
            Swing=Orient(-angle,0,0);
            Depress=FQuat(FVector::ForwardVector,.429*force);
            Stem=Hinge+Swing.RotateVector(FVector(0.,135.4,123.2));
            Bar=Stem+rotation().RotateVector(FVector(22.1,-15.9,0.));
        }
    }
    FQuat rotation()const{return Swing*Depress;}
};
}
void ARainPlayer::FitGloves(){
    auto glove=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Archive/Actors/SK_Grasp.SK_Grasp"));
    auto cloth=Play->Get(TEXT("SM_Cuff"));
    if(!glove||!glove->GetSkeleton()||!cloth){UE_LOG(LogTemp,Error,TEXT("Missing first-person materials"));return;}
    UStaticMeshComponent* reference=cloth->GetStaticMeshComponent();
    for(auto* sleeve:{RightSleeve.Get(),LeftSleeve.Get()}){
        sleeve->SetStaticMesh(reference->GetStaticMesh());
        for(int k=0;k<reference->GetNumMaterials();k++)sleeve->SetMaterial(k,reference->GetMaterial(k));
    }
    for(auto* hand:{RightGlove.Get(),LeftGlove.Get()}){
        hand->SetSkinnedAssetAndUpdate(glove,true);
        hand->MorphTargetWeights.Init(0,glove->GetMorphTargets().Num());
        hand->SetBoundsScale(1.58f);
    }
    UE_LOG(LogTemp,Display,TEXT("RAIN_GRIP %d shapes / %d materials"),glove->GetMorphTargets().Num(),reference->GetNumMaterials());
}
void ARainPlayer::PushLever(FVector& Eye,FRotator& Gaze,float& Field){
    const auto& S=Play->Room;int j=S.held;
    bool active=j>=0&&!Play->bAerial&&!S.survey&&!S.notes&&S.target<0;
    auto mesh=Cast<USkeletalMesh>(RightGlove->GetSkinnedAsset());
    if(!active||!mesh){
        RightGlove->SetVisibility(false);LeftGlove->SetVisibility(false);
        RightSleeve->SetVisibility(false);LeftSleeve->SetVisibility(false);
        return;
    }
    const auto& g=S.door[j];
    const bool gate=j==0;
    const float t=g.t;
    auto smooth=[](float x){return RainWalk::fade(x);};
    const float attention=smooth(t/.308f)*(1.f-smooth((t-.498f)/.449f));
    const float lean=smooth((t-.244f)/.346f)*(1.f-smooth((t-.593f)/.281f));
    const FQuat base=gate?FQuat::Identity:FQuat(FVector::UpVector,PI);
    const float shift=FMath::Sin(PI*lean);
    Eye+=base.RotateVector(FVector(10.8*lean,gate?.36*shift:-2.47*lean,
                             gate?5.76*attention+2.9*lean:-5.18*attention-2.78*lean));
    auto goal=gate?Site(.008,1.956-.045*g.press(),4.196):Site(g.x+.318,1.279-.049*g.press(),-4.134);
    goal+=base.RotateVector(FVector(17.1*lean,0.,0.));
    FRotator focus=(goal-Eye).Rotation();
    focus.Roll=gate?.73*shift:1.27*shift;
    Gaze=FQuat::Slerp(Gaze.Quaternion(),focus.Quaternion(),attention).Rotator();
    Field=FMath::Lerp(Field,gate?87.5f:78.1f,attention);
    // Keep a palm on each half of the heavy double gate. The single
    // library door has one lever on the near side and needs only one hand.
    for(int side:{1,-1}){
        auto hand=side>0?RightGlove.Get():LeftGlove.Get();
        auto sleeve=side>0?RightSleeve.Get():LeftSleeve.Get();
        float u=t-(side<0?.021f:0.f);
        bool present=(side>0||gate)&&u>.082f&&u<.768f;
        hand->SetVisibility(present);sleeve->SetVisibility(present);
        if(!present)continue;
        const auto& targets=mesh->GetMorphTargets();
        float open=1.f-smooth((u-.262f)/.063f)+smooth((u-.496f)/.064f);
        open=FMath::Clamp(open,0.f,1.f);
        hand->ActiveMorphTargets.Reset();
        for(int h=0;h<targets.Num();h++){
            float a=targets[h]->GetName().EndsWith(TEXT("Uncurl"))?1.f-FMath::Abs(2.f*open-1.f):FMath::Max(0.f,2.f*open-1.f);
            hand->MorphTargetWeights[h]=a;
            if(a>.0001f)hand->ActiveMorphTargets.Add(targets[h],h);
        }
        // The grip travels exactly with the bar until the thumb comes free.
        // Once released, allow the heavy leaf to swing past the withdrawing hand.
        float follow=t;
        if(t>.561f)follow=.561f+.032f*(1.f-FMath::Exp(-31.25f*(t-.561f)));
        const Archive::FLever lever(g,j,side,follow);
        double scale=gate?1.:.956;
        float reach=smooth((u-.086f)/.158f);
        float letGo=smooth((u-.594f)/.163f);
        float charge=reach*(1.-letGo);
        const auto hold=lever.rotation()*base*FQuat(FVector::RightVector,gate?-.688:.043);
        const auto rest=base*FQuat(FVector::UpVector,-side*.16)*FQuat(FVector::RightVector,gate?-.294:.246);
        const auto rotation=FQuat::Slerp(rest,hold,charge).GetNormalized();
        float lift=1.f-smooth((u-.226f)/.059f)+smooth((u-.536f)/.064f);
        // Approach from above, with a little radial clearance on the
        // outside of the fingers and the leather thumb below the bar.
        auto contact=lever.Bar+hold.RotateVector(FVector(-.5*lift,0.,7.7*lift));
        FVector right=Gaze.Quaternion().GetRightVector();
        FVector down=Gaze.Quaternion().GetUpVector();
        FVector low=Eye+base.GetForwardVector()*16.+right*(side*(gate?36.:24.))-down*57.;
        FVector mid=Eye+base.RotateVector(FVector(17.,side*(gate?33.5:8.4),gate?19.7:-13.));
        // Quadratic in space: the elbow first brings the wrist up in front
        // of the coat, then the palm advances over the top of the handle.
        FVector point=FMath::Lerp(FMath::Lerp(low,mid,charge),FMath::Lerp(mid,contact,charge),charge);
        point+=base.RotateVector(FVector(0.,side*2.73*FMath::Sin(charge*PI),0.));
        hand->SetWorldTransform(FTransform(rotation,point,FVector(scale,scale*side,scale)));
        hand->MarkRefreshTransformDirty();
        const auto wrist=point+rotation.RotateVector(FVector(-9.83,1.14*side,1.22)*scale);
        const auto elbow=Eye+base.RotateVector(FVector(6.23,side*(gate?31.6:23.9),gate?-29.6:-58.7));
        const auto direction=(elbow-wrist).GetSafeNormal();
        FQuat cuff=FRotationMatrix::MakeFromYZ(direction,base.GetUpVector()).ToQuat();
        sleeve->SetWorldTransform(FTransform(cuff,wrist,FVector(scale,1.15,scale)));
    }
    if(t>.301f&&t<.665f){
        Play->FocusPlane=FVector::Dist(goal,Eye);
        Play->BlurFraction=.00176f*smooth((t-.301f)/.084f)*smooth((.665f-t)/.146f);
    }
}
