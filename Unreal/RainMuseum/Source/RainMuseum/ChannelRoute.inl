    // Deterministic, offline gameplay excerpts. Use the real targeting checks,
    // movement, timing, doors and interaction keys. Only the first mark is staged.
    if(FParse::Param(FCommandLine::Get(),TEXT("RainPassFilm"))){
        using St=Voyage::Stage;
        const bool blocking=FParse::Param(FCommandLine::Get(),TEXT("RainBlock"));
        // Pre-roll in the same view. Keep the first lens and temporal shader
        // initialization out of the gameplay frames and the sound timebase.
        if(D.RollWarm<36){
            if(!D.RollWarm){
                ChangePassage(1);D.Watch.Title=-1;
                V.atSketch();
                V.Time=.2f;V.World=Voyage::RunTo(8)+V.Time;V.T=V.Time;
            }
            ++D.RollWarm;C.Visits=0;
            return;
        }
        if(n==0){V.Time=1.4f;V.World=Voyage::RunTo(8)+V.Time;V.T=V.Time;}
        D.RollKey=FKey();D.RollWalk=false;
        auto press=[&](FKey key,int target){
            UE_LOG(LogTemp,Display,TEXT("ROUTE_KEY %d %d expected %d actual %d cam %.2f %.2f angle %.2f"),n,int(V.State),target,V.TargetId,V.ship()?V.X:S.x,V.ship()?V.Y:S.z,V.ship()?V.Yaw:S.yaw);
            if(target>=0)witnessCheck(V.TargetId==target,TEXT("aim"));
            D.RollKey=key;
        };
        auto f=[](int frame,int first,int last){return RainWalk::fade(float(frame-first)/float(last-first));};
        if(D.RollState!=int(V.State)){D.RollState=int(V.State);D.RollClock=0;D.RollWait=0;}
        int q=D.RollClock;
        if(D.Watch.Title<0)++D.RollClock;
        // Remove the old reaction holds from the input schedule only. The
        // camera, player, score and level continue ticking at the same rate.
        if(V.State==St::Sail){
            if(q>=423)q+=74;     // 0.9 s to read the now-asked reply
            if(q>=1643)q+=77;    // turn toward the glass after his answer
        }
        if(V.State==St::Sail&&q<1835){
            if(q==47)press(EKeys::T,Voyage::Woman);
            if(q==98)press(Archive::Numbers[0],-1);
            if(q==497)press(EKeys::E,-1);
            if(q>=526&&q<900){
                V.Yaw=FMath::Lerp(PacketHull::PassengerStart.yaw,150.f,f(q,526,558));
                V.Pitch=FMath::Lerp(PacketHull::FirstPitch,-27.8f,f(q,526,559));
            }
            if(q==586)press(EKeys::E,Voyage::Invitation);
            if(q==864)press(EKeys::E,-1);
            if(q>=900&&q<1292){
                V.Yaw=150.f*(1.f-f(q,900,951))-90.f*f(q,1041,1072)+90.f*f(q,1129,1155);
                V.Pitch=-27.8f+26.8f*f(q,900,946)+4.5f*f(q,1054,1105)-9.1f*f(q,1182,1275);
                D.RollWalk=(q>=951&&q<1039)||(q>=1072&&q<1129)||(q>=1155&&q<1297);
            }
            if(q>=1292&&q<1755)V.Yaw=13.f*f(q,1292,1311);
            if(q==1322)press(EKeys::T,Voyage::Man);
            if(q==1370)press(Archive::Numbers[0],-1);
            if(q==1720)press(EKeys::E,-1);
            if(q>=1755){
                V.Yaw=13.f+77.f*f(q,1755,1780)-82.39f*f(q,1804,1834);
                V.Pitch=-5.6f+11.22f*f(q,1755,1834);
                D.RollWalk=q>=1780&&q<1803;
            }
        }else if(V.State==St::Sail){
            q-=1835;
            // Approach across the weather deck, then bring the glass to eye.
            V.Yaw=7.61f+29.3f*f(q,17,46)-13.4f*f(q,70,103);
            V.Pitch=5.62f-12.31f*f(q,33,101);
            D.RollWalk=q>=42&&q<75;
            if(q==121)press(EKeys::E,Voyage::Spyglass);
            if(q>161&&q<294){
                V.LookX=-7.94f*f(q,161,193)+16.1f*f(q,193,253)-8.14f*f(q,253,302);
                V.scopeZoom=.411f*f(q,167,211)-.411f*f(q,257,294);
            }
            if(q==332)press(EKeys::E,-1);
            if(q>351){V.Yaw=23.51f-19.43f*f(q,351,389);V.Pitch=-6.69f+14.51f*f(q,351,395);}
            if(q==409){witnessCheck(V.enough(),TEXT("scoped"));press(EKeys::Enter,-1);}
        }else if(V.State==St::Tour&&D.Watch.Title<0){
            if(q==37)press(EKeys::E,0);
            if(q>=102&&q<240){D.RollWalk=true;S.pitch=.061f-.126f*f(q,103,126)+.135f*f(q,129,166)-.132f*f(q,185,239);}
            if(q>=240&&q<376){
                S.yaw=-.5f*PI*(f(q,240,270)+f(q,341,370));
                S.pitch=-.062f-.047f*f(q,335,369);
            }
            if(q>=270&&q<341)D.RollWalk=true;
            if(q==378)press(EKeys::E,2);
            if(q>=436&&q<499)D.RollWalk=true;
            if(q>=436&&q<544){S.yaw=PI+.432f*f(q,488,523);S.pitch=-.185f+.104f*f(q,443,485);}
            if(q==540)press(EKeys::T,5);
            if(V.Windows&&V.Exam<0&&++D.RollWait==26)press(EKeys::Enter,-1);
        }else if(V.State==St::Patrol){
            if(q==34)press(EKeys::E,4);
            if(q>=207&&q<449){
                S.yaw=-.5f*PI*(f(q,207,243)-f(q,314,349));
                S.pitch=.061f-.092f*f(q,211,261);
            }
            if(q>=243&&q<314)D.RollWalk=true;
            if(q==369)press(EKeys::E,1);
            if(q>=409&&q<532){
                V.LookX=-6.77f*f(q,409,442)+11.79f*f(q,444,508);
                V.LookZ=5.85f*f(q,435,492);
            }
            if(q>=549){
                if(q==549)witnessCheck((V.Windows&18)==18&&V.Exam==1,TEXT("watched through the glass"));
                UE_LOG(LogTemp,Display,TEXT("END_PASSAGE %d %d"),n,C.Tests);
                if(!FScreenshotRequest::IsScreenshotRequested())FPlatformMisc::RequestExit(false);
                return;
            }
        }
        if(C.Tests){UE_LOG(LogTemp,Error,TEXT("ROUTE_STOP %d"),n);FPlatformMisc::RequestExit(false);return;}
        if(n>6210){witnessCheck(false,TEXT("crossing took too long"));FPlatformMisc::RequestExit(false);return;}
        if(blocking){
            if((q%59==36&&V.State!=St::Land)||q==339||q==74||q==546||q==118||q==378||q==498)
                pic(*FString::Printf(TEXT("tour-%d-%04d"),int(V.State),q));
        }else pic(*FString::Printf(TEXT("reel-%05d"),n));
        return;
    }
