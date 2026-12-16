// Sea, island approach and investigation are independent. Itinerary records
// only the selected destination and the investigation clock, never evidence.
void ARainPlayer::SavePassage(bool bRead){
    auto& D=*Play;auto& C=D.Chapter;auto& V=D.Route;auto& S=D.Room;
    const FString folder=CaseFile::Folder(C);
    auto& Files=IFileManager::Get();
    auto write=[&](const FString& name,TArray<uint8>& bytes){
        Files.MakeDirectory(*folder,true);
        uint32 crc=FCrc::MemCrc32(bytes.GetData(),bytes.Num());
        bytes.Append(reinterpret_cast<const uint8*>(&crc),sizeof(crc));
        auto file=folder/name;auto temp=file+TEXT(".new");
        if(FFileHelper::SaveArrayToFile(bytes,*temp)&&Files.Move(*file,*temp,true,true))return true;
        C.Badge=4;C.Warning=1;C.Status=TEXT("航程未能保存，请检查空间");
        return false;
    };
    auto read=[&](const FString& name,TArray<uint8>& bytes){
        if(Files.FileSize(*(folder/name))>256||!FFileHelper::LoadFileToArray(bytes,*(folder/name))||bytes.Num()<8)return false;
        uint32 crc=0;FMemory::Memcpy(&crc,bytes.GetData()+bytes.Num()-4,4);bytes.SetNum(bytes.Num()-4);
        return crc==FCrc::MemCrc32(bytes.GetData(),bytes.Num());
    };
    const FString ship=TEXT("Eastbound.sav"),hall=TEXT("BeforeDawn.sav"),last=TEXT("Itinerary.sav");
    if(bRead){
        auto restore=[&](const FString& file,Voyage::Record& target,bool boat){
            target={};
            TArray<uint8> data;if(!read(file,data))return;
            FMemoryReader r(data,true);Voyage::Record tmp;tmp.data(r);
            if(!r.IsError()&&r.AtEnd()&&tmp.Saved&&tmp.safe()&&(boat?tmp.Beat==1:(tmp.Beat==3||tmp.Beat==5||tmp.Beat==7||tmp.Beat==8)))target=tmp;
        };
        restore(ship,V.Deck,true);restore(hall,V.East,false);
        // Early 0.3 builds wrote a case timestamp over the island bookmark.
        // Preserve that clock, without ever treating it as an island visit.
        const bool priorMorning=V.East.Saved&&V.East.Beat==8;
        V.InquiryTime=priorMorning?V.East.Time:0.f;
        if(priorMorning)V.East={};
        V.MostRecent=0;
        TArray<uint8> data;
        if(read(last,data)){
            FMemoryReader r(data,true);int32 which=0;r<<which;
            if(!r.IsError()&&r.AtEnd()&&priorMorning&&which==Voyage::OnIsland)which=Voyage::AtDawn;
            float seconds=V.InquiryTime;
            if(!r.IsError()&&!r.AtEnd())r<<seconds;
            if(!r.IsError()&&r.AtEnd()&&which>=Voyage::AtSea&&which<=Voyage::AtDawn&&
               FMath::IsFinite(seconds)&&seconds>=0&&seconds<1.e7f){
                V.MostRecent=which;V.InquiryTime=seconds;
            }
        }
    }else{
        if(C.Mode==FEastChapter::Title||V.film())return;
        int32 which=Voyage::AtDawn;
        if(V.active()){
            const bool boat=V.ship();
            Voyage::Record slot;
            slot.Saved=true;slot.Beat=uint8(V.State);slot.Time=V.Time;
            if(boat){
                slot.X=V.X;slot.Y=V.Y;slot.Yaw=V.Yaw;slot.Pitch=V.Pitch;slot.Spoken=V.Spoken;slot.Items=V.Items;
            }else{
                slot.X=S.x;slot.Y=S.z;slot.Yaw=FMath::UnwindRadians(S.yaw);slot.Pitch=S.pitch;slot.Windows=V.Windows;
                for(int i=0;i<5;i++)if(S.door[i].opening&&V.State==Voyage::Stage::Tour)slot.Doors|=1<<i;
            }
            TArray<uint8> bytes;FMemoryWriter a(bytes,true);slot.data(a);a.Close();
            if(!write(boat?ship:hall,bytes))return;
            if(boat)V.Deck=slot;else V.East=slot;
            which=boat?Voyage::AtSea:Voyage::OnIsland;
        }else if(!C.HasSave)return;
        float seconds=V.active()?V.InquiryTime:V.Time;
        TArray<uint8> mark;FMemoryWriter b(mark,true);b<<which<<seconds;b.Close();
        if(write(last,mark)){V.MostRecent=which;V.InquiryTime=seconds;}
        V.Idle=0;
    }
    C.HasPassage=V.started();
}
void ARainPlayer::SpeakPassage(int Index,int Count){
    auto& V=Play->Route;StopEntry();
    V.LineId=Index;V.Read=0;V.Start=Index;V.Until=Index+Count;V.Keys.Reset();V.Holding=false;
    if(Index<0||Index>=int(UE_ARRAY_COUNT(Voyage::Lines))){V.LineId=-1;return;}
    const auto& cue=Voyage::Lines[Index];
    auto root=FPaths::ProjectContentDir()/TEXT("Archive/Recall")/FString::Printf(TEXT("crossing%02d"),Index);
    if(V.actressSpeaking()||FCString::Strcmp(cue.Name,TEXT("船长"))==0)FFileHelper::LoadFileToArray(V.Keys,*(root+TEXT(".keys")));
    if(Play->bSilent)return;
    TArray<uint8> data;
    if(!FFileHelper::LoadFileToArray(data,*(root+TEXT(".voice")))||data.Num()<44)return;
    ReadingWave=NewObject<USoundWaveProcedural>(this);
    ReadingWave->SetSampleRate(24000);ReadingWave->NumChannels=1;ReadingWave->Duration=cue.Duration;
    ReadingWave->SoundGroup=SOUNDGROUP_Voice;ReadingWave->bLooping=false;
    ReadingWave->QueueAudio(data.GetData()+44,data.Num()-44);
    ReadingVoice=UGameplayStatics::CreateSound2D(this,ReadingWave,.861f*DialogueGain(),1,0,nullptr,false,false);
    if(ReadingVoice){
        ReadingVoice->bReverb=false;
        ReadingVoice->bAllowSpatialization=false;
        ReadingVoice->Play();
    }
}
void ARainPlayer::ChangePassage(int StageNo,bool Resume){
    using St=Voyage::Stage;
    auto& D=*Play;auto& V=D.Route;auto& C=D.Chapter;auto PC=Cast<APlayerController>(Controller);
    auto st=St(StageNo);
    const St previous=V.State;
    if(st==St::Inquiry)C.HasSave=ChapterLoad(false);
    const bool arriving=C.active()&&!Resume&&((st==St::Land&&V.State==St::Sail)||
                                               (st==St::Inquiry&&V.State==St::Find));
    if(arriving){
        D.Room.stop();SavePassage();
        // An older morning case is never an island bookmark. Crossing from
        // the ship always leads to the first visit unless the player chooses
        // their existing pre-dawn bookmark explicitly.
        if(!C.bRun&&(st==St::Land?V.East.Saved:C.HasSave)){
            V.Exam=V.TargetId=-1;V.Fade=0;V.Dropping=false;
            C.go(FEastChapter::Pause);C.Confirm=FEastChapter::Transfer;C.Chosen=StageNo;
            if(Interface)Interface->Mode(PC,true,nullptr,true);
            return;
        }
    }
    const auto& rec=st<=St::Sail?V.Deck:V.East;
    if(st!=St::Inquiry){Resume=Resume&&rec.Saved;if(Resume)st=St(rec.Beat);}
    if(st==St::Inquiry){
        if(Resume&&!C.HasSave){
            C.Warning=1;C.Badge=6.f;C.Selection=0;
            C.Status=TEXT("未找到可读取的清晨手记，未开启新调查。");return;
        }
        if(!Resume&&C.HasSave&&!C.bRun){
            if(C.Chosen!=8||(C.Confirm!=FEastChapter::Replace&&C.Confirm!=FEastChapter::Transfer)){
                if(!C.menu())C.go(FEastChapter::Pause);
                C.Confirm=FEastChapter::Replace;C.Selection=0;C.Chosen=8;C.Guard=.15f;
                return;
            }
            if(!CaseFile::KeepInvestigation(C)){
                C.Warning=1;C.Badge=8.f;C.Selection=0;
                C.Status=TEXT("未能备份清晨手记。原档没有更改，请检查本机空间。");return;
            }
        }
        const float seconds=Resume?V.InquiryTime:V.State==St::Find?V.Time:0.f;
        V.Forced=true;StartCase(Resume);V.Time=seconds;V.Forced=false;
        if(C.active())ChapterSave(true);
        return;
    }
    if(Interview&&Interview->InConversation())Interview->Leave();
    const bool seamless=previous==St::Inlet&&st==St::Sail&&!Resume&&V.LineId<0&&!D.bAerial;
    D.Desk->Exit(PC);StopEntry();
    if(!seamless)SetFlight(false);
    if(Interface)Interface->Mode(PC,false);
    D.bClean=D.bHelp=D.Prefs.open=false;D.Study=RainWalk::Instrument{};D.Study.beginTriptych();
    C.go(FEastChapter::World);C.PrologueSeen=false;C.Look={};C.Cue=-1;C.NextLeaf=-1;
    C.Badge=0;C.Black=1;C.Warning=0;C.HasEntered=false;D.Bridge=FGazeChange{};
    auto& S=D.Room;S=RainWalk::Walk{};S.catwalk=true;S.z=6.15f;S.pitch=.096f;
    D.Watch={};
    if(!Resume&&(!C.bRun||FParse::Param(FCommandLine::Get(),TEXT("RainTitleTake"))||FParse::Param(FCommandLine::Get(),TEXT("RainTideFilm"))||FParse::Param(FCommandLine::Get(),TEXT("RainPassFilm"))||FParse::Param(FCommandLine::Get(),TEXT("RainDialTest")))){
        // Show the name once at the cut. A resumed bookmark goes straight to play.
        // The prologue title is over the water. Do not block the player's reply.
        if(previous==St::Inlet&&st==St::Sail)D.Watch.Title=-1;
        if(previous==St::Land&&st==St::Tour)D.Watch.Title=1;
    }
    V.next(st);V.Time=0;V.Spoken=0;V.Items=0;V.Windows=0;
    if(!Resume&&(st==St::Inlet||st==St::Sail))V.atSketch();
    if(Resume){
        V.Time=rec.Time;
        if(V.ship()){
            V.Items=rec.Items;V.Spoken=rec.Spoken;V.Door=V.visited(Voyage::Hatch)?1:0;
            if(PacketHull::valid(rec.X,rec.Y,V.Door)){V.X=rec.X;V.Y=rec.Y;V.Yaw=rec.Yaw;V.Pitch=rec.Pitch;}
        }else{
            V.Windows=rec.Windows;
            for(int i=0;i<5;i++)if(rec.Doors&(1<<i)){S.door[i].t=1;S.door[i].opening=true;}
            if(S.valid(rec.X,rec.Y)){S.x=rec.X;S.z=rec.Y;S.yaw=rec.Yaw;S.pitch=rec.Pitch;}
        }
    }
    if(!Resume&&((previous==St::Land&&st==St::Tour)||(previous==St::Storm&&st==St::Patrol))){
        S.z=Voyage::FCrossingRide::ExitSouth;S.pitch=Voyage::FCrossingRide::ExitPitch;
        C.Black=0;
    }
    if(!Resume&&previous==St::Inlet&&st==St::Sail)C.Black=0;
    if(st==St::Patrol)S.torch=true;
    if(st==St::Land||st==St::Light||st==St::Storm)SetFlight(true);
    auto say=[&](Voyage::Group g){SpeakPassage(g.First,g.Count);};
    if(st==St::Inlet)say(Voyage::Arrival);
    if(V.islandRide())D.Ride.select(true);
    if(st==St::Storm)say(Voyage::Missing);
    if(st==St::Light)say(Voyage::Dawn);
    if(!V.film())SavePassage();
    // The final shot has already arrived at the playable lens. Preserve its
    // render history and lens for this hand-off, even on the title's first tick.
    if(!seamless)CameraCut();
    UpdateSet();
}
void ARainPlayer::PatrolAction(int id){
    using St=Voyage::Stage;
    auto& D=*Play;auto& V=D.Route;auto& S=D.Room;
    auto mode=[&](bool on){if(Interface)Interface->Mode(Cast<APlayerController>(Controller),on,nullptr,on);};
    auto say=[&](Voyage::Group g){SpeakPassage(g.First,g.Count);};
    D.bClean=D.bHelp=false;
    S.stop();V.Guide=0;V.Fade=0;V.Dropping=false;V.LookX=V.LookZ=0;
    if(V.ship()){
        V.Exam=id;
        if(id<=2){V.Selection=0;mode(true);return;}
        V.Items|=1<<id;
        switch(id){
        case Voyage::Invitation:say(Voyage::Letter);break;
        case Voyage::Gazette:say(Voyage::Press);break;
        case Voyage::Case:say(Voyage::Luggage);break;
        case Voyage::Hatch:V.Exam=-1;Sound(TEXT("door"),.22f,.82f);break;
        case Voyage::Map:say(Voyage::Chart);break;
        case Voyage::Spyglass:V.Focus=V.scopeZoom=0;say(Voyage::Scope);break;
        case Voyage::Wheel:Sound(TEXT("stop"),.19f,.81f);break;
        case Voyage::Leave:
            V.Exam=-1;SavePassage();V.FerryExit=0;V.Walk=0;V.TargetId=-1;return;
        }
        if(id==Voyage::Invitation||id==Voyage::Gazette||id==Voyage::Map)Sound(TEXT("paper"),.29f);
    }else if(V.State==St::Tour){
        if(id<5){S.approachDoor(id);return;}
        if(id==6){
            SavePassage();V.Departure=0;V.TargetId=-1;V.LastShot=-1;return;
        }
        V.Exam=id;say(Voyage::Stay);
    }else if(id==4){
        V.Grip=0;S.approachDoor(0);S.door[0].opening=false;
        V.Windows|=16;say(Voyage::Locked);
    }else{
        V.Exam=id;
        if(V.State==St::Find&&id==1)say(Voyage::Four);
        else if(V.State==St::Patrol){
            const bool returned=(V.Windows&15)==15&&id==1;
            V.Windows|=1<<id;
            if(returned)say(Voyage::Empty);
            else say(Voyage::Check[id]);
        }
    }
    SavePassage();
}
void ARainPlayer::TickPassage(float dt){
    using St=Voyage::Stage;
    auto& D=*Play;auto& V=D.Route;auto& C=D.Chapter;auto& S=D.Room;
    auto PC=Cast<APlayerController>(Controller);if(!PC)return;
    auto hit=[&](FKey k){
#if !UE_BUILD_SHIPPING
        if(C.bVoyageTest&&D.RollKey==k)return C.Guard<=0;
#endif
        return C.Guard<=0&&FRainInput::Hit(PC,k);
    };
    auto down=[&](FKey k){
#if !UE_BUILD_SHIPPING
        if(C.bVoyageTest&&D.RollWalk&&k==EKeys::W)return true;
#endif
        return PC->IsInputKeyDown(k);
    };
    const bool back=hit(EKeys::Escape),act=hit(EKeys::E)||hit(EKeys::LeftMouseButton);
    auto ui=[&](bool on){if(Interface)Interface->Mode(PC,on,nullptr,on);};
    auto release=[&](){
        if(V.ship()&&V.Exam<=2)ui(false);
        V.Dropping=true;V.Doing=-1;V.Log=false;SpeakPassage(-1,0);
    };
    auto next=[&](){
        if(V.emerging()){V.FerryExit=-1;ChangePassage(2);}
        else if(V.leaving()){V.Departure=-1;ChangePassage(4);}
        else if(V.State==St::Inlet)ChangePassage(1);
        else if(V.State==St::Land)ChangePassage(3);
        else if(V.State==St::Storm)ChangePassage(5);
        else if(V.State==St::Light)ChangePassage(7);
    };
    if(!V.film()&&V.Exam<0&&!V.Log&&!V.speaking()){
        if(hit(EKeys::H)){D.bClean=false;D.bHelp=!D.bHelp;}
        if(hit(EKeys::V)){D.bHelp=false;D.bClean=!D.bClean;}
        if(hit(EKeys::G))D.bClean=false;
    }
    if(back){
        if(D.bHelp){D.bHelp=false;return;}
        if(V.Log){V.Log=false;return;}
        if(V.Exam>=0&&!V.film()&&V.Start!=Voyage::Four.First&&V.Start!=Voyage::Empty.First){release();return;}
        S.stop();SavePassage();C.go(FEastChapter::Pause);ui(true);
        if(ReadingVoice)ReadingVoice->SetPaused(true);
        return;
    }
    if(V.film()&&hit(EKeys::Enter)){next();D.Watch.Title=-1;return;}
    const bool space=hit(EKeys::SpaceBar);
    if(V.film()&&space){
        V.Holding=!V.Holding;if(ReadingVoice)ReadingVoice->SetPaused(V.Holding);
    }
    if(V.Holding)return;
    // Walking still uses a bounded collision step. Run shots and dialogue on
    // the presentation clock so an expensive frame cannot slow a speaker down.
    const float elapsed=C.bRun?dt:FMath::Clamp(GetWorld()->DeltaTimeSeconds,dt,.251f);
    V.T+=elapsed;V.World+=elapsed;V.Idle+=elapsed;D.Clock+=elapsed;C.Clock+=elapsed;
    if(V.leaving()){
        V.Departure+=elapsed;
        // The evening establishing shot always shows the main door shut.
        // Never change the daytime bookmark or any inspection progress.
        if(V.Departure>=.91f&&V.Departure-elapsed<.91f){S.door[0].t=0.f;S.door[0].opening=false;}
        if(V.Departure>=5.4f){next();return;}
    }
    if(V.emerging()&&(V.FerryExit+=elapsed)>=2.3f){next();return;}
    if(V.State==St::Land&&!V.LandingStarted&&V.T>=17.80f-Voyage::Lines[40].Duration-.31f){
        V.LandingStarted=true;SpeakPassage(Voyage::Landing.First,Voyage::Landing.Count);
    }
    if(V.speaking()){
        const auto& line=Voyage::Lines[V.LineId];
        const float before=V.Read;
        V.Read+=elapsed;
        if(!C.bRun&&ReadingVoice&&ReadingWave&&ReadingVoice->IsPlaying()){
            const int32 remaining=ReadingWave->GetAvailableAudioByteCount();
            const float position=line.Duration-remaining/48000.f-.048f;
            if(position>.078f&&before<line.Duration-.09f&&position>before-.15f){
                const float lag=position-V.Read;
                if(FMath::Abs(lag)>.045f)V.Read=FMath::Max(before,V.Read+FMath::Clamp(.41f*lag,-.028f,.17f));
            }
        }
        if((space&&!V.film())||V.Read>=line.Duration+.31f){
            auto start=V.Start;
            if(V.LineId+1<V.Until){
                int index=V.LineId+1;
                SpeakPassage(index,V.Until-index);V.Start=start;
            }else{
                SpeakPassage(-1,0);V.Doing=-1;
                if(V.film()&&!V.islandRide()){next();return;}
                if(start==Voyage::Stay.First){V.Windows=1;release();SavePassage();}
                if(start==Voyage::Four.First){ChangePassage(8);return;}
                if(start==Voyage::Empty.First){ChangePassage(6);return;}
                if((start==Voyage::Locked.First||start==Voyage::Return.First)&&V.Exam<0)C.Guard=.11f;
            }
        }
    }
    if(V.islandRide()&&!V.speaking()&&(V.State==St::Storm||V.LandingStarted)
            &&V.T>Voyage::FCrossingRide::Duration(V.State==St::Storm)+.183f){next();return;}
    if(!V.film()&&V.Idle>8.5f&&S.held<0)SavePassage();
    if(V.Exam>=0){
        const bool note=V.ship()&&V.Exam==Voyage::Invitation;
        const float rate=note?(V.Dropping?-.889f:.792f):(V.Dropping?-1.19f:1.13f);
        V.Fade=FMath::Clamp(V.Fade+rate*elapsed,0.f,1.f);
        if(V.Dropping&&V.Fade<=0){
            V.Dropping=false;V.Exam=-1;
            if(V.State==St::Patrol&&(V.Windows&15)==15&&!(V.Windows&32)){
                V.Windows|=32;SpeakPassage(Voyage::Return.First,Voyage::Return.Count);
            }
        }
    }
    V.Door=FMath::Min(1.f,V.Door+(V.visited(Voyage::Hatch)?dt:0));
    V.Lid=FMath::Clamp(V.Lid+(V.Exam==Voyage::Case&&!V.Dropping?dt*1.03f:-dt*1.19f),0.f,1.f);
    float mx=0,my=0;if(!Interface||Interface->MayTurn())PC->GetInputMouseDelta(mx,my);
    if(V.film()){
        if(V.islandRide()&&!V.alighted())V.Crossing.Look(mx,my,float(hit(EKeys::MouseScrollUp))-float(hit(EKeys::MouseScrollDown)),V.T,V.State==St::Storm);
        S.time+=dt;D.Flight=FMath::Min(15.6f,V.T*1.01f+1.1f);
    }else if(V.Exam>=0){
        if(!V.Dropping){
            if(V.ship()&&V.Exam<=2){
                if(!V.speaking()){
                    if(hit(EKeys::Down)||hit(EKeys::S))V.Selection=(V.Selection+1)%3;
                    if(hit(EKeys::Up)||hit(EKeys::W))V.Selection=(V.Selection+2)%3;
                    int sel=hit(EKeys::Enter)?V.Selection:-1;
                    for(int j=0;j<3;j++)if(hit(Archive::Numbers[j]))sel=j;
                    if(sel>=0){
                        auto g=Voyage::Talks[V.Exam][sel];V.Selection=sel;V.Doing=sel;
                        SpeakPassage(g.First,g.Count);V.Items|=1<<V.Exam;V.Spoken|=1<<(V.Exam*3+sel);SavePassage();
                    }
                    if(hit(EKeys::E))release();
                }
            }else{
                if(V.patrol()||V.Exam==Voyage::Spyglass){
                    if(V.Exam==Voyage::Spyglass){
                        const float wheel=float(hit(EKeys::MouseScrollUp))-float(hit(EKeys::MouseScrollDown));
                        V.scopeZoom=FMath::Clamp(V.scopeZoom+.135f*wheel,-.46f,1.f);
                        V.Focus=FMath::FInterpTo(V.Focus,V.scopeZoom,dt,7.f);
                    }
                    V.LookX=FMath::Clamp(V.LookX+mx*.14f,-26.f,26.f);
                    V.LookZ=FMath::Clamp(V.LookZ+my*.132f,-31.f,31.f);
                }
                if((act||hit(EKeys::RightMouseButton))&&V.Fade>.42f&&V.Start!=Voyage::Four.First&&V.Start!=Voyage::Empty.First&&V.Start!=Voyage::Stay.First)release();
            }
        }
    }else{
        if(hit(EKeys::N)&&V.ship())V.Log=!V.Log;
        bool fast=down(EKeys::LeftShift);
        float forward=int(down(EKeys::W))-int(down(EKeys::S)),side=int(down(EKeys::D))-int(down(EKeys::A));
        const bool zoom=down(EKeys::RightMouseButton)||down(EKeys::Z);
        if(V.ship()){
            V.Focus=FMath::FInterpTo(V.Focus,zoom?1.f:0.f,dt,7.8f);
            V.Yaw=FMath::UnwindDegrees(V.Yaw+(mx*.21f+92.f*dt*(down(EKeys::Right)-down(EKeys::Left)))*(1-.55f*V.Focus));
            V.Pitch=FMath::Clamp(V.Pitch+(my*.189f+dt*77.f*(down(EKeys::Up)-down(EKeys::Down)))*(1-.52f*V.Focus),-79.f,79.f);
            if(hit(EKeys::G))V.Guide=1.79f;
            if(FMath::Abs(mx)+FMath::Abs(my)>1.f)V.Guide=0;
            if(V.Guide>0){
                int id=!V.visited(Voyage::Invitation)?Voyage::Invitation:!V.visited(Voyage::Woman)?Voyage::Woman:!V.visited(Voyage::Man)?Voyage::Man:Voyage::Spyglass;
                FVector aim=Voyage::mark(id);
                if(V.X< -642)aim=FVector(-626,0,129);
                else if(id==Voyage::Man||id==Voyage::Spyglass){
                    if(V.X<147)aim=FVector(177,0,148);
                    else if(V.X<294)aim=FVector(266,V.Y<0?-302.:302.,139);
                    else if(V.X<990)aim=FVector(1066,V.Y<0?-258.:258.,148);
                }
                auto desired=(aim-FVector(V.X,V.Y,162+PacketHull::height(V.X,V.Y))).Rotation();
                V.Yaw+=FMath::UnwindDegrees(float(desired.Yaw)-V.Yaw)*FMath::Min(1.f,dt*5.22f);
                V.Pitch=FMath::FInterpTo(V.Pitch,float(desired.Pitch),dt,5.02f);V.Guide-=dt;
            }
            const float dist=dt*(fast?322:179)/FMath::Max(1.f,FMath::Sqrt(side*side+forward*forward));
            const auto vel=FRotator(0,V.Yaw,0).RotateVector(FVector(forward,side,0)*dist);
            auto fits=[&](float x,float y){
                if(!PacketHull::valid(x,y,V.Door))return false;
                for(int j=0;j<3;j++)if(FVector::Dist2D(Voyage::mark(j),FVector(x,y,0))<52.)return false;
                return true;
            };
            float a=V.X,b=V.Y;
            if(!V.Log){
                if(fits(V.X+vel.X,V.Y))V.X+=vel.X;
                if(fits(V.X,V.Y+vel.Y))V.Y+=vel.Y;
            }
            float d=RainWalk::distance(V.X-a,V.Y-b);
            V.Walk=FMath::FInterpTo(V.Walk,d>0?1.f:0.f,dt,11.f);V.Step+=d;
            if(V.FirstAnswer>0.f){
                if(d>.01f||FMath::Abs(FMath::UnwindDegrees(V.Yaw-PacketHull::PassengerStart.yaw))>11.f||
                   FMath::Abs(V.Pitch-PacketHull::FirstPitch)>9.f||zoom||V.Guide>0.f)V.LeftDesk=true;
                if(V.LeftDesk)V.FirstAnswer=FMath::Max(0.f,V.FirstAnswer-dt*.946f);
            }
            if(int(V.Step/72)!=int((V.Step-d)/72))S.stepSound=1;
            auto eye=FVector(V.X,V.Y,PacketHull::height(V.X,V.Y)+165);
            const auto view=FRotator(V.Pitch,V.Yaw,0).Vector();
            V.TargetId=-1;float score=.39f;
            for(int j=0;j<=Voyage::Wheel;j++){
                if((j==Voyage::Hatch&&V.Door>.15f)||(j==Voyage::Case&&V.X> -650)||
                   ((j==Voyage::Map||j==Voyage::Helm||j==Voyage::Wheel)&&eye.Z<253)||
                   (j==Voyage::Woman&&(V.X< -638||FMath::Abs(V.Y)>248))||
                   ((j==Voyage::Invitation||j==Voyage::Gazette)&&FMath::Abs(V.Y)>248))continue;
                FVector offset=Voyage::mark(j)-eye;
                float distance=offset.Size();
                const bool document=j==Voyage::Invitation||j==Voyage::Gazette;
                if(distance>(j<3?241.f:document?223.f:193.f))continue;
                const float alignment=FVector::DotProduct(view,offset.GetSafeNormal());
                if(alignment<.73f)continue;
                // Aimed-at paper wins over a nearby shoulder even from the starting mark.
                float weight=alignment-distance*.00032f;
                if(document&&V.Pitch<-17.f&&alignment>.943f)weight+=.092f;
                if(weight>score){score=weight;V.TargetId=j;}
            }
            if(V.enough()&&V.X>1050&&hit(EKeys::Enter)&&!V.Log){
                PatrolAction(Voyage::Leave);return;
            }
            if(!V.Log&&V.TargetId>=0&&(act||(V.TargetId<3&&hit(EKeys::T))))PatrolAction(V.TargetId);
        }else{
            if(hit(EKeys::F))S.torch=!S.torch;
            if(FMath::Abs(mx)+FMath::Abs(my)>.0001f)S.turn(mx*.89f,my*.89f);
            S.w=forward>0;S.s=forward<0;S.d=side>0;S.a=side<0;S.fast=fast;
            S.left=down(EKeys::Left);S.right=down(EKeys::Right);S.up=down(EKeys::Up);S.down=down(EKeys::Down);S.inspect=zoom;
            if(V.Grip>=0){
                V.Grip+=dt;
                auto& g=S.door[0];
                g.t=V.Grip<.81f?.401f*V.Grip/.81f:.401f*(1.f-RainWalk::fade((V.Grip-1.024f)/.76f));
                if(V.Grip>=.77f&&V.Grip-dt<.77f)Sound(TEXT("stop"),.39f,.71f);
                if(V.Grip>=1.784f){S.held=-1;g.t=0;V.Grip=-1;}
            }
            float oldX=S.x,oldZ=S.z;
            S.update(dt);
            V.TargetId=-1;
            if(V.State==St::Tour){
                if(V.FirstVisit.Ready()?V.FirstVisit.Blocks(S.x,S.z):RainWalk::distance(S.x+5.58f,S.z-1.71f)<.54f){S.x=oldX;S.z=oldZ;}
                int interact=S.interaction();
                if(interact>=0&&interact<5)V.TargetId=interact;
                if(!V.Windows&&S.x< -2.8f&&S.z> -2.f&&FMath::Abs(S.pitch)<.611f){
                    const auto faces=[&](float x,float z,float range){
                        const float dx=x-S.x,dz=z-S.z;
                        const float distance=RainWalk::distance(dx,dz);
                        return distance<range&&dx*FMath::Sin(S.yaw)-dz*FMath::Cos(S.yaw)>.702f*distance;
                    };
                    if(faces(-5.58f,1.71f,2.84f)||faces(-6.28f,.95f,2.68f))V.TargetId=5;
                }
                if(hit(EKeys::G)){
                    S.guideTime=3.6f;S.guideY=1.45f;
                    S.guideX=S.z> -3.91f&&S.x> -2?0:-5.58f;
                    S.guideZ=S.z>4?3.67f:S.z> -3.90f&&S.x> -2?-5.13f:S.x> -4.3f?-5.1f:1.71f;
                }
                if(V.Windows&&hit(EKeys::Enter)&&S.held<0){PatrolAction(6);return;}
            }else{
                S.z=FMath::Max(S.z,4.664f);
                if(V.State==St::Patrol&&!(V.Windows&16)){
                    if(S.ahead(0,4.08,2.34))V.TargetId=4;
                }else for(int i=0;i<4;i++)if(S.ahead(RainWalk::rooms[i],4.13f,2.156f))V.TargetId=i;
                if(hit(EKeys::G)){
                    S.guideTime=3.6f;S.guideY=1.86f;S.guideZ=4.9f;
                    int id=0;while(id<4&&(V.Windows&(1<<id)))++id;
                    S.guideX=V.State==St::Find||id>=4?-5:!(V.Windows&16)?0:RainWalk::rooms[id];
                    if(S.z>5.72&&FMath::Abs(S.x)<1.91){S.guideX=0;S.guideZ=5.12f;}
                    else if(FMath::Abs(S.x-S.guideX)<1.51)S.guideZ=4;
                }
            }
            if(V.TargetId>=0&&S.held<0&&!V.speaking()&&(act||hit(EKeys::T)))PatrolAction(V.TargetId);
        }
    }
    if(S.doorSound){Sound(S.doorSound==1?TEXT("door"):TEXT("stop"),.462f);S.doorSound=0;}
    if(S.stepSound){Sound(FName(*FString::Printf(TEXT("Step%s%d"),V.ship()?TEXT("Wood"):S.z>4?TEXT("Wet"):TEXT("Slate"),(D.StrideIndex++*5)%6)),.0204f*D.Prefs.coast,.974f+.04f*FMath::Sin(D.Clock));S.stepSound=0;}
    if(!V.ship()){
        // A daytime visit uses the same window/door occlusion as the playable case.
        D.Coast.advance(S,dt,V.patrol()||V.film(),false,V.speaking());
        for(int i=0;i<Atmos.Num();i++)if(IsValid(Atmos[i])){
            const float weather=i==1&&!V.inverted()?.008f:.093f;
            const float amp=D.Coast.track[i]*D.Prefs.coast*weather;
            Atmos[i]->SetVolumeMultiplier(amp);
#if !UE_BUILD_SHIPPING
            if(D.bMixLog)UE_LOG(LogTemp,Display,TEXT("CHANNEL_SEA %d %d %.6f"),C.Visits-1,i,amp);
#endif
        }
    }
    UpdateSet();
}
