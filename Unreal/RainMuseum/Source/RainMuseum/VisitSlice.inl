// A single opt-in visual pass through the chapter. No global keyboard events,
// live account, or real save slot. Move the camera between stations to keep
// local development passes short. The observations and proof do run in game.
void ARainPlayer::VisitSlice(){
    auto& D=*Play;auto& C=D.Chapter;auto& S=D.Room;auto& Q=D.Study;
    if(!C.bRun)return;
    int n=C.Visits++;
    auto PC=Cast<APlayerController>(Controller);
    auto ensureSlice=[&](bool ok,const TCHAR* test){
        if(!ok){++C.Tests;UE_LOG(LogTemp,Error,TEXT("SLICE_FAILED %d %s"),n,test);}
    };
    auto picture=[&](const TCHAR* label){
        if(D.ShotDir.IsEmpty())D.ShotDir=FPaths::ProjectSavedDir()/TEXT("RainQA/Slice");
        IFileManager::Get().MakeDirectory(*D.ShotDir,true);
        FString path=D.ShotDir/(FString(label)+TEXT(".png"));
        FScreenshotRequest::RequestScreenshot(path,true,false,false);
        UE_LOG(LogTemp,Display,TEXT("SLICE_FRAME %d %s · page %d clues %d step %d"),n,label,D.Reader.Current,S.seen,Q.stage);
    };
    auto look=[&](float x,float z,float yaw,float pitch){
        S.stop();S.x=x;S.z=z;S.yaw=yaw;S.pitch=pitch;
        S.focus=S.bob=0;S.held=-1;S.reading=S.target=-1;S.withdrawing=false;
        C.Look={};C.Cue=-1;C.Prompt=0;
    };
    auto hold=[&](int i,float p){
        S.approach=p;S.target=i;S.reading=p>=1?i:-1;S.withdrawing=false;S.stop();
        if(p>=1)S.seen|=1<<i;
    };
    auto observe=[&](int i,float p){
        C.Look={};C.Look.start(S,i);C.Look.progress=p;
    };
    auto seek=[&](int shot){
        D.Reader.Time=Journal::VoiceLines[Journal::Pages[C.filmIndex()].Offset+shot].Start+.802f;
    };
    // Respect temporal history at each mark; skip only dead time between takes.
    if(n<155){
        if(n==18)ensureSlice(QuietCast&&QuietCast->GetStaticMesh()&&Leaves.Num()==28&&D.Reader.Current==35,TEXT("assets"));
        if(n==29)picture(TEXT("01-invitation"));
        constexpr int cut[]={1,2,3,4,5,6,7,8,9};
        int i=(n-30)/13;
        if(n>=30&&i<9){
            if(n==30+i*13)seek(cut[i]);
            if(n==41+i*13){
                FString key=FString::Printf(TEXT("02-film-%d"),cut[i]);
                picture(*key);
            }
        }
        if(n==151)FinishFilm();
        return;
    }
    if(n==183)picture(TEXT("03-entry"));
    if(n==184){
        look(0,5.08f,0,0);ensureSlice(S.interaction()==0,TEXT("front door"));S.action();
    }
    if(n==207)picture(TEXT("04-grip"));
    if(n==259){
        ensureSlice(S.door[0].t>=.996f,TEXT("door opens"));
        look(0,1.17f,-.54f,0);S.time=17;D.Arrival.played=true;
    }
    if(n==283)picture(TEXT("05-vestibule"));
    if(n==285){
        look(-4.99f,-4.83f,RainWalk::circleHalf,-.19f);
        ensureSlice(S.interaction()==2,TEXT("study door"));S.action();
    }
    if(n==304)picture(TEXT("06-study-hand"));
    if(n==345)look(-5.f,-3.14f,3.14159f,-.277f);
    if(n==375)picture(TEXT("07-study"));
    if(n==377){look(-5.712f,.28f,3.02f,-.86f);observe(12,.62f);}
    if(n==406){ensureSlice((S.seen&32)&&D.Reader.Current==14,TEXT("pocket evidence"));picture(TEXT("08-pocket"));}
    if(n>=408&&n<=420)C.AtRest=1.07f;
    if(n==420)picture(TEXT("09-stitch"));
    if(n==422){look(-5.48f,-.184f,1.59f,-.9f);observe(14,.84f);}
    if(n==445)picture(TEXT("10-tape"));
    if(n==446){look(-5.17f,2.43f,3.11f,-.38f);hold(3,.685f);}
    if(n==452)picture(TEXT("11-pickup"));
    if(n==472)picture(TEXT("12-findings"));
    if(n==473){look(-10.43f,-4.92f,0,0);observe(1,.61f);}
    if(n==497)picture(TEXT("13-scale"));
    if(n==498){look(-8.7f,1.21f,3.07f,-.29f);observe(3,.29f);}
    if(n==517)picture(TEXT("14-blueprint"));
    if(n==518){look(5,2.07f,3.14f,-.22f);observe(8,.71f);}
    if(n==538)picture(TEXT("15-third-window"));
    if(n==539){look(10,2.f,1.69f,-.48f);observe(11,.44f);}
    if(n==557)picture(TEXT("16-case"));
    if(n==558){look(.19f,2.79f,2.61f,.08f);hold(0,1);}
    if(n==573)picture(TEXT("17-handle"));
    if(n==574){look(-5,-2.6f,3.14f,-.76f);hold(2,1);}
    if(n==594)picture(TEXT("18-floor"));
    if(n==590&&D.Reader.Current==34)ensureSlice(D.Reader.HasAudio||D.bSilent,TEXT("Tower reads observations"));
    if(n==595){
        look(-.74f,-.34f,-1.9f,-.03f);
        ensureSlice((S.seen&237)==237,TEXT("all required evidence"));
        Q.book(S);Q.index=Q.previous=10;
    }
    if(n==626)picture(TEXT("19-journal"));
    if(n==627){Q.close(S);D.Bridge={};Interview->Enter(S.seen,true);}
    if(n==663){Interview->ShowRecords(false);}
    if(n==675)picture(TEXT("20-evidence"));
    if(n==676){Interview->Present(6);}
    if(n==712)picture(TEXT("21-interview"));
    if(n==713)Interview->Leave();
    if(n==752){Q.model(S);Q.mark(S,3);Q.mark(S,6);Q.step(S,1);}
    if(n==791)picture(TEXT("22-diorama"));
    auto reason=[&](const TCHAR* text){
        D.Desk->Open(PC,S,Q,true);
        D.Desk->Speak(FString(text),Q,true);
        D.Desk->Read(S,Q);
        ensureSlice(Q.feedback==RainWalk::Instrument::Check::Review,TEXT("reason checked"));
    };
    auto accept=[&](int next){
        Q.submitCase(S);D.Desk->Exit(PC);
        ensureSlice(Q.stage==next,TEXT("confirmed inquiry"));
    };
    if(n==795)reason(TEXT("长廊竖起后，二十五米的长度就成了落差。"));
    if(n==815)picture(TEXT("23-proof"));
    if(n==817){
        accept(1);Q.mark(S,0);Q.mark(S,5);Q.step(S,1);ChapterSave(true);
    }
    if(n==859){
        ensureSlice(C.HasSave,TEXT("checkpoint written"));
        StartCase(true);
        ensureSlice(D.Study.stage==1&&D.Study.picked==33&&D.Study.dial(S)==2&&(S.seen&237)==237,
               TEXT("restore accepted theory and selection"));
        if(!S.survey)Q.model(S);
    }
    if(n==889)reason(TEXT("巨人馆上下颠倒，门把手应该上提。"));
    if(n==906){accept(2);Q.mark(S,2);Q.mark(S,7);Q.step(S,1);}
    if(n==945)Q.step(S,1);
    if(n==998)reason(TEXT("夜里吸水板挡住了四个人。今晨馆体转回原位，板子滑回去，我们又看见了他们。"));
    if(n==1012)accept(3);
    if(n==1029)picture(TEXT("24-solved"));
    if(n==1031){
        if(Interface)Interface->Mode(PC,false);SetFlight(true,true);D.Flight=16.9f;
    }
    if(n==1057)picture(TEXT("25-replay"));
    if(n==1058)EndReplay(true);
    if(n==1090){
        ensureSlice(Q.afterword&&Q.autoRead&&D.Reader.Current==6,TEXT("review to notebook"));
        D.Reader.Time=Journal::Pages[6].Duration*.76f;
    }
    if(n==1105)picture(TEXT("26-epilogue"));
    if(n==1106){Q.index=Q.previous=8;D.Reader.Again=true;}
    if(n==1110){D.Reader.Time=Journal::Pages[8].Duration-.03f;}
    if(n==1168)ensureSlice(C.Mode==FEastChapter::Closing,TEXT("last page to closing"));
    if(n==1180)picture(TEXT("27-closure"));
    if(n==1181&&C.film())FinishFilm();
    if(n==1195)picture(TEXT("28-end"));
    if(n==1196)OpenTitle();
    if(n==1227){
        ensureSlice(C.Mode==FEastChapter::Title&&C.HasSave,TEXT("continue menu"));
        picture(TEXT("29-main"));
    }
    if(n>1230&&!FScreenshotRequest::IsScreenshotRequested()){
        FString text=FString::Printf(TEXT("%s  checks failed %d   stage %d   seen %d   pages %d   restored %d"),
             !C.Tests?TEXT("PASS"):TEXT("FAIL"),C.Tests,Q.stage,S.seen,Leaves.Num(),int(C.HasSave));
        D.saveCheck(TEXT("SecondWindow.txt"),text);
        UE_LOG(LogTemp,Display,TEXT("SLICE_DONE %s"),*text);
        FPlatformMisc::RequestExit(false);
    }
}
