// Named, opt-in end-to-end acceptance route for this window only. No global OS
// input, saved progress, or simulated changes to a player's running session.
void ARainPlayer::KeyboardVisit(){
    auto& R=*Play;
    if(!R.bKeyVisit||!R.bInputReady||!Interface||!Interview)return;
    APlayerController* PC=Cast<APlayerController>(Controller);
    if(!PC||!FSlateApplication::IsInitialized()||!GetWorld()->GetGameViewport())return;
    auto& App=FSlateApplication::Get();
    auto VC=GetWorld()->GetGameViewport();
    auto Window=VC->GetWindow();
    auto Viewport=VC->GetGameViewportWidget();
    if(!Window||!Viewport)return;
    auto& S=R.Room;auto& Q=R.Study;auto& Desk=*R.Desk;
    auto end=[&](const TCHAR* Reason,bool Pass=false){
        FString Message=FString::Printf(TEXT("%s %s step %d menu %d writing %d cursor %d phase %d page %d known %d guide %d model %d replies %d"),
             Pass?TEXT("PASS"):TEXT("FAIL"),Reason,R.KeyStep,int(Interview->State),int(Desk.View),int(PC->bShowMouseCursor),
             int(Q.argument.issue),Q.index,int(Q.argument.known),int(Desk.HelpVisible()),int(LocalActor->Status),LocalActor->Replies);
        UE_LOG(LogTemp,Display,TEXT("RAIN_INPUT %s"),*Message);
        R.saveCheck(TEXT("Keys.txt"),Message);
        R.bKeyVisit=false;FPlatformMisc::RequestExit(false);
    };
    if(++R.KeyAge>2200){end(TEXT("timeout"));return;}
    if(!App.IsActive()||App.GetActiveTopLevelWindow()!=Window){
        if(++R.LostFocus>300)end(TEXT("inactive game window"));
        return;
    }
    if(--R.KeyDelay>0)return;
    auto key=[&](FKey K,bool Ctrl=false){
        FModifierKeysState mods(false,false,Ctrl,false,false,false,false,false,false);
        FKeyEvent E(K,mods,uint32(0),false,0,0);
        App.ProcessKeyDownEvent(E);App.ProcessKeyUpEvent(E);
    };
    auto write=[&](const FString& Phrase){
        for(TCHAR Char:Phrase)App.ProcessKeyCharEvent(FCharacterEvent(Char,FModifierKeysState(),uint32(0),false));
    };
    FVector2D Size;VC->GetViewportSize(Size);
    auto click=[&](double x,double y){
        const auto& Geo=Viewport->GetCachedGeometry();
        FVector2D Units=Geo.GetLocalSize();
        FVector2D Pos=Geo.LocalToAbsolute(FVector2D(x*Units.X/Size.X,y*Units.Y/Size.Y));
        TSet<FKey> Buttons;Buttons.Add(EKeys::LeftMouseButton);
        FPointerEvent Mouse(0,Pos,Pos,Buttons,EKeys::LeftMouseButton,0,FModifierKeysState());
        App.ProcessMouseButtonDownEvent(Window->GetNativeWindow(),Mouse);
        Buttons.Reset();
        App.ProcessMouseButtonUpEvent(FPointerEvent(0,Pos,Pos,Buttons,EKeys::LeftMouseButton,0,FModifierKeysState()));
    };
    const FString Question=TEXT("昨晚你觉得哪里不对劲？"),First=TEXT("房间上下颠倒。"),Next=TEXT("地板遮住了人，门把手应该上提。");
    const float Scale=FMath::Min(Size.X/1440.,Size.Y/810.);
    const float DeskX=Size.X-637*Scale,DeskY=(Size.Y-700*Scale)/2;
    using Beat=URainInterview::EBeat;
    using Page=FTheoryDesk::Page;
    using Test=RainWalk::Instrument::Check;
    int Delay=12;
    switch(R.KeyStep){
        case 0:
            S.stop();S.door[0].opening=true;S.door[0].t=1;S.seen=Q.lastSeen=7;
            S.x=FMath::Clamp(float(Guest->GetActorLocation().Y*.01+.389),-1.6f,1.6f);
            S.z=FMath::Clamp(float(1.26-Guest->GetActorLocation().X*.01),-2.79f,2.67f);
            S.yaw=-.29f;S.pitch=-.071f;
            Delay=30;break;
        case 1:
            if(!CanSpeak()){
                UE_LOG(LogTemp,Display,TEXT("RAIN_INPUT range %f forward %s guest %s eye %s"),Guest->Distance(View->GetComponentLocation()),*View->GetForwardVector().ToString(),*Guest->LookAt().ToString(),*View->GetComponentLocation().ToString());
                end(TEXT("out of range"));return;
            }
            key(EKeys::T);Delay=32;break;
        case 2:
            if(Interview->State!=Beat::Choose||!PC->bShowMouseCursor||!Interface->Visible||
                App.GetPlatformCursor()->GetType()==EMouseCursor::None||
                VC->GetMouseCaptureMode()!=EMouseCaptureMode::NoCapture){end(TEXT("dialogue focus"));return;}
            key(EKeys::Down);break;
        case 3:
            if(Interview->Choice!=1){end(TEXT("arrow key"));return;}
            key(EKeys::T);break;
        case 4:
            if(Interview->State!=Beat::Type){end(TEXT("question field"));return;}
            write(Question);break;
        case 5:key(EKeys::Enter);break;
        case 6:
            if(Interview->Question!=Question){end(TEXT("typed question"));return;}
            key(EKeys::SpaceBar);Delay=21;break;
        case 7:
            if(Interview->State!=Beat::Choose){
                key(EKeys::SpaceBar);R.KeyDelay=16;return;
            }
            if(Interview->SpokenCount()<1){end(TEXT("testimony not recorded"));return;}
            key(EKeys::J);break;
        case 8:
            if(!Interview->InspectingNotes()){end(TEXT("dialogue history"));return;}
            key(EKeys::Escape);break;
        case 9:key(EKeys::Escape);Delay=29;break;
        case 10:
            if(Interview->InConversation()||Interface->Visible||PC->bShowMouseCursor){end(TEXT("return to walk"));return;}
            key(EKeys::M);Delay=35;break;
        case 11:
            if(!S.survey){end(TEXT("open model"));return;}
            key(EKeys::One);break;
        case 12:key(EKeys::Three);break;
        case 13:key(EKeys::E);break;
        case 14:
            if(Desk.View!=Page::Notes||Q.picked!=5){end(TEXT("desk focus"));return;}
            key(EKeys::T);break;
        case 15:write(First);break;
        case 16:
            if(Desk.DraftText()!=First){end(TEXT("typing"));return;}
            key(EKeys::G,true);break;
        case 17:
            if(!Desk.HelpVisible()){end(TEXT("Ctrl G"));return;}
            click(DeskX+205*Scale,DeskY+652*Scale);break;
        case 18:
            if(Desk.View!=Page::Testimony){end(TEXT("click testimony"));return;}
            key(EKeys::J);break;
        case 19:
            if(Desk.View!=Page::Writing||Desk.DraftText()!=First){end(TEXT("restore focus"));return;}
            click(DeskX+480*Scale,DeskY+652*Scale);Delay=23;break;
        case 20:
            if(Q.argument.known!=1||Q.argument.turns!=1){end(TEXT("first accepted claim"));return;}
            key(EKeys::T);break;
        case 21:write(Next);break;
        case 22:key(EKeys::Escape);break;
        case 23:
            if(Desk.Active()||Q.argument.known!=1||!S.survey){end(TEXT("escape to model"));return;}
            key(EKeys::R);Delay=64;break;
        case 24:key(EKeys::E);break;
        case 25:key(EKeys::T);break;
        case 26:
            if(Desk.DraftText()!=Next||Q.argument.known!=1){end(TEXT("draft or progress"));return;}
            key(EKeys::R,true);Delay=70;break;
        case 27:
            if(Desk.View!=Page::Writing||Desk.DraftText()!=Next||!Q.agrees(S)){end(TEXT("turn and keep typing"));return;}
            key(EKeys::Enter);Delay=22;break;
        case 28:
            if(Q.assess(S)!=Test::Review||Q.argument.turns!=2||Q.solved){end(TEXT("review before verdict"));return;}
            key(EKeys::E);break;
        case 29:
            if(!Q.solved||!Q.offer||!Interface->Visible){end(TEXT("replay button"));return;}
            click(Size.X*.5,Size.Y-156*Scale);Delay=31;break;
        case 30:
            if(!Q.playback||!R.bAerial){end(TEXT("click replay"));return;}
            key(EKeys::SpaceBar);break;
        case 31:
            if(!S.hold){end(TEXT("pause film"));return;}
            R.AtPause=R.Flight;break;
        case 32:
            if(R.Flight!=R.AtPause){end(TEXT("pause drift"));return;}
            key(EKeys::Right);break;
        case 33:
            if(!FMath::IsNearlyEqual(R.Flight,R.AtPause+.5f,.003f)){end(TEXT("seek film"));return;}
            R.Flight=RainWalk::Winding::Duration-.185f;key(EKeys::SpaceBar);Delay=39;break;
        case 34:
            if(!S.notes||Q.index!=6||!Q.afterword||!R.Reader.Playing){end(TEXT("afterword"));return;}
            key(EKeys::SpaceBar);break;
        case 35:
            if(!R.Reader.Paused){end(TEXT("pause narration"));return;}
            key(EKeys::Right);Delay=24;break;
        case 36:
            if(R.Reader.Current!=7||!R.Reader.Playing||R.Reader.Paused||R.Reader.VisiblePage!=-1||
               R.Reader.Layers[0].Stage!=255||R.Reader.Layers[1].Stage!=255){
                end(TEXT("browse complete pages"));return;
            }
            key(EKeys::Escape);Delay=26;break;
        case 37:
            if(S.notes||!S.survey||R.Reader.Playing){end(TEXT("stop narration"));return;}
            key(EKeys::M);Delay=30;break;
        case 38:key(EKeys::Escape);break;
        case 39:
            if(!R.Prefs.open){end(TEXT("settings"));return;}
            key(EKeys::I);R.WaitStart=FPlatformTime::Seconds();break;
        case 40:
            if(FParse::Param(FCommandLine::Get(),TEXT("RainBasicTest"))){
                if(LocalActor->Status!=FEastActor::State::Missing||LocalActor->Enabled()){
                    end(TEXT("offline fallback"));return;
                }
                LocalActor->Enable(false);R.KeyStep=41;break;
            }
            if(LocalActor->Status==FEastActor::State::Loading&&FPlatformTime::Seconds()-R.WaitStart<45.){R.KeyDelay=4;--R.KeyAge;return;}
            if(!LocalActor->Online()){end(TEXT("start actor"));return;}
            {
                auto Check=MakeShared<FJsonObject>();
                Check->SetNumberField(TEXT("id"),1);Check->SetNumberField(TEXT("observed"),1);
                Check->SetStringField(TEXT("question"),TEXT("昨晚我们是怎么试门的？"));
                R.WaitStart=FPlatformTime::Seconds();
                if(!LocalActor->Request(TEXT("/talk"),Check,28.f,[Weak=TWeakObjectPtr<ARainPlayer>(this)](const FEastReply& Reply){
                    if(!Weak.IsValid()||!Weak->Play)return;
                    TSharedPtr<FJsonObject> Body;FString Zh,En;
                    Weak->Play->ActorCheckValid=Reply.OK()&&FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Reply.Text()),Body)
                        &&Body.IsValid()&&Body->TryGetStringField(TEXT("reply"),Zh)&&Body->TryGetStringField(TEXT("en"),En)&&!Zh.IsEmpty()&&!En.IsEmpty();
                    Weak->Play->ActorCheckFinished=true;
                })){end(TEXT("ask actor"));return;}
            }
            break;
        case 41:
            if(!R.ActorCheckFinished&&FPlatformTime::Seconds()-R.WaitStart<29.){R.KeyDelay=4;return;}
            if(!R.ActorCheckValid||LocalActor->Replies<1){end(TEXT("retrieve bilingual memory"));return;}
            key(EKeys::I);break;
        case 42:
            if(LocalActor->Enabled()){end(TEXT("stop actor"));return;}
            key(EKeys::Escape);break;
        case 43:
            if(R.Prefs.open||PC->bShowMouseCursor||S.survey||S.notes){end(TEXT("exit settings"));return;}
            S.stop();S.door[2].opening=true;S.door[2].t=1;
            S.x=-4.201;S.z=-2.661;S.yaw=2.063;S.pitch=-.974;
            Delay=20;break;
        case 44:
            if(S.interaction()!=5+RainWalk::Walk::Caddy){end(TEXT("reach box"));return;}
            key(EKeys::E);Delay=129;break;
        case 45:
            if(S.reading!=RainWalk::Walk::Caddy||!Q.keepsake||S.seen!=7||R.Reader.Current!=12||
               !R.Reader.Playing||(!R.bSilent&&!R.Reader.HasAudio)){end(TEXT("first rummage"));return;}
            key(EKeys::E);Delay=10;break;
        case 46:
            if(!S.pocketing()||S.putAway()<.3f||S.standUp()>.001f){end(TEXT("grip before rise"));return;}
            Delay=49;break;
        case 47:
            if(S.survey||!S.notes||S.seen!=7||Q.index!=9||R.Reader.Current!=9||
               !R.Reader.Playing||(!R.bSilent&&!R.Reader.HasAudio)){end(TEXT("diary voice"));return;}
            key(EKeys::T);Delay=7;break;
        case 48:
            if(!R.Reader.Playing||R.Reader.Time>.31f){end(TEXT("repeat entry"));return;}
            key(EKeys::Escape);Delay=23;break;
        case 49:
            if(S.notes||R.Reader.Playing||S.interaction()!=5+RainWalk::Walk::Caddy){end(TEXT("return to box"));return;}
            key(EKeys::E);Delay=126;break;
        case 50:
            if(!S.searchAgain||R.Reader.Current!=13||S.seen!=7||S.notes){end(TEXT("repeat rummage"));return;}
            key(EKeys::Escape);Delay=33;break;
        default:
            end(TEXT("conversation desk replay actor diary"),!R.Prefs.open&&!PC->bShowMouseCursor&&
                S.target<0&&!S.notes&&S.seen==7&&Q.solved&&Q.keepsake&&Q.argument.turns==2);
            return;
    }
    UE_LOG(LogTemp,Display,TEXT("RAIN_INPUT step %d"),R.KeyStep);
    ++R.KeyStep;R.KeyDelay=Delay;
}
