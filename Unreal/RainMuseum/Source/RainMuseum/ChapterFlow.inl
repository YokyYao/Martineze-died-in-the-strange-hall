namespace Archive::Menu {
enum class Action { Continue, Fresh, Resume, Review, Return, Settings, Quit, Cancel, Accept };
static Action item(const FEastChapter& C,int n){
    if(C.Confirm!=FEastChapter::None)return n==0?Action::Cancel:Action::Accept;
    static constexpr Action title[]={Action::Continue,Action::Fresh,Action::Settings,Action::Quit};
    static constexpr Action pause[]={Action::Resume,Action::Settings,Action::Return,Action::Quit};
    static constexpr Action end[]={Action::Review,Action::Resume,Action::Return,Action::Quit};
    return C.Mode==FEastChapter::Title?title[n+!C.HasSave]:C.Mode==FEastChapter::Credits?end[n]:pause[n];
}
static const TCHAR* name(const FEastChapter& C,int i){
    switch(item(C,i)){
    case Action::Continue:return TEXT("继续调查");
    case Action::Fresh:return TEXT("从头开始");
    case Action::Resume:return C.Mode==FEastChapter::Credits?TEXT("留在馆内"):TEXT("返回现场");
    case Action::Review:return TEXT("回看当夜");
    case Action::Settings:return TEXT("声音与画面    /    本地 AI");
    case Action::Quit:return TEXT("退出游戏");
    case Action::Return:return TEXT("回到主菜单");
    case Action::Accept:return C.Confirm==FEastChapter::Quit?TEXT("确认退出"):TEXT("开启新调查");
    default:return TEXT("取消");
    }
}
static FKey key(int n){return Numbers[n];}
}
void ARainPlayer::OpenTitle(){
    auto& D=*Play;auto& C=D.Chapter;auto PC=Cast<APlayerController>(Controller);
    if(C.active()||C.Mode==FEastChapter::Pause||C.Mode==FEastChapter::Credits)ChapterSave(true);
    if(Interview&&Interview->InConversation())Interview->Leave();
    D.Desk->Exit(PC);D.Study.close(D.Room);
    D.Prefs.open=false;D.bClean=D.bHelp=false;C.Cue=-1;
    StopEntry();
    C.go(FEastChapter::Title);C.HasSave=ChapterLoad(false);
    SetFlight(true);D.Flight=12.49f;D.Bridge=FGazeChange{};
    if(Interface)Interface->Mode(PC,true,nullptr,true);
    UpdateSet();
}
void ARainPlayer::StartCase(bool Continue){
    auto& D=*Play;auto& C=D.Chapter;auto PC=Cast<APlayerController>(Controller);
    if(Interface)Interface->Mode(PC,false);
    D.Desk->Exit(PC);
    if(Interview)Interview->ResetProgress();
    StopEntry();SetFlight(false);
    D.Room=RainWalk::Walk{};D.Room.occupied=true;
    D.Study=RainWalk::Instrument{};D.Study.beginTriptych();
    D.Arrival=RainWalk::Arrival{};D.Recall=D.Invite=0;
    D.Desk=MakeShared<FTheoryDesk>();D.Desk->LocalActor=LocalActor;
    D.Bridge=FGazeChange{};
    const bool qa=C.bRun,existed=C.HasSave;
    const int checks=C.Tests,eventFrame=C.Visits;
    const bool overridePrefs=C.Adjusted;
    auto preferences=D.Prefs;
    C=FEastChapter{};C.Enabled=true;C.HasSave=existed;
    C.bRun=qa;C.Tests=checks;C.Visits=eventFrame;
    for(int i=0;i<3;i++){
        auto path=FPaths::ProjectContentDir()/TEXT("Archive/Recall")/FString::Printf(TEXT("mouth%d.keys"),i+35);
        FFileHelper::LoadFileToArray(C.Lips[i],*path);
    }
    if(Continue){
        if(!ChapterLoad(true)){
            OpenTitle();C.HasSave=false;C.Warning=1;
            C.Status=TEXT("上一次手记无法读取，旧文件仍保留。");C.Badge=6.f;
            return;
        }
        if(overridePrefs)D.Prefs=preferences;
        if(FParse::Param(FCommandLine::Get(),TEXT("RainLocalAI")))D.Prefs.actor=true;
        ApplyOptions();C.go(FEastChapter::World);C.Black=.66f;
        C.Prompt=6.4f;
    }else{
        C.go(FEastChapter::Opening);
        SetFlight(true);D.Flight=.31f;
    }
    CameraCut();UpdateSet();
}
void ARainPlayer::StartClosing(){
    auto& D=*Play;auto& C=D.Chapter;
    C.Jump=false;
    if(!D.Study.solved||!C.Enabled)return;
    if(Interface)Interface->Mode(Cast<APlayerController>(Controller),false);
    StopEntry();D.Study.close(D.Room);
    C.Cue=-1;C.go(FEastChapter::Closing);D.Bridge=FGazeChange{};
    D.bHelp=D.bClean=false;SetFlight(false);CameraCut();
}
void ARainPlayer::FinishFilm(){
    auto& D=*Play;auto& C=D.Chapter;
    const bool beginning=C.Mode==FEastChapter::Opening;
    StopEntry();SetFlight(false);
    D.Bridge=FGazeChange{};D.Room.stop();D.Room.focus=0;C.Shot=-1;
    if(beginning){
        C.PrologueSeen=true;C.go(FEastChapter::World);C.Black=.76f;
        C.Prompt=12.73f;
        D.Room.z=6.11f;D.Room.pitch=.046f;D.Room.time=0.f;
    }else{
        C.Completed=true;C.go(FEastChapter::Credits);
        SetFlight(true);D.Flight=11.57f;
        if(Interface)Interface->Mode(Cast<APlayerController>(Controller),true,nullptr,true);
    }
    CameraCut();ChapterSave(true);UpdateSet();
}
bool ARainPlayer::ChapterTick(float dt){
    auto& D=*Play;auto& C=D.Chapter;auto& S=D.Room;auto& Q=D.Study;
    if(!C.Enabled)return false;
    auto PC=Cast<APlayerController>(Controller);
    auto Press=[PC](FKey K){return FRainInput::Hit(PC,K);};
    C.Guard=FMath::Max(0.f,C.Guard-dt);
    C.Badge=FMath::Max(0.f,C.Badge-dt);C.Autosaved=FMath::Max(0.f,C.Autosaved-dt);
    C.Black=FMath::Max(0.f,C.Black-dt*1.51f);
    if(C.Jump){StartClosing();return true;}
    if(C.active()){
        C.Clock+=dt;C.SinceWrite+=dt;
        if(C.NextLeaf>=0&&S.target<0){
            if(!S.notes)Q.book(S);
            Q.index=Q.previous=C.NextLeaf;Q.leaf=1;C.NextLeaf=-1;
        }
        C.Advice=S.survey?FMath::Max(0.f,C.Advice-dt):0;
        if(S.target<0&&!S.notes&&!S.survey&&C.Look.at<0&&!(Interview&&Interview->InConversation())){
            C.Prompt=FMath::Max(0.f,C.Prompt-dt);
        }
        // Checkpoint as soon as an actual discovery or an accepted explanation changes.
        auto stamp=uint64(S.seen)|(uint64(Q.scraps)<<8)|(uint64(Q.stage)<<24)|
            (uint64(Q.afterword)<<28)|(uint64(C.Completed)<<29)|(uint64(Q.keepsake)<<30);
        if(C.SinceWrite>.35f&&(stamp!=C.LastFeatures||C.SinceWrite>11.f||
                              (Interview&&C.LastAnswer!=Interview->SpokenCount())))ChapterSave(false);
        if(!D.bAerial&&C.Look.at<0&&S.target<0&&!S.notes&&!S.survey&&!(Interview&&Interview->InConversation())){
            if(!D.Arrival.played&&S.door[0].t>=.72f){D.Arrival.played=true;C.Cue=37;}
            if(!C.HasEntered&&RainWalk::Observations::inStudy(S)&&S.z<0){
                C.HasEntered=true;C.Cue=38;C.Reveal=1.f;
            }
        }else C.Cue=-1;
        if(C.Cue>=0&&C.Cue==D.Reader.Current&&!D.Reader.Playing&&D.Reader.Delay<=0)C.Cue=-1;
        C.Reveal=FMath::Max(0.f,C.Reveal-dt*.46f);
        return false;
    }
    if(!PC)return true;
    if(C.menu()&&Interface&&!Interface->Visible&&PC->PlayerInput)Interface->Mode(PC,true,nullptr,true);
    if(D.Prefs.open){
        SettingsKeys(PC);
        if(!D.Prefs.open){
            C.Guard=.15f;C.Adjusted=true;
            if(Interface)Interface->Mode(PC,true);
            ChapterSave(true);
        }
        return true;
    }
    auto ambient=[&](){
        auto& water=D.Coast;
        water.advance(S,dt,D.bAerial,false,D.Reader.Playing,D.Ride.seated);
        float gain=C.menu()?.029f:.092f;
        for(int n=0;n<Atmos.Num();n++)if(IsValid(Atmos[n]))
            Atmos[n]->SetVolumeMultiplier(water.track[n]*gain*D.Prefs.coast);
    };
    if(C.film()){
        if(!C.Guard&&(Press(EKeys::Enter)||Press(EKeys::E)||Press(EKeys::Escape))){
            if(Press(EKeys::Escape)&&C.Mode==FEastChapter::Opening)OpenTitle();
            else FinishFilm();
            return true;
        }
        if(!C.Guard&&Press(EKeys::SpaceBar)){
            C.FilmPaused=!C.FilmPaused;
            D.Reader.Paused=C.FilmPaused;
            if(ReadingVoice)ReadingVoice->SetPaused(C.FilmPaused);
        }
        if(!C.FilmPaused){
            C.Clock+=dt;D.Clock+=dt;S.time+=dt;ReadEntry(dt);
            if(D.Reader.Current>=0&&D.Reader.Delay<=0&&!D.Reader.Playing){
                FinishFilm();return true;
            }
            const int i=D.Reader.Segment();
            if(i!=C.Shot){
                C.Shot=i;CameraCut();
                if(C.Mode==FEastChapter::Opening){
                    if(i==4)Sound(TEXT("stop"),.21f,.874f);
                    if(i==7)Sound(TEXT("door"),.16f,.79f);
                }
            }
            // Hold the room state fixed during each memory. No camera move
            // may reveal the four-person scene in the previous night's search.
            const bool exterior=C.Mode==FEastChapter::Opening?(i<=3||i==7):i==3;
            if(exterior!=D.bAerial)SetFlight(exterior);
            D.Ride.seated=exterior&&D.Ride.available&&C.Mode==FEastChapter::Opening&&(i==1||i==2);
            D.Flight=FMath::Clamp(C.Mode==FEastChapter::Opening?
                (i<=3?D.Reader.Time*.69f+1.05f:11.18f+(D.Reader.Time-Journal::VoiceLines[Journal::Pages[35].Offset+7].Start)*.7f):
                10.68f+(D.Reader.Time-Journal::VoiceLines[Journal::Pages[36].Offset+3].Start)*.62f,0.f,15.78f);
            UpdateSet();
        }
        ambient();return true;
    }
    C.Clock+=dt;
    if(C.Mode!=FEastChapter::Pause){
        D.Clock+=dt;D.Flight=11.85f+1.59f*FMath::Sin(.106*C.Clock);UpdateSet();
    }
    ambient();
    if(C.Guard>0)return true;
    if(Press(EKeys::Up)||Press(EKeys::W))C.Selection=(C.Selection+C.options()-1)%C.options();
    if(Press(EKeys::Down)||Press(EKeys::S))C.Selection=(C.Selection+1)%C.options();
    bool back=Press(EKeys::Escape)||Press(EKeys::RightMouseButton);
    if(back&&C.Confirm!=FEastChapter::None){C.Confirm=FEastChapter::None;C.Selection=0;C.Guard=.12f;return true;}
    int activated=-1;
    if(Press(EKeys::Enter)||Press(EKeys::SpaceBar)||Press(EKeys::E))activated=C.Selection;
    for(int i=0;i<C.options();i++)if(Press(Menu::key(i)))activated=i;
    if(back&&C.Mode==FEastChapter::Pause)activated=0;
    if(back&&C.Mode==FEastChapter::Credits)activated=1;
    if(activated<0)return true;
    const auto action=Menu::item(C,activated);C.Guard=.14f;
    Sound(TEXT("paper"),.086f,1.136f);
    using Op=Menu::Action;
    switch(action){
    case Op::Resume:
    case Op::Review:
        if(Interface)Interface->Mode(PC,false);
        if(D.bAerial)SetFlight(false);
        C.go(FEastChapter::World);D.Bridge=FGazeChange{};D.Room.stop();
        if(action==Op::Review)SetFlight(true,true);
        break;
    case Op::Continue:StartCase(true);break;
    case Op::Fresh:
        if(C.HasSave){C.Confirm=FEastChapter::Replace;C.Selection=0;}
        else StartCase(false);
        break;
    case Op::Settings:SettingsKeys(PC);break;
    case Op::Quit:C.Confirm=FEastChapter::Quit;C.Selection=0;break;
    case Op::Return:OpenTitle();break;
    case Op::Cancel:C.Confirm=FEastChapter::None;C.Selection=0;break;
    case Op::Accept:
        if(C.Confirm==FEastChapter::Quit){
            ChapterSave(true);FPlatformMisc::RequestExit(false);
        }else StartCase(false);
        break;
    }
    return true;
}
