// One private local case file. The checksum includes evidence, conversations,
// the exact selected pair, the explanations for other pairs and the book.
// A partial write must not displace the last usable generation.
namespace Archive::CaseFile {
static constexpr uint32 Magic=0x32485345;
static constexpr int32 Version=3;
static constexpr int32 Limit=2*1024*1024;
struct FLimitedReader final : public FMemoryReader {
    explicit FLimitedReader(TArray<uint8>& Bytes):FMemoryReader(Bytes,true){ArMaxSerializeSize=Limit;}
};
static FString Folder(const FEastChapter& C){
    return FPaths::ProjectSavedDir()/(C.bRun?(C.bVoyageTest?TEXT("RainQA/Passage"):TEXT("RainQA")):TEXT("SaveGames"));
}
static FString Path(const FEastChapter& C){
    // Keep the 0.2 filename and schema. Each automated walk has its own files.
    return Folder(C)/(C.bRun&&!C.bVoyageTest?TEXT("Slice.sav"):TEXT("SecondWindow.sav"));
}
static bool Decode(const FString& Filename,TArray<uint8>& Bytes){
    if(IFileManager::Get().FileSize(*Filename)>Limit)return false;
    if(!FFileHelper::LoadFileToArray(Bytes,*Filename)||Bytes.Num()<48||Bytes.Num()>Limit)return false;
    uint32 Hash=0;FMemory::Memcpy(&Hash,Bytes.GetData()+Bytes.Num()-4,4);Bytes.SetNum(Bytes.Num()-4);
    if(FCrc::MemCrc32(Bytes.GetData(),Bytes.Num())!=Hash)return false;
    FMemoryReader Reader(Bytes,true);uint32 Header=0;int32 Schema=0;Reader<<Header<<Schema;
    return !Reader.IsError()&&Header==Magic&&Schema==Version;
}
// A deliberate restart has a separate, immutable backup. The rolling
// .previous checkpoint is replaced on almost every subsequent autosave.
static bool KeepInvestigation(const FEastChapter& C){
    TArray<uint8> prior;
    if(!Decode(Path(C),prior)){
        prior.Reset();
        if(!Decode(Path(C)+TEXT(".previous"),prior))return false;
    }
    auto& files=IFileManager::Get();
    const auto folder=Folder(C)/TEXT("Backups");
    files.MakeDirectory(*folder,true);
    uint32 crc=FCrc::MemCrc32(prior.GetData(),prior.Num());
    const auto filename=folder/FString::Printf(TEXT("SecondWindow-%08x.sav"),crc);
    auto identical=[&](const FString& name){
        TArray<uint8> copy;
        return Decode(name,copy)&&prior==copy;
    };
    if(files.FileExists(*filename))return identical(filename);
    const auto tmp=filename+TEXT(".writing");
    TArray<uint8> packed=prior;
    packed.Append(reinterpret_cast<const uint8*>(&crc),sizeof(crc));
    return FFileHelper::SaveArrayToFile(packed,*tmp)&&identical(tmp)&&
           files.Move(*filename,*tmp,false)&&identical(filename);
}
static bool Serialize(FArchive& Ar,FRainRuntime& D,URainInterview* Interview){
    auto& S=D.Room;auto& Q=D.Study;auto& C=D.Chapter;
    const bool load=Ar.IsLoading();
    uint32 Header=Magic;int32 Schema=Version;
    Ar<<Header<<Schema;
    if(Ar.IsError()||Header!=Magic||Schema!=Version)return false;
    Ar<<S.seen<<Q.scraps<<Q.keepsake<<Q.afterword<<Q.index<<C.Completed<<C.HasEntered;
    Ar<<S.x<<S.z<<S.yaw<<S.pitch<<S.torch;
    for(auto& Door:S.door){
        Ar<<Door.opening;
        if(load)Door.t=Door.opening?1.f:0.f;
    }
    bool greeted=D.Arrival.played;Ar<<greeted;
    auto& O=D.Prefs;
    Ar<<O.resolution<<O.brightness<<O.dialogue<<O.coast<<O.score<<O.actor;
    if(Ar.IsError())return false;
    if(load){
        if((S.seen&~255)||(Q.scraps&~0x7fffu)||(Q.scraps&0x102u)||
           O.resolution<0||O.resolution>2||O.brightness< -4||O.brightness>4||
           O.dialogue<0||O.dialogue>10||O.coast<0||O.coast>10||O.score<0||O.score>10||
           !FMath::IsFinite(S.yaw)||!FMath::IsFinite(S.pitch)||!FMath::IsFinite(S.x)||!FMath::IsFinite(S.z))return false;
        D.Arrival.played=greeted;S.collectedLetter=Q.keepsake;
        S.pitch=FMath::Clamp(S.pitch,-1.39f,1.39f);
        if(!S.valid(S.x,S.z)){
            S.x=0;S.z=S.door[0].opening?1.19f:7.55f;S.yaw=S.pitch=0;
        }
        S.time=15.f;
    }
    D.Desk->SaveProgress(Ar,Q,S);
    if(Ar.IsError()||!Interview)return false;
    Interview->SaveProgress(Ar);
    if(Ar.IsError())return false;
    if(load){
        if(!Ar.AtEnd()||(Interview->SceneSeen&~S.seen)||(Q.afterword&&!Q.solved)||(C.Completed&&!Q.solved))return false;
        if(!Q.unlocked(S,Q.index))Q.index=0;
        Q.previous=Q.index;Q.leaf=1;Q.autoRead=false;
        // Restore a pending final review, not a stale input widget or editor.
        if(Q.offer||(!C.Completed&&Q.solved&&!Q.afterword)){Q.model(S);Q.offer=true;}
    }
    return true;
}
}
bool ARainPlayer::ChapterLoad(bool Apply){
    auto& D=*Play;auto& C=D.Chapter;
    const auto File=CaseFile::Path(C);
    TArray<uint8> Bytes;
    for(int i=0;i<2;i++){
        Bytes.Reset();
        if(!CaseFile::Decode(i?File+TEXT(".previous"):File,Bytes))continue;
        if(!Apply)return true;
        CaseFile::FLimitedReader Reader(Bytes);
        if(CaseFile::Serialize(Reader,D,Interview)){
            C.LastHash=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num());
            C.HasSave=true;C.PrologueSeen=true;
            C.Status=i?TEXT("已恢复上一份手记"):TEXT("已接续调查");
            C.Badge=2.4f;
            return true;
        }
        D.Room=RainWalk::Walk{};D.Room.occupied=true;D.Room.catwalk=true;
        D.Study=RainWalk::Instrument{};D.Study.beginTriptych();
        D.Desk=MakeShared<FTheoryDesk>();D.Desk->LocalActor=LocalActor;
        if(Interview)Interview->ResetProgress();
    }
    return false;
}
void ARainPlayer::ChapterSave(bool Force){
    if(!Play||!Interview)return;
    auto& D=*Play;auto& C=D.Chapter;auto& S=D.Room;auto& Q=D.Study;
    if(C.Enabled&&C.Mode!=FEastChapter::Title&&D.Route.active()){if(!D.Route.film())SavePassage();return;}
    if(!C.Enabled||!C.PrologueSeen||C.Mode==FEastChapter::Title||C.Mode==FEastChapter::Opening)return;
    if(!Force&&(S.held>=0||D.Desk->Active()||Interview->InConversation()||C.film()))return;
    const auto File=CaseFile::Path(C);
    TArray<uint8> Data;
    FMemoryWriter Writer(Data,true);
    if(!CaseFile::Serialize(Writer,D,Interview)||Writer.IsError())return;
    uint32 Hash=FCrc::MemCrc32(Data.GetData(),Data.Num());
    C.LastAnswer=Interview->SpokenCount();
    C.LastFeatures=uint64(S.seen)|(uint64(Q.scraps)<<8)|(uint64(Q.stage)<<24)|
        (uint64(Q.afterword)<<28)|(uint64(C.Completed)<<29)|(uint64(Q.keepsake)<<30);
    C.SinceWrite=0;
    if(C.HasSave&&C.LastHash==Hash){
        // Returning to an unmodified investigation still changes Continue.
        if(Force||D.Route.MostRecent!=Voyage::AtDawn||FMath::Abs(D.Route.InquiryTime-D.Route.Time)>10.f)SavePassage();
        return;
    }
    Writer<<Hash;Writer.Close();
    auto& Files=IFileManager::Get();
    Files.MakeDirectory(*FPaths::GetPath(File),true);
    auto Temp=File+TEXT(".writing");
    auto Previous=File+TEXT(".previous");
    bool ok=FFileHelper::SaveArrayToFile(Data,*Temp);
    if(ok){
        TArray<uint8> Verified;
        ok=CaseFile::Decode(Temp,Verified);
        if(ok&&CaseFile::Decode(File,Verified)){
            // Keep a recoverable checkpoint if the OS interrupts replacement.
            Files.Copy(*Previous,*File,true);
        }
        if(ok)ok=Files.Move(*File,*Temp,true,true);
    }
    if(ok){C.LastHash=Hash;C.HasSave=true;C.Warning=0;C.Autosaved=1.8f;SavePassage();}
    else {
        C.Warning=1;C.Status=TEXT("手记未能保存，请检查本机空间。");C.Badge=8.f;
        UE_LOG(LogTemp,Error,TEXT("RAIN_CASE failed to store checkpoint"));
    }
}
