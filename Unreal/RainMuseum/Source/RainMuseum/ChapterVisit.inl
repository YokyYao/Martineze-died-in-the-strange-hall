// Editor-only continuity check. Start at the threshold of the loose papers
// with the first two notes, then use the actual interactions, desk and film.
// No forced success flags, camera keyframes or synthetic notebook pages.
namespace Archive {
void ChapterVisit(FRainRuntime& D,ARainPlayer* Player){
    auto& S=D.Room;
    auto& Q=D.Study;
    auto& Desk=*D.Desk;
    using Page=FTheoryDesk::Page;
    using Check=RainWalk::Instrument::Check;
    const int n=D.VisitFrame;
    auto fail=[&](const TCHAR* Where){
        UE_LOG(LogTemp,Error,TEXT("VISIT_FAILED frame %d %s · seen %d · %d/%d · phase %d claims %d"),n,Where,
            S.seen,S.interaction(),S.reading,int(Q.argument.issue),int(Q.argument.known));
        D.VisitEnd=FMath::Max(0,n+1);
    };
    if(n==-63){
        S.stop();S.time=16;D.Arrival.played=true;
        S.door[0].t=S.door[2].t=1;S.door[0].opening=S.door[2].opening=true;
        S.x=-4.201;S.z=-2.661;S.yaw=2.063;S.pitch=-.131;
        S.seen=Q.lastSeen=3;
    }
    if(n<0)return;
    if(n<=50){
        float u=RainWalk::fade(n/50.f);
        S.yaw=1.42f+.643f*u;S.pitch=-.226f-.748f*u;
    }
    if(n==61){
        if(S.interaction()!=10){fail(TEXT("find the case"));return;}
        S.action();
        UE_LOG(LogTemp,Display,TEXT("CHAPTER_CASE %d"),n);
    }
    if(n==320){
        if(S.reading!=RainWalk::Walk::Caddy||S.seen!=3||!Q.keepsake||D.Reader.Playing){
            fail(TEXT("extract the page"));return;
        }
        S.action();
    }
    if(n==897){
        if(!S.notes||Q.index!=9||D.Reader.Playing||S.seen!=3){fail(TEXT("read the diary"));return;}
        Q.book(S);
    }
    if(n>=922&&n<=982){
        float u=RainWalk::fade((n-922.f)/60.f);
        S.yaw=2.063f+1.766f*u;S.pitch=-.974f+.183f*u+.212f*FMath::Sin(u*PI);
    }
    if(n==1001){
        if(S.interaction()!=7){fail(TEXT("find floor"));return;}
        S.action();
        UE_LOG(LogTemp,Display,TEXT("CHAPTER_FLOOR %d"),n);
    }
    if(n==1283){
        if(S.reading!=2||S.seen!=7){fail(TEXT("floor reading"));return;}
        S.action();
    }
    if(n==1334){
        Q.model(S);
        UE_LOG(LogTemp,Display,TEXT("CHAPTER_DESK %d"),n);
    }
    if(n==1389)Q.mark(S,0);
    if(n==1415)Q.mark(S,2);
    if(n==1445)Desk.Open(nullptr,S,Q,true);
    const FString first=TEXT("整个房间上下颠倒了。");
    const FString next=TEXT("地板遮住了人，门把手应该上提。");
    const FString draft=next.Left(7);
    if(n==1502)Desk.Type(nullptr);
    if(n>=1503&&n<=1567){
        if(!Desk.SimulateText(first.Left(FMath::Clamp((n-1503)/4,0,first.Len())),n==1567,Q)){
            fail(TEXT("first statement"));return;
        }
    }
    if(n==1650){
        if(Desk.View!=Page::Notes||Q.argument.known!=1||Q.argument.turns!=1){fail(TEXT("keep statement"));return;}
        Desk.Type(nullptr);
    }
    if(n>=1651&&n<=1686){
        if(!Desk.SimulateText(draft.Left(FMath::Clamp((n-1651)/4,0,draft.Len())),false,Q)){
            fail(TEXT("write draft"));return;
        }
    }
    if(n==1706){
        Desk.Exit(nullptr);S.paperSound=true;
        UE_LOG(LogTemp,Display,TEXT("CHAPTER_RETURN %d"),n);
    }
    if(n==1751||n==1817)Q.step(S,1);
    if(n==1897)Desk.Open(nullptr,S,Q,true);
    if(n==1951){
        Desk.Type(nullptr);
        if(Desk.DraftText()!=draft||Q.argument.known!=1||!Q.agrees(S)){
            fail(TEXT("draft after two turns"));return;
        }
        UE_LOG(LogTemp,Display,TEXT("CHAPTER_RESTORE %d"),n);
    }
    if(n>=1971&&n<=2024){
        int entered=FMath::Clamp(draft.Len()+(n-1971)/4,0,next.Len());
        if(!Desk.SimulateText(next.Left(entered),n==2024,Q)){fail(TEXT("second statement"));return;}
    }
    if(n==2141){
        if(Q.assess(S)!=Check::Review||Q.argument.turns!=2||Q.solved){fail(TEXT("verify separately"));return;}
        Q.submitCase(S);S.paperSound=true;Desk.Exit(nullptr);
        UE_LOG(LogTemp,Display,TEXT("CHAPTER_CONFIRM %d"),n);
    }
    if(n==2228){
        if(!Q.solved||!Q.offer){fail(TEXT("invite replay"));return;}
        if(Player->Interface)Player->Interface->Mode(Cast<APlayerController>(Player->GetController()),false);
        Player->SetFlight(true,true);
        UE_LOG(LogTemp,Display,TEXT("CHAPTER_REPLAY %d"),n);
    }
    if(n==3348&&(!Q.afterword||!S.notes||Q.index!=6||!D.Reader.Playing)){
        fail(TEXT("automatic journal"));return;
    }
    if(n>3348&&D.PromptAt<0&&!Q.autoRead){
        if(!S.notes||Q.index!=8||D.Reader.Playing||!Q.solved||S.count()!=3){
            fail(TEXT("automatic summary end"));return;
        }
        D.PromptAt=n;
        D.VisitEnd=FMath::Min(D.VisitEnd,n+52);
        UE_LOG(LogTemp,Display,TEXT("CHAPTER_COMPLETE %d %d"),n,D.VisitEnd);
    }
    if(n==5270&&D.PromptAt<0)fail(TEXT("automatic reading timeout"));
}
}
