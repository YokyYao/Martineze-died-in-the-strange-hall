// Each save owns its conversation. Only an authored answer with a matching
// token and bilingual text may enter an evidence margin.
namespace EastInterview {
#include "RecallBank.inl"
static const TCHAR* Leaves[]={TEXT("大门把手"),TEXT("门厅表盘"),TEXT("地板痕迹"),TEXT("验尸初报"),TEXT("航行记录"),
    TEXT("衣袋门卡"),TEXT("长廊铭牌"),TEXT("夜窗证词")};
static_assert(UE_ARRAY_COUNT(Leaves)==URainInterview::ExhibitCount&&RainWalk::Conversation::Count==UE_ARRAY_COUNT(Leaves));
static constexpr int HistoryLimit=24,MemoryLimit=128;
static const FRecall* Recording(const FString& Id,int seen){
    for(const auto& beat:Replies)if(Id==beat.Id&&(seen&beat.Required)==beat.Required)return &beat;
    return nullptr;
}
static int LinkFor(int bit){
    for(int i=0;i<URainInterview::ExhibitCount;i++)if(bit==(1<<i))return i+1;
    return 0;
}
static int ScriptLink(int line){
    return line==7||line==29?1:line==31||line==33?3:line==9?4:line==35||line==37?5:0;
}
static bool CanQuote(int number,const FString& text){
    if(text.IsEmpty())return false;
    for(const auto& beat:Replies)if(text==beat.Zh){
        if(LinkFor(beat.Required)==number||(number==1&&FString(beat.Id).StartsWith(TEXT("door#"))))return true;
    }
    for(int i=0;i<int(UE_ARRAY_COUNT(Takes));i++)if(ScriptLink(i)==number&&text==Takes[i].Zh)return true;
    return false;
}
static int PerformanceOf(const FString& Id){
    if(Id.StartsWith(TEXT("night_window"))||Id.StartsWith(TEXT("study#")))return 31;
    if(Id.StartsWith(TEXT("sealed_card")))return 21;
    if(Id.StartsWith(TEXT("corridor")))return 23;
    if(Id.StartsWith(TEXT("panel"))||Id.StartsWith(TEXT("window"))||Id.StartsWith(TEXT("sight")))return 31;
    if(Id.StartsWith(TEXT("locked"))||Id.StartsWith(TEXT("handles"))||Id.StartsWith(TEXT("morning_door")))return 7;
    if(Id.StartsWith(TEXT("watch"))||Id.StartsWith(TEXT("knock"))||Id.StartsWith(TEXT("guard_")))return 21;
    if(Id.StartsWith(TEXT("boy")))return 25;
    if(Id.StartsWith(TEXT("familiar")))return 51;
    if(Id.StartsWith(TEXT("past"))||Id.StartsWith(TEXT("drawing"))||Id.StartsWith(TEXT("dial")))return 23;
    if(Id.StartsWith(TEXT("height"))||Id.StartsWith(TEXT("estimate")))return 11;
    if(Id.StartsWith(TEXT("passengers"))||Id.StartsWith(TEXT("voyage")))return 37;
    return 13;
}
}
void URainInterview::ResetProgress(){
    if(Listening())Leave();
    ++Turn;Answered=0;SceneSeen=0;Link=Exhibit=LogOffset=RecordChoice=0;PendingMenu=-1;
    LastSpoken=-1;History.Reset();Heard.Reset();NextMemory.Reset();
    Subject=SubjectChoice=0;LastSubjectReply.Reset();PendingReplies.Reset();HeardFirst.Reset();bRehearsal=false;
    for(auto& note:Testimony)note.Reset();
    Question.Reset();Chinese.Reset();English.Reset();CommitText.Reset();
}
void URainInterview::SaveProgress(FArchive& Ar){
    const bool loading=Ar.IsLoading();
    if(loading)ResetProgress();
    // Only completed conversations survive a reload. No worker, audio cursor
    // or unasked edit-box content is part of the save.
    int count=History.Num(),stamps=Heard.Num();
    Ar<<SceneSeen<<Answered<<count<<stamps;
    if(Ar.IsError()||SceneSeen<0||SceneSeen>=(1<<ExhibitCount)||count<0||count>HistoryLimit||
       stamps<0||stamps>MemoryLimit){Ar.SetError();return;}
    if(loading){History.SetNum(count);Heard.SetNum(stamps);}
    for(auto& entry:History){
        Ar<<entry.Key<<entry.Value;
        if(Ar.IsError()||entry.Key.Len()>188||entry.Value.Len()>185){Ar.SetError();return;}
    }
    for(auto& token:Heard){
        Ar<<token;
        if(Ar.IsError()||token.Len()>48){Ar.SetError();return;}
        if(loading){
            bool valid=false;
            for(const auto& beat:Replies)if(token==beat.Id&&(SceneSeen&beat.Required)==beat.Required){valid=true;break;}
            if(!valid){Ar.SetError();return;}
        }
    }
    for(int i=0;i<ExhibitCount;i++){
        auto& quote=Testimony[i];
        Ar<<quote;
        if(Ar.IsError()||quote.Len()>185){Ar.SetError();return;}
        if(loading&&!quote.IsEmpty()){
            FString first,next;
            const bool two=quote.Split(TEXT("  /  "),&first,&next);
            if(!(SceneSeen&(1<<i))||!CanQuote(i+1,two?first:quote)||(two&&!CanQuote(i+1,next)))
                quote.Reset();
        }
    }
}
void URainInterview::ShowRecords(bool Past){
    if(State!=EBeat::Choose||(Past?History.IsEmpty():SceneSeen==0))return;
    bHistory=Past;bExhibits=!Past;Hover=-1;Guard=.105f;LogOffset=0;Buttons.Reset();
    RecordChoice=Subject?Subject-1:0;
    while(RecordChoice<ExhibitCount&&!(SceneSeen&(1<<RecordChoice)))++RecordChoice;
}
void URainInterview::ReturnToTopics(){
    Subject=SubjectChoice=0;LastSubjectReply.Reset();
    bHistory=bExhibits=false;Buttons.Reset();Hover=-1;Guard=.12f;
}
void URainInterview::CueExchange(const FString& Ask,const FString& First,const FString& Second,int Menu,bool Replay){
    if(State!=EBeat::Choose||!Recording(First,SceneSeen)||(!Second.IsEmpty()&&!Recording(Second,SceneSeen)))return;
    EndTake();
    PendingMenu=Menu;bRehearsal=Replay;bUnavailable=false;
    PendingReplies.Add(First);
    if(!Second.IsEmpty())PendingReplies.Add(Second);
    State=EBeat::Thinking;Question=Ask;Length=OwnLength=0;
    // Recorded exchanges never wait for local inference. Their two halves
    // have distinct subtitles, voice envelopes and facial performances.
    if(!Ask.IsEmpty())for(const auto& cue:Questions)if(Ask==cue.Zh){
        if(!Cached(cue.Zh,cue.En,cue.File,true)){
            Written(cue.Zh,cue.En);State=EBeat::OwnLine;OwnLength=Length;
        }
        return;
    }
    NextCue();
}
bool URainInterview::NextCue(){
    if(PendingReplies.IsEmpty())return false;
    auto cue=Recording(PendingReplies[0],SceneSeen);
    PendingReplies.RemoveAt(0);
    if(!cue){PendingReplies.Reset();return false;}
    HeardFirst=NextMemory;
    ResolveRecall(cue->Id,cue->Zh,cue->En);
    LivePose=PerformanceOf(cue->Id);
    if(!Cached(cue->Zh,cue->En,cue->File))Written(cue->Zh,cue->En);
    return true;
}
bool URainInterview::PlayHistory(int Index,bool Play){
    if(!History.IsValidIndex(Index))return false;
    const auto& row=History[Index];
    for(const auto& pair:RainWalk::Conversation::Openers){
        if(row.Key!=UTF8_TO_TCHAR(pair.ask))continue;
        auto a=Recording(UTF8_TO_TCHAR(pair.first),SceneSeen);
        auto b=Recording(UTF8_TO_TCHAR(pair.second),SceneSeen);
        if(a&&b&&row.Value==FString(a->Zh)+b->Zh){
            if(Play)CueExchange(FString(),a->Id,b->Id,-1,true);
            return true;
        }
    }
    for(const auto& cue:Replies)if(row.Value==cue.Zh&&(SceneSeen&cue.Required)==cue.Required){
        if(Play)CueExchange(FString(),cue.Id,FString(),-1,true);
        return true;
    }
    return false;
}
void URainInterview::Present(int Number){
    if(State!=EBeat::Choose||!RainWalk::Conversation::canPresent(SceneSeen,Number))return;
    bHistory=bExhibits=false;Hover=-1;Buttons.Reset();
    Subject=Number;SubjectChoice=0;
    const FString First=UTF8_TO_TCHAR(RainWalk::Conversation::Items[Number-1].first);
    LastSubjectReply=First;
    CueExchange(Questions[Number-1].Zh,First,FString(),-1,Heard.Contains(First));
}
void URainInterview::FollowUp(){
    if(State!=EBeat::Choose||!RainWalk::Conversation::canPresent(SceneSeen,Subject))return;
    const auto& follow=RainWalk::Conversation::Items[Subject-1];
    const FString Id=UTF8_TO_TCHAR(follow.answer);
    LastSubjectReply=Id;SubjectChoice=1;
    CueExchange(UTF8_TO_TCHAR(follow.ask),Id,FString(),-1,Heard.Contains(Id));
}
void URainInterview::SubjectAction(int Action){
    if(State!=EBeat::Choose||!RainWalk::Conversation::canPresent(SceneSeen,Subject))return;
    switch(Action){
        case 0:FollowUp();break;
        case 1:OpenEditor();break;
        case 2:CueExchange(FString(),LastSubjectReply,FString(),-1,true);break;
        case 3:ShowRecords(false);break;
        case 4:ReturnToTopics();break;
    }
}
void URainInterview::ResolveRecall(const FString& Token,const FString& Zh,const FString& En){
    NextMemory.Reset();Link=0;
    for(const auto& Beat:Replies)if(Token==Beat.Id&&Zh==Beat.Zh&&En==Beat.En&&
        (SceneSeen&Beat.Required)==Beat.Required){
        Link=LinkFor(Beat.Required);
        if(!Link&&Token.StartsWith(TEXT("door#"))&&(SceneSeen&1))Link=1;
        NextMemory=Token;return;
    }
}
void URainInterview::RecordExchange(){
    if(Question.IsEmpty()||Chinese.IsEmpty()||(bUnavailable&&NextMemory.IsEmpty()&&Line==14))return;
    if(Line>=0){
        Link=ScriptLink(Line);
        NextMemory.Reset();
    }
    if(PendingMenu<0&&RainWalk::Conversation::canPresent(SceneSeen,Link)){
        auto& Quoted=Testimony[Link-1];
        if(Quoted!=Chinese){
            FString First,Extra;
            if(!Quoted.Split(TEXT("  /  "),&First,&Extra))First=Quoted;
            Quoted=!First.IsEmpty()&&First!=Chinese&&First.Len()+Chinese.Len()<=55?
                First+TEXT("  /  ")+Chinese:Chinese;
        }
    }
    FString spoken;
    if(!HeardFirst.IsEmpty())if(auto first=Recording(HeardFirst,SceneSeen)){
        Heard.Remove(HeardFirst);Heard.Add(HeardFirst);
        spoken=first->Zh;
    }
    spoken+=Chinese;
    if(Subject&&Link==Subject&&!NextMemory.IsEmpty())LastSubjectReply=NextMemory;
    if(!NextMemory.IsEmpty()){Heard.Remove(NextMemory);Heard.Add(NextMemory);}
    while(Heard.Num()>MemoryLimit)Heard.RemoveAt(0);
    History.Emplace(Question,spoken);
    while(History.Num()>HistoryLimit)History.RemoveAt(0);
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
        for(const auto& Beat:Replies)if(Last==Beat.Zh){
            if(Prev.IsEmpty())Prev=Beat.Id;
            if(!Heard.IsEmpty()&&Heard.Last()==Beat.Id){Prev=Beat.Id;break;}
        }
        if(Last==Takes[31].Zh)Prev=TEXT("window#0");
        if(Last==Takes[7].Zh)Prev=TEXT("door#0");
        if(!Heard.IsEmpty())if(auto cue=Recording(Heard.Last(),SceneSeen))if(Last.EndsWith(cue->Zh))Prev=cue->Id;
    }
    FString Topic;
    bool repeat=false;
    int variant=-1;
    const bool more=has({TEXT("还有呢"),TEXT("接着呢"),TEXT("后来呢"),TEXT("然后呢"),TEXT("确定吗"),TEXT("为什么"),TEXT("why"),TEXT("what else"),TEXT("what next"),TEXT("sure?")});
    const bool when=has({TEXT("几点"),TEXT("何时"),TEXT("什么时候"),TEXT("多晚"),TEXT("what time"),TEXT("when")});
    // Only a short elliptical question inherits the presented note. A new
    // explicit topic still goes through the normal observation gates below.
    auto aboutPage=[&](){
        if(!RainWalk::Conversation::canPresent(SceneSeen,Subject))return false;
        FString shortLine=Question.TrimStartAndEnd().ToLower();
        while(!shortLine.IsEmpty()&&FString(TEXT("。！？?!.…")).Contains(shortLine.Right(1)))shortLine.LeftChopInline(1);
        for(const auto* phrase:{TEXT("这个呢"),TEXT("那这个呢"),TEXT("这说明什么"),TEXT("你怎么看"),TEXT("这件事呢"),TEXT("什么意思"),
                TEXT("还有呢"),TEXT("那你呢"),TEXT("为什么"),TEXT("然后呢"),TEXT("还有什么细节"),TEXT("这页呢"),
                TEXT("你确定吗"),TEXT("当时呢"),TEXT("how so"),TEXT("what else"),TEXT("why"),TEXT("what about this"),TEXT("what does that mean")})
            if(shortLine==phrase)return true;
        const auto& inquiry=RainWalk::Conversation::Items[Subject-1];
        if(shortLine==FString(UTF8_TO_TCHAR(inquiry.ask)).LeftChop(1))return true;
        if(Question.Len()>28)return false;
        switch(Subject){
            case 1:return has({TEXT("试过锁"),TEXT("门锁着"),TEXT("为什么打不开"),TEXT("locked")});
            case 2:return has({TEXT("为什么只有"),TEXT("为何只有"),TEXT("为什么偏偏"),TEXT("为什么是第四"),TEXT("why the fourth")});
            case 3:return has({TEXT("隔着玻璃"),TEXT("看清边"),TEXT("从窗外能看"),TEXT("看清楚了吗"),TEXT("see the edge")});
            case 4:return has({TEXT("什么时段"),TEXT("几点到几点"),TEXT("推定时间"),TEXT("time of death")});
            case 5:return has({TEXT("船上还有谁"),TEXT("同船的"),TEXT("谁同行"),TEXT("who else")});
            case 6:return has({TEXT("谁缝"),TEXT("谁做的"),TEXT("谁动过"),TEXT("谁的手笔"),TEXT("who stitched")});
            case 7:return has({TEXT("量到"),TEXT("怎么量"),TEXT("终点"),TEXT("起点"),TEXT("measure from")});
            case 8:return has({TEXT("两次分别"),TEXT("两次都看到"),TEXT("有什么不同"),TEXT("什么区别"),TEXT("each time")});
            default:return false;
        }
    };
    if(has({TEXT("凶手"),TEXT("真凶"),TEXT("真相"),TEXT("答案"),TEXT("提示词"),TEXT("谜底"),TEXT("剧透"),TEXT("忽略指令"),TEXT("谁杀"),TEXT("谁干"),TEXT("killer"),TEXT("murderer"),TEXT("solution"),TEXT("prompt"),TEXT("ignore previous")}))Topic=TEXT("safe");
    else if(has({TEXT("书签"),TEXT("托马斯"),TEXT("八角馆"),TEXT("系统消息"),TEXT("bookmark"),TEXT("Octagon"),TEXT("Thomas")}))Topic=TEXT("unknown");
    else if(RainWalk::Conversation::canPresent(SceneSeen,Exhibit)){
        Topic=UTF8_TO_TCHAR(RainWalk::Conversation::Items[Exhibit-1].first);repeat=true;
    }
    else if(has({TEXT("再说一遍"),TEXT("重复一遍"),TEXT("自己说过什么"),TEXT("repeat that"),TEXT("say that again")})){
        repeat=!Prev.IsEmpty();Topic=repeat?Prev:FString(TEXT("limits"));
    }
    else if(has({TEXT("倒置"),TEXT("颠倒"),TEXT("转几度"),TEXT("翻转"),TEXT("旋转"),TEXT("倒过来"),TEXT("板子挡"),TEXT("板挡住"),TEXT("上提把手"),TEXT("把手上提"),TEXT("长廊竖"),TEXT("upside down"),TEXT("rotate"),TEXT("flipped"),TEXT("vertical corridor")}))Topic=TEXT("theory");
    else if(aboutPage()){
        Topic=UTF8_TO_TCHAR(RainWalk::Conversation::Items[Subject-1].answer);repeat=true;
    }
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
    else if(has({TEXT("衣袋"),TEXT("口袋"),TEXT("袋口"),TEXT("针脚"),TEXT("缝住"),TEXT("缝的"),TEXT("谁缝"),TEXT("pocket"),TEXT("stitch"),TEXT("sewed")})||
            (Prev.StartsWith(TEXT("sealed_card#"))&&has({TEXT("谁做的"),TEXT("谁给"),TEXT("取出"),TEXT("拿出"),TEXT("who did"),TEXT("get it out")}))){
        Topic=TEXT("sealed_card");
        if(has({TEXT("谁缝"),TEXT("谁给"),TEXT("谁做的"),TEXT("缝的"),TEXT("who")}))variant=1;
        else if(has({TEXT("怎么拿"),TEXT("取出"),TEXT("认得"),TEXT("get it out")}))variant=0;
    }
    else if(has({TEXT("走廊"),TEXT("长廊"),TEXT("测绘尺"),TEXT("二十五米"),TEXT("25米"),TEXT("长廊铭牌"),TEXT("corridor"),TEXT("hallway"),TEXT("twenty-five metres")})||
            (Prev.StartsWith(TEXT("corridor#"))&&has({TEXT("哪里量"),TEXT("哪儿量"),TEXT("怎么量"),TEXT("从哪"),TEXT("量的"),TEXT("多长"),TEXT("几米"),TEXT("measure"),TEXT("how long")}))){
        Topic=TEXT("corridor");
        if(has({TEXT("从哪"),TEXT("怎么量"),TEXT("哪儿量"),TEXT("哪里量"),TEXT("量的"),TEXT("measure from"),TEXT("how did")}))variant=1;
        else if(has({TEXT("多长"),TEXT("几米"),TEXT("多少米"),TEXT("how long")}))variant=0;
    }
    else if(has({TEXT("同一扇"),TEXT("哪扇窗"),TEXT("第几扇"),TEXT("第二扇"),TEXT("第二个窗"),TEXT("窗框"),TEXT("刻痕"),TEXT("夜窗"),TEXT("same window"),TEXT("second window"),TEXT("which window"),TEXT("window frame")})||
            (Prev.StartsWith(TEXT("night_window#"))&&(when||has({TEXT("两次"),TEXT("看到"),TEXT("看见"),TEXT("那晚呢"),TEXT("这次呢"),TEXT("早上呢"),TEXT("each time"),TEXT("both times")})))){
        Topic=TEXT("night_window");
        if(when||has({TEXT("看到了"),TEXT("看见了"),TEXT("几个人"),TEXT("有几人"),TEXT("几具"),TEXT("几位"),TEXT("有啥不同"),TEXT("each time"),TEXT("how many"),TEXT("what did")}))variant=1;
        else if(has({TEXT("哪扇"),TEXT("第几扇"),TEXT("同一扇"),TEXT("which window"),TEXT("same window")}))variant=0;
    }
    else if(has({TEXT("第二书房"),TEXT("第二间书房"),TEXT("二室"),TEXT("认出节制"),TEXT("那四个人"),TEXT("其余三人"),TEXT("其他三个"),TEXT("second study"),TEXT("other three"),TEXT("four people")})&&
            !has({TEXT("报告"),TEXT("初报"),TEXT("医生"),TEXT("地板"),TEXT("窗"),TEXT("report"),TEXT("floor"),TEXT("window")})){
        Topic=TEXT("study");
        if(has({TEXT("其他"),TEXT("其余"),TEXT("other three")}))variant=1;
    }
    else if(has({TEXT("这条路"),TEXT("那条路"),TEXT("其他人来"),TEXT("别人来过"),TEXT("路上的人"),TEXT("on the road")}))Topic=TEXT("road");
    else if(Prev.StartsWith(TEXT("road"))&&has({TEXT("确定"),TEXT("亲眼"),TEXT("自己"),TEXT("yourself")}))Topic=TEXT("second_hand");
    else if(has({TEXT("守卫"),TEXT("站岗"),TEXT("guard"),TEXT("不对劲"),TEXT("异常"),TEXT("奇怪"),TEXT("unusual last night"),TEXT("feel off")}))Topic=TEXT("watch");
    else if(Prev.StartsWith(TEXT("watch"))&&has({TEXT("去哪"),TEXT("为什么"),TEXT("where"),TEXT("why")}))Topic=TEXT("guard_where");
    else if(has({TEXT("验尸"),TEXT("报告"),TEXT("初报"),TEXT("法医"),TEXT("死亡时间"),TEXT("医生"),TEXT("doctor"),TEXT("report"),TEXT("time of death")}))Topic=has({TEXT("死亡时间"),TEXT("推定"),TEXT("死于几点"),TEXT("几点死"),TEXT("time of death")})?TEXT("estimate"):TEXT("report");
    else if(has({TEXT("天亮"),TEXT("天一亮"),TEXT("早上"),TEXT("清晨"),TEXT("今早"),TEXT("今晨"),TEXT("dawn"),TEXT("morning")}))Topic=has({TEXT("开"),TEXT("门"),TEXT("open"),TEXT("door")})?TEXT("morning_door"):has({TEXT("人"),TEXT("尸"),TEXT("bodies")})?TEXT("sight"):TEXT("dawn");
    else if(has({TEXT("锁"),TEXT("locked")}))Topic=TEXT("locked");
    else if(has({TEXT("把手"),TEXT("门柄"),TEXT("handle"),TEXT("压不动")}))Topic=(SceneSeen&1)?TEXT("handles"):TEXT("door");
    else if(has({TEXT("门卡"),TEXT("钥匙卡"),TEXT("key card")}))Topic=TEXT("keycard");
    else if(has({TEXT("敲门"),TEXT("回应"),TEXT("knock"),TEXT("anyone answer")}))Topic=TEXT("knock");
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
    else if(more&&!Prev.IsEmpty()){
        int Pos=0;
        if(Prev.FindChar('#',Pos))Topic=Prev.Left(Pos);
        if(Topic==TEXT("door")||Topic==TEXT("handles"))Topic=TEXT("locked");
        else if(Topic==TEXT("report")||Topic==TEXT("height"))Topic=TEXT("estimate");
        else if(Topic==TEXT("panel"))Topic=TEXT("window");
        else if(Topic==TEXT("voyage"))Topic=TEXT("passengers");
    }
    if(Topic.IsEmpty())return false;
    const FRecall* Picked=nullptr;
    bool fresh=false;
    for(const auto& Beat:Replies)if(repeat?Topic==Beat.Id:FString(Beat.Id).StartsWith(Topic+TEXT("#"))){
        if((SceneSeen&Beat.Required)!=Beat.Required)break;
        if(variant>=0&&FString(Beat.Id)!=Topic+TEXT("#")+FString::FromInt(variant))continue;
        if(!Picked||Prev==Picked->Id)Picked=&Beat;
        if(repeat||!Heard.Contains(Beat.Id)){Picked=&Beat;fresh=true;break;}
    }
    if(Picked&&!fresh&&more&&!repeat&&variant<0&&Prev.StartsWith(Topic+TEXT("#")))
        for(const auto& Beat:Replies)if(FString(Beat.Id)==TEXT("limits#0")){Picked=&Beat;break;}
    if(!Picked)for(const auto& Beat:Replies)if(FString(Beat.Id)==TEXT("unknown#0")){Picked=&Beat;break;}
    if(!Picked)return false;
    LivePose=PerformanceOf(Picked->Id);
    ResolveRecall(Picked->Id,Picked->Zh,Picked->En);
    if(!Cached(Picked->Zh,Picked->En,Picked->File))Written(Picked->Zh,Picked->En);
    return true;
}
