// The same dry cue levels drive UE playback and deterministic offscreen dailies.
// Interactive reductions and edition credits are documented in the project README.
namespace Channel {
enum Cue : int {
    Departure, Aboard, Haul, Rooms, Absence, Patrol, Dawn, Sight, Examine, Deduce,
    Parlor, InterviewBed, Folio, Crossing, Returning, Spray, RaiseGlass, LowerGlass, TurnCard, Spindle, Glove, Thunder, Newsprint, VaultLatch, WharfBell, Count
};
static constexpr const TCHAR* Tags[]={
    TEXT("ChDeparture"),TEXT("ChAboard"),TEXT("ChHaul"),TEXT("ChRooms"),TEXT("ChAbsence"),
    TEXT("ChPatrol"),TEXT("ChDawn"),TEXT("ChSight"),TEXT("ChExamine"),TEXT("ChDeduce"),
    TEXT("ChParlor"),TEXT("ChInterview"),TEXT("ChFolio"),
    TEXT("CabinCrossing"),TEXT("CabinReturn"),TEXT("BreakOnStone"),TEXT("GlassFocus"),
    TEXT("GlassRelease"),TEXT("CardTurn"),TEXT("LockedSpindle"),TEXT("WindowSleeve"),TEXT("DistantSquall"),
    TEXT("Newsprint"),TEXT("VaultLatch"),TEXT("WharfBell")};
static_assert(UE_ARRAY_COUNT(Tags)==Count);
static constexpr float BedGain[]={.264f,.202f,.204f,.193f,.224f,.212f,.169f,.24f,.173f,.156f,.153f,.160f,.138f};
static constexpr bool Loop[]={false,true,false,true,false,true,false,false,true,true,true,true,true,false,false,true};
static_assert(UE_ARRAY_COUNT(BedGain)==Crossing && UE_ARRAY_COUNT(Loop)==RaiseGlass);
}
void ARainPlayer::LoadChannel(){
    if(!Play||Play->bSilent)return;
    ChannelSources.SetNum(Channel::Count);
    ChannelBeds.SetNum(Channel::RaiseGlass);
    int n=0;
    for(int i=0;i<Channel::Count;++i){
        const auto* key=Channel::Tags[i];
        auto ref=FString::Printf(TEXT("/Game/Archive/Sound/%s.%s"),key,key);
        auto* asset=LoadObject<USoundBase>(nullptr,*ref);
        ChannelSources[i]=asset;
        if(asset)++n;else UE_LOG(LogTemp,Error,TEXT("CHANNEL_SOUND missing %s"),key);
    }
    UE_LOG(LogTemp,Display,TEXT("CHANNEL_SOUND available %d/%d"),n,int(Channel::Count));
}
void ARainPlayer::ChannelMix(float dt){
    if(!Play||!Play->Chapter.Enabled)return;
    auto& D=*Play;auto& M=D.Spot;auto& V=D.Route;auto& C=D.Chapter;
    static_assert(UE_ARRAY_COUNT(M.Mix)==Channel::RaiseGlass);
    using St=Voyage::Stage;
    // The editor-only route pre-roll does not consume the start of the score.
#if !UE_BUILD_SHIPPING
    if(D.RollWarm>0&&C.Visits==0)return;
#endif
    const bool pause=(C.menu()&&C.Mode!=FEastChapter::Title)||V.Holding||D.Prefs.open||C.FilmPaused;
    const bool title=C.Mode==FEastChapter::Title;
    const bool tour=V.State==St::Tour,night=V.State==St::Patrol,returning=V.State==St::Storm;
    const bool land=V.State==St::Land;
    const bool onshore=land||tour||night||returning||V.State==St::Light||V.State==St::Find;
    const bool conversation=Interview&&Interview->InConversation();
    const bool cabinTalk=V.State==St::Sail&&V.Exam>=Voyage::Woman&&V.Exam<=Voyage::Helm;
    using Beat=URainInterview::EBeat;
    const bool answering=conversation&&(Interview->SpeakingAsTower()||
        Interview->State==Beat::Answer||Interview->State==Beat::Reply);
    const bool voice=(V.speaking()&&!V.betweenLines()&&V.Read<Voyage::Lines[V.LineId].Duration+.08f)||
                        (D.Reader.Playing&&!D.Reader.Paused)||answering;
    const bool presentation=D.Study.playback||(D.bAerial&&!V.active());
    const bool moved=M.Serial!=V.Serial;
    const float music=.1f*D.Prefs.score,foley=.1f*D.Prefs.coast;
    if(moved){
        M.LastT=-1.f;M.Line=-1;M.Exam=-1;M.Dropping=false;M.Read=-1.f;
        M.Serial=V.Serial;M.Dwell=0.f;M.Focus=-1;
    }
    float targets[Channel::RaiseGlass]={};
    int cue=-1;
    if(!title&&!presentation){
        if(V.State==St::Inlet){
            const bool salon=V.LineId==7||(V.LineId==6&&V.T>=58.14f);
            cue=salon?Channel::Aboard:Channel::Departure;
        }
        else if(V.State==St::Sail)cue=Channel::Aboard;
        else if(land)cue=Channel::Haul;
        else if(tour)cue=Channel::Rooms;
        else if(returning)cue=Channel::Absence;
        else if(night)cue=Channel::Patrol;
        else if(V.State==St::Light||V.State==St::Find){
            if(V.LineId>=61&&V.LineId<=63&&V.Fade>.18f)cue=Channel::Sight;
            else cue=V.State==St::Find&&(V.T>=5.24f||M.Playtime[Channel::Dawn]>15.4f)?Channel::Examine:Channel::Dawn;
        }
        else if(D.Room.survey)cue=Channel::Deduce;
        else if(C.active()||C.film())cue=Channel::Examine;
    }
    dt=FMath::Clamp(dt,.0001f,.1f);
    // Let the first gesture land before changing music. Paging within the
    // journal, presenting a clue and typing are all continuous interactions.
    if(!pause){
        int focus=-1;
        if(!title&&!presentation&&C.active()){
            if(cabinTalk)focus=Channel::Parlor;
            else if(!V.active()&&conversation)focus=Channel::InterviewBed;
            else if(!V.active()&&!D.Room.survey&&
                    (D.Room.notes||D.Room.reading==3||D.Room.reading==4))focus=Channel::Folio;
        }
        if(M.Focus!=focus){M.Focus=focus;M.Dwell=0.f;}
        if(focus>=0){
            M.Dwell=FMath::Min(1.f,M.Dwell+dt);
            if(M.Dwell>=(focus==Channel::Folio?.73f:.48f))cue=focus;
        }
    }
    auto approach=[&](float& v,float target,float up,float down){
        v+=(target-v)*(1.f-FMath::Exp(-dt/(target>v?up:down)));
    };
    if(!pause){
        const float clear=conversation||cabinTalk?.84f:1.f;
        approach(M.Duck,voice?(V.film()?.595f:(conversation||cabinTalk)?.46f:.536f):clear,.758f,.112f);
        if(cue>=0){
            float level=Channel::BedGain[cue];
            if(V.State==St::Inlet&&!V.inGallery()&&(V.LineId==4||V.LineId==5))level*=.651f;
            if(V.State==St::Sail&&V.Exam==Voyage::Spyglass)level*=1.31f;
            if(tour&&V.Exam==5)level*=.881f;
            if(night)level*=V.Exam>=0?.872f:1.064f;
            if(cue==Channel::Sight)level*=V.Read<1.23f&&V.LineId==61?1.24f:.87f;
            targets[cue]=level*M.Duck;
        }
        if(!title&&onshore)targets[Channel::Spray]=(tour?.108f:night?.183f:.146f)*
                (V.Exam>=0?.578f:1.f)*(voice?.647f:1.f)*(D.Room.z<4.1f&&tour?.173f:1.f);
        if(land&&V.T<18.2f)targets[Channel::Crossing]=voice?.186f:.271f;
        if(returning&&V.T>=Voyage::FCrossingRide::NightLead&&!V.alighted())
            targets[Channel::Returning]=voice?.228f:.294f;
    }
    for(int i=0;i<Channel::RaiseGlass;++i){
        const bool musical=i<Channel::Crossing;
        const bool one=!Channel::Loop[i];
        auto* player=ChannelBeds.IsValidIndex(i)?ChannelBeds[i].Get():nullptr;
        if(pause){
            if(IsValid(player))player->SetPaused(true);
            continue;
        }
        const bool requested=targets[i]>.0001f;
        // Only keep loops belonging to the current playable area. Pausing the
        // component preserves its decoder position, even on compressed builds.
        const bool keep=!title&&((V.ship()&&(i==Channel::Aboard||i==Channel::Parlor))||
            (!V.active()&&(i==Channel::Examine||i==Channel::Deduce||
                           i==Channel::InterviewBed||i==Channel::Folio)));
        if(M.Parked[i]&&!requested&&keep)continue;
        if((M.Paused||M.Parked[i])&&IsValid(player)&&(!M.Parked[i]||requested))player->SetPaused(false);
        M.Parked[i]=false;
        if(requested&&(!M.Live[i]||(one&&M.Serial!=M.Started[i]&&i!=Channel::Dawn))){
            if(IsValid(player)){player->Stop();player->DestroyComponent();}
            M.Playtime[i]=0;M.Started[i]=M.Serial;M.Live[i]=true;
            M.Mix[i]=0;
            if(!D.bSilent&&ChannelSources.IsValidIndex(i)&&IsValid(ChannelSources[i])){
                player=UGameplayStatics::CreateSound2D(this,ChannelSources[i],.0001f,1,0,nullptr,false,false);
                ChannelBeds[i]=player;
                if(player){
                    player->bReverb=false;player->bAllowSpatialization=false;
                    player->Play();
                }
            }
        }
        if(!M.Live[i])continue;
        approach(M.Mix[i],targets[i],i==Channel::Sight?.089f:keep?.53f:musical?.304f:.087f,
                 requested?.107f:presentation?.087f:keep?.314f:musical?.347f:.138f);
        const float gain=M.Mix[i]*(musical?music:foley);
        if(IsValid(player))player->SetVolumeMultiplier(FMath::Max(.00001f,gain));
        if(!requested&&M.Mix[i]<.00059f){
            if(keep){
                if(IsValid(player))player->SetPaused(true);
                M.Parked[i]=true;
                continue;
            }
            if(IsValid(player)){player->Stop();player->DestroyComponent();}
            if(ChannelBeds.IsValidIndex(i))ChannelBeds[i]=nullptr;
            M.Mix[i]=0;M.Live[i]=false;
        }
#if !UE_BUILD_SHIPPING
        if(D.bMixLog&&M.Live[i])UE_LOG(LogTemp,Display,TEXT("CHANNEL_BED %d %s %.6f %.6f"),C.Visits-1,Channel::Tags[i],M.Playtime[i],gain);
#endif
        M.Playtime[i]+=dt;
    }
    M.Paused=pause;
    if(title||pause)return;
    auto strike=[&](int i,float amp){
        const float gain=amp*foley;
        if(gain<.0001f)return;
        if(!D.bSilent&&ChannelSources.IsValidIndex(i)&&IsValid(ChannelSources[i]))
            UGameplayStatics::PlaySound2D(this,ChannelSources[i],gain);
#if !UE_BUILD_SHIPPING
        if(D.bMixLog)UE_LOG(LogTemp,Display,TEXT("CHANNEL_HIT %d %s %.6f"),C.Visits-1,Channel::Tags[i],gain);
#endif
    };
    const float prior=V.LineId==M.Line?M.Read:-1.f;
    auto crossed=[&](float seconds){return prior<seconds&&V.Read>=seconds;};
    if(V.ship()&&V.Exam==Voyage::Spyglass){
        if(M.Exam!=V.Exam)strike(Channel::RaiseGlass,.234f);
        if(!M.Dropping&&V.Dropping)strike(Channel::LowerGlass,.191f);
    }
    if(V.State==St::Inlet){
        if(V.LineId==0&&crossed(Voyage::Passage::HeadlineAt-.115f))strike(Channel::Newsprint,.187f);
        if(V.LineId==1&&crossed(Voyage::Passage::LetterAt-.071f))strike(Channel::Glove,.136f);
        if(V.LineId==5&&crossed(Voyage::Passage::WalkGallery-.393f))strike(Channel::VaultLatch,.181f);
        if(V.LineId==5&&crossed(Voyage::Passage::FacesAt-1.587f))strike(Channel::WharfBell,.247f);
        if(V.LineId==5&&crossed(Voyage::Passage::FacesAt-.154f))strike(Channel::Glove,.081f);
    }
    if(tour&&V.LineId==44&&crossed(Voyage::Lines[44].Duration*.649f))strike(Channel::Glove,.171f);
    if(tour&&V.LineId==45&&crossed(Voyage::Lines[45].Duration*.541f))strike(Channel::TurnCard,.217f);
    if(returning&&M.LastT<1.837f&&V.T>=1.837f)strike(Channel::Thunder,.214f);
    if(night&&V.LineId==50&&crossed(.159f))strike(Channel::Spindle,.235f);
    if(V.patrol()&&V.Exam>=0&&V.Exam<4&&V.Exam!=M.Exam)strike(Channel::Glove,.153f);
    if(V.LineId==63&&crossed(.34f))strike(Channel::TurnCard,.176f);
    M.Line=V.LineId;M.Read=V.Read;M.Exam=V.Exam;M.LastT=V.T;M.Dropping=V.Dropping;
#if !UE_BUILD_SHIPPING
    if(D.bMixLog){
        const auto& A=D.CabinSound;
        UE_LOG(LogTemp,Display,TEXT("CHANNEL_EDIT %d %d %.5f %d %.5f %d %.5f %.5f %.5f %.5f"),
            C.Visits-1,int(V.State),V.T,V.LineId,V.Read,V.Exam,V.Fade,A.Track[0],A.Track[1],A.Track[2]);
    }
#endif
}
