// Opt-in off-screen walkthrough. Calls the same navigation, audio, menu and case
// actions as the player and never uses the player's files.
void ARainPlayer::CheckPassage(){
    auto& D=*Play;auto& S=D.Room;auto& V=D.Route;auto& C=D.Chapter;auto& Q=D.Study;
    const int n=C.Visits++;
    auto witnessCheck=[&](bool ok,const TCHAR* label){if(!ok){C.Tests++;UE_LOG(LogTemp,Error,TEXT("CROSS_FAIL %d %s"),n,label);}};
    auto pic=[&](const TCHAR* name){
        if(D.ShotDir.IsEmpty())D.ShotDir=FPaths::ProjectSavedDir()/TEXT("RainQA/Deck");
        IFileManager::Get().MakeDirectory(*D.ShotDir,true);
        FString p=D.ShotDir/(FString(TEXT("v3-"))+name+TEXT(".png"));
        FScreenshotRequest::RequestScreenshot(p,true,false,false);
        UE_LOG(LogTemp,Display,TEXT("CROSS_FRAME %d %s scene %d target %d"),n,name,int(V.State),V.TargetId);
    };
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("RainGestureSlow"))){
        // The same player camera and authored poses sampled at 60 Hz. Hide
        // the dialogue layer only for the silent 1/2-speed motion review.
        if(n<30)return;
        constexpr int32 first=46,grip=420,turn=121;
        const int32 k=n-first;
        if(k>=grip+turn){
            if(!FScreenshotRequest::IsScreenshotRequested())FPlatformMisc::RequestExit(false);
            return;
        }
        const float seconds=k<grip?FMath::Max(0,k)/60.f:.9f+(k-grip)/60.f;
        const float cut=Voyage::Lines[4].Duration+.31f;
        const int cue=k>=grip?7:seconds<cut?4:5;
        if(V.LineId!=cue){SpeakPassage(cue,8-cue);CameraCut();}
        V.Read=(cue==5?seconds-cut:seconds)-1.f/30;
        V.T=V.Read;
        for(int i=0;i<cue;++i)V.T+=Voyage::Lines[i].Duration+.31f;
        V.World=V.T;
        if(k>=0)pic(*FString::Printf(TEXT("overture-%04d"),k));
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("RainGestureTest"))){
        // Sample the real cinematic, then a free look and an interaction,
        // reproducing the editorial camera cuts and the player's entry blend.
        if(n<27)return;
        constexpr int32 hold=9;
        struct Point {int Cue;float Time;const TCHAR* Name;};
        constexpr Point cuts[]={
            {2,1.91f,TEXT("seal")},{4,.15f,TEXT("porch")},{4,1.736f,TEXT("pull")},
            {4,2.835f,TEXT("present")},{4,3.241f,TEXT("edge")},
            {5,.09f,TEXT("receive")},{5,.31f,TEXT("touch")},{5,.65f,TEXT("grip")},
            {5,1.437f,TEXT("free")},{5,3.334f,TEXT("thanks")},{6,2.36f,TEXT("rail")},
            {7,.28f,TEXT("pencil")},{7,.871f,TEXT("lift")},{7,1.136f,TEXT("up")},
            {7,1.348f,TEXT("open")},{7,1.634f,TEXT("shoulder")},{7,1.940f,TEXT("face")},
            {7,2.492f,TEXT("read")},{7,3.265f,TEXT("end")}
        };
        const int32 index=(n-27)/hold;
        auto snap=[&](const TCHAR* name){
            auto* tex=FindObject<UTexture2D>(nullptr,TEXT("/Game/Archive/Textures/T_Lover_Pigment_d49ca823.T_Lover_Pigment_d49ca823"));
            if(tex)UE_LOG(LogTemp,Display,TEXT("PIGMENT %s %d %d/%d"),name,tex->GetSizeX(),tex->GetNumResidentMips(),tex->GetNumMips());
            pic(name);
        };
        if(index<int(UE_ARRAY_COUNT(cuts))){
            const auto& cut=cuts[index];
            const int32 part=(n-27)%hold;
            if(!part){SpeakPassage(cut.Cue,8-cut.Cue);CameraCut();}
            V.Read=cut.Time-1.f/30;V.T=V.Read;
            for(int k=0;k<cut.Cue;++k)V.T+=Voyage::Lines[k].Duration+.31f;
            V.World=V.T;
            if(part==hold-1)snap(cut.Name);
            return;
        }
        const int32 f=n-27-hold*UE_ARRAY_COUNT(cuts);
        if(f==0)ChangePassage(1);
        if(f==46)snap(TEXT("start"));
        if(f==47){V.Pitch=-26;V.Yaw=134;}
        if(f==62)snap(TEXT("aim"));
        if(f==63){V.X=-287;V.Y=56;V.Yaw=152;V.Pitch=-25;CameraCut();}
        if(f==79)snap(TEXT("side"));
        if(f==80)PatrolAction(Voyage::Invitation);
        if(f==98)snap(TEXT("reach"));
        if(f==123)snap(TEXT("letter"));
        if(f==124){V.Dropping=true;SpeakPassage(-1,0);}
        if(f==177){V.Pitch=-6;V.Yaw=170;CameraCut();}
        if(f==193)snap(TEXT("ready"));
        if(f==194)PatrolAction(Voyage::Woman);
        if(f==209)snap(TEXT("talk-start"));
        if(f==233)snap(TEXT("talk"));
        if(f==234)SpeakPassage(Voyage::LoverOne.First+1,2);
        if(f==260)snap(TEXT("smile"));
        if(f==303)snap(TEXT("tease"));
        if(f>305&&!FScreenshotRequest::IsScreenshotRequested())FPlatformMisc::RequestExit(false);
        return;
    }
