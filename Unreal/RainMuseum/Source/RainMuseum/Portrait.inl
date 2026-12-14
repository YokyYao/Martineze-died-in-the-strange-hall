// An editor-only moving-camera study of a single interview. The operator follows
// the live patrol before settling into the existing first-person game camera.
// Only this explicitly selected synthetic test writes the generated speech to disk.
namespace Archive {
void StartPortrait(FRainRuntime& D,ARainWitness* Guest,URainInterview* Talk,bool InReach){
    int n=D.VisitFrame;
    auto& room=D.Room;
    if(!Guest||!Talk){
        UE_LOG(LogTemp,Error,TEXT("VISIT_FAILED no witness"));
        D.VisitEnd=0;return;
    }
    if(n<0){
        room.x=.054f;room.z=2.735f;room.pitch=-.079f;
        room.door[0].opening=true;room.door[0].t=1;
        D.bClean=true;
        Guest->Life=Guest->Patrol=0;
        return;
    }
    room.w=n>=289&&n<312;
    if(n>=312)room.yaw=-.814f;
    if(n==333)D.bClean=false;
    if(n==348){
        if(!InReach){UE_LOG(LogTemp,Error,TEXT("VISIT_FAILED listener out of range"));D.VisitEnd=n+1;return;}
        Talk->Enter(room.seen,true);Talk->bCapture=true;
        D.PromptAt=389;
    }
    if(D.PromptAt>=0&&n>=D.PromptAt){
        const TCHAR* prompts[]={TEXT("刚才你为什么把手放在铜环上？"),
            TEXT("我从门口就觉得你很眼熟。你还记得我吗？"),
            TEXT("要是我们找回了记忆，你第一件想做的事是什么？")};
        int f=n-D.PromptAt;
        if((!f&&Talk->State!=URainInterview::EBeat::Choose)||D.PromptCount>=int(UE_ARRAY_COUNT(prompts))){
            UE_LOG(LogTemp,Error,TEXT("VISIT_FAILED interview timing"));D.VisitEnd=n+1;return;
        }
        // Use the real editable Slate widget and Enter handler, including the normal
        // two voice requests and the witness's accumulated conversation history.
        if(!f)Talk->MenuAction(3);
        FString sentence=prompts[D.PromptCount];
        int count=0,at=6;
        for(;count<sentence.Len()&&at<=f;count++){
            TCHAR c=sentence[count];
            at+=c==TEXT('。')||c==TEXT('，')?6:(count%3?2:3);
        }
        bool submit=count==sentence.Len()&&f>=at+12;
        if(!Talk->TypeForCapture(sentence.Left(count),submit)){
            UE_LOG(LogTemp,Error,TEXT("VISIT_FAILED editor unavailable"));D.VisitEnd=n+1;return;
        }
        if(submit){
            UE_LOG(LogTemp,Display,TEXT("VISIT_INPUT %d %d %d"),D.PromptAt,n,count);
            ++D.PromptCount;D.PromptAt=-1;
        }
    }
    if(n>388&&D.PromptAt<0&&Talk->State==URainInterview::EBeat::Choose){
        if(D.WaveCount!=D.PromptCount*2||Talk->bUnavailable){
            UE_LOG(LogTemp,Error,TEXT("VISIT_FAILED live speech missing"));D.VisitEnd=n+1;return;
        }
        if(D.PromptCount<3)D.PromptAt=n+21;
        else{
            Talk->Leave();
            D.VisitEnd=n+54;D.bClean=false;
            UE_LOG(LogTemp,Display,TEXT("VISIT_DIALOGUE %d %d"),D.WaveCount,D.VisitEnd);
        }
    }
    if(D.WaveCount==6&&n>=D.VisitEnd-33)D.bClean=true;
}
void RecordLine(FRainRuntime& D,URainInterview* Talk){
    if(!Talk||Talk->CapturePCM.IsEmpty())return;
    int i=D.WaveCount++;
    FString name=FString::Printf(TEXT("speech%d.wav"),i);
    bool ok=FFileHelper::SaveArrayToFile(Talk->CapturePCM,*(D.ShotDir/name));
    // Only the dedicated editor performance with these three scripted test prompts
    // writes a transcript. Ordinary free questions stay in memory.
    if(D.bPortrait&&Talk->bCapture&&Talk->bSimulated){
        FString pair=Talk->Chinese.Replace(TEXT("\n"),TEXT(" "))+TEXT("\n")+Talk->English.Replace(TEXT("\n"),TEXT(" "));
        FString text=FString::Printf(TEXT("speech%d.txt"),i);
        ok=ok&&FFileHelper::SaveStringToFile(pair,*(D.ShotDir/text),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
    if(!ok||bool(i%2)==Talk->SpeakingAsTower()||i>=6){
        UE_LOG(LogTemp,Error,TEXT("VISIT_FAILED voice order or write"));
    }
    UE_LOG(LogTemp,Display,TEXT("VISIT_LINE %d %d %.5f"),D.VisitFrame,i,Talk->Length);
    Talk->CapturePCM.Empty();
}
void PortraitCamera(FRainRuntime& D,ARainWitness* Actor,FVector& cam,FRotator& gaze,float& fov){
    if(D.VisitFrame>=334||!Actor)return;
    float n=FMath::Max(0,D.VisitFrame);
    struct FMark {double Time; FVector Position; double Width; double Roll;};
    static const FMark keys[]={
        {-51.,{277.,-195.,135.},42.,-1.3},
        {0.,{261.,-197.,141.},34.,-.6},
        {33.,{250.,-199.,146.},34.5,1.2},
        {54.,{264.,-179.,151.},46.2,1.73},
        {86.,{306.,-54.,144.},66.1,1.22},
        {121.,{212.,110.,108.},69.5,-2.72},
        {164.,{29.,143.,95.},67.9,-1.36},
        {196.,{-96.,37.,133.},63.,1.1},
        {234.,{-128.,-67.,157.},49.,1.22},
        {276.,{-113.,-109.,152.},41.6,-.8},
        {305.,{-127.,-72.,156.},55.,-.8},
        {334.,{-112.,5.,169.},90.,0.},
        {367.,{-113.,5.,169.},90.,0.}
    };
    int i=1;
    while(i<int(UE_ARRAY_COUNT(keys))-3&&n>=keys[i+1].Time)++i;
    auto& a=keys[i-1];auto& b=keys[i];auto& c=keys[i+1];auto& d=keys[i+2];
    double span=c.Time-b.Time;
    double u=FMath::Clamp((n-b.Time)/span,0.,1.);
    auto path=[&](auto k){
        return FMath::CubicInterp(b.*k,(c.*k-a.*k)*(span/(c.Time-a.Time)),c.*k,(d.*k-b.*k)*(span/(d.Time-b.Time)),u);
    };
    auto ease=[&](float x,float y){return double(RainWalk::fade((n-x)/(y-x)));};
    FVector p=path(&FMark::Position);
    FVector body=Actor->GetActorLocation()+FVector(0.,0.,143.-51.*ease(80,119)+56.5*ease(170,239));
    auto center=FMath::Lerp(FVector(192.4,-210.7,138.89),body,ease(35,78));
    auto angle=(center-p).Rotation();
    angle.Roll=path(&FMark::Roll);
    double depart=ease(301,334);
    cam=FMath::Lerp(p,cam,depart);
    // The walking controller turns near the end of the move. Aim at its
    // final direction while easing across, avoiding a one-frame yaw snap.
    FRotator destination(-4.5263,-46.639,0.);
    gaze=FQuat::Slerp(angle.Quaternion(),destination.Quaternion(),depart).Rotator();
    fov=FMath::Lerp(float(path(&FMark::Width)),fov,float(depart));
    D.FocusPlane=FVector::Dist(p,center);
    D.BlurFraction=(.0035f+.0023f*ease(0,33)-.0031f*ease(39,82)+.0029f*ease(186,259))*(1.-depart);
}
}
