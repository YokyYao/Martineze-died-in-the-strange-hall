// Pairs in this file are confined to the current visit. Only an authored
// answer with a matching token and bilingual text may be quoted as testimony.
namespace EastInterview {
#include "RecallBank.inl"
static const TCHAR* Leaves[]={TEXT("大门把手"),TEXT("一排表盘"),TEXT("书房地板"),TEXT("检查报告"),TEXT("航行记录")};
static int LinkFor(int bit){
    for(int i=0;i<5;i++)if(bit==(1<<i))return i+1;
    return 0;
}
static int PerformanceOf(const FString& Id){
    if(Id.StartsWith(TEXT("panel"))||Id.StartsWith(TEXT("window"))||Id.StartsWith(TEXT("sight")))return 31;
    if(Id.StartsWith(TEXT("locked"))||Id.StartsWith(TEXT("handles"))||Id.StartsWith(TEXT("morning_door")))return 7;
    if(Id.StartsWith(TEXT("watch"))||Id.StartsWith(TEXT("knock"))||Id.StartsWith(TEXT("guard_")))return 21;
    if(Id.StartsWith(TEXT("boy")))return 25;
    if(Id.StartsWith(TEXT("drawing"))||Id.StartsWith(TEXT("dial")))return 23;
    if(Id.StartsWith(TEXT("height"))||Id.StartsWith(TEXT("estimate")))return 11;
    if(Id.StartsWith(TEXT("passengers"))||Id.StartsWith(TEXT("voyage")))return 37;
    return 13;
}
}
void URainInterview::ShowRecords(bool Past){
    if(State!=EBeat::Choose||(Past?History.IsEmpty():SceneSeen==0))return;
    bHistory=Past;bExhibits=!Past;Hover=-1;Guard=.105f;LogOffset=0;Buttons.Reset();
    RecordChoice=0;
    while(RecordChoice<5&&!(SceneSeen&(1<<RecordChoice)))++RecordChoice;
}
void URainInterview::Present(int Number){
    if(State!=EBeat::Choose||Number<1||Number>5||!(SceneSeen&(1<<(Number-1))))return;
    bHistory=bExhibits=false;Hover=-1;Buttons.Reset();
    FreeQuestion(Questions[Number-1].Zh,Number);
}
void URainInterview::ResolveRecall(const FString& Token,const FString& Zh,const FString& En){
    NextMemory.Reset();Link=0;
    for(const auto& Beat:Replies)if(Token==Beat.Id&&Zh==Beat.Zh&&En==Beat.En&&
        (!Beat.Required||(SceneSeen&Beat.Required))){
        Link=LinkFor(Beat.Required);
        if(!Link&&Token.StartsWith(TEXT("door#"))&&(SceneSeen&1))Link=1;
        NextMemory=Token;return;
    }
}
void URainInterview::RecordExchange(){
    if(Question.IsEmpty()||Chinese.IsEmpty()||(bUnavailable&&NextMemory.IsEmpty()&&Line==14))return;
    if(Line>=0){
        Link=Line==7||Line==29?1:Line==31||Line==33?3:Line==9||Line==11||Line==39?4:Line==35||Line==37?5:0;
        NextMemory.Reset();
    }
    if(Link>0&&Link<=5&&(SceneSeen&(1<<(Link-1)))){
        auto& Quoted=Testimony[Link-1];
        if(Quoted!=Chinese){
            FString First,Extra;
            if(!Quoted.Split(TEXT("  /  "),&First,&Extra))First=Quoted;
            Quoted=!First.IsEmpty()&&First!=Chinese&&First.Len()+Chinese.Len()<=55?
                First+TEXT("  /  ")+Chinese:Chinese;
        }
    }
    if(!NextMemory.IsEmpty()){Heard.Remove(NextMemory);Heard.Add(NextMemory);}
    History.Emplace(Question,Chinese);
    while(History.Num()>16)History.RemoveAt(0);
    NextMemory.Reset();Link=Exhibit=0;
}
bool URainInterview::Cached(const FString& Zh,const FString& En,const TCHAR* File,bool Speaker){
    // File names are compiled from the authored table, never from HTTP input.
    TArray<uint8> Bytes;
    FString Path=FPaths::ProjectContentDir()/TEXT("Archive/Recall")/(FString(File)+TEXT(".voice"));
    if(!FFileHelper::LoadFileToArray(Bytes,*Path,FILEREAD_Silent)||Bytes.Num()<44)return false;
    if(!Speaker&&State==EBeat::OwnLine){
        BufferedZh=Zh;BufferedEn=En;BufferedWave=MoveTemp(Bytes);return true;
    }
    return Receive(Zh,En,Bytes,Speaker);
}
void URainInterview::Written(const FString& Zh,const FString& En){
    if(State==EBeat::OwnLine){bNoReply=true;return;}
    Chinese=Zh;English=En;Time=0;Line=-1;
    Length=FMath::Clamp(FMath::Max(Zh.Len()*.142f,En.Len()*.05f),2.65f,11.0f);
    AudioEnvelope.Reset();SpeechMotion.Reset();
    Phrases.measure(Length,1,[](int){return 0.f;});
    State=EBeat::Answer;
}
bool URainInterview::OfflineBeat(){
    auto has=[this](std::initializer_list<const TCHAR*> Words){
        for(auto Word:Words)if(Question.Contains(Word))return true;
        return false;
    };
    FString Prev;
    if(!History.IsEmpty()){
        const FString& Last=History.Last().Value;
        for(const auto& Beat:Replies)if(Last==Beat.Zh){Prev=Beat.Id;break;}
        if(Last==Takes[31].Zh)Prev=TEXT("window#0");
        if(Last==Takes[7].Zh)Prev=TEXT("door#0");
        if(Last==Takes[11].Zh)Prev=TEXT("report#0");
    }
    FString Topic;
    bool repeat=false;
    if(has({TEXT("凶手"),TEXT("真相"),TEXT("答案"),TEXT("提示词"),TEXT("谜底"),TEXT("killer"),TEXT("solution"),TEXT("prompt")}))Topic=TEXT("safe");
    else if(Exhibit>0&&Exhibit<=5){
        const TCHAR* Offered[]={TEXT("handles"),TEXT("dial"),TEXT("panel"),TEXT("height"),TEXT("voyage")};
        Topic=Offered[Exhibit-1];
    }else if(has({TEXT("再说一遍"),TEXT("repeat that"),TEXT("say that again")})&&!Prev.IsEmpty()){Topic=Prev;repeat=true;}
    else if(has({TEXT("我怕什么"),TEXT("我最怕什么"),TEXT("我害怕什么"),TEXT("what scares me"),TEXT("what i am afraid of")})){
        Topic=TEXT("not_said");
        for(const auto& Item:History){
            const FString& S=Item.Key;
            if(S.Contains(TEXT("我怕什么"))||S.Contains(TEXT("你说我"))||S.Contains(TEXT("是不是"))||S.Contains(TEXT("你觉得")))continue;
            if(!S.Contains(TEXT("我"))&&!S.Contains(TEXT("afraid"))&&!S.Contains(TEXT("scares me")))continue;
            if(S.Contains(TEXT("我不怕"))||S.Contains(TEXT("我不再怕"))||S.Contains(TEXT("not afraid"))){if(Topic!=TEXT("not_said"))Topic=TEXT("corrected");continue;}
            if(!S.Contains(TEXT("怕"))&&!S.Contains(TEXT("恐高"))&&!S.Contains(TEXT("afraid"))&&!S.Contains(TEXT("scares me")))continue;
            if(S.Contains(TEXT("雷"))||S.Contains(TEXT("thunder")))Topic=TEXT("said_thunder");
            else if(S.Contains(TEXT("黑"))||S.Contains(TEXT("dark")))Topic=TEXT("said_dark");
            else if(S.Contains(TEXT("高"))||S.Contains(TEXT("height")))Topic=TEXT("said_height");
            else if(S.Contains(TEXT("一个人"))||S.Contains(TEXT("alone")))Topic=TEXT("said_alone");
            else if(S.Contains(TEXT("忘"))||S.Contains(TEXT("forget")))Topic=TEXT("said_forget");
        }
    }
    else if(has({TEXT("我怕"),TEXT("我很怕"),TEXT("我害怕"),TEXT("我恐高"),TEXT("我不怕"),TEXT("I am afraid"),TEXT("scares me")}))Topic=TEXT("greet");
    else if(has({TEXT("这条路"),TEXT("那条路"),TEXT("其他人来"),TEXT("别人来过"),TEXT("路上的人"),TEXT("on the road")}))Topic=TEXT("road");
    else if(Prev.StartsWith(TEXT("road"))&&has({TEXT("确定"),TEXT("亲眼"),TEXT("自己"),TEXT("yourself")}))Topic=TEXT("second_hand");
    else if(has({TEXT("守卫"),TEXT("站岗"),TEXT("guard"),TEXT("不对劲"),TEXT("异常"),TEXT("奇怪"),TEXT("unusual last night"),TEXT("feel off")}))Topic=TEXT("watch");
    else if(Prev.StartsWith(TEXT("watch"))&&has({TEXT("去哪"),TEXT("为什么"),TEXT("where"),TEXT("why")}))Topic=TEXT("guard_where");
    else if(has({TEXT("天亮"),TEXT("天一亮"),TEXT("早上"),TEXT("清晨"),TEXT("dawn"),TEXT("morning")}))Topic=has({TEXT("开"),TEXT("门"),TEXT("open"),TEXT("door")})?TEXT("morning_door"):has({TEXT("人"),TEXT("尸"),TEXT("bodies")})?TEXT("sight"):TEXT("dawn");
    else if(has({TEXT("锁"),TEXT("locked")}))Topic=TEXT("locked");
    else if(has({TEXT("门卡"),TEXT("钥匙卡"),TEXT("key card")}))Topic=TEXT("keycard");
    else if(has({TEXT("敲门"),TEXT("回应"),TEXT("knock"),TEXT("anyone answer")}))Topic=TEXT("knock");
    else if(has({TEXT("验尸"),TEXT("报告"),TEXT("报告书"),TEXT("法医"),TEXT("死亡时间"),TEXT("doctor"),TEXT("report"),TEXT("time of death")}))Topic=has({TEXT("时间"),TEXT("几点"),TEXT("time")})?TEXT("estimate"):TEXT("report");
    else if(has({TEXT("坠"),TEXT("几层"),TEXT("fall"),TEXT("height")}))Topic=TEXT("height");
    else if(has({TEXT("到馆"),TEXT("到巨人馆"),TEXT("到门口"),TEXT("到达"),TEXT("reach"),TEXT("arrive")}))Topic=TEXT("arrival");
    else if(has({TEXT("几点"),TEXT("什么时候"),TEXT("what time"),TEXT("when")})&&!Prev.IsEmpty())
        Topic=Prev.StartsWith(TEXT("report"))||Prev.StartsWith(TEXT("height"))?TEXT("estimate"):Prev.StartsWith(TEXT("butler"))?TEXT("butler"):Prev.StartsWith(TEXT("dawn"))?TEXT("dawn"):TEXT("arrival");
    else if(has({TEXT("管家"),TEXT("butler")}))Topic=TEXT("butler");
    else if(has({TEXT("守在"),TEXT("折回"),TEXT("折返"),TEXT("回去"),TEXT("go back")}))Topic=TEXT("return_window");
    else if(has({TEXT("窗"),TEXT("手电"),TEXT("window"),TEXT("torch")}))Topic=TEXT("window");
    else if(has({TEXT("地板"),TEXT("吸水"),TEXT("擦痕"),TEXT("floor"),TEXT("panel")}))Topic=TEXT("panel");
    else if(has({TEXT("表盘"),TEXT("dial")}))Topic=TEXT("dial");
    else if(has({TEXT("航行"),TEXT("船票"),TEXT("voyage")}))Topic=TEXT("voyage");
    else if(has({TEXT("船舱"),TEXT("同船"),TEXT("甲板"),TEXT("cabin")}))Topic=TEXT("passengers");
    else if(has({TEXT("有人吗"),TEXT("屋里的人"),TEXT("尸体"),TEXT("bodies")}))Topic=TEXT("sight");
    else if(has({TEXT("节制"),TEXT("temperance")}))Topic=TEXT("answering");
    else if(has({TEXT("还有呢"),TEXT("后来呢"),TEXT("然后呢"),TEXT("确定吗"),TEXT("why"),TEXT("what else"),TEXT("what next"),TEXT("sure?")})&&!Prev.IsEmpty()){
        int Pos=0;
        if(Prev.FindChar('#',Pos))Topic=Prev.Left(Pos);
        if(Topic==TEXT("door")||Topic==TEXT("handles"))Topic=TEXT("locked");
        else if(Topic==TEXT("report")||Topic==TEXT("height"))Topic=TEXT("estimate");
        else if(Topic==TEXT("panel"))Topic=TEXT("window");
        else if(Topic==TEXT("voyage"))Topic=TEXT("passengers");
    }
    if(Topic.IsEmpty())return false;
    const FRecall* Picked=nullptr;
    for(const auto& Beat:Replies)if(repeat?Topic==Beat.Id:FString(Beat.Id).StartsWith(Topic+TEXT("#"))){
        if(Beat.Required&&!(SceneSeen&Beat.Required))break;
        if(!Picked)Picked=&Beat;
        if(repeat||!Heard.Contains(Beat.Id)){Picked=&Beat;break;}
    }
    if(!Picked)for(const auto& Beat:Replies)if(FString(Beat.Id)==TEXT("unknown#0")){Picked=&Beat;break;}
    if(!Picked)return false;
    LivePose=PerformanceOf(Picked->Id);
    ResolveRecall(Picked->Id,Picked->Zh,Picked->En);
    if(!Cached(Picked->Zh,Picked->En,Picked->File))Written(Picked->Zh,Picked->En);
    return true;
}