#endif
    if(FParse::Param(FCommandLine::Get(),TEXT("RainChannelTake"))){
        // The whole opening can be exported one native game frame at a time.
        if(V.State==Voyage::Stage::Inlet){
            if(FParse::Param(FCommandLine::Get(),TEXT("RainChannelShort"))&&V.LineId>=4){
                if(!FScreenshotRequest::IsScreenshotRequested())FPlatformMisc::RequestExit(false);
                return;
            }
            if(n==0||V.Read<.034f)UE_LOG(LogTemp,Display,TEXT("CHANNEL_CUE %d @ frame %d"),V.LineId,n);
            pic(*FString::Printf(TEXT("overture-%04d"),n));
#if !UE_BUILD_SHIPPING
        }else if(FParse::Param(FCommandLine::Get(),TEXT("RainTitleTake"))&&V.State==Voyage::Stage::Sail){
            // A recorded input sequence after the cut. Uses the live watch target,
            // investigation prompt, conversation choice and game-controlled speaking queue.
            const int f=D.AfterTitle++;
            FVector2D size;GetWorld()->GetGameViewport()->GetViewportSize(size);
            const float unit=FMath::Min(size.X/1440.,size.Y/810.);
            if(f==158)D.Watch.TestPointer=true;
            if(f==171)witnessCheck(Interface&&Interface->PressAt(FVector2D(63,72)*unit),TEXT("timepiece"));
            if(f==172)D.Watch.TestPointer=false;
            if(f==239)D.Watch.Open=false;
            if(f==267)witnessCheck(FMath::Abs(V.Pitch-PacketHull::FirstPitch)<.1f&&FMath::Abs(V.Yaw-PacketHull::PassengerStart.yaw)<.1f,TEXT("view lock"));
            if(f>=272&&f<=391){
                const float blend=RainWalk::fade((f-272)/40.f)*(1.f-RainWalk::fade((f-350)/41.f));
                V.Pitch=FMath::Lerp(PacketHull::FirstPitch,-27.8f,blend);V.Yaw=FMath::Lerp(PacketHull::PassengerStart.yaw,150.f,blend);
            }
            if(f==336)witnessCheck(V.TargetId==Voyage::Invitation,TEXT("nearest letter"));
            if(f==410){witnessCheck(V.TargetId==0,TEXT("speak"));PatrolAction(Voyage::Woman);}
            if(f==484)witnessCheck(Interface&&Interface->PressAt(FVector2D(size.X*.746+87*unit,size.Y*.505-39*unit)),TEXT("first question"));
            if(V.speaking()&&V.Read<.034f)UE_LOG(LogTemp,Display,TEXT("CHANNEL_CUE %d @ frame %d"),V.LineId,n);
            if(f<920){
                if(f==910)witnessCheck((V.Spoken&1)&&!V.speaking()&&V.Exam==0,TEXT("full answer"));
                pic(*FString::Printf(TEXT("overture-%04d"),n));
            }else if(!FScreenshotRequest::IsScreenshotRequested()){
                UE_LOG(LogTemp,Display,TEXT("CHANNEL_END %d ERRORS %d"),n,C.Tests);FPlatformMisc::RequestExit(false);
            }
#endif
        }else if(!FScreenshotRequest::IsScreenshotRequested()){
            UE_LOG(LogTemp,Display,TEXT("CHANNEL_END %d"),n);FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("RainBreakwater"))){
        struct Sight { int Cue; int Detail; float Sec; const TCHAR* Name; };
        constexpr Sight Stops[]={
            {0,0,.68f,TEXT("out")},{0,0,1.98f,TEXT("mid")},{0,0,3.82f,TEXT("end")},
            {1,0,.22f,TEXT("port")},{1,0,2.18f,TEXT("broad")},{1,0,3.98f,TEXT("turn")},
            {3,0,.31f,TEXT("haven")},{3,0,1.62f,TEXT("approach")},{3,0,3.59f,TEXT("land")},
            {0,1,1.01f,TEXT("vessel-same")},{3,2,1.08f,TEXT("island-same")},
            {3,3,.73f,TEXT("light")},{3,4,.86f,TEXT("dock")},{0,5,1.41f,TEXT("bow")},{0,6,1.39f,TEXT("wake")},
            {7,0,1.27f,TEXT("lady")},{2,0,1.7f,TEXT("invite")},
            {2,0,3.74f,TEXT("lamp-in")},{2,0,5.31f,TEXT("lamp-out")},
            {3,0,2.32f,TEXT("greeting")},{4,0,.05f,TEXT("host")},{4,0,3.29f,TEXT("host-b")},
            {5,0,.14f,TEXT("tower")},{5,0,2.55f,TEXT("tower-b")},
            {3,7,.82f,TEXT("portico")},{3,8,.42f,TEXT("inset")},
            {3,9,.5f,TEXT("brass")},{3,10,.5f,TEXT("volute")},{3,11,.6f,TEXT("roof")},
            {3,12,.6f,TEXT("entrance")},{3,13,.6f,TEXT("marina")}};
        if(n<25)return;
        int i=(n-25)/14,part=(n-25)%14;
        if(i<int(UE_ARRAY_COUNT(Stops))){
            auto& set=Stops[i];
            if(part==0){
                SpeakPassage(set.Cue,8-set.Cue);V.Read=set.Sec;
                V.T=V.Read;for(int p=0;p<set.Cue;p++)V.T+=Voyage::Lines[p].Duration+.31f;
                V.World=V.T;V.CloseFrame=set.Detail;CameraCut();
            }
            if(part==13)pic(set.Name);
        }else{
            int extra=n-25-14*UE_ARRAY_COUNT(Stops);
            if(extra==0){V.CloseFrame=0;ChangePassage(1);}
            if(extra==23)pic(TEXT("lounge"));
            if(extra==24){V.X=1214;V.Y=217;V.Yaw=-17;V.Pitch=-16;CameraCut();}
            if(extra==45)pic(TEXT("atsea"));
            if(extra==46){V.X=1382;V.Y=42;V.Yaw=-156;V.Pitch=0;CameraCut();}
            if(extra==69)pic(TEXT("astern"));
            if(extra>70&&!FScreenshotRequest::IsScreenshotRequested())FPlatformMisc::RequestExit(false);
        }
        return;
    }
    auto travel=[&](float x,float y,float yaw,float pitch=0){
        V.X=x;V.Y=y;V.Yaw=yaw;V.Pitch=pitch;
        V.Exam=-1;V.Fade=0;V.Dropping=false;
        SpeakPassage(-1,0);if(Interface&&Interface->Visible)Interface->Mode(Cast<APlayerController>(Controller),false);
        CameraCut();
    };
    auto foot=[&](float x,float z,float yaw,float pitch=0){
        S.stop();S.x=x;S.z=z;S.yaw=yaw;S.pitch=pitch;S.focus=S.bob=0;S.held=S.reading=S.target=-1;
        V.Exam=-1;V.Fade=0;V.Dropping=false;SpeakPassage(-1,0);CameraCut();
    };
