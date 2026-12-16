// Crossing Foley. These independent loop gains also go to the offline capture:
// each location has a different recording, not a large artificial reverb.
namespace FerrySound {
static constexpr const TCHAR* Beds[]={TEXT("UnderDeck"),TEXT("ByRail"),TEXT("PortSteps")};
static constexpr const TCHAR* Effects[]={TEXT("FobUp"),TEXT("FobDown"),TEXT("PassToken"),
                                       TEXT("Graphite"),TEXT("Sleeve"),TEXT("Escapement")};
}
void ARainPlayer::LoadFerrySound(){
    if(!Play||Play->bSilent)return;
    auto load=[&](const TCHAR* name){
        const FString ref=FString::Printf(TEXT("/Game/Archive/Sound/%s.%s"),name,name);
        return LoadObject<USoundBase>(nullptr,*ref);
    };
    for(auto name:FerrySound::Effects)if(auto clip=load(name))Cues.Add(FName(name),clip);
    for(auto name:FerrySound::Beds){
        auto clip=load(name);
        auto audio=clip?UGameplayStatics::CreateSound2D(this,clip,.001f,1.f,0.f,nullptr,false,false):nullptr;
        Ferry.Add(audio);
        if(audio){
            audio->bReverb=false;
            audio->bAllowSpatialization=false;
            audio->Play();audio->SetPaused(true);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("PACKET_SOUND perspectives %d cues %d"),Ferry.Num(),Cues.Num());
}
void ARainPlayer::FerryMix(float dt){
    if(!Play)return;
    using St=Voyage::Stage;
    auto& D=*Play;auto& V=D.Route;auto& C=D.Chapter;auto& A=D.CabinSound;
    const bool transit=C.Enabled&&V.ship()&&C.Mode!=FEastChapter::Title;
    const bool menu=!C.active()||V.Holding||D.Prefs.open;
    const bool live=transit&&!menu;
    const bool running=C.Enabled&&C.active()&&!V.Holding;
    const float level=FMath::Clamp(.1f*D.Prefs.coast,0.f,1.f);
    dt=FMath::Clamp(dt,0.f,.095f);
    auto effect=[&](const TCHAR* id,float gain,float pitch=1.f){
        if(!running||level<.001f)return;
        Sound(FName(id),gain*level,pitch);
    };
    if(D.Watch.Open!=A.Looking){
        A.Looking=D.Watch.Open;A.TickSecond=int64(V.localTime()+1.e-8);
        if(C.active()&&D.Watch.Title<0)
            effect(A.Looking?TEXT("FobUp"):TEXT("FobDown"),A.Looking?.114f:.109f);
    }
    if(A.Looking&&running){
        const int64 second=int64(V.localTime()+1.e-8);
        if(A.TickSecond!=second){
            A.TickSecond=second;A.Stroke=!A.Stroke;
            effect(TEXT("Escapement"),A.Stroke?.026f:.021f,A.Stroke?1.041f:.962f);
        }
    }
    if(transit!=A.Sailing){
        A.Sailing=transit;A.Cue=-1;A.Transfer=0;A.Sketch=2.9f;
        for(auto track:Ferry)if(IsValid(track))track->SetPaused(!transit);
        for(auto track:Atmos)if(IsValid(track))track->SetPaused(transit);
        if(!transit)for(float& weight:A.Track)weight=0.f;
    }
    if(!transit)return;
    const int id=V.LineId;
    float inner=0.f,rail=0.f,stone=0.f;
    const bool film=V.State==St::Inlet;
    if(film){
        if(V.inGallery()){inner=.016f;stone=.069f;}
        else if(V.onPrint()||V.onLetter()){inner=.068f;stone=.026f;}
        else if(id==1){inner=.013f;stone=.053f;}
        else if(id<=1){rail=id==0?.129f:.071f;stone=id==0?.076f:.137f;}
        else if(id==2){rail=.023f;stone=.047f;}
        else if(id==3){stone=.042f+.126f*RainWalk::fade(V.stepIn()*5.f);
            if(live){
                const float p=V.stepIn();
                const float last=A.Cue==id?A.Sketch:-1.f;
                if(last<.04f&&p>=.04f)effect(TEXT("StepSlate2"),.117f,.984f);
                if(last<.243f&&p>=.243f)effect(TEXT("StepSlate4"),.103f,1.05f);
                if(last<.458f&&p>=.458f)effect(TEXT("StepSlate0"),.071f,.907f);
                A.Sketch=p;
            }
        }
        else if(id==4||id==5)stone=.135f;
        else if(id==7)inner=.121f;
        else if(id==6&&V.Read<Voyage::Beats::ReportAt){
            // The invitation is still on land. Only air and slate footsteps
            // should come through the outer leaf. No running engine at the call.
            inner=.006f;stone=.093f+.046f*RainWalk::fade((V.Read-2.76f)/.97f);
        }
        else rail=id==6?.166f:.139f;
        if(live&&id!=A.Cue){
            if(id==7){effect(TEXT("Graphite"),.074f);A.Sketch=3.27f;}
            if(id==6)effect(TEXT("Sleeve"),.112f,1.01f);
            if(id==2)effect(TEXT("Sleeve"),.061f,.94f);
        }
        if(live&&id==6){
            const float previous=A.Cue==6?A.Sketch:-.01f;
            auto over=[&](float where){return previous<where&&V.Read>=where;};
            const float step=Voyage::Beats::RosterEnd;
            if(over(step-.241f))effect(TEXT("door"),.082f,.947f);
            static constexpr float taps[]={.141f,.651f,1.296f,1.895f,3.814f,4.232f,4.693f,5.115f};
            static constexpr int order[]={1,3,5,0,2,4,1,3};
            for(int j=0;j<8;j++)if(over(step+taps[j])){
                Sound(FName(*FString::Printf(TEXT("StepSlate%d"),order[j])),
                      (j<4?.081f:.116f)*level,.961f+.017f*((j*3)%5));
            }
            if(over(step+1.882f))effect(TEXT("Sleeve"),.049f,.877f);
            A.Sketch=V.Read;
        }
        const float take=V.greeting();
        if(live&&(id==4||id==5)){
            if(id==5){
                const float step=V.Read-Voyage::Passage::FacesAt;
                const float last=A.Cue==5?A.Sketch:-10.f;
                if(last<-.413f&&step>=-.413f)effect(TEXT("StepCloth1"),.081f,.941f);
                if(last<.19f&&step>=.19f)effect(TEXT("StepCloth2"),.091f);
                if(last<.784f&&step>=.784f)effect(TEXT("StepCloth0"),.111f,1.017f);
                if(last<1.319f&&step>=1.319f)effect(TEXT("StepCloth3"),.131f,.958f);
                if(last<1.481f&&step>=1.481f)effect(TEXT("stop"),.049f,1.104f);
                if(last<1.889f&&step>=1.889f)effect(TEXT("StepCloth4"),.148f,1.02f);
                if(last<2.479f&&step>=2.479f)effect(TEXT("StepCloth2"),.086f,.921f);
                if(last<2.74f&&step>=2.74f)effect(TEXT("Sleeve"),.069f,.864f);
                A.Sketch=step;
            }
            if(A.Transfer<.124f&&take>=.124f)effect(TEXT("Sleeve"),.135f);
            if(A.Transfer<.486f&&take>=.486f)effect(TEXT("PassToken"),.173f);
            if(A.Transfer<.798f&&take>=.798f)effect(TEXT("Sleeve"),.098f,.88f);
        }
        A.Transfer=take;
    }else{
        const float lateral=FMath::Abs(V.Y);
        const float saloon=RainWalk::fade((V.X+1060.f)/85.f)*RainWalk::fade((192.f-V.X)/147.f)*RainWalk::fade((269.f-lateral)/60.f);
        const float bridge=RainWalk::fade((V.X-552.f)/116.f)*RainWalk::fade((1043.f-V.X)/82.f)*RainWalk::fade((249.f-lateral)/71.f);
        const float indoor=FMath::Max(saloon,bridge);
        const float draft=V.Door*(1.f-RainWalk::fade(FVector2D(V.X+652,V.Y).Size()/181.));
        inner=.046f+.112f*indoor;
        rail=.199f*(1.f-indoor)+.018f*draft;
        if(V.X<-655.f&&saloon>.97f)inner*=.79f;
        if(live){
            const float dist=FVector2D(V.X-PacketHull::Lover.position.x,V.Y-PacketHull::Lover.position.y).Size();
            A.Sketch-=dt;
            if(A.Sketch<=0.f){
                if(V.Exam<0&&V.Walk<.25f&&dist<280.f&&!V.speaking()){
                    const float amp=1.f-RainWalk::fade((dist-73.f)/207.f);
                    effect(TEXT("Graphite"),.058f*amp,.867f+.18f*FMath::Abs(FMath::Sin(D.Clock)));
                }
                A.Sketch=3.76f+1.61f*FMath::Sin(.866f*D.Clock);
            }
            if(V.Exam!=A.Visit){
                if(V.Exam==Voyage::Man)effect(TEXT("Sleeve"),.097f,.96f);
                if(V.Exam==Voyage::Woman)effect(TEXT("Sleeve"),.075f);
                A.Visit=V.Exam;
            }
        }
    }
    if(live)A.Cue=id;
    // Retain floor and hull presence between phrases. Never gate the ship on
    // syllables, or put the gallery's rain-on-glass loop on a sunny crossing.
    const float duck=menu?.205f:!film&&V.speaking()?.78f:1.f;
    const float targets[3]={inner*duck,rail*duck,stone*duck};
    for(int i=0;i<3;i++){
        float tau=targets[i]<A.Track[i]?.129f:.236f;
        A.Track[i]+=(targets[i]-A.Track[i])*(1.f-FMath::Exp(-dt/tau));
        if(Ferry.IsValidIndex(i)&&IsValid(Ferry[i]))
            Ferry[i]->SetVolumeMultiplier(FMath::Max(.0001f,level*A.Track[i]));
    }
#if !UE_BUILD_SHIPPING
    if(C.bVoyageTest&&D.bCaptureSound)
        UE_LOG(LogTemp,Display,TEXT("CHANNEL_MIX %d %.6f %.6f %.6f %d %.4f"),
            C.Visits-1,A.Track[0]*level,A.Track[1]*level,A.Track[2]*level,id,V.Read);
#endif
}
