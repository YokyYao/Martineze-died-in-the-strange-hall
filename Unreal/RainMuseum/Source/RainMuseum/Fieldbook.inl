namespace Journal {
constexpr int32 Width=2160,Height=1440;
static bool Sheet(const FString& File,TArray<FColor>& Pixels){
    TArray<uint8> Packed;
    Pixels.SetNumUninitialized(Width*Height);
    return FFileHelper::LoadFileToArray(Packed,*(FPaths::ProjectContentDir()/TEXT("Archive/Recall")/File))&&
       FCompression::UncompressMemory(NAME_Zlib,Pixels.GetData(),Pixels.Num()*4,Packed.GetData(),Packed.Num());
}
void FInkLayer::Load(int Page,TArray<FColor>& Pixels){
    TArray<FColor> Ink;
    if(!Sheet(FString::Printf(TEXT("ink%02d.leaf"),Page),Ink)){
        UE_LOG(LogTemp,Error,TEXT("RAIN_BOOK missing leaf %d"),Page);return;
    }
    for(int n=0;n<Ink.Num();n++)if(Ink[n].A){
        uint8 Stamp=Ink[n].A;
        Ink[n].A=255;
        Pixels[n]=Ink[n];
        if(Page>=6&&Page<=8)Marks[Stamp].Add({n,Ink[n]});
    }
}
void FInkLayer::Paint(int Target,TArray<FColor>& Surface,const TArray<FColor>& Stock,UTexture2D* Texture){
    if(!Texture||Stock.Num()!=Width*Height||Target==Stage)return;
    const bool Reset=Target<Stage;
    if(Reset){Surface=Stock;Stage=0;}
    int L=Width,T=Height,R=-1,B=-1;
    for(int n=Stage+1;n<=Target;++n)for(const auto& Mark:Marks[n]){
        Surface[Mark.At]=Mark.Color;
        int x=Mark.At%Width,y=Mark.At/Width;
        L=FMath::Min(x,L);T=FMath::Min(y,T);R=FMath::Max(x,R);B=FMath::Max(y,B);
    }
    Stage=Target;
    if(Reset){L=T=0;R=Width-1;B=Height-1;}
    if(R<L||B<T)return;
    // Metal expects aligned source rows on some devices.
    int32 Span=R-L+1,Rows=B-T+1,Pitch=Align(Span*4,256);
    auto* Copy=static_cast<uint8*>(FMemory::Malloc(Pitch*Rows));
    for(int Row=0;Row<Rows;Row++)
        FMemory::Memcpy(Copy+Pitch*Row,Surface.GetData()+(T+Row)*Width+L,Span*4);
    auto* Area=new FUpdateTextureRegion2D(L,T,0,0,Span,Rows);
    Texture->UpdateTextureRegions(0,1,Area,Pitch,4,Copy,[](uint8* Data,const FUpdateTextureRegion2D* Region){
        FMemory::Free(Data);delete Region;
    });
}
static UTexture2D* NewLeaf(int Page,FReader& F){
    auto Pixels=F.Stock;
    FInkLayer Flat;
    auto& Layer=Page>=6&&Page<=8?F.Layers[Page-6]:Flat;
    Layer.Load(Page,Pixels);
    UTexture2D* Tex=UTexture2D::CreateTransient(Width,Height,PF_B8G8R8A8,NAME_None,
        TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*4));
    if(Tex){Tex->SRGB=true;Tex->NeverStream=true;Tex->UpdateResource();}
    return Tex;
}
static void Bind(ARainPlayer* P,FReader& F){
    if(!Sheet(TEXT("stock.leaf"),F.Stock)){
        UE_LOG(LogTemp,Error,TEXT("RAIN_BOOK stock missing"));
        F.Stock.Init(FColor(222,204,179),Width*Height);
    }
    P->Leaves.SetNum(RainWalk::Instrument::TotalPages);
    for(int Page:{0,4,6,7,8,9})P->Leaves[Page]=NewLeaf(Page,F);
}
static void Ensure(ARainPlayer* P,FReader& F,int A,int B){
    // Two spreads can be on the mesh simultaneously. Unreferenced leaves
    // are released instead of keeping an entire stack of 12 MB textures.
    for(int i=10;i<P->Leaves.Num();i++){
        if(i==A||i==B){
            if(!P->Leaves[i])P->Leaves[i]=NewLeaf(i,F);
        }else P->Leaves[i]=nullptr;
    }
}
}
void ARainPlayer::StopEntry(){
    if(IsValid(ReadingVoice)){ReadingVoice->Stop();ReadingVoice->DestroyComponent();}
    ReadingVoice=nullptr;ReadingWave=nullptr;
    auto& R=Play->Reader;
    R.Paused=R.Playing=R.HasAudio=false;R.Still=0;
    if(R.VisiblePage>=6&&R.VisiblePage<=8&&Leaves.IsValidIndex(R.VisiblePage)){
        R.Layers[R.VisiblePage-6].Paint(255,R.Surface,R.Stock,Cast<UTexture2D>(Leaves[R.VisiblePage]));
    }
    R.VisiblePage=-1;R.Current=-1;R.Time=0;R.Delay=0;
}
void ARainPlayer::VoiceAction(bool Repeat){
    auto& R=Play->Reader;
    if(Repeat||(!R.Playing&&R.Delay<=0)){
        R.Again=true;return;
    }
    R.Paused=!R.Paused;
    if(ReadingVoice)ReadingVoice->SetPaused(R.Paused);
}

