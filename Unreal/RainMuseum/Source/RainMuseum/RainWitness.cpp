#include "RainWitness.h"
#include "Companion.h"
#include "Transit.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/MorphTarget.h"
#include "Math/UnrealMathUtility.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace Guest {
struct FPaceKey {
    float advance,across,rise;
    FQuat q[14];
};
#include "Footwork.inl"
struct FTurn { float Start,Stop; double Basis,Angle; };
struct FChange { float Side,Drop,Blend,Yaw; FQuat q[6]; };
#include "Pivot.inl"
static_assert(UE_ARRAY_COUNT(Changes)==UE_ARRAY_COUNT(CompassTurns));
struct FFootTurn {
    const FChange *Left=nullptr,*Right=nullptr;
    int DrapeKey=0;
    float Part=0,Phase=0,Weight=0,Sign=0;
    double Yaw=CompassTurns[0].Basis;
    explicit FFootTurn(float time){
        for(int j=0;j<int(UE_ARRAY_COUNT(CompassTurns));++j){
            auto& t=CompassTurns[j];
            if(time<t.Start)break;
            if(time>t.Stop){Yaw=t.Basis+t.Angle;continue;}
            Phase=(time-t.Start)/(t.Stop-t.Start);
            int intervals=UE_ARRAY_COUNT(Changes[0])-1;
            float key=Phase*intervals;
            int id=FMath::Clamp(int(key),0,intervals-1);
            Part=key-id;
            DrapeKey=UE_ARRAY_COUNT(Stride)+j*(intervals+1)+id;
            Left=&Changes[j][id];Right=Left+1;
            Sign=t.Angle<0?-1.f:1.f;
            Weight=FMath::Lerp(Left->Blend,Right->Blend,Part);
            Yaw=t.Basis+FMath::Lerp(Left->Yaw,Right->Yaw,Part);
            break;
        }
    }
};
const FName Names[]={TEXT("waist"),TEXT("torso"),TEXT("ArmR"),TEXT("SleeveR"),TEXT("LegR"),TEXT("ShinR"),TEXT("BootR"),TEXT("hemR"),
                     TEXT("ArmL"),TEXT("SleeveL"),TEXT("LegL"),TEXT("ShinL"),TEXT("BootL"),TEXT("hemL"),TEXT("head")};
const TCHAR* Features[]={TEXT("Jaw"),TEXT("Round"),TEXT("Blink"),TEXT("Concern"),TEXT("WindEast"),TEXT("WindWest"),
                         TEXT("ReflectRight"),TEXT("ReflectLeft"),TEXT("Spread"),TEXT("Press"),TEXT("Soften"),
                         TEXT("OpenLids"),TEXT("TightenLids"),TEXT("SmileLeft"),TEXT("SmileRight"),
                         TEXT("Frown"),TEXT("Breath"),TEXT("ChinRaise"),TEXT("Wince")};
