#include "Handwork.inl"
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
    Archive::FHandwork::Install(RightGlove.Get());
    UE_LOG(LogTemp,Display,TEXT("RAIN_GRIP %d shapes / %d materials"),glove->GetMorphTargets().Num(),reference->GetNumMaterials());
}
void ARainPlayer::PushLever(FVector& Eye,FRotator& Gaze,float& Field){
    const auto& S=Play->Room;int j=S.held;
    if(auto* Fine=Archive::FHandwork::Fine(RightGlove.Get()))Fine->SetVisibility(false);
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
    const float attention=smooth(t/.295f)*(1.f-smooth((t-.494f)/.446f));
    const float lean=smooth((t-.246f)/.319f)*(1.f-smooth((t-.594f)/.29f));
    const FQuat base=gate?FQuat::Identity:FQuat(FVector::UpVector,PI);
    const float shift=FMath::Sin(PI*lean);
    const float push=smooth((t-.377f)/.217f)*(1.f-smooth((t-.623f)/.291f));
    // The lower lever is 33 cm to the player's left when looking into the
    // study. Shift the left shoulder towards it, instead of reaching across
    // the chest with the opposite hand.
    Eye+=base.RotateVector(FVector(7.4*lean+(gate?2.73:9.47)*push,gate?.49*shift+.93*push:-5.34*lean-1.63*push,
                             gate?4.65*attention+2.25*lean:-5.27*attention-3.26*lean));
    const auto held=Archive::FLever(g,j,1,t);
    const auto facing=gate?Site(.017,1.957,4.181):Site(g.x+.329,1.267,-4.116);
    const FVector latch=gate?FVector(held.Bar.X,1.18,held.Bar.Z-2.35):held.Bar+FVector(0,-4.21,3.27);
    FVector goal=FMath::Lerp(facing,latch,gate?.594:.667);
    FRotator focus=(goal-Eye).Rotation();
    focus.Roll=(gate?.47:-.83)*shift-(gate?.63:-1.28)*push;
    Gaze=FQuat::Slerp(Gaze.Quaternion(),focus.Quaternion(),attention).Rotator();
    Field=FMath::Lerp(Field,gate?88.f:75.4f,attention);
    for(int side:{1,-1}){
        auto hand=side>0?RightGlove.Get():LeftGlove.Get();
        auto sleeve=side>0?RightSleeve.Get():LeftSleeve.Get();
        const float trail=gate&&side<0?.023f:0.f;
        const float walk=RainWalk::sat(g.travel/1.07f);
        const float reach=Archive::FHandwork::Ease(t,.068f+trail+.039f*walk,.236f+.46f*trail+.018f*walk);
        const float release=Archive::FHandwork::Ease(t,.594f+trail,.789f+trail);
        const float charge=reach*(1.f-release);
        const bool present=(gate||side<0)&&charge>.0005f;
        hand->SetVisibility(present);sleeve->SetVisibility(present);
        if(!present)continue;
        // The open pads slide down the near arc. Close before either latch
        // moves, and let the thumb clear before the hand rises off the bar.
        const float close=Archive::FHandwork::Ease(t,.274f+.29f*trail,.320f+.22f*trail);
        const float spread=Archive::FHandwork::Ease(t,.477f+.39f*trail,.533f+.39f*trail);
        const float open=(1.f-close+spread)*(.55f+.45f*smooth(charge/.764f));
        Archive::FHandwork::Bend(hand,open);
        float follow=t;
        if(t>.564f)follow=.564f+.018f*(1.f-FMath::Exp(-55.556f*(t-.564f)));
        const Archive::FLever lever(g,j,side,follow);
        const double scale=gate?.998:.949;
        const double wristAngle=gate?-.578-.059*(side<0)-.108*close-.049*g.press()+.077*spread:
                                     .156+.050*close+.103*g.press()-.074*spread;
        const FQuat hold=lever.rotation()*base*FQuat(FVector::RightVector,wristAngle);
        const FQuat rest=base*FQuat(FVector::UpVector,side*(gate?-.264:-.293))*
                         FQuat(FVector::RightVector,gate?-.243:.194)*
                         FQuat(FVector::ForwardVector,side*(gate?.224:.32));
        const FQuat rotation=FQuat::Slerp(rest,hold,smooth(charge/.961f)).GetNormalized();
        const float lift=1.f-Archive::FHandwork::Ease(t,.211f+.42f*trail,.284f+.27f*trail)
                            +Archive::FHandwork::Ease(t,.535f+.39f*trail,.606f+.35f*trail);
        const FVector contact=lever.Bar+hold.RotateVector(FVector(-.68*lift,gate?(side>0?-1.04:.68):.43,7.43*lift));
        const FQuat view=Gaze.Quaternion();
        const FVector low=Eye+view.RotateVector(FVector(18.4,side*(gate?34.6:27.3),-42.8));
        const FVector raised=Eye+base.RotateVector(FVector(16.3,side*(gate?30.1:28.7),
                                                             gate?(side>0?14.8:12.4):-10.3));
        const float carry=FMath::Sin(charge*PI);
        FVector point=Archive::FHandwork::Arc(low,raised,contact,charge);
        point+=base.RotateVector(FVector(-2.68*release,side*(3.11+1.66*release),1.81*release))*carry;
        hand->SetWorldTransform(FTransform(rotation,point,FVector(scale,scale*side,scale)));
        hand->MarkRefreshTransformDirty();
        const auto wrist=point+rotation.RotateVector(FVector(-9.83,1.14*side,1.22)*scale);
        const auto elbow=Eye+base.RotateVector(FVector(.35+4.17*push,side*((gate?31.1-11.6*g.press():28.1)+4.52*carry+2.1*push),
                                   (gate?-22.4:-25.2)+4.46*push-3.5*carry-1.63*trail/.023));
        const FVector seamUp=(rotation.GetUpVector()*.69+base.GetUpVector()*.31).GetSafeNormal();
        Archive::FHandwork::Cuff(sleeve,wrist,elbow,seamUp,scale,side,1.01);
    }
    if(t>.301f&&t<.665f){
        Play->FocusPlane=FVector::Dist(goal,Eye);
        Play->BlurFraction=.00176f*smooth((t-.301f)/.084f)*smooth((.665f-t)/.146f);
    }
}