#if !UE_BUILD_SHIPPING
#include "ChannelFrames.inl"
#include "ChannelRoute.inl"
    if(FParse::Param(FCommandLine::Get(),TEXT("RainDialTest"))){
        auto& watch=D.Watch;
        if(n==10)ChangePassage(1);
        if(n==55)pic(TEXT("overture-title"));
        if(n==132)pic(TEXT("at-table"));
        if(n==134)watch.TestPointer=true;
        if(n==138){
            FVector2D area(1920,1080);GetWorld()->GetGameViewport()->GetViewportSize(area);
            const float k=FMath::Min(area.X/1440.,area.Y/810.);
            witnessCheck(Interface&&!Interface->PressAt(FVector2D(18,42)*k),TEXT("missed click"));
            witnessCheck(Interface&&Interface->PressAt(FVector2D(63,72)*k),TEXT("watch pointer"));
        }
        if(n==139)watch.TestPointer=false;
        if(n==144)pic(TEXT("open-arc"));
        if(n==158){witnessCheck(watch.Open&&watch.Zoom>.99f,TEXT("zoom"));pic(TEXT("first-day"));}
        if(n==166)watch.Open=false;
        if(n==187){
            UE_LOG(LogTemp,Display,TEXT("WATCH_CLOSED pitch %.5f yaw %.5f"),V.Pitch,V.Yaw);
            witnessCheck(!watch.Open&&!watch.Pointing&&watch.Zoom<.001f&&FMath::Abs(V.Pitch-PacketHull::FirstPitch)<.01f&&FMath::Abs(V.Yaw-PacketHull::PassengerStart.yaw)<.01f,TEXT("restore look"));
            pic(TEXT("small"));
        }
        if(n==191)PatrolAction(0);
        if(n==224)pic(TEXT("speak"));
        if(n==225)ChangePassage(2);
        if(n==229)ChangePassage(3);
        if(n==264)pic(TEXT("chapter-title"));
        if(n==268){watch.Title=-1;C.Black=0;}
        if(n==287)pic(TEXT("hall"));
        if(n==288)ChangePassage(5);
        if(n==315)watch.Open=true;
        if(n==340)pic(TEXT("second-day"));
        if(n==342)watch.Open=false;
        if(n==357)ChangePassage(7);
        if(n==389)watch.Open=true;
        if(n==419)pic(TEXT("third-day"));
        if(n==421)watch.Open=false;
        if(n==445)pic(TEXT("last"));
        if(n>447&&!FScreenshotRequest::IsScreenshotRequested())FPlatformMisc::RequestExit(false);
        return;
    }