void ARainPlayer::ReadEntry(float dt){
    using namespace Journal;
    auto& D=*Play;auto& S=D.Room;auto& Q=D.Study;auto& Read=D.Reader;
    // The two loose sheets have their own wording, distinct from Tower's notes.
    const auto& Ch=D.Chapter;
    int Target=S.notes?FReader::LeafVoice(Q.index):S.reading==3?10:S.reading==4?11:S.reading==RainWalk::Walk::Caddy?(S.searchAgain?13:12):-1;
    if(Ch.Enabled){
        if(Ch.film())Target=Ch.filmIndex();
        else if(Ch.menu())Target=-1;
        else if(Ch.Look.at>=0)Target=Ch.Look.noted&&!Ch.Look.returning?RainWalk::Observations::audio(Ch.Look.at):-1;
        else if(S.target>=0&&S.target<3&&!S.withdrawing&&S.approach>=.712f)Target=32+S.target;
        else if(S.target<0&&!S.survey&&!S.notes&&!D.bAerial&&Ch.Cue>=0&&!(Interview&&Interview->InConversation()))Target=Ch.Cue;
    }
    if(Target!=Read.Current||Read.Again){
        bool Again=Read.Again;Read.Again=false;
        StopEntry();
        if(Target<0||Target>=int(UE_ARRAY_COUNT(Pages)))return;
        Read.Current=Target;
        // Do not speak the incoming entry while the outgoing text is still
        // facing the reader. A second click can replace a turn in progress.
        const float PageDelay=Q.leaf<1.f?(1.f-Q.leaf)*RainWalk::PageTurn::Duration+.038f:.298f;
        Read.Delay=Again?.01f:Ch.film()?.31f:S.notes?PageDelay:.08f;
        // Guided read-through and explicit replay animate the strokes. When
        // browsing back to a finished spread, show the full page immediately.
        if((Q.autoRead||Again)&&Target>=6&&Target<=8&&Leaves.IsValidIndex(Target)){
            Read.VisiblePage=Target;
            Read.Layers[Target-6].Paint(1,Read.Surface,Read.Stock,Cast<UTexture2D>(Leaves[Target]));
        }
    }
    if(Target<0||Read.Paused)return;
    const auto& Page=Pages[Target];
    if(Read.Delay>0){
        Read.Delay-=dt;
        if(Read.Delay>0)return;
        Read.Time=0;Read.Playing=true;
#if !UE_BUILD_SHIPPING
        if(D.bVisit)UE_LOG(LogTemp,Display,TEXT("VISIT_FOLIO %d %d %.5f"),D.VisitFrame,Target,Page.Duration);
#endif
        if(!D.bSilent&&DialogueGain()>.001f){
            TArray<uint8> Wave;
            FString File=FPaths::ProjectContentDir()/TEXT("Archive/Recall")/FString::Printf(TEXT("folio%02d.voice"),Target);
            if(FFileHelper::LoadFileToArray(Wave,*File)&&Wave.Num()>44&&
              !FMemory::Memcmp(Wave.GetData(),"RIFF",4)&&!FMemory::Memcmp(Wave.GetData()+36,"data",4)&&
              FMath::Abs((Wave.Num()-44)/48000.f-Page.Duration)<.005f){
                if(ThoughtVoice){ThoughtVoice->Stop();ThoughtVoice=nullptr;D.ThoughtTail=0;}
                ReadingWave=NewObject<USoundWaveProcedural>(this);
                ReadingWave->SetSampleRate(24000);ReadingWave->NumChannels=1;ReadingWave->Duration=Page.Duration;
                ReadingWave->SoundGroup=SOUNDGROUP_Voice;ReadingWave->bLooping=false;
                ReadingWave->QueueAudio(Wave.GetData()+44,Wave.Num()-44);
                ReadingVoice=UGameplayStatics::CreateSound2D(this,ReadingWave,.873f*DialogueGain(),1,0,nullptr,false,false);
                if(ReadingVoice){
                    ReadingVoice->bReverb=false;
                    ReadingVoice->bAllowSpatialization=false;
                    ReadingVoice->Play();
                }
                Read.HasAudio=IsValid(ReadingVoice);
            }else UE_LOG(LogTemp,Error,TEXT("RAIN_JOURNAL invalid sheet recording %d"),Target);
        }
        UE_LOG(LogTemp,Display,TEXT("RAIN_JOURNAL page %d audio %d seconds %.2f"),Target,int(Read.HasAudio),Page.Duration);
    }
    if(Read.Playing){
        // Follow consumed PCM so subtitles stay with the voice across frame drops.
        // Silent devices and inspection runs retain the same time-based fallback.
        float Next=Read.Time+dt;
        if(Read.HasAudio&&ReadingWave&&ReadingVoice&&D.Test<0){
            int32 Remains=ReadingWave->GetAvailableAudioByteCount();
            float Now=FMath::Max(0.f,Page.Duration-Remains/48000.f-.064f);
            Read.Still=Now>Read.Time?.0f:Read.Still+dt;
            if(Remains>0&&Read.Still<.75f&&ReadingVoice->IsPlaying())Next=FMath::Max(Read.Time,Now);
        }
        Read.Time=Next;
        if(Read.VisiblePage>=6&&Read.VisiblePage<=8){
            int ID=Read.VisiblePage;
            Read.Layers[ID-6].Paint(Read.Stroke(),Read.Surface,Read.Stock,Cast<UTexture2D>(Leaves[ID]));
        }
        if(Read.Time>=Page.Duration){
            Read.Playing=false;Read.Still=0;
            if(ReadingVoice)ReadingVoice->Stop();
        }
    }else if(Q.autoRead&&Target>=6&&Target<=8){
        Read.Still+=dt;
        if(Read.Still>.974f){
            if(Target<8)Q.change(S,Target+1);
            else {Q.autoRead=false;if(D.Chapter.Enabled&&!D.Chapter.Completed)D.Chapter.Jump=true;}
        }
    }
}
void ARainHUD::Caption(ARainPlayer* User,float W,float H){
    const auto& R=User->Play->Reader;
    int Line=R.Line();
    if(!R.Playing||Line<0)return;
    const float k=FMath::Min(W/1440.f,H/810.f);
    const FLinearColor text(.986,.941,.817,1),bar(.0018,.0043,.007,.911);
    UFont* Font=GEngine->GetMediumFont();
    FString Words=Journal::VoiceLines[Line].Text;
    float w=0,h=0,size=1.286f*k;
    GetTextSize(Words,w,h,Font,size);
    if(w>W*.877f){size*=W*.877f/w;GetTextSize(Words,w,h,Font,size);}
    float y=H-(R.Current>=10&&R.Current<14?73.f:91.f)*k;
    DrawRect(bar,(W-w)*.5f-29*k,y-h*.5f-10*k,w+58*k,h+20*k);
    DrawLine((W-w)*.5f-13*k,y-h*.5f,(W-w)*.5f-13*k,y+h*.5f,FLinearColor(.86,.47,.15),2*k);
    DrawText(Words,text,(W-w)*.5f,y-h*.5f,Font,size);
}
