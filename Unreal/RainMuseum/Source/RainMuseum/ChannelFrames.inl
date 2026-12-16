    if(FParse::Param(FCommandLine::Get(),TEXT("RainPierCheck"))){
        // Contact sheets from the actual running scene. In the final section
        // the normal chapter change hands the view to the player unaided.
        struct Take { int Cue; float At; int Length,Step; const TCHAR* Shot; };
        static constexpr Take Study[]={
            {2,.136f,51,17,TEXT("tower")},{4,.65f,153,9,TEXT("gift")},
            {5,7.12f,167,7,TEXT("gather")},{6,.04f,249,5,TEXT("exit")},
            {6,8.29f,195,13,TEXT("bow")},{6,16.277f,293,9,TEXT("eye")}};
        int first=0,last=int(UE_ARRAY_COUNT(Study));
        FParse::Value(FCommandLine::Get(),TEXT("RainFrom="),first);
        FParse::Value(FCommandLine::Get(),TEXT("RainUntil="),last);
        last=FMath::Clamp(last,0,int(UE_ARRAY_COUNT(Study)));first=FMath::Clamp(first,0,last);
        int frame=n-34;
        if(frame<0)return;
        for(int i=first;i<last;++i){
            const Take& cue=Study[i];
            if(frame>=cue.Length){frame-=cue.Length;continue;}
            if(!frame){
                SpeakPassage(cue.Cue,8-cue.Cue);
                V.Read=cue.At;V.World=V.T=Voyage::RunTo(cue.Cue)+cue.At;V.Time=V.T;
                CameraCut();
            }
            if(i==5){
                if(frame==216)D.Watch.Open=true;
                if(frame==250)D.Watch.Open=false;
                if(frame==271)PatrolAction(Voyage::Woman);
                if(frame==199)witnessCheck(V.State==Voyage::Stage::Sail&&V.TargetId==Voyage::Woman,TEXT("unbroken approach"));
                if(frame%9==8)UE_LOG(LogTemp,Display,TEXT("RAIN_EYE %03d phase %d word %d clock %.4f   X %.3f Y %.3f yaw %.2f focal %.3f"),frame,int(V.State),V.LineId,V.localTime(),V.X,V.Y,V.Yaw,V.FirstAnswer);
            }
            if((frame+1)%cue.Step==0||frame+1==cue.Length)pic(*FString::Printf(TEXT("%s-%03d"),cue.Shot,frame));
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("RainSeaway"))){
            // View the water from positions a player can reach, including
            // the reverse angle from the stern and the saloon's side lights.
            struct WatchPoint { float X,Y,Yaw,Pitch; const TCHAR* Label; };
            static constexpr WatchPoint look[]={
                {-306,55,109,-8,TEXT("window")},{189,86,81,-15,TEXT("porch")},
                {405,-303,-82,-23,TEXT("rail")},{1082,221,42,-7,TEXT("ridge")},
                {1274,-86,2,0,TEXT("approach")},{1324,104,39,-31,TEXT("water")},
                {-1107,-287,-134,-24,TEXT("trail")},{-1320,-105,178,-13,TEXT("wake")}};
            const int i=frame/25,at=frame%25;
            if(i<int(UE_ARRAY_COUNT(look))){
                const auto& p=look[i];
                if(!at){
                    if(V.State!=Voyage::Stage::Sail)ChangePassage(1);
                    D.Watch={};D.Watch.Title=-1;V.FirstAnswer=0;V.LeftDesk=true;
                    travel(p.X,p.Y,p.Yaw,p.Pitch);C.Black=0;
                    UE_LOG(LogTemp,Display,TEXT("SEA_CHECK %s available %d"),p.Label,int(PacketHull::valid(p.X,p.Y,V.Door)));
                }
                if(at==13||at==24)pic(*FString::Printf(TEXT("sea-%s-%02d"),p.Label,at));
                return;
            }
        }
        if(!FScreenshotRequest::IsScreenshotRequested())FPlatformMisc::RequestExit(false);
        return;
    }
    // Editorial marks are in seconds, except for the fractions within a speaking cue.
    // They never set a camera transform or choose a different shader than the live game.
    if(FParse::Param(FCommandLine::Get(),TEXT("RainChannelPlates"))){
        if(n<28)return;
        using St=Voyage::Stage;
        struct Mark{const TCHAR* Label;uint8 State;int8 Line;float Phase;};
        constexpr Mark Setup[]={
            {TEXT("sea"),0,0,.11f},{TEXT("lantern"),0,0,.86f},{TEXT("rise"),0,1,.14f},
            {TEXT("window"),0,1,.88f},{TEXT("library"),0,2,.07f},{TEXT("shelves"),0,2,.431f},{TEXT("room"),0,2,.94f},
            {TEXT("approach"),0,3,.21f},{TEXT("meet"),0,3,.87f},{TEXT("porch"),0,4,.48f},{TEXT("gift"),0,5,.21f},
            {TEXT("cutter"),0,6,.045f},{TEXT("keel"),0,6,.31f},{TEXT("rail"),0,6,.49f},{TEXT("guest"),0,6,.66f},
            {TEXT("aboard"),0,6,.80f},{TEXT("saloon"),0,6,.96f},{TEXT("draw"),0,7,.15f},{TEXT("look"),0,7,.56f},{TEXT("reply"),0,7,.77f},
            {TEXT("deck"),1,-1,1},{TEXT("bow"),1,-2,34},{TEXT("scope"),1,-3,45},{TEXT("focus"),1,-4,74},
            {TEXT("gangway"),2,-1,.14f},{TEXT("car"),2,-1,3.7f},{TEXT("view"),2,-1,8.42f},
            {TEXT("glass"),2,-1,11.85f},{TEXT("station"),2,-1,14.80f},{TEXT("exit"),2,-1,16.25f},{TEXT("gate"),2,-1,18.50f},
            {TEXT("arrival"),3,-1,.15f},{TEXT("study"),3,-2,2.f},
            {TEXT("welcome"),3,43,.68f},{TEXT("handoff"),3,44,.91f},{TEXT("take"),3,45,.11f},{TEXT("red"),3,45,.455f},
            {TEXT("flip"),3,45,.747f},{TEXT("blue"),3,45,.941f},{TEXT("pocket"),3,46,.78f},{TEXT("dusk"),3,-3,2.7f},
            {TEXT("back"),4,-1,7.79f},{TEXT("gone"),4,-1,12.66f},{TEXT("closed"),4,-1,15.59f},
            {TEXT("night"),5,-1,4},{TEXT("last"),5,-2,6},{TEXT("day"),7,-1,3},{TEXT("dawn"),7,-2,5},
            {TEXT("weather"),4,-1,1.3f},{TEXT("return"),4,-1,6.6f},{TEXT("dock"),2,-1,22.42f},
            {TEXT("leather"),0,2,.68f},{TEXT("edge"),0,6,.352f},{TEXT("thumb"),0,6,.579f},{TEXT("wideship"),0,6,.026f},
            {TEXT("light"),0,0,.988f},{TEXT("frame"),0,1,.974f},{TEXT("low"),0,7,.381f},{TEXT("landing"),2,-1,17.852f},
            {TEXT("masks"),0,1,.501f},{TEXT("three"),0,1,.726f},{TEXT("gaze"),0,1,.969f},
            {TEXT("through"),0,1,.422f},{TEXT("profile"),0,6,.702f},{TEXT("hand"),2,-1,24.62f},
            {TEXT("laststep"),2,-1,26.52f},{TEXT("cut"),0,2,.015f},{TEXT("gesture"),3,43,.34f},
            {TEXT("visor"),1,-5,40.1f},{TEXT("throughlens"),1,-6,46.4f},
            {TEXT("lean1"),1,-7,.14f},{TEXT("lean2"),1,-7,.30f},{TEXT("lean3"),1,-7,.41f},
            {TEXT("lean4"),1,-7,.503f},{TEXT("lean5"),1,-7,.573f},{TEXT("lean6"),1,-7,.61f},
            {TEXT("lean7"),1,-7,.684f},{TEXT("lean8"),1,-7,.769f},{TEXT("lean9"),1,-7,.879f},
            {TEXT("left1"),1,-8,.51f},{TEXT("left2"),1,-8,.713f},
            {TEXT("post1"),2,-1,17.10f},{TEXT("post2"),2,-1,17.97f},{TEXT("duty"),2,-1,18.96f},
            {TEXT("cable1"),4,-1,9.38f},{TEXT("cable2"),4,-1,11.03f},{TEXT("cable3"),4,-1,12.13f},
            {TEXT("cable4"),4,-1,13.31f},{TEXT("cable5"),4,-1,15.06f},{TEXT("absent"),4,-1,17.4f},
            {TEXT("sea2"),0,0,.38f},{TEXT("glass2"),0,1,.12f},{TEXT("book2"),0,1,.31f},
            {TEXT("masks2"),0,1,.52f},{TEXT("arc2"),0,1,.74f},{TEXT("end2"),0,1,.976f},
            {TEXT("vow"),0,2,.24f},{TEXT("vowb"),0,3,.135f},{TEXT("vowc"),0,3,.32f},
            {TEXT("step1"),0,3,.417f},{TEXT("step2"),0,3,.51f},{TEXT("step3"),0,3,.617f},
            {TEXT("step4"),0,3,.741f},{TEXT("step5"),0,3,.834f},{TEXT("step6"),0,3,.966f},
            {TEXT("portico"),0,4,.054f},{TEXT("pass2"),0,5,.13f},{TEXT("mark2"),0,5,.95f},
            {TEXT("list1"),0,6,.003f},{TEXT("list2"),0,6,.17f},{TEXT("list3"),0,6,.324f},
            {TEXT("pilot1"),0,6,.383f},{TEXT("pilot2"),0,6,.474f},{TEXT("sailing2"),0,6,.623f},
            {TEXT("lean"),0,6,.803f},{TEXT("lounge2"),0,6,.939f},{TEXT("tip"),0,7,.063f},
            {TEXT("turna"),0,7,.28f},{TEXT("turnb"),0,7,.459f},{TEXT("turnc"),0,7,.623f},
            {TEXT("turnd"),0,7,.935f},
            // A continuous view through the octagon and over the embarkation desk.
            {TEXT("a0"),0,0,.41f},{TEXT("a1"),0,0,.73f},{TEXT("a2"),0,0,.886f},{TEXT("a3"),0,0,.98f},
            {TEXT("b0"),0,1,.035f},{TEXT("b1"),0,1,.13f},{TEXT("b2"),0,1,.2f},{TEXT("b3"),0,1,.28f},
            {TEXT("b4"),0,1,.38f},{TEXT("b5"),0,1,.5f},{TEXT("b6"),0,1,.6f},{TEXT("b7"),0,1,.66f},
            {TEXT("b8"),0,1,.7f},{TEXT("b9"),0,1,.85f},{TEXT("b10"),0,1,.96f},{TEXT("c0"),0,2,.15f},
            {TEXT("c1"),0,2,.7f},{TEXT("d0"),0,3,.071f},{TEXT("d1"),0,3,.272f},{TEXT("d2"),0,3,.47f},
            {TEXT("d3"),0,3,.588f},{TEXT("d4"),0,3,.62f},{TEXT("d5"),0,3,.75f},{TEXT("d6"),0,3,.9f},
            {TEXT("e0"),0,4,.07f},{TEXT("e1"),0,4,.69f},{TEXT("f0"),0,5,.04f},{TEXT("f1"),0,5,.201f},
            {TEXT("f2"),0,5,.259f},{TEXT("f3"),0,5,.269f},{TEXT("f4"),0,5,.292f},{TEXT("f5"),0,5,.34f},
            {TEXT("f6"),0,5,.38f},{TEXT("f7"),0,5,.42f},{TEXT("f8"),0,5,.46f},{TEXT("f9"),0,5,.5f},
            {TEXT("f10"),0,5,.55f},{TEXT("f11"),0,5,.6f},{TEXT("f12"),0,5,.65f},{TEXT("f13"),0,5,.689f},
            {TEXT("f14"),0,5,.71f},{TEXT("f15"),0,5,.75f},{TEXT("f16"),0,5,.8f},{TEXT("f17"),0,5,.86f},
            {TEXT("f18"),0,5,.9f},{TEXT("f19"),0,5,.95f},{TEXT("f20"),0,5,.99f},{TEXT("g0"),0,6,.003f},
            {TEXT("g1"),0,6,.12f},{TEXT("g2"),0,6,.235f},{TEXT("g3"),0,6,.31f},{TEXT("g4"),0,6,.36f},
            {TEXT("g5"),0,6,.435f},{TEXT("g6"),0,6,.56f},{TEXT("g7"),0,6,.75f},{TEXT("g8"),0,6,.9f},
            {TEXT("h0"),0,7,.2f},{TEXT("h1"),0,7,.53f},{TEXT("h2"),0,7,.77f}
        };
        constexpr int hold=10;
        int start=0,end=UE_ARRAY_COUNT(Setup);
        FParse::Value(FCommandLine::Get(),TEXT("RainFrom="),start);FParse::Value(FCommandLine::Get(),TEXT("RainTo="),end);
        const int i=FMath::Max(start,0)+(n-28)/hold;
        if(i>=FMath::Min<int>(end,UE_ARRAY_COUNT(Setup))){
            if(!FScreenshotRequest::IsScreenshotRequested())FPlatformMisc::RequestExit(false);
            return;
        }
        const auto& cut=Setup[i];
        const auto stage=St(cut.State);
        const int frame=(n-28)%hold;
        const int cue=cut.Line;
        if(stage!=V.State||C.Mode==FEastChapter::Title)ChangePassage(cut.State);
        if(frame==0){
            CameraCut();V.Departure=-1.f;
            if(stage==St::Sail){
                if(cue==-1)travel(405,-303,7,-5);
                else travel(1165,-114,4.6f,5.71f);
                if(cue<=-7){
                    if(cue==-7)travel(-315,-2,134,-26);else travel(-521,-3,62,-33);
                    PatrolAction(Voyage::Invitation);
                }else if(cue<=-3)PatrolAction(Voyage::Spyglass);
            }
            if(stage==St::Tour){
                if(cue==-1)foot(0,5.13,0,.068);
                else if(cue==-3){foot(-5.11f,-.184f,3.f);V.Departure=cut.Phase;V.Windows=1;}
                else{foot(-5.11f,-.184f,3.f);V.Windows=0;V.Exam=cue<0?-1:5;
                    S.door[2].t=1.f;S.door[2].opening=true;}
            }
            if(V.patrol()){
                foot(-5,5.17f,0);V.Windows=17;
                if(cue==-2)PatrolAction(1);
            }
            if(cue>=0)SpeakPassage(cue,1);
        }
        V.T=cue>=0?Voyage::RunTo(cue)-Voyage::RunTo(stage==St::Inlet?0:43)+cut.Phase*Voyage::Lines[cue].Duration:cut.Phase;
        V.World=V.T;V.Time=V.T;
        if(cue>=0)V.Read=cut.Phase*Voyage::Lines[cue].Duration;
        if(V.islandRide()){V.LandingStarted=true;
            const int show=stage==St::Land?(V.T<17.85f?40:V.T<21.2f?41:42):V.T<10.6f?47:V.T<15.f?48:49;
            if(V.LineId!=show)SpeakPassage(show,1);
            V.Read=.051f;}
        if(V.leaving())V.Departure=cut.Phase;
        if(V.Exam>=0)V.Fade=1;
        if(stage==St::Sail&&cue<=-5)V.Fade=cue<=-7?cut.Phase:cue==-5?.283f:.466f;
        if(stage==St::Sail&&cue==-4)V.Focus=V.scopeZoom=.74f;
        C.Black=0.f;
        if(frame==hold-1)pic(cut.Label);
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("RainSeaFilm"))){
        // Four accessible places, at eye level. The user-facing cuts are
        // confined to this capture path. The glass is acquired via normal E.
        const bool plates=FParse::Param(FCommandLine::Get(),TEXT("RainSeaProof"));
        auto stand=[&](float x,float y){
            witnessCheck(PacketHull::valid(x,y,V.Door),TEXT("sea viewpoint on deck"));
            travel(x,y,0);V.FirstAnswer=0.;V.LeftDesk=true;D.Watch={};D.Watch.Title=-1;
            V.Guide=0;D.bHelp=false;C.Black=0.;
        };
        if(D.RollWarm<38){
            if(!D.RollWarm){
                ChangePassage(1);stand(-1320,-105);
                V.Time=4.;V.World=Voyage::RunTo(8)+V.Time;V.T=V.Time;
                V.Yaw=154;V.Pitch=-12;
            }
            ++D.RollWarm;C.Visits=0;return;
        }
        D.RollKey=FKey();
        auto pan=[&](int first,int last){
            const float u=RainWalk::sat(float(n-first)/(last-first));
            return .216f*u+.784f*RainWalk::fade(u);
        };
        if(n<118){
            V.Yaw=154.f+31.f*pan(0,125);V.Pitch=-12.f+8.2f*pan(12,117);
        }else if(n<232){
            if(n==118)stand(-306,55);
            V.Yaw=125.f-46.2f*pan(113,237);V.Pitch=-9.4f+4.2f*pan(129,227);
        }else if(n<352){
            if(n==232)stand(405,-303);
            V.Yaw=-116.3f+59.4f*pan(226,358);
            V.Pitch=-19.2f-5.9f*pan(228,262)+17.7f*pan(268,357);
        }else{
            if(n==352)stand(1244,-31);
            if(n<452){
                V.Yaw=-17.4f+42.3f*pan(348,445);
                V.Pitch=7.1f-16.7f*pan(392,443);
            }
            if(n==452){
                witnessCheck(V.TargetId==Voyage::Spyglass,TEXT("spyglass from deck"));
                D.RollKey=EKeys::E;
            }
            if(n>=491&&n<616){
                V.LookX=-5.41f*pan(491,517)+11.29f*pan(517,583)-5.88f*pan(583,615);
                V.scopeZoom=.386f*(pan(499,531)-pan(561,614));
            }
            if(n==622){
                witnessCheck(V.Exam==Voyage::Spyglass&&!V.speaking(),TEXT("full scope narration"));
                D.RollKey=EKeys::E;
            }
            if(n>639){
                V.Yaw=24.9f-19.8f*pan(639,697);
                V.Pitch=-9.6f+17.67f*pan(642,699);
            }
            if(n==704)witnessCheck(V.Exam<0&&V.visited(Voyage::Spyglass),TEXT("glass recorded"));
        }
        if(n<714){
            if(!plates||n%24==14||n==713||(n>=451&&n<482)||(n>=619&&n<654))
                pic(*FString::Printf(TEXT("reel-%05d"),n));
        }else if(!FScreenshotRequest::IsScreenshotRequested()){
            UE_LOG(LogTemp,Display,TEXT("SEA_END %d ERRORS %d"),n,C.Tests);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("RainTideFilm"))){
        // Hold the same camera through the playable reply and a watch inspection.
        // Only input events are scheduled. The scene and watch have no overrides.
        const bool extend=FParse::Param(FCommandLine::Get(),TEXT("RainHandover"));
        const bool sail=V.State==Voyage::Stage::Sail;
        const int q=extend&&sail?D.AfterTitle++:-1;
        if(q>=0){
            D.RollKey=FKey();
            if(q==85){
                witnessCheck(V.TargetId==Voyage::Woman,TEXT("Lovers within reach"));
                D.RollKey=EKeys::T;
            }
            if(q==130){
                witnessCheck(V.Exam==Voyage::Woman&&!V.speaking(),TEXT("first question available"));
                D.RollKey=Archive::Numbers[0];
            }
            if(q==426){
                witnessCheck((V.Spoken&1)&&!V.speaking(),TEXT("whole reply"));
                D.RollKey=EKeys::E;
            }
            if(q==486||q==704)D.RollKey=EKeys::Tab;
            if(q==558||q==678)witnessCheck(D.Watch.Open&&D.Watch.Zoom>.999f,TEXT("pocket watch"));
            if(q==733)witnessCheck(D.Watch.Zoom<.001f&&!D.Watch.Open&&V.TargetId==Voyage::Woman,TEXT("return to Lovers"));
            if(q%15==0)UE_LOG(LogTemp,Display,TEXT("PIER_PLAY %d sail %d dial %.6f zoom %.3f XY %.3f %.3f yaw %.3f focus %.3f"),
                              n,q,V.localTime(),D.Watch.Zoom,V.X,V.Y,V.Yaw,V.FirstAnswer);
        }
        // A pickup preserves the entire run-up, animation, camera history
        // and cue clock. It limits only the output frames, inclusive.
        int32 first=0,last=MAX_int32;
        FParse::Value(FCommandLine::Get(),TEXT("RainFromFrame="),first);
        FParse::Value(FCommandLine::Get(),TEXT("RainToFrame="),last);
        if(n<=last&&(V.State==Voyage::Stage::Inlet||(sail&&(extend?q<750:V.T<2.45f)))){
            if(n>=first)pic(*FString::Printf(TEXT("reel-%05d"),n));
        }
        else if(!FScreenshotRequest::IsScreenshotRequested()){
            UE_LOG(LogTemp,Display,TEXT("CHANNEL_END %d ERRORS %d"),n,C.Tests);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