#include "InteriorPlates.inl"
#endif
    if(n==29){
        for(int i=0;i<Voyage::Count;i++)witnessCheck(V.Mesh[i]&&V.Mesh[i]->GetStaticMesh(),Voyage::Names[i]);
        witnessCheck(V.FirstVisit.Ready(),TEXT("hand-key"));
        witnessCheck(V.Caller.OnQuay(),TEXT("quay actor / walking keys"));
        witnessCheck(V.Coastline.Ready,TEXT("bow bearing"));
        witnessCheck(IsValid(V.EyeGlass),TEXT("eyepiece material"));
        if(!D.bSilent){
            witnessCheck(ChannelSources.Num()==Channel::Count,TEXT("sound count"));
            for(const auto& audio:ChannelSources)witnessCheck(IsValid(audio.Get()),TEXT("sound asset"));
        }
        pic(TEXT("01-crossing"));
    }
    if(n>=30&&n<135){
        int a=1+(n-30)/15;
        if((n-30)%15==0){SpeakPassage(a,8-a);V.Read=1.04f;}
        if((n-30)%15==14)pic(*FString::Printf(TEXT("02-shot%d"),a));
        return;
    }
    if(n==136)ChangePassage(1);
    if(n==174)pic(TEXT("03-saloon"));
    if(n==175)PatrolAction(0);
    if(n==215)pic(TEXT("04-Lovers"));
    if(n==217){travel(-322,14,160);PatrolAction(Voyage::Invitation);}
    if(n==253)pic(TEXT("05-paper"));
    if(n==255){travel(-870,-12,103,-40);V.Door=1;V.Items|=1<<Voyage::Hatch;V.Comparison=true;}
    if(n==267)pic(TEXT("06a-before"));
    if(n==268)V.Comparison=false;
    if(n==283)pic(TEXT("06b-after"));
    if(n==284){PatrolAction(Voyage::Case);V.Lid=.87f;V.Fade=.78f;}
    if(n==295)pic(TEXT("06-chest"));
    if(n==296)travel(197,-53,0);
    if(n==314)pic(TEXT("07-stairs"));
    if(n==315)travel(681,-1,-36);
    if(n==334)pic(TEXT("08-bridge"));
    if(n==335)PatrolAction(Voyage::Helm);
    if(n==372)pic(TEXT("09-captain"));
    if(n==374)travel(405,-303,7);
    if(n==398)pic(TEXT("10-sea"));
    if(n==399){travel(1240,145,-52,-18);V.Comparison=true;}
    if(n==409)pic(TEXT("10a-before"));
    if(n==410)V.Comparison=false;
    if(n==424)pic(TEXT("10b-after"));
    if(n==425)travel(1080,-158,-44);
    if(n==427)PatrolAction(Voyage::Man);
    if(n==468)pic(TEXT("11-guest"));
    if(n==469){travel(1238,8,0);V.Spoken=9;V.Items|=3;PatrolAction(Voyage::Spyglass);}
    if(n==482){
        witnessCheck(V.InLens&&!V.AtOcular&&IsValid(V.GlassCapture)&&V.GlassCapture->TextureTarget,TEXT("eyepiece approach"));
        pic(TEXT("11a-eyepiece"));
    }
    if(n==514){
        pic(TEXT("12-scope"));
        witnessCheck(V.enough()&&!D.bAerial&&V.Coastline.Ready&&V.Coastline.Active&&V.AtOcular,TEXT("board"));
        SavePassage();
    }
    if(n==515)ChangePassage(2);
    if(n==549){witnessCheck(V.islandRide()&&D.Ride.seated&&D.bAerial,TEXT("day car"));pic(TEXT("13-hall"));}
    if(n==550)ChangePassage(3);
    if(n==582)pic(TEXT("14-door"));
    if(n==584){foot(0,5.1f,0);S.approachDoor(0);}
    if(n==607)pic(TEXT("15-hands"));
    if(n==656){
        witnessCheck(S.door[0].t>.99f,TEXT("door"));
        foot(-4.99f,-4.83f,RainWalk::circleHalf,-.19f);S.approachDoor(2);
    }
    if(n==675)pic(TEXT("16-left"));
    if(n==715)foot(-5.11f,-.184f,3.f);
    if(n==742){pic(TEXT("17-visit"));witnessCheck(V.TargetId==5,TEXT("study"));}
    if(n==743)PatrolAction(5);
    if(n==781){witnessCheck(V.speaking()&&V.Exam==5,TEXT("present card"));pic(TEXT("18-live"));}
    if(n==782)ChangePassage(4);
    if(n==823)pic(TEXT("19-storm"));
    if(n==824)ChangePassage(5);
    if(n==859){witnessCheck(V.TargetId==4,TEXT("door target"));PatrolAction(4);}
    if(n==884)pic(TEXT("20-locked"));
    if(n==922){
        witnessCheck(!S.door[0].opening&&S.door[0].t==0&&S.held==-1,TEXT("locked"));
        foot(-3.36f,5.32f,-1.43f,-.052f);
    }
    if(n==951)pic(TEXT("21-walk"));
    if(n==952){foot(-5,5.17,0);V.Windows=17;}
    if(n==970){witnessCheck(V.TargetId==1,TEXT("second window"));PatrolAction(1);}
    if(n==1009)pic(TEXT("22-night"));
    if(n==1010){foot(5,5.17,0);PatrolAction(2);}
    if(n==1050)pic(TEXT("23-inverse"));
    if(n==1051){foot(10,5.17,0);PatrolAction(3);}
    if(n==1085){
        witnessCheck((V.Windows&15)==15&&!QuietCast->IsVisible(),TEXT("panes"));
        SavePassage();ChangePassage(1,true);
        witnessCheck(V.Spoken==9&&V.enough()&&FMath::Abs(V.X-1238)<.1f,TEXT("boat save"));
    }
    if(n==1100){SavePassage(true);ChangePassage(2,true);witnessCheck(V.State==Voyage::Stage::Patrol&&(V.Windows&15)==15,TEXT("night save"));foot(-5,5.17,0);PatrolAction(1);}
    if(n==1134)V.Read=20;
    if(n==1148){witnessCheck(V.State==Voyage::Stage::Light,TEXT("dawn"));ChangePassage(7);foot(-5,5.17,0);}
    if(n==1180)pic(TEXT("24-dawn"));
    if(n==1183)PatrolAction(1);
    if(n==1225){pic(TEXT("25-four"));witnessCheck(QuietCast->IsVisible(),TEXT("reveal"));}
    if(n>=1227&&n<1230)V.Read=20;
    if(n==1252){
        witnessCheck(V.State==Voyage::Stage::Inquiry&&C.active(),TEXT("handoff"));
        foot(0,1.17f,-.54f);D.Arrival.played=true;S.door[0].t=1;S.door[0].opening=true;
        S.seen=255;Q.book(S);Q.index=Q.previous=0;
    }
    if(n==1298)Q.change(S,1);
    if(n==1307)pic(TEXT("26-lift"));
    if(n==1312)pic(TEXT("26-contact"));
    if(n==1316)pic(TEXT("27-leaf"));
    if(n==1355){
        Q.close(S);D.Bridge={};Interview->Enter(S.seen,true);
    }
    if(n==1393)pic(TEXT("28-topics"));
    if(n==1395)Interview->MenuAction(0);
    if(n>1395&&n<1498&&n%8==0)Interview->Time=Interview->Length+1;
    if(n==1506){
        witnessCheck(Interview->Option(0)==0&&Interview->Option(1)==2&&Interview->Option(2)==4&&
            RainWalk::Conversation::asked(Interview->Answered,0),TEXT("fixed answers"));pic(TEXT("29-asked"));
    }
    if(n==1508)Interview->ShowRecords(false);
    if(n==1522)Interview->Present(6);
    if(n>1522&&n<1622&&n%8==0)Interview->Time=Interview->Length+1;
    if(n==1624)pic(TEXT("30-follow"));
    if(n==1626){
        witnessCheck(Interview->FocusedExhibit()==6,TEXT("exhibit"));Interview->FollowUp();
    }
    if(n==1642){Interview->Leave();ChapterSave(true);OpenTitle();C.Chapters=true;}
    if(n==1676)pic(TEXT("31-chapters"));
    if(n==1678){ChangePassage(8,true);witnessCheck(RainWalk::Conversation::asked(Interview->Answered,0)&&S.seen==255,TEXT("saved conversation"));}
    if(n==1697){witnessCheck(V.East.Beat==7&&V.MostRecent==3,TEXT("separate morning"));OpenTitle();}
    if(n==1730)pic(TEXT("32-main"));
    if(n>1734&&!FScreenshotRequest::IsScreenshotRequested()){
        FString results=FString::Printf(TEXT("%s  checks failed %d  ship %d  hall %d  voices %d"),!C.Tests?TEXT("PASS"):TEXT("FAIL"),C.Tests,int(V.Deck.Saved),int(V.East.Saved),int(UE_ARRAY_COUNT(Voyage::Lines)));
        D.saveCheck(TEXT("Voyage.txt"),results);UE_LOG(LogTemp,Display,TEXT("CROSS_DONE %s"),*results);
        FPlatformMisc::RequestExit(false);
    }
}
