// Editor-only playable regression. Walk the normal route until the first
// conversation. Do not set the pose, the observation mask, or any reply.
namespace Archive {
void PracticeInquiry(FRainRuntime& D,ARainWitness* Guest,URainInterview* Talk,bool InRange){
    auto& S=D.Room;
    auto& Q=D.Study;
    auto& Desk=*D.Desk;
    using Beat=URainInterview::EBeat;
    int n=D.VisitFrame;
    auto fail=[&](const TCHAR* Reason){
        UE_LOG(LogTemp,Error,TEXT("VISIT_FAILED frame %d %s"),n,Reason);D.VisitEnd=n+1;
    };
    if(!Guest||!Talk){fail(TEXT("actor"));return;}
    int f=n-D.ExtraFrames;
    if(n<657||D.PromptCount==4){
        if(f<2040){
            auto Input=RainWalk::Visit::buttons(S,Q,f);
            if(Input.interaction!=-100){
                UE_LOG(LogTemp,Display,TEXT("VISIT_EVENT %d %d %d %d"),n,Input.interaction,S.target,S.seen);
            }
        }
        if(f==1968)UE_LOG(LogTemp,Display,TEXT("INQUIRY_BENCH %d"),n);
        if(f==2015){Q.sightline(S);UE_LOG(LogTemp,Display,TEXT("INQUIRY_WINDOW %d"),n);}
        if(f>=2038&&f<2094)Q.aside=3.8f*RainWalk::fade(float(f-2038)/56.f);
        if(f==2094)Q.sightline(S);
        if(f>=2015&&f<2126)return;
        if(f>=2126)f-=111;
        if(f==2025)Q.mark(S,0);
        if(f==2047)Q.mark(S,2);
        if(f==2082){
            if(!S.survey||Q.picked!=5){fail(TEXT("selection"));return;}
            Desk.Open(nullptr,S,Q,true);
            UE_LOG(LogTemp,Display,TEXT("INQUIRY_OPEN %d"),n);
        }
        if(f==2152)Desk.Type(nullptr);
        if(f>=2152&&f<=2274){
            const FString Line=TEXT("我选把手和地板。那晚两边都压不动，所以我认为有人从里面反锁了门。");
            const int chars=FMath::Clamp((f-2157)/3,0,Line.Len());
            if(!Desk.SimulateText(Line.Left(chars),f==2274,Q)){
                fail(TEXT("editor"));return;
            }
        }
        if(f>=2275&&D.PromptAt<0&&!Desk.InFlight()){
            if(Q.solved||Q.argument.issue!=RainWalk::Inquiry::Issue::Conflict||
               !(Q.argument.contrary&RainWalk::Inquiry::Grip)){
                fail(TEXT("wrong cause accepted"));return;
            }
            D.PromptAt=n;
            UE_LOG(LogTemp,Display,TEXT("INQUIRY_CHALLENGE %d %d"),n,int(Desk.Assisted()));
        }
        if(f>2275&&D.PromptAt>0){
            const int waited=n-D.PromptAt;
            if(waited==139)Desk.InspectTestimony();
            if(waited==249){
                if(!Talk->Quote(0).Contains(TEXT("锁"))||Q.solved){fail(TEXT("witness link"));return;}
                D.VisitEnd=n+1;
                UE_LOG(LogTemp,Display,TEXT("VISIT_INQUIRY %d"),D.VisitEnd);
            }
        }
        return;
    }
    S.stop();
    if(n==657){
        if(!InRange||!(S.seen&1)){fail(TEXT("out of range"));return;}
        Talk->Enter(S.seen,true);Talk->bCapture=true;
    }
    if(n==697)Talk->ShowRecords(false);
    if(n==743){Talk->Present(1);D.PromptCount=1;}
    if(D.PromptCount==1&&Talk->State==Beat::Choose){
        if(D.WaveCount!=2||Talk->bUnavailable||Talk->Quote(0).IsEmpty()){fail(TEXT("first exchange"));return;}
        D.PromptAt=n+29;D.PromptCount=2;
    }
    if(D.PromptCount==2&&n>=D.PromptAt){
        int t=n-D.PromptAt;
        if(!t)Talk->MenuAction(3);
        const FString Question=TEXT("你确定门锁着吗？");
        int chars=FMath::Clamp((t-5)/4,0,Question.Len());
        if(!Talk->TypeForCapture(Question.Left(chars),t==54)){fail(TEXT("typing"));return;}
        if(t==54)D.PromptCount=3;
    }
    if(D.PromptCount==3&&Talk->State==Beat::Choose){
        if(D.WaveCount!=4||Talk->bUnavailable||!Talk->Quote(0).Contains(TEXT("锁"))){fail(TEXT("follow-up"));return;}
        UE_LOG(LogTemp,Display,TEXT("INQUIRY_FINISHED_TALK %d"),n);
        Talk->Leave();
        D.PromptAt=-1;D.PromptCount=4;D.ExtraFrames=n-917;
    }
}
}