float S(float a,float b,float v){float u=FMath::Clamp((v-a)/(b-a),0.f,1.f);return u*u*(3.f-2.f*u);}
float pulse(float t,float mid,float span){return FMath::Exp(-FMath::Square((t-mid)/span));}
FQuat X(double t){return FQuat(FVector::ForwardVector,t);}
FQuat Y(double t){return FQuat(FVector::RightVector,t);}
FQuat Z(double t){return FQuat(FVector::UpVector,t);}
FQuat local(double x,double y,double z){return Z(z)*Y(y)*X(x);}
FQuat between(FQuat a,FQuat b,float f){return FQuat::Slerp(a,b,f).GetNormalized();}
FVector position(double t){return FVector(177.-138.6*t,-152.7+4.1*t,0);}
// Solve the elbow on the inside of the reaching arc. The middle and ring
// fingertips stay on either side of a brass lip while her shoulders breathe.
// Lengths use the actual centimetre bind of the left sleeve and gloved hand.
void FindRail(const FVector& shoulder,const FVector& origin,const FQuat& facing,
              double upperLength,float amount,FQuat& upper,FQuat& fore){
    float mix=S(.021f,.94f,amount);
    if(mix<.0001f||upperLength<1.)return;
    FVector pad(2.287,-.53,-40.78);
    FVector touch(193.83,-212.83+18.6*(1.-mix),139.211);
    FVector target=facing.UnrotateVector(touch-origin);
    FVector path=target-shoulder;
    double len=FMath::Max(path.Size(),.01);
    FVector along=path/len;
    FVector normal=FVector::VectorPlaneProject(FVector(-.16,0.,-1.),along).GetSafeNormal();
    double advance=FMath::Clamp((len*len+upperLength*upperLength-pad.SizeSquared())/(2.*len),0.,upperLength);
    FVector delta=along*advance+normal*FMath::Sqrt(FMath::Max(0.,upperLength*upperLength-advance*advance));
    auto fit=[](const FQuat& q,const FVector& src,const FVector& dst){
        return (FQuat::FindBetweenNormals(q.RotateVector(src.GetSafeNormal()),dst.GetSafeNormal())*q).GetNormalized();
    };
    upper=between(upper,fit(upper,FVector(0.,0.,-1.),delta),mix);
    fore=between(fore,fit(fore,pad,path-delta),mix);
}
}
ARainWitness::ARainWitness(){
    PrimaryActorTick.bCanEverTick=false;
    Body=CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Lover"));
    Body->SetMobility(EComponentMobility::Movable);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetGenerateOverlapEvents(false);
    Body->SetCastShadow(true);
    Body->SetBoundsScale(1.37f);
    RootComponent=Body;
    auto Practical=[this](const TCHAR* id,FVector local,FLinearColor tint,float power){
        auto lamp=CreateDefaultSubobject<UPointLightComponent>(id);
        lamp->SetupAttachment(Body);lamp->SetRelativeLocation(local);
        lamp->SetLightColor(tint);lamp->SetIntensityUnits(ELightUnits::Lumens);lamp->SetIntensity(power);
        lamp->SetAttenuationRadius(145);lamp->SetSourceRadius(18);lamp->SetCastShadows(false);
        return lamp;
    };
    Fill=Practical(TEXT("Bounce"),FVector(-39.,51.,185.),FLinearColor(.86,.815,.731),2.82);
    Edge=Practical(TEXT("Hair light"),FVector(39.,-34.,174.),FLinearColor(.368,.722,.945),6.17);
    Voice=CreateDefaultSubobject<UAudioComponent>(TEXT("Voice"));
    Voice->SetupAttachment(Body);Voice->SetRelativeLocation(FVector(0.,0.,157.));
    Voice->bAutoActivate=false;
    SetActorEnableCollision(false);
}
void ARainWitness::BeginPlay(){
    Super::BeginPlay();
    auto dress=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Archive/Actors/SK_Lover.SK_Lover"));
    if(!dress){SetActorHiddenInGame(true);return;}
    Body->SetSkinnedAssetAndUpdate(dress,true);
    // The garment and curls share a tightly packed 8K atlas. Low mips bleed
    // across UV islands on her shoulder when the saloon comes into view.
    Body->PrestreamTextures(24.f,true);
    auto& skeleton=dress->GetRefSkeleton();
    for(int i=0;i<skeleton.GetNum();++i){
        int parent=skeleton.GetParentIndex(i);
        FTransform rest=skeleton.GetRefBonePose()[i];
        if(parent>=0)rest=rest*Reference[parent];
        Reference.Add(rest);
        UE_LOG(LogTemp,Display,TEXT("RAIN_BONE %s %d %s %s"),*skeleton.GetBoneName(i).ToString(),i,*rest.GetLocation().ToString(),*rest.GetScale3D().ToString());
    }
    for(const auto& name:Guest::Names){
        int i=Body->GetBoneIndex(name);Joint.Add(i);
        if(i==INDEX_NONE){UE_LOG(LogTemp,Error,TEXT("Missing joint %s"),*name.ToString());Reference.Reset();return;}
    }
    const auto& morphs=dress->GetMorphTargets();
    Body->MorphTargetWeights.Init(0,morphs.Num());
    Expression.Init(-1,UE_ARRAY_COUNT(Guest::Features));
    Cloth.Init(-1,1+UE_ARRAY_COUNT(Guest::Drape[0]));
    for(int m=0;m<Body->GetNumMaterials();m++)if(auto Surface=Body->GetMaterial(m)){
        if(Surface->GetName().EndsWith(TEXT("Lover_face")))Eyes=Body->CreateDynamicMaterialInstance(m);
    }
    for(int k=0;k<morphs.Num();k++){
        auto id=morphs[k]->GetName();
        UE_LOG(LogTemp,Display,TEXT("RAIN_EXPRESSION %s"),*id);
        if(id.EndsWith(TEXT("WritingGrip")))WritingGrip=k;
        for(int j=0;j<int(UE_ARRAY_COUNT(Guest::Features));j++)if(id.EndsWith(Guest::Features[j]))Expression[j]=k;
        for(int j=0;j<Cloth.Num();j++)if(id.EndsWith(FString::Printf(TEXT("Fold%02d"),j)))Cloth[j]=k;
    }
    if(Cloth.Contains(-1)||Expression.Contains(-1))
        UE_LOG(LogTemp,Error,TEXT("RainMuseum: incomplete facial, hand or wardrobe blend targets"));
    UE_LOG(LogTemp,Display,TEXT("RAIN_CAST %d joints %d targets %d slots"),Reference.Num(),morphs.Num(),Body->GetNumMaterials());
}
void ARainWitness::KeepCostumeSharp(){
    // Renew only during the performance. Let the atlas stream out again
    // when the next room has no close character.
    const float now=float(GetWorld()->GetRealTimeSeconds());
    if(CostumeRefresh<=now){
        Body->PrestreamTextures(19.f,true);
        CostumeRefresh=now+9.f;
    }
}
void ARainWitness::Express(FRainArticulation Lips,float Blink,float Think,float Warmth,float Right,float Left,int Key,float Part,float Walking){
    auto mesh=Cast<USkeletalMesh>(Body->GetSkinnedAsset());
    if(!mesh||Expression.Num()!=UE_ARRAY_COUNT(Guest::Features))return;
    auto& morphs=mesh->GetMorphTargets();
    typedef RainWalk::Acting Mark;
    const float* expressionWeights=Feeling.value;
    const float active=(1.f-Blink)*(1.f-Blink);
    const float express=1.f-.347f*Lips.Funnel-.132f*Lips.Jaw;
    if(Lips.Jaw<.006f&&Lips.Seal<.04f&&Lips.Funnel<.05f){
        Lips.Jaw=Feeling.parted;
        Lips.Seal=Feeling.held*(1-Lips.Jaw);
    }
    const float a[]={Lips.Jaw,Lips.Funnel,Blink,Think*(1-Blink),FMath::Max(0.f,Overlap),FMath::Max(0.f,-Overlap),Right,Left,
                     Lips.Spread,Lips.Seal,Warmth*(1-Blink)*.521f,
                     expressionWeights[Mark::OpenLids]*active,expressionWeights[Mark::TightenLids]*active,
                     expressionWeights[Mark::SmileLeft]*express,expressionWeights[Mark::SmileRight]*express,
                     expressionWeights[Mark::Frown]*express*.681f,expressionWeights[Mark::Breath],expressionWeights[Mark::ChinRaise]*.79f,expressionWeights[Mark::Wince]*active};
    static_assert(UE_ARRAY_COUNT(a)==UE_ARRAY_COUNT(Guest::Features));
    Body->ActiveMorphTargets.Reset();
    if(Body->MorphTargetWeights.IsValidIndex(WritingGrip))Body->MorphTargetWeights[WritingGrip]=0.f;
    for(int i=0;i<int(UE_ARRAY_COUNT(a));++i){
        int k=Expression[i];
        if(k>=0&&k<Body->MorphTargetWeights.Num()&&morphs.IsValidIndex(k)){
            Body->MorphTargetWeights[k]=FMath::Clamp(a[i],0.f,1.f);
            if(a[i]>.0001f)Body->ActiveMorphTargets.Add(morphs[k],k);
        }
    }
    // Each signed mode deforms the complete panel including the hem piping.
    // Unlike a static pose this follows the knee, the raised heel and the
    // cloth's delayed return together. No allocations or solver in the tick.
    static_assert(UE_ARRAY_COUNT(Guest::Drape)==UE_ARRAY_COUNT(Guest::Stride)+
                  UE_ARRAY_COUNT(Guest::Changes)*UE_ARRAY_COUNT(Guest::Changes[0]));
    for(int j=0;j<Cloth.Num();++j){
        int k=Cloth[j];
        if(!Body->MorphTargetWeights.IsValidIndex(k)||!morphs.IsValidIndex(k))continue;
        float v=j==0?1.f:FMath::Lerp(Guest::Drape[Key][j-1],Guest::Drape[Key+1][j-1],Part);
        v=FMath::Clamp(v*Walking,-1.f,1.f);
        Body->MorphTargetWeights[k]=v;
        if(FMath::Abs(v)>.0001f)Body->ActiveMorphTargets.Add(morphs[k],k);
    }
}
FVector ARainWitness::LookAt() const{
    return GetActorLocation()+GetActorQuat().RotateVector(FVector(0.,5.5,158.3));
}
float ARainWitness::Distance(const FVector& Eye)const{return FVector::Dist2D(GetActorLocation(),Eye);}
bool ARainWitness::WithinReach(const FVector& Eye,const FVector& Forward) const {
    return Ready()&&Eye.Y>-213&&Eye.Y<226&&Eye.X<386&&Eye.X>-278&&
        Distance(Eye)<251&&FVector::DotProduct((LookAt()-Eye).GetSafeNormal(),Forward)>.515;
}
void ARainWitness::Perform(float dt,const FVector& Eye,bool bTalking,FRainArticulation Mouth,float SampleTime,int Topic,float At,bool Passenger,
                           const Voyage::FCompanion* Companion){
    using namespace Guest;
    if(DrawingPencil&&DrawingPencil->IsVisible())DrawingPencil->SetVisibility(false);
    if(!IsHidden()&&Distance(Eye)<370.)KeepCostumeSharp();
    if(!Ready()||Reference.Num()!=Body->BoneSpaceTransforms.Num())return;
    LastStep=-1;
    float previousPatrol=Patrol;
    bool frozen=SampleTime>=0;
    float beforeGaze=Gaze,beforeSettle=Settle;
    if(frozen){if(!Passenger&&!Companion)Life=Patrol=SampleTime;}
    else{
        Life+=dt;
        bool corridor=Eye.X>2&&Eye.X<215&&FMath::Abs(Eye.Y+151)<82;
        Speed=FMath::FInterpTo(Speed,(bTalking||corridor)?0.f:1.f,dt,11.f);
        Patrol+=dt*Speed;
    }
    float now=Passenger?7.823f:FMath::Fmod(Patrol,22.f);
    if(Companion)now=7.f;
    float walkTime=now<11.f?now-3.11f:now-14.04f;
    float u=FMath::Clamp((walkTime-WalkStart)/WalkDuration,0.f,1.f);
    float weight=S(-.53f,.064f,walkTime)*S(2.51f,1.96f,walkTime);
    float grounded=S(-.69f,WalkStart,walkTime)*S(2.626f,2.375f,walkTime);
    int count=UE_ARRAY_COUNT(Stride);
    float raw=u*(count-1);
    if(Companion){
        // Two consecutive contacts of the same boot in the captured stride.
        // Sample by measured root travel instead of elapsed wall time.
        constexpr int First=35,Last=105;
        static_assert(Last<UE_ARRAY_COUNT(Stride));
        const float span=Stride[Last].advance-Stride[First].advance;
        const float progress=Stride[First].advance+FMath::Fmod(Companion->Distance/138.66f,span);
        int k=First;
        while(k+1<Last&&Stride[k+1].advance<progress)++k;
        raw=k+FMath::Clamp((progress-Stride[k].advance)/FMath::Max(.0001f,Stride[k+1].advance-Stride[k].advance),0.f,1.f);
    }
    int i=FMath::Clamp((int)raw,0,count-2);
    auto& a=Stride[i];auto& b=Stride[i+1];float f=raw-i;
    const float Seam=Companion?S(92.f,105.f,raw):0.f;
    const int Earlier=FMath::Max(0,i-70);
    float d=FMath::Lerp(a.advance,b.advance,f);
    if(now>=11)d=1-d;
    FVector origin=position(d);
    // Turn into the track before weight transfers. Facing must follow the
    // exact slant of position() or the supporting boot skates sideways.
    FFootTurn pivot(now);
    double yaw=pivot.Yaw;
    float listening=Passenger?RainWalk::Transit::attention(SampleTime):0;
    if(Passenger){
        origin=FVector(33.,47.,-194.83);
        yaw=-1.417-.554*listening+1.105*RainWalk::fade((SampleTime-8.041f)/6.18f);
    }
    if(Companion){
        origin=Companion->Feet;
        yaw=FMath::DegreesToRadians(Companion->Heading);
    }
    FVector toEye=Eye-origin;
    float dist=toEye.Size2D();
    float attention=(bTalking?1.f:S(298,121,dist))*(Eye.X<394?1.f:0.f);
    if(Passenger)attention=listening;
    Settle=frozen?(bTalking?1.f:0.f):FMath::FInterpTo(Settle,bTalking||Speed<.42f?1.f:0.f,dt,6.f);
    weight*=1-Settle;
    grounded*=1-Settle;
    float pivotLoad=pivot.Weight*(1-Settle);
    if(Companion){
        weight=grounded=Companion->Weight;
        pivotLoad=0.f;
        attention=.79f*(1.f-weight);
    }
    if(!frozen&&!Passenger&&!bTalking&&pivotLoad>.8f&&Speed>.51f){
        // The quieter shuffle is emitted on loading the second foot.
        for(const auto& change:CompassTurns){
            float scuff=FMath::Lerp(change.Start,change.Stop,.69f);
            if(now>=scuff&&now-(Patrol-previousPatrol)<scuff)LastStep=change.Angle>0?5:4;
        }
    }
    if(!frozen&&!Passenger&&!bTalking&&weight>.38f&&Speed>.51f){
        // The same four contact times drive sound, sole roll and knee extension.
        for(int k=0;k<int(UE_ARRAY_COUNT(Strike));k++){
            if(walkTime>=Strike[k]&&walkTime-(Patrol-previousPatrol)<Strike[k])LastStep=k;
        }
    }
    float proximity=FMath::Min(1.f,attention*(1-weight*.763f));
    float desired=FMath::Atan2(toEye.Y,toEye.X);
    float diff=FMath::UnwindRadians(desired-float(yaw));
    if(Companion)diff=FMath::Clamp(diff,-.56f,.56f);
    float goal=diff*proximity;
    // Keep interpolation local at the back-facing seam, without accumulating full turns.
    if(proximity>.8f&&FMath::Abs(diff)>PI-.525f&&FMath::Abs(Gaze)>1.42f&&Gaze*diff<0)
        goal=(diff+(Gaze>0?2.f:-2.f)*PI)*proximity;
    Gaze=frozen?goal:FMath::FInterpTo(Gaze,goal,dt,4.97f);
    double turn=Gaze*.58*(1-grounded)*(1-pivotLoad);
    if(bTalking)turn=Gaze*.727f;
    FQuat world=Z(yaw-PI*.5+turn);
    float sideShift=grounded*FMath::Lerp(a.across,b.across,f);
    if(Seam>0)sideShift=FMath::Lerp(sideShift,grounded*FMath::Lerp(Stride[Earlier].across,Stride[Earlier+1].across,f),Seam);
    if(pivotLoad>0)sideShift=FMath::Lerp(sideShift,FMath::Lerp(pivot.Left->Side,pivot.Right->Side,pivot.Part),pivotLoad);
    origin+=world.RotateVector(FVector(sideShift,0.,0.));
    SetActorLocationAndRotation(origin,world);
    float glance=Gaze-turn;
    float t=(Passenger||Companion)?SampleTime:Life;
    // Finish both reaches before the cycle wraps, with time for a small pause at contact.
    float curious=(S(.01f,.948f,now)*S(2.127f,1.137f,now)+S(18.117f,19.51f,now)*S(21.86f,20.04f,now))*(1-proximity);
    float musing=pulse(now,9.26,1.813)*(1-proximity);
    if(!frozen&&!Passenger&&!bTalking){
        if(weight>.56f&&Speed>.51f)RecentGesture=2;
        else if(curious>.82f)RecentGesture=1;
        else if(musing>.72f)RecentGesture=3;
    }
    float whisper=pulse(FMath::Fmod(t,5.7),2.31,.76)*(bTalking?1.f:0.f);
    // A small reaction to what she is saying. Eye motion begins before the head follows.
    float glanceGoal=0,reflect=0,speakWithHands=0;
    if(bTalking){
        switch(Topic){
        case 41:glanceGoal=-.152f*pulse(At,1.746,.493);reflect=.121f*pulse(At,2.263,.539);speakWithHands=.411f*pulse(At,.921,.712);break;
        case 43:glanceGoal=.298f*pulse(At,.432,.461);reflect=.072f*pulse(At,1.47,.613);speakWithHands=.61f*pulse(At,1.904,.571);break;
        case -3:
            // Stay with the other speaker, then acknowledge the end of the sentence.
            glanceGoal=-.047f*pulse(At,.437,.21);
            reflect=.057f*pulse(At,1.086,.232)-.024f*pulse(At,1.491,.287);
            break;
        case -2:glanceGoal=.17f*pulse(FMath::Fmod(At,3.4),.79,.61);reflect=.117f*pulse(FMath::Fmod(At,3.4),1.33,.95);break;
        case 45:glanceGoal=.287f*pulse(At,.84,.65);speakWithHands=.51f*pulse(At,2.193,.87);break;
        case 47:glanceGoal=.256f*pulse(At,.54,.64);reflect=.118f*pulse(At,2.545,.75);speakWithHands=.61f*pulse(At,2.3,.73);break;
        case 49:glanceGoal=-.201f*pulse(At,.934,.76);reflect=-.034f*pulse(At,2.824,.47);break;
        case 5:case 17:case 51:
            // Break eye contact as she pictures the table. Catch Tower's eyes
            // before "you" and let the smile fade when recognition hurts.
            glanceGoal=-.137f*pulse(At,1.514,.637)+.052f*pulse(At,2.436,.389);
            reflect=.121f*pulse(At,1.925,.893)-.046f*pulse(At,3.165,.498)+.084f*pulse(At,4.482,.519);
            speakWithHands=.194f*pulse(At,1.237,.611);break;
        case 15:case 19:case 55:
            glanceGoal=.183f*pulse(At,1.61,.794);
            reflect=.168f*pulse(At,2.371,.927)+.081f*pulse(At,3.987,.759);break;
        case 1:case 7:
            glanceGoal=-.261f*pulse(At,1.177,.666);
            reflect=.097f*pulse(At,2.54,.748);speakWithHands=.39f*pulse(At,2.281,.788);break;
        case 21:case 29:glanceGoal=-.34f*pulse(At,1.17,.91);reflect=.084f*pulse(At,.38,.36);break;
        case 23:case 31:glanceGoal=.263f*pulse(At,.92,.803);speakWithHands=.69f*pulse(At,1.711,.98);break;
        case 25:case 27:reflect=.139f*pulse(At,.921,.751);speakWithHands=.26f*pulse(At,2.084,.609);break;
        case 33:case 35:glanceGoal=-.213f*pulse(At,1.36,1.04);reflect=-.071f*pulse(At,1.78,1.113);break;
        case 54:
            glanceGoal=.185f*pulse(At,.081,.247)-.117f*pulse(At,1.549,.402);
            reflect=-.119f*pulse(At,.173,.282)+.124f*pulse(At,1.55,.514);
            speakWithHands=.461f*pulse(At,.394,.307);break;
        case 52:
            glanceGoal=-.412f*pulse(At,.599,.661);
            reflect=-.083f*pulse(At,.734,.677)+.061f*pulse(At,2.392,.492);
            speakWithHands=.542f*pulse(At,1.19,.711);break;
        case 53:
            glanceGoal=.074f*pulse(At,1.71,.388);
            reflect=.137f*pulse(At,.272,.19)-.077f*pulse(At,.73,.476);
            speakWithHands=.36f*pulse(At,.714,.385);break;
        case 37:case 39:reflect=.109f*pulse(At,.901,.73);speakWithHands=.481f*pulse(At,.86,.81);break;
        default:break;
        }
    }
    auto settle=[dt](float from,float to,float rate){return to+(from-to)*FMath::Exp(-rate*dt);};
    Aside=settle(Aside,glanceGoal,8.45f);
    Attend=settle(Attend,reflect,8.86f);
    Tell=settle(Tell,speakWithHands,9.08f);
    float sigh=.5+.5*FMath::Sin(t*2.479);
    float nod=FMath::Sin(t*3.017)*.019+whisper*.077;
    float shift=.036*FMath::Sin(t*1.74);
    // Work in component coordinates. Compose local poses against the imported reference axes.
    FQuat pose[15];
    pose[0]=local(.008,shift*.4,shift);
    pose[1]=local(-.018-sigh*.015-curious*.096,.022*FMath::Sin(1.464*t),glance*.347-.247*curious+.361*Aside);
    pose[14]=local(-.033+nod-Attend-.214*curious-.122*musing+FMath::Atan2(Eye.Z-origin.Z-161.,FMath::Max(dist,46.f))*proximity,
                   .038*FMath::Sin(1.83*t)+.116*musing+.077*whisper+Attend*.39,glance+Aside-.183*curious+.056*FMath::Sin(2.032*t));
    for(int side=0;side<2;++side){
        int k=side==0?1:-1;
        int base=2+6*side;
        float gesture=side==0?musing:curious;
        float lift=side==0?whisper:Tell;
        pose[base]=Z(glance*.313)*local(.074+.061*FMath::Sin(1.52*t+k)+.53*gesture+.32*lift,-k*(.21-.116*gesture),0);
        pose[base+1]=Z(glance*.313)*local(.343+.053*FMath::Sin(t*1.66+k)+.931*lift,-k*(.094-.176*lift),k*.039);
        if(!side){
            // Let the knuckles lead the hand up next to the cheek, never through the lips.
            const float flex=.037f*FMath::Sin(t*4.413f-.94f);
            pose[base+1]=between(pose[base+1],local(3.145+flex,-.263,-.056+.026*FMath::Sin(t*2.)),gesture);
        }
        else pose[base+1]=between(pose[base+1],local(2.081,-.078,-.244),gesture);
        pose[base+2]=local(k*.046,-.051*k,0);
        pose[base+3]=local(k*.026-.04,.014*k,0);
        pose[base+4]=local(0,0,-k*.139);
        pose[base+5]=local(.018*FMath::Cos(t*1.97+k),.014*FMath::Sin(t+.117*k),.013*FMath::Cos(t));
    }
    for(int j=0;j<14;j++){
        auto capture=between(a.q[j],b.q[j],f);
        if(Seam>0)capture=between(capture,between(Stride[Earlier].q[j],Stride[Earlier+1].q[j],f),Seam);
        bool leg=j==0||(j>=4&&j<=7)||j>=10;
        pose[j]=between(pose[j],capture,leg?grounded:weight);
    }
    pose[14]=Z(.061*FMath::Sin(t*3.73)*weight)*pose[14];
    float rise=FMath::Lerp(.13f*FMath::Sin(1.97*t),FMath::Lerp(a.rise,b.rise,f),grounded);
    if(Seam>0)rise+=grounded*Seam*(FMath::Lerp(Stride[Earlier].rise,Stride[Earlier+1].rise,f)-FMath::Lerp(a.rise,b.rise,f));
    if(pivotLoad>0.f){
        // The eyes lead, the shoulders follow, and the hem turns last.
        float lead=pivot.Sign*pivotLoad*FMath::Sin(PI*pivot.Phase);
        rise=FMath::Lerp(rise,FMath::Lerp(pivot.Left->Drop,pivot.Right->Drop,pivot.Part),pivotLoad);
        pose[0]=between(pose[0],FQuat::Identity,pivotLoad);
        pose[1]=Z(lead*.121)*pose[1];
        pose[14]=Z(lead*.284)*pose[14];
        for(int k=0;k<2;++k){
            int j=2+6*k;
            pose[j]=Z(lead*.063)*pose[j];
            pose[j+1]=Z(lead*.054)*pose[j+1];
            for(int offset=0;offset<3;++offset){
                int bone=k*3+offset;
                auto change=between(pivot.Left->q[bone],pivot.Right->q[bone],pivot.Part);
                pose[j+2+offset]=between(pose[j+2+offset],change,pivotLoad);
            }
            pose[j+5]=between(pose[j+5],Z(-lead*.128),pivotLoad);
        }
    }
    const auto& ref=Body->GetSkinnedAsset()->GetRefSkeleton();
    TArray<FTransform,TInlineAllocator<24>> temp;
    TArray<FQuat,TInlineAllocator<24>> rotation;
    for(int j=0;j<Reference.Num();++j){
        int node=Joint.IndexOfByKey(j);int parent=ref.GetParentIndex(j);
        auto adj=node==INDEX_NONE?FQuat::Identity:pose[node].GetNormalized();
        FTransform dst=Reference[j];
        FVector pos=dst.GetLocation();
        if(parent>=0){
            pos=temp[parent].GetLocation()+rotation[parent].RotateVector(pos-Reference[parent].GetLocation());
        }
        if(node==8&&curious>.021f&&!Passenger){
            double length=(Reference[Joint[9]].GetLocation()-Reference[j].GetLocation()).Size();
            FindRail(pos,origin,world,length,curious,pose[8],pose[9]);
            adj=pose[8];
        }
        if(j==Joint[0])pos.Z+=rise;
        dst.SetLocation(pos);dst.SetRotation((adj*dst.GetRotation()).GetNormalized());
        rotation.Add(adj);temp.Add(dst);
        Body->BoneSpaceTransforms[j]=parent<0?dst:dst.GetRelativeTransform(temp[parent]);
        Body->BoneSpaceTransforms[j].NormalizeRotation();
    }
    if(LastStep>=0){
        int heel=Joint[(LastStep&1)?6:12];
        FVector contact=temp[heel].GetLocation()+rotation[heel].RotateVector(FVector(0.,-5.05,-9.2));
        Footfall=origin+world.RotateVector(contact);
    }
    // A damped second-order response prevents the outer ringlets from tracking the hat rigidly.
    float newYaw=float(yaw)+Gaze;
    float drift=Starting||frozen?0.f:FMath::Clamp(FMath::UnwindRadians(newYaw-LastYaw)/FMath::Max(.003f,dt),-4.f,4.f);
    Starting=false;LastYaw=newYaw;
    float air=-.177f*drift+.091f*FMath::Sin(t*3.13f)+weight*.24f*FMath::Sin(8.47f*t);
    int pieces=FMath::Max(1,FMath::CeilToInt(dt*131.f));
    float sub=dt/pieces;
    for(int k=0;k<pieces;++k){
        Velocity+=((air-Overlap)*116.f-Velocity*11.73f)*sub;
        Overlap=FMath::Clamp(Overlap+Velocity*sub,-1.f,1.f);
    }
    if(Eyes){
        // Settle on the interlocutor, occasionally checking the wall or glancing down.
        float sideLook=pulse(FMath::Fmod(t,7.31),3.96,.22)-pulse(FMath::Fmod(t,8.61),7.43,.46);
        float downLook=pulse(FMath::Fmod(t,6.32),2.17,.39);
        if(bTalking&&Topic!=-1){
            // Keep idle eye wander from contradicting a staged look.
            sideLook*=.221f;downLook*=.27f;
        }
        float x=FMath::Clamp(-4.63f*(diff-Gaze)*proximity+3.96f*sideLook+curious*3.f+glanceGoal*10.f,-5.8f,5.8f);
        float y=FMath::Clamp(2.74f*downLook+reflect*18.1f+curious*2.54f+musing*1.4f-1.1f*nod,-2.2f,3.1f);
        // The speaker's eyes alternate between the listener's eyes,
        // then flick to the relevant object before the shoulders follow.
        float refocus=.917f*pulse(FMath::Fmod(t,3.96),1.137,.197)-.79f*pulse(FMath::Fmod(t,5.51),4.217,.214);
        x+=refocus+.34f*FMath::Sin(t*4.13f);
        y+=.466f*pulse(FMath::Fmod(t,4.29),1.917,.291);
        FocusX=settle(FocusX,x,29.f);
        FocusY=settle(FocusY,y,19.f);
        Eyes->SetVectorParameterValue(TEXT("Follow"),FLinearColor(FocusX,FocusY,proximity*.59f));
    }
    auto eyelid=[](float phase,float peak){
        float rel=phase-peak;
        return S(-.076f,-.009f,rel)*S(.126f,.015f,rel);
    };
    float blink=FMath::Max(eyelid(FMath::Fmod(t,3.94f),2.674f),eyelid(FMath::Fmod(t,6.551f),5.731f));
    if(Topic==54)blink=FMath::Max(blink,eyelid(At,.813f));
    if(bTalking&&(Topic==5||Topic==51||Topic==17)){
        blink*=1.f-S(1.943f,2.1f,At)*S(3.706f,3.58f,At);
        blink=FMath::Max(blink,eyelid(At,2.603f));
    }
    // Diction is already smoothed across adjacent phonemes in the voice model.
    // Closing consonants must reach full contact even on a variable-rate frame.
    VoiceLevel=Mouth.Jaw;
    float warmth=.097f+.084f*sigh;
    float unease=.094f+.159f*sigh+.229f*musing;
    if(bTalking){
        const bool familiar=Topic==5||Topic==51||Topic==9||Topic==23||Topic==25||Topic==39||Topic==47||Topic==52;
        warmth+=familiar?.529f*pulse(At,1.281,.948):.173f*pulse(At,1.7,.85);
        if(Topic==-3)warmth+=.271f*pulse(At,1.178,.57);
        unease+=FMath::Min(.398f,Attend*.921f)+(Topic==-2?.22f:.0f);
        if(Topic==54)unease+=.516f*pulse(At,1.42,.674);
        // A single uneven blink when she breaks eye contact to think.
        if(Topic==-2)blink=FMath::Max(blink,pulse(At,.573,.081));
    }
    if(frozen&&Mouth.Jaw==0&&!bTalking)warmth=.153f;
    else if(!Passenger&&Speed>.15f&&!bTalking)warmth*=.66f;
    // Small grip changes begin just before the arm reaches the face or wall.
    float gather=FMath::Clamp(.319f+.107f*FMath::Sin(t*2.671f)+weight*.17f,.1f,.68f);
    float right=FMath::Lerp(gather,.846f+.089f*FMath::Cos(t*4.076f),S(.0f,.806f,musing));
    float left=FMath::Lerp(gather,.042f,S(.0f,.871f,FMath::Max(curious,Tell)));
    bool changing=pivotLoad>0.f;
    Feeling.step(Topic,At,t,dt,bTalking,musing,curious);
    Express(Mouth,blink,FMath::Min(.91f,unease),FMath::Min(.87f,warmth),right,left,
            changing?pivot.DrapeKey:i,changing?pivot.Part:f,changing?pivotLoad:grounded);
    Body->MarkRefreshTransformDirty();
    if(Passenger||Companion){Gaze=beforeGaze;Settle=beforeSettle;Starting=true;}
}
#include "PassengerSketch.h"
