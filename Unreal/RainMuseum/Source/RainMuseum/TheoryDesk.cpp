#include "TheoryDesk.h"
#include "RainPlayer.h"
#include "RainInput.h"
#include "RainInterview.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/UserInterfaceSettings.h"
#include "HAL/PlatformTime.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Styling/CoreStyle.h"
#include "EastActor.h"
#include "Serialization/Archive.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace Ledger {
using namespace RainWalk::Inquiry;
const TCHAR* Cards[]={TEXT("大门把手"),TEXT("门厅表盘"),TEXT("地板痕迹"),TEXT("验尸初报"),
    TEXT("航行记录"),TEXT("衣袋门卡"),TEXT("长廊铭牌"),TEXT("夜窗证词")};
const TCHAR* Record[]={
    TEXT("把手在门的正中。那晚两人一起试过，左右两边都压不动。"),
    TEXT("八只表盘并排，只有第四只还在走。"),
    TEXT("吸水板四边留有擦痕。天花板和地板一样黑。"),
    TEXT("初报写着高处坠落，推定在昨晚九点四十五至十一点之间。"),
    TEXT("几班船都在中心岛换乘。船票只写下了航程。"),
    TEXT("第二书房里，节制的门卡还在自己的衣袋里。袋口已经缝住了。"),
    TEXT("从第一书房对面的刻度量起，长廊东西两端相距二十五米。"),
    TEXT("昨夜十一点二十，今晨六点二十。两次都在第二扇窗外，只有今早看见了人。")};
static_assert(UE_ARRAY_COUNT(Cards)==RainWalk::Instrument::Clues&&UE_ARRAY_COUNT(Record)==UE_ARRAY_COUNT(Cards));
struct Layout {
    float W,H,K,X,Y,Wide,High;
    Layout(float Width,float Height):W(Width),H(Height){
        K=FMath::Min(W/1440.f,H/810.f);
        X=W-637*K;Y=(H-700*K)*.5f;Wide=586*K;High=700*K;
    }
};
FString Retell(const RainWalk::Instrument& Q){
    const unsigned bits=Q.argument.known;
    TArray<FString> rows;
    if(bits&Vertical)rows.Add(TEXT("长廊竖起"));
    if(bits&Frame)rows.Add(TEXT("馆内上下对调"));
    if(bits&Screen)rows.Add(TEXT("板材遮住了人"));
    if(bits&Restored)rows.Add(TEXT("板随馆复位"));
    if(bits&Revealed)rows.Add(TEXT("人重新可见"));
    if(Q.picked&1){if(bits&Grip)rows.Add(TEXT("把手要反向用力"));}
    else if(bits&Earlier)rows.Add(TEXT("事发在夜访之前"));
    else if(bits&Drop)rows.Add(TEXT("通道给出了落差"));
    return FString::Join(rows,TEXT("  ·  "));
}
}
FString FTheoryDesk::Title(const RainWalk::Instrument& Q){
    if(!Q.triptych)return TEXT("复原陈述");
    switch(Q.stage){
        case 0:return TEXT("01 / 03    落差");
        case 1:return TEXT("02 / 03    大门");
        case 2:return TEXT("03 / 03    夜窗");
        default:return TEXT("03 / 03    复原完成");
    }
}
FString FTheoryDesk::Question(const RainWalk::Instrument& Q){
    if(!Q.triptych)return TEXT("昨夜，窗前究竟发生了什么？");
    switch(Q.stage){
        case 0:return TEXT("巨人馆只有一层。高处坠落的落差从哪里来？");
        case 1:return TEXT("昨晚我和恋人都压过把手。为什么门纹丝不动？");
        case 2:return TEXT("同一扇窗，为什么昨夜看不见人，今晨却看得见？");
        default:return TEXT("从事发到清晨，馆里发生的变化已经连起来了。");
    }
}
FString FTheoryDesk::QuestionAt(const RainWalk::Walk& S,const RainWalk::Instrument& Q){
    if(Q.triptych&&Q.stage==0&&!(S.seen&8)){
        if(!(S.seen&32))return TEXT("昨晚还空着的房间里，躺着谁？");
        return TEXT("这四个人出事时，我们已经来过了吗？");
    }
    return Question(Q);
}
FString FTheoryDesk::Guidance(const RainWalk::Walk& S,const RainWalk::Instrument& Q,bool Location){
    using Check=RainWalk::Instrument::Check;
    if(Q.solved)return TEXT("复原已确认。    P   回看当夜      B   翻开复盘手记");
    const int missing=Q.needed(S);
    if(missing&&!Location){
        if(missing&8)return TEXT("再去现场看看。有人或许已经检查过那间书房。    G   指引");
        if(missing&64)return TEXT("要判断这个高度是否可能，得有一份实测的尺寸。    G   指引");
        if(missing&1)return TEXT("昨晚，你们两个人都做了同一个动作。    G   指引");
        if(missing&32)return TEXT("谁保管着门卡？他随身带着什么？    G   指引");
        if(missing&4)return TEXT("还需要一处贴近地面才能看清的痕迹。    G   指引");
        return TEXT("能不能确认两次观察时站的位置？    G   指引");
    }
    if(missing&8)return TEXT("去第二书房靠海一侧看看。    M   回到现场后按 G 辨认方向");
    if(missing&64)return TEXT("还缺长廊的实测记录。看看第一书房对面的墙。");
    if(missing&1)return TEXT("落差已确认。回到大门，仔细看看把手。");
    if(missing&32)return TEXT("落差已确认。还要查看第二书房里节制的衣袋。");
    if(missing&4)return TEXT("大门已确认。还缺第二书房的地板痕迹。");
    if(missing&128)return TEXT("大门已确认。去第三书房看看朝海的窗框。");
    const auto state=Q.assess(S);
    if(state==Check::Busy)return TEXT("等模型停稳。刚才的陈述还在。");
    if(state==Check::Review)return TEXT("理由与模型吻合。    E   核对并确认本题");
    if(state==Check::Inconsistent)return TEXT("已记下理由。再摆一次模型，让它与你说的那一刻吻合。");
    if(state==Check::Evidence)return TEXT("这组手记还不够。换一页，或按 E 打开笔录，再按 G 看提示。");
    if(state==Check::Explain)return Q.argument.turns?TEXT("已保留这组笔录。    E   接着说"):TEXT("已选两份手记。    E   陈述理由");
    if(Q.triptych&&Q.stage==1&&!Q.picked)return TEXT("落差已确认。现在摆出昨晚试门时的样子，再选两份手记。");
    if(Q.triptych&&Q.stage==2&&!Q.picked)return TEXT("大门已确认。比较昨夜与今晨，最后把模型停在今晨。");
    return TEXT("选出两份能互相印证的手记，再按 E 说明理由。");
}
void FTheoryDesk::SyncStage(int Stage){
    if(SavedStage==Stage)return;
    SavedStage=Stage;
    for(auto& Item:Saved)Item={};
    Draft.Reset();PrevLine.Reset();Words.Reset();Last={};bRewrite=false;
}

void FTheoryDesk::SaveProgress(FArchive& Ar,RainWalk::Instrument& Q,RainWalk::Walk& S){
    using Rig=RainWalk::Instrument;
    using Puzzle=RainWalk::Inquiry::Triptych;
    using Issue=RainWalk::Inquiry::Issue;
    const bool load=Ar.IsLoading();
    if(!load){
        SyncStage(Q.stage);
        if(Active())Store();
    }
    // Resolve an in-flight rotation to its selected stop. Do not serialize any
    // transient Slate widgets, gameplay camera, or pending reader callbacks.
    int dial=Q.dial(S);
    bool upper=Q.board>0;
    Ar<<Q.stage<<Q.picked<<Q.first<<dial<<upper<<Q.offer;
    for(auto& mask:Q.accepted)Ar<<mask;
    if(Ar.IsError())return;
    if(load){
        if(Q.stage<0||Q.stage>Puzzle::Finished||dial<0||dial>3||
           Q.picked<0||Q.picked>=256||Rig::Pop(Q.picked)>2||(Q.picked&~S.seen)||
           (Q.picked?(Q.first<0||Q.first>=Rig::Clues||!(Q.picked&(1<<Q.first))):Q.first!=-1)){
            Ar.SetError();return;
        }
        for(int i=0;i<3;i++){
            const int mask=Q.accepted[i];
            if(i<Q.stage?(!Puzzle::usable(i,mask)||((mask|Puzzle::required(i))&~S.seen)!=0):mask!=0){
                Ar.SetError();return;
            }
        }
        if((Q.stage==Puzzle::Finished&&Q.picked!=Q.accepted[2])||(Q.offer&&Q.stage!=Puzzle::Finished)){
            Ar.SetError();return;
        }
        ++Sequence;bPending=false;SavedStage=-1;SyncStage(Q.stage);
        Q.beginTriptych();Q.solved=Q.stage==Puzzle::Finished;
        Q.source=Q.body=S.goal=S.swing=float(dial)*RainWalk::circleHalf*.5f;
        Q.stroke=1;Q.dz=0;
        Q.board=(dial==2||((dial&1)&&upper))?Rig::stopAt:-Rig::stopAt;
        Q.poseDirty=true;++Q.revision;Q.lastSeen=S.seen;Q.feedback=Rig::Check::Neutral;
        Q.argument={};
        for(auto& item:Q.records)item={};
    }
    for(int i=1;i<Rig::Slots;++i){
        auto& a=i==Rig::slot(Q.picked)?Q.argument:Q.records[i];
        auto& entry=Saved[i];
        bool used=a.turns>0||!entry.Draft.IsEmpty()||!entry.LastLine.IsEmpty();
        Ar<<used;
        if(Ar.IsError())return;
        if(!used)continue;
        int issue=int(a.issue);
        Ar<<a.known<<a.contrary<<a.focus<<a.recent<<a.touched<<a.turns<<a.followups<<issue<<a.usedReader;
        // Reject invalid exchanges before admitting their text into the desk.
        if(load){
            if(Ar.IsError()||issue<0||issue>int(Issue::Complete)||a.turns<0||a.turns>100000||
               a.followups<0||a.followups>2||((a.known|a.contrary|a.focus|a.recent|a.touched)&~255u)){
                Ar.SetError();return;
            }
            a.issue=Issue(issue);
        }
        FString draft=entry.Draft.Left(4096);
        Ar<<draft<<entry.LastLine<<entry.Rewrite;
        if(load){
            if(Ar.IsError()||draft.Len()>4096||entry.LastLine.Len()>340){Ar.SetError();return;}
            entry.Draft=MoveTemp(draft);
        }
    }
}
bool FTheoryDesk::Turning(const RainWalk::Walk& S,const RainWalk::Instrument& Q)const{
    return Q.prepared(S)==RainWalk::Instrument::Check::Busy;
}
FString FTheoryDesk::DraftText()const{
    return View==Page::Writing&&Edit?Edit->GetText().ToString():Draft;
}
void FTheoryDesk::SaveDraft(){
    if(View==Page::Writing&&Edit)Draft=Edit->GetText().ToString();
    else if(View==Page::Reading)Draft=Words;
}
void FTheoryDesk::Store(){
    SaveDraft();
    if(int i=RainWalk::Instrument::slot(Selection))Saved[i]={Draft,PrevLine,bRewrite};
}
void FTheoryDesk::ClearEditor(APlayerController* PC){
    View=Page::Notes;
    if(Overlay&&GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
    Edit.Reset();Overlay.Reset();bSubmitted=bReturn=false;
    if(!bSim)if(auto UI=FRainInput::For(PC))UI->Mode(PC,true);
    Guard=.145f;
}
void FTheoryDesk::Exit(APlayerController* PC){
    ++Sequence;
    if(Active())Store();
    if(View==Page::Writing)ClearEditor(PC);
    if(!bSim&&Active())if(auto UI=FRainInput::For(PC))UI->Mode(PC,false);
    bResumeTyping=false;
    View=Page::Outside;bPending=bSubmitted=bReturn=bShowHelp=false;
    bTooLong=false;Guard=.116f;
}
void FTheoryDesk::Open(APlayerController* PC,RainWalk::Walk& S,RainWalk::Instrument& Q,bool Sim){
    if(Q.triptych&&Q.solved){Q.offer=true;return;}
    if(Q.prepared(S)!=RainWalk::Instrument::Check::Explain){
        Q.feedback=Q.prepared(S);Q.soundTick=true;return;
    }
    if(Active())Exit(PC);
    SyncStage(Q.stage);
    if(Selection!=Q.picked){Last={};}
    const auto& Record=Saved[RainWalk::Instrument::slot(Q.picked)];
    Draft=Record.Draft;PrevLine=Record.LastLine;bRewrite=Record.Rewrite;
    if(!Sim)if(auto UI=FRainInput::For(PC))UI->Mode(PC,true,nullptr,true);
    bSim=Sim;Revision=Q.revision;Selection=Q.picked;Orientation=Q.dial(S);
    View=Page::Notes;Guard=.135f;SecondsIn=0;bShowHelp=false;bTooLong=false;
    ClueDepth=0;Q.soundTick=S.paperSound=true;S.stop();
}
void FTheoryDesk::Type(APlayerController* PC,bool Rewrite,const FString& Prefill){
    if(!GEngine||!GEngine->GameViewport||!FSlateApplication::IsInitialized()||Overlay||View!=Page::Notes)return;
    bReturn=bSubmitted=bTooLong=false;
    if(Rewrite)Draft=PrevLine;
    bRewrite=Rewrite||(bRewrite&&!Draft.IsEmpty());
    Words.Reset();
    View=Page::Writing;
    TWeakPtr<FTheoryDesk> Weak=AsShared();
    FVector2D Size(1440,810);GEngine->GameViewport->GetViewportSize(Size);
    const Ledger::Layout L(Size.X,Size.Y);
    const float Dpi=FMath::Max(.1f,GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(FIntPoint(int32(Size.X),int32(Size.Y))));
    const float K=L.K/Dpi;
    Overlay=SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(FMargin(L.X/Dpi+31*K,L.Y/Dpi+457*K,0,0))
    [
        SNew(SBox).WidthOverride(524*K).HeightOverride(143*K)
        [
            SAssignNew(Edit,SMultiLineEditableTextBox)
              .Text(FText::FromString(!Prefill.IsEmpty()?Prefill:Draft))
              .HintText(FText::FromString(TEXT("我选这两份手记，是因为……")))
              .Font(FCoreStyle::GetDefaultFontStyle("Regular",FMath::Clamp(FMath::RoundToInt(K*15.6f),12,32)))
              .Padding(FMargin(14*K,12*K)).AllowContextMenu(false)
              .AutoWrapText(true).ModiferKeyForNewLine(EModifierKey::Shift)
              .ClearKeyboardFocusOnCommit(false)
              .ForegroundColor(FLinearColor(.986f,.94f,.831f))
              .FocusedForegroundColor(FLinearColor(.986f,.94f,.831f))
              .BackgroundColor(FLinearColor(.027f,.047f,.057f,.97f))
              .OnKeyDownHandler_Lambda([Weak](const FGeometry&,const FKeyEvent& Ev){
                  if(auto P=Weak.Pin())if(P->View==Page::Writing&&Ev.GetKey()==EKeys::Escape){
                      P->bReturn=true;return FReply::Handled();
                  }
                  return FReply::Unhandled();
              })
              .OnTextCommitted_Lambda([Weak](const FText& Value,ETextCommit::Type Why){
                  if(auto P=Weak.Pin())if(P->View==Page::Writing&&Why==ETextCommit::OnEnter){
                      P->Words=Value.ToString().TrimStartAndEnd();
                      P->bSubmitted=true;
                  }
              })
        ]
    ];
    GEngine->GameViewport->AddViewportWidgetContent(Overlay.ToSharedRef(),73);
    if(!bSim)if(auto UI=FRainInput::For(PC))UI->Mode(PC,true,Edit);
}
void FTheoryDesk::Reply(int ActiveTurn,RainWalk::Inquiry::Reading Reading){
    if(Sequence==ActiveTurn&&View==Page::Reading&&!bPending){Last=Reading;bPending=true;}
}
void FTheoryDesk::Speak(const FString& Statement,const RainWalk::Instrument& Q,bool Offline){
    if(Statement.TrimStartAndEnd().IsEmpty()||Statement.Len()>340||View!=Page::Notes)return;
    ReadingStarted=FPlatformTime::Seconds();Words=Statement;SecondsIn=0;Last={};bPending=false;bShowHelp=false;
    const int ActiveTurn=++Sequence;View=Page::Reading;
    if(Offline||!LocalActor||!LocalActor->Enabled()){Reply(ActiveTurn,{});return;}
    auto Object=MakeShared<FJsonObject>();
    Object->SetStringField(TEXT("statement"),Words);
    Object->SetNumberField(TEXT("focus"),bRewrite?0:(Q.argument.focus&RainWalk::Inquiry::Whole));
    const TWeakPtr<FTheoryDesk> Weak=AsShared();
    auto OnReading=[Weak,ActiveTurn](const FEastReply& R){
        auto P=Weak.Pin();
        if(!P||P->Sequence!=ActiveTurn||P->View!=Page::Reading)return;
        RainWalk::Inquiry::Reading Got;
        if(R.OK()&&R.Bytes.Num()<=512){
            TSharedPtr<FJsonObject> Data;bool Available=false;
            int32 A=0,B=0;
            if(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(R.Text()),Data)&&Data.IsValid()
              &&Data->TryGetBoolField(TEXT("reader"),Available)&&Available
              &&Data->TryGetNumberField(TEXT("support"),A)&&Data->TryGetNumberField(TEXT("object"),B)
              &&A>=0&&B>=0&&A<=31&&B<=31&&!(A&B))Got={unsigned(A),unsigned(B),true};
        }
        P->Reply(ActiveTurn,Got);
    };
    if(!LocalActor->Request(TEXT("/reason"),Object,11.f,OnReading))Reply(ActiveTurn,{});
}
void FTheoryDesk::Read(RainWalk::Walk& S,RainWalk::Instrument& Q){
    if(View!=Page::Reading||!bPending)return;
    bPending=false;View=Page::Notes;Guard=.18f;
    if(Revision!=Q.revision||Selection!=Q.picked||Orientation!=Q.dial(S)||Q.prepared(S)!=RainWalk::Instrument::Check::Explain)return;
    if(bRewrite)Q.argument={};
    Q.explain(S,TCHAR_TO_UTF8(*Words),Last);
    UE_LOG(LogTemp,Display,TEXT("RAIN_READING %.3f s"),FPlatformTime::Seconds()-ReadingStarted);
    PrevLine=Words;Draft.Reset();Words.Reset();bRewrite=false;ClueDepth=0;
    UE_LOG(LogTemp,Display,TEXT("RAIN_DM turn %d reader %d issue %d review %d"),Q.argument.turns,int(Last.assisted),
        int(Q.argument.issue),int(Q.feedback==RainWalk::Instrument::Check::Review));
}
void FTheoryDesk::Update(APlayerController* PC,RainWalk::Walk& S,RainWalk::Instrument& Q,float dt){
    Attention=FMath::FInterpTo(Attention,Active()?1.f:0.f,dt,8.4f);
    if(S.survey&&!bAtTable&&S.count()>=2&&LocalActor)
        LocalActor->Request(TEXT("/desk"),MakeShared<FJsonObject>(),8.f);
    bAtTable=S.survey||Q.resume;
    if(!Active())return;
    if(!S.survey||Revision!=Q.revision||Selection!=Q.picked||Orientation!=Q.dial(S)){Exit(PC);return;}
    Guard-=dt;SecondsIn+=dt;
    if(bSim)Attention=1;
    if(View==Page::Reading){
        const double Elapsed=FPlatformTime::Seconds()-ReadingStarted;
        if(!bPending&&Elapsed>.92){
            using namespace RainWalk::Inquiry;
            const unsigned Focus=bRewrite?0:Q.argument.focus;
            auto Local=Q.triptych?Triptych::interpret(TCHAR_TO_UTF8(*Words),Q.stage,Focus,bRewrite?0:Q.argument.known):
                Meaning::interpret(TCHAR_TO_UTF8(*Words),Focus);
            const unsigned Request=Q.triptych?Triptych::need(Q.stage,Q.picked):Exchange::need(Q.picked);
            const unsigned SoftOnly=(Local.plausible&~Local.certain)&Request;
            if(Elapsed>10.9||!SoftOnly||Local.evasive||Local.reject){++Sequence;Last={};bPending=true;}
        }
        if(bPending&&SecondsIn>.28f&&!Turning(S,Q)){Read(S,Q);return;}
    }
    if(!IsValid(PC)||bSim)return;
    auto Hit=[PC](FKey K){return FRainInput::Hit(PC,K);};
    using State=RainWalk::Inquiry::Issue;
    const bool Back=Hit(EKeys::Escape)||Hit(EKeys::RightMouseButton)||bReturn;
    const bool Writing=View==Page::Writing;
    if(Back||Hit(EKeys::M)){
        if(!Hit(EKeys::M)&&View==Page::Testimony){
            View=Page::Notes;
            if(bResumeTyping)Type(PC);
            bResumeTyping=false;return;
        }
        Exit(PC);S.paperSound=true;return;
    }
    if(View==Page::Reading){
        if(Hit(EKeys::SpaceBar)){++Sequence;Last={};bPending=true;}
        return;
    }
    if(Guard>0&&!Writing)return;
    if(Hit(EKeys::J)){
        if(View==Page::Testimony){
            View=Page::Notes;
            if(bResumeTyping)Type(PC);
            bResumeTyping=false;
        }else{
            bResumeTyping=Writing;
            if(Writing){SaveDraft();ClearEditor(PC);}
            View=Page::Testimony;
        }
        S.paperSound=true;return;
    }
    if(View==Page::Testimony)return;
    if(Hit(EKeys::G)&&Q.argument.issue!=State::Complete&&Q.argument.issue!=State::Review){
        ClueDepth=bShowHelp?ClueDepth+1:1;
        if(ClueDepth>2)ClueDepth=0;
        bShowHelp=ClueDepth>0;return;
    }
    if(Hit(EKeys::Tab)){
        if(Writing){SaveDraft();ClearEditor(PC);}
        else Type(PC);
        return;
    }
    int Turn=int(Hit(EKeys::Right)||(Writing&&Hit(EKeys::R)))-int(Hit(EKeys::Left)||Hit(EKeys::Q));
    if(Turn){
        Q.step(S,Turn);
        Revision=Q.revision;Orientation=Q.dial(S);
        return;
    }
    if(Hit(EKeys::N)){
        Exit(PC);Q.book(S);return;
    }
    if(Hit(EKeys::SpaceBar)){Q.sightline(S);return;}
    int i=0;
    for(const auto& Digit:{EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight}){
        if(i<Q.clueCount()&&Hit(Digit)&&(S.seen&(1<<i))){
            Exit(PC);Q.mark(S,i);
            if(Q.prepared(S)==RainWalk::Instrument::Check::Explain){
                Open(PC,S,Q);
                if(Writing)Type(PC);
            }
            return;
        }
        ++i;
    }
    if(Writing){
        if(Edit&&(Hit(EKeys::Enter)||Hit(EKeys::E))){
            Words=Edit->GetText().ToString().TrimStartAndEnd();
            bSubmitted=true;
        }
        if(bSubmitted){
            if(Words.IsEmpty()||Words.Len()>340||Turning(S,Q)){
                bTooLong=Words.Len()>340;bSubmitted=false;return;
            }
            ClearEditor(PC);Speak(Words,Q);
        }
        return;
    }
    if(Hit(EKeys::E)&&Q.assess(S)==RainWalk::Instrument::Check::Review){
        Q.submitCase(S);S.paperSound=true;Exit(PC);SyncStage(Q.stage);return;
    }
    if(Hit(EKeys::T)||Hit(EKeys::Enter)||(Hit(EKeys::E)&&Q.argument.issue!=State::Complete))
        Type(PC);
    else if(Hit(EKeys::R)&&Q.argument.turns)Type(PC,true);
}

namespace Ledger {
FString StagePrompt(const RainWalk::Walk& S,const RainWalk::Instrument& Q,int help){
    using namespace RainWalk::Inquiry;
    const auto& a=Q.argument;
    if(Q.needed(S))return FTheoryDesk::Guidance(S,Q,help>0)+TEXT("    Esc   回到模型");
    if(a.issue==Issue::Complete)return TEXT("三段陈述都记下了。到复原台回看那一夜吧。");
    if(a.issue==Issue::Review)return Q.stage==2?
        TEXT("两次观察都能解释了。请核对下面的记录，确认后就能回看整晚的经过。"):
        TEXT("模型和你的理由对得上。核对一下我记下的判断，确认后我们就看下一刻。");
    if(a.issue==Issue::Position){
        if(Q.stage==0)return help?TEXT("试着让长廊的两端一高一低。模型停在落差最大的那一刻。"):
            TEXT("这段解释我记下了。把模型摆在你说的落差出现的那一刻。");
        if(Q.stage==1)return help?TEXT("盯住把手。对照今早，哪种姿态会让你昨晚的动作失效？"):
            TEXT("理由说通了。请把模型从事发时刻转到昨晚我们试门的那一刻。");
        return help?TEXT("从窗外看。把吸水板和四个人摆成你今晨见到的样子。"):
            TEXT("我保留了你的判断。还差最后一步，把模型停在今晨第二次看窗的时候。");
    }
    if(a.issue==Issue::Pair||(help&&!Triptych::usable(Q.stage,Q.picked))){
        if(Q.picked&16&&!help)return TEXT("航程能告诉我谁到了岛上。它还能证明馆里发生过什么吗？换一份手记试试。");
        if(Q.stage==0)return help==2?TEXT("找出记录了死因的那页，再选一页写着馆内实际尺寸的记录。"):
            TEXT("这两页里，还缺一处可以拿来比较的事实。一边是医生的判断，另一边该是什么？");
        if(Q.stage==1)return help==2?TEXT("把手的位置你见过。再看看节制的衣袋，门卡在哪里？"):
            TEXT("先用一页说明我们碰过什么，再用一页核实那晚的情况。");
        return help==2?TEXT("把书房地面的痕迹和你在两次探视时站的位置放在一起。"):
            TEXT("这两页还没能连起窗内和窗外。一页选屋里的痕迹，另一页选能核对的现场记录。");
    }
    if(a.issue==Issue::Speculation&&!help)return TEXT("你还在考虑几种可能。挑一种你能用这两份手记支持的说法，告诉我依据。");
    if(help){
        if(a.focus==Earlier)return help==1?TEXT("医生写的时段，是检查时刻还是推定事发时刻？"):
            TEXT("把初报的最晚时刻和昨夜十一点二十排在一起。哪件事发生在前？");
        if(Q.stage==0)return help==1?TEXT("不加楼层的话，馆里哪一段距离最长？"):
            TEXT("旋转模型，看长廊的两个端点。它们之间的距离在什么时候能当作高度？");
        if(Q.stage==1)return help==1?TEXT("按不动和锁住是同一件事吗？把手距离门顶和门底各有多远？"):
            TEXT("把指尖放在模型的门中央。转过模型再看，和今晨相比，昨晚该往哪边用力？");
        return help==1?TEXT("两次站在同一扇窗外，窗里会移动的东西留下了什么痕迹？"):
            TEXT("开窗外视角。盯着那块板的同一面，比较昨夜和今晨，哪一次人的身影在它后面？");
    }
    if(a.issue==Issue::Conflict){
        if(Q.stage==0)return TEXT("初报和尺寸都得成立。你说的落差在这一层里能找到吗？试着用模型摆出来。");
        if(Q.stage==1)return a.focus==Grip?TEXT("我们只试过往下压。衣袋里的门卡能证明门锁的状态吗？换个方向想。"):
            TEXT("你说的方向和手上的动作对不上。把模型和今晨进门时的样子比一比。");
        return a.focus==Screen||a.focus==Earlier?TEXT("对照初报和昨夜的到达时间。我们能肯定屋里无人，还是仅仅没看见？"):
            TEXT("今早在同一扇窗外，我们确实看到了人。你的说法和这次观察能同时成立吗？");
    }
    if(a.issue==Issue::New)return TEXT("为什么挑这两份手记？我想先听一处你确定的事实，再听你怎么解释它。可以分开说。");
    switch(a.focus){
        case Vertical:return TEXT("模型里是平常走过的那条长廊。事发时，它和地面是什么关系？");
        case Drop:return TEXT("你说的是一段长度。它和医生写的高处坠落有什么关系？");
        case Frame:return TEXT("你讲了手上的动作。昨晚的馆和今早相比，哪里不一样？");
        case Grip:return TEXT("把手还在原来的位置。按你的摆法，昨晚的手该往哪里用力？");
        case Earlier:return TEXT("既然引用了验尸初报，事发和我们看窗，哪件事更早？");
        case Screen:return TEXT("回到昨晚，你从窗外往里看。是什么让你看漏了那四个人？");
        case Restored:return TEXT("两次看窗之间，馆里有什么变化？用刚才那件东西说说看。");
        case Revealed:return TEXT("说完它的位置，再说一次我们今早从同一扇窗看进去会看见什么。");
        default:return TEXT("举个能在模型上重现的细节。它怎么支持你说的那件事？");
    }
}
}
FString FTheoryDesk::Host(const RainWalk::Walk& S,const RainWalk::Instrument& Q)const{
    using namespace RainWalk::Inquiry;
    if(Q.triptych)return Ledger::StagePrompt(S,Q,bShowHelp?ClueDepth:0);
    const auto& A=Q.argument;
    unsigned subject=A.focus;
    if(A.issue==Issue::Pair){
        if(bShowHelp&&ClueDepth==1)return TEXT("把两页分开读。各去掉一页，你的判断会少掉哪一步？如果毫无影响，就换掉那页。");
        if(Q.picked&16)return bShowHelp&&ClueDepth>1?
            TEXT("换一条能在馆里亲自复查的记录。船上有谁，能决定窗外看得到什么吗？"):
            TEXT("这张纸能交代谁上过船。可到了馆门口，它还能替你证明哪一件事？");
        if(!(Q.picked&4))return bShowHelp&&ClueDepth>1?
            TEXT("先想想你站在窗外时，哪一件东西可能影响视线。"):
            TEXT("我听见了你的推测。可这两页里，哪一页能解释窗外的人为什么会看漏？");
        return bShowHelp&&ClueDepth>1?
            TEXT("再找一个方向或时间可以核实的细节。两页各自都得承担一部分解释。"):
            TEXT("我同意表盘很特别。它记录的数字，足够证明昨晚屋里的状况吗？");
    }
    if(A.issue==Issue::Position)return bShowHelp?
        TEXT("看模型上哪一面此刻在下。把它摆到你描述的位置，刚才的陈述我会留着。"):
        TEXT("我听懂了。可按你的说法，我站到模型的窗边，真的会看到昨晚的景象吗？再摆一次给我看。");
    if(A.issue==Issue::Review)return TEXT("我把你的意思记在下面了。请核对，尤其是先后和方向。和你想说的一样，再确认这次复原。");
    if(A.issue==Issue::Complete)return TEXT("这份陈述已经记下。回到复原台，就可以回看那一夜。");
    if(A.issue==Issue::Speculation&&!bShowHelp)return TEXT("这是你还在考虑的可能，还是你愿意负责的判断？先挑一句你能用手记说明的话。");
    if(bShowHelp){
        if(!subject)subject=(Q.picked&1)?Grip:(Q.picked&8)?Earlier:(Q.picked&4)?Screen:Frame;
        if(subject==Grip)return ClueDepth==1?
            TEXT("把那晚双手做过的动作说一遍。先别替门锁下结论。"):
            TEXT("想象你把手搭回模型的同一位置。你的手会往哪边用力？为什么？");
        if(subject==Screen)return ClueDepth==1?
            TEXT("从窗外看进去，眼睛和你要找的人中间隔着什么？"):
            TEXT("擦痕说明它可能动过。把它动过以后的位置，和你当时的视线放在一起讲。");
        if(subject==Earlier)return ClueDepth==1?
            TEXT("你写下的有推定时段和检查时刻。比较之前，先分清这两个时间。"):
            TEXT("把报告的时间范围和你们到门口的时刻排在一起。哪个发生在先？");
        if(subject==Drop)return ClueDepth==1?
            TEXT("你走过这座馆。哪一段空间足够长？"):
            TEXT("模型换了姿态后，原来的长、宽、高各自指向哪里？");
        return ClueDepth==1?TEXT("先把自己放回那扇窗外。你现在摆的是哪一刻？"):
            TEXT("找一处牢牢固定在馆里的参照物。它与脚下、头顶的关系会变吗？");
    }
    bool more=A.followups>0;
    if(A.issue==Issue::Conflict){
        if(subject==Grip)return more?TEXT("两只把手都没动。如果换一个动作，你预期会发生什么？"):
            TEXT("你们试过把手。可你亲自试过锁吗？先说说，当时手上是怎么用力的？");
        if(subject==Screen)return more?TEXT("如果人是后来才出现的，你能拿哪份记录证明他们来过？"):
            TEXT("这一句和窗边的观察对不上。你说的是确实没人，还是没看见人？为什么？");
        if(subject==Earlier)return more?TEXT("你刚才说的那个时刻，是医生见到他的时刻吗？"):
            TEXT("你的先后顺序有一处矛盾。把推定时段和自己抵达的时刻再比一次。");
        if(subject==Drop)return TEXT("你提到了更高的一层。你在馆里走过，真的见过那层楼吗？");
        return TEXT("你说馆的朝向没变，或者只在平面上动过。这样还能同时解释两条记录吗？");
    }
    if(A.issue==Issue::New)return TEXT("为什么选这两页？先说一处你能确定的细节，再说它怎样支持眼前这座模型。");
    if(subject==Grip)return more?TEXT("你替我示范一下。手放在把手上，往哪边使力？"):
        TEXT("两只把手都没压动。按你的摆法，昨晚这个动作为什么没用？");
    if(subject==Screen)return more?TEXT("那块板、人和窗户，谁在谁前面？这会影响你看到什么？"):
        TEXT("你还没把地上的发现和窗前的经历连起来。站在当时的位置，为什么会看漏？");
    if(subject==Earlier)return more?TEXT("你们看窗时，报告里写的那件事发生了吗？如果说的是高度，解释落差来自哪里也行。"):
        TEXT("这份报告让你排除了什么可能？你可以讲时间的先后，也可以解释这座馆里的落差。");
    if(subject==Drop)return TEXT("你提到的是一段距离。它在这座馆里怎么变成落差？");
    if(subject==Frame)return more?TEXT("方向再说得具体些。跟你今天走进去时相比，昨晚哪里变了？"):
        TEXT("这一条我记下了。你摆的模型，和昨晚我们在窗外看见的馆有什么关系？");
    return TEXT("我还没听清两者的关系。选一处你亲眼确认的细节，说说它为什么支持你的判断。");
}
void FTheoryDesk::Draw(ARainHUD* Hud,const RainWalk::Walk& S,const RainWalk::Instrument& Q,
                       const URainInterview* Witness,float W,float H)const{
    if(!Active()||!S.survey||W<300||H<200)return;
    using namespace RainWalk::Inquiry;
    const Ledger::Layout L(W,H);
    float k=L.K,x=L.X,y=L.Y;
    const auto& A=Q.argument;
    const FLinearColor paper(.954f,.89f,.752f,.993f),gold(.968f,.633f,.257f,1),
        quiet(.573f,.652f,.668f,1),ink(.006f,.014f,.021f,.965f),line(.29f,.22f,.133f,.67f),
        copper(.976f,.522f,.32f,1),teal(.537f,.843f,.753f,1);
    UFont* Font=GEngine->GetMediumFont();
    auto rule=[&](float top,float left=31,float end=555){
        Hud->DrawLine(x+left*k,y+top*k,x+end*k,y+top*k,line,FMath::Max(.8f,k));
    };
    auto label=[&](const FString& msg,float left,float top,float size,FLinearColor color,float max=0.f){
        float sw=0,sh=0;
        Hud->GetTextSize(msg,sw,sh,Font,size*k);
        if(max&&sw>max*k)size*=max*k/sw;
        Hud->DrawText(msg,color,x+left*k,y+top*k,Font,size*k);
    };
    auto para=[&](FString msg,float left,float top,float width,int rows,float size,FLinearColor color,float lead=32.f){
        msg.ReplaceInline(TEXT("\n"),TEXT(" "));msg.ReplaceInline(TEXT("\r"),TEXT(""));
        for(int n=0;n<rows&&!msg.IsEmpty();n++){
            int lo=1,hi=msg.Len();float sw=0,sh=0;
            while(lo<hi){
                int mid=(lo+hi+1)/2;
                Hud->GetTextSize(msg.Left(mid),sw,sh,Font,size*k);
                if(sw<=width*k)lo=mid;else hi=mid-1;
            }
            int end=lo;
            if(end<msg.Len()){
                if(FChar::IsAlpha(msg[end])&&msg[end]<128)
                    for(int i=end;i>FMath::Max(0,end-13);i--)if(msg[i-1]==' '){end=i;break;}
                if(FString(TEXT("。，、：！？」.,?")).Contains(msg.Mid(end,1)))++end;
            }
            FString part=msg.Left(end);
            if(n==rows-1&&end<msg.Len())part=part.LeftChop(1)+TEXT("…");
            label(part,left,top+lead*n,size,color,width+11);
            msg=msg.Mid(end).TrimStart();
        }
    };
    Hud->DrawRect(FLinearColor(.001,.003,.006,.43),x-6*k,y+8*k,L.Wide+11*k,L.High+3*k);
    Hud->DrawRect(ink,x,y,L.Wide,L.High);
    Hud->DrawRect(FLinearColor(.047,.062,.067,.94),x,y,L.Wide,6*k);
    Hud->DrawRect(gold,x+31*k,y,64*k,3*k);
    const FString heading=View==Page::Testimony?FString(TEXT("证  人  笔  录")):Title(Q);
    label(heading,32,27,1.65f,paper,335);
    label(FString::Printf(TEXT("东 岛    /    第 %02d 轮"),A.turns+(View==Page::Reading||!A.turns?1:0)),386,37,1.f,gold,168);
    rule(85);
    int n=0;
    for(int i=0;i<Q.clueCount();i++)if(Q.picked&(1<<i)){
        bool quoted=Witness&&!Witness->Quote(i).IsEmpty();
        if(View==Page::Testimony){
            float t=118.f+n*247.f;
            label(FString::Printf(TEXT("%02d    %s"),i+1,Ledger::Cards[i]),31,t,1.22,gold);
            para(Ledger::Record[i],31,t+42,514,2,1.13,paper);
            label(TEXT("恋人"),31,t+118,1.03,teal);
            para(quoted?Witness->Quote(i):FString(TEXT("这一页还没和她谈过。")),96,t+115,450,3,1.12,quoted?paper:quiet);
            rule(t+218);
        }else{
            float left=31+267*n;
            label(FString::Printf(TEXT("%02d"),i+1),left,115,1.f,gold);
            label(Ledger::Cards[i],left+39,108,1.31,paper,177);
            if(quoted)Hud->DrawRect(teal,x+(left+21)*k,y+141*k,4*k,4*k);
        }
        ++n;
    }
    auto UI=FRainInput::For(Hud->GetOwningPlayerController());
    auto button=[&](FKey Key,const FString& Caption,float left,float top,float span,bool primary=false){
        float X=x+left*k,Y=y+top*k;
        bool hot=UI&&UI->Target(Key,X,Y,span*k,46*k);
        FLinearColor tint=primary?(hot?paper:gold):hot?gold:paper;
        Hud->DrawRect(primary?tint:hot?FLinearColor(.151,.109,.071,.98):FLinearColor(.024,.037,.046,.974),X,Y,span*k,46*k);
        if(!primary)Hud->DrawLine(X,Y+45*k,X+span*k,Y+45*k,hot?gold:line,k);
        float sw=0,sh=0,size=1.04;
        Hud->GetTextSize(Caption,sw,sh,Font,size*k);
        if(sw>(span-14)*k)size*=(span-14)*k/sw;
        Hud->GetTextSize(Caption,sw,sh,Font,size*k);
        Hud->DrawText(Caption,primary?ink:tint,X+(span*k-sw)*.5f,Y+(46*k-sh)*.5f,Font,size*k);
    };
    if(View==Page::Testimony){
        label(TEXT("只有她亲口说过的话会记在这里。"),31,608,1.f,quiet);
        button(EKeys::J,bResumeTyping?TEXT("J   继续书写"):TEXT("J   回到陈述"),397,632,158,true);
        return;
    }
    rule(162);
    label(TEXT("主持人"),31,186,1.05,A.issue==Issue::Conflict?copper:gold);
    if(bShowHelp)label(FString::Printf(TEXT("提示   %d / 2"),ClueDepth),449,186,.98f,quiet);
    else if(A.turns)label(TEXT("已保留笔录"),431,186,.99f,quiet);
    if(Turning(S,Q)){
        para(TEXT("等模型停稳。刚才的话还记在这里。"),31,230,514,3,1.24f,paper,35);
    }else if(View==Page::Reading){
        para(TEXT("让我听听，你是怎么把这两件事连起来的……"),31,230,514,3,1.24f,paper,35);
    }else para(Host(S,Q),31,230,514,3,1.24f,paper,35);
    FString said=Ledger::Retell(Q);
    if(!said.IsEmpty()&&!(View==Page::Writing&&bRewrite)){
        label(TEXT("已记下的判断"),31,347,.97f,teal);
        label(said,31,377,1.14f,paper,522);
    }else {
        label(Q.triptych?TEXT("待解之处"):TEXT("当晚窗前"),31,347,.97f,quiet);
        label(QuestionAt(S,Q),31,377,1.1f,paper,518);
    }
    rule(417);
    bool writing=View==Page::Writing,waiting=View==Page::Reading;
    bool review=A.issue==Issue::Review||A.issue==Issue::Complete;
    label(writing?(bRewrite?TEXT("重新陈述"):TEXT("塔   /   我的理由")):TEXT("塔"),31,431,1.02,gold);
    if(!writing&&!waiting&&!Draft.IsEmpty()){
        label(TEXT("草稿已存"),444,431,.98f,teal);
        para(Draft,31,472,510,4,1.11,paper,30);
    }else if(!writing){
        bool empty=PrevLine.IsEmpty()&&!waiting;
        para(empty?FString(TEXT("先说说选它的理由。两份手记可以分开解释。")):waiting?Words:PrevLine,31,472,510,4,1.11,empty?quiet:paper,30);
    }
    rule(615);
    if(waiting){
        button(EKeys::SpaceBar,TEXT("Space   先核对原句"),31,633,235);
        button(EKeys::Escape,TEXT("Esc   暂存并返回模型"),278,633,277);
        return;
    }
    float bar=-x/k*.5f-315;
    if(Q.triptych){
        // Same evidence shortcuts as the model, also reachable with a click
        // while the text box owns keyboard focus. Keep the cutaway unobscured.
        const FKey digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
        Hud->DrawRect(FLinearColor(.005,.012,.015,.91),x+(bar-13)*k,y,656*k,153*k);
        label(writing?TEXT("Ctrl 1–8    换手记   ·   每组单独暂存"):TEXT("1–8    换手记   ·   每组单独暂存"),bar,10,1.f,quiet,435);
        label(FString::Printf(TEXT("模型    %03d°"),Q.dial(S)*90),bar+508,10,1.f,gold,118);
        for(int i=0;i<RainWalk::Instrument::Clues;i++){
            const float left=bar+159.f*(i%4),top=41.f+51.f*(i/4);
            if(S.seen&(1<<i)){
                const FString caption=FString::Printf(TEXT("%d   %s"),i+1,Ledger::Cards[i]);
                button(digits[i],caption,left,top,153,(Q.picked&(1<<i))!=0);
            }else label(FString::Printf(TEXT("%d   未记录"),i+1),left+29,top+10,.98f,quiet,118);
        }
    }
    Hud->DrawRect(FLinearColor(.005,.012,.015,.94),x+(bar-13)*k,y+620*k,656*k,69*k);
    button(EKeys::Left,writing?TEXT("Ctrl Q  左转"):TEXT("←   左转"),bar,631,114);
    button(EKeys::Right,writing?TEXT("Ctrl R  右转"):TEXT("→   右转"),bar+122,631,114);
    if(S.seen&4)button(EKeys::SpaceBar,Q.window?TEXT("回到全景"):TEXT("窗外视角"),bar+244,631,118);
    button(EKeys::N,TEXT("翻手记"),bar+370,631,95);
    button(EKeys::M,TEXT("Esc   回模型"),bar+473,631,157);
    if(writing){
        int count=Edit?Edit->GetText().ToString().Len():0;
        bool excess=count>340;
        label(excess?TEXT("超过 340 字，请分两次说"):FString::Printf(TEXT("Shift Enter  换行     %d / 340"),count),286,431,.94f,excess?copper:quiet,266);
        button(EKeys::Tab,TEXT("Tab  暂存"),31,633,107);
        button(EKeys::J,TEXT("Ctrl J  证词"),146,633,122);
        if(review)label(A.issue==Issue::Complete?TEXT("已确认"):TEXT("待核对"),306,645,.99,quiet);
        else button(EKeys::G,TEXT("Ctrl G  提示"),276,633,126);
        button(EKeys::Enter,Turning(S,Q)?TEXT("等待停稳"):TEXT("Enter  提交"),410,633,145,!excess&&!Turning(S,Q));
    }else if(review){
        button(EKeys::J,TEXT("J  证词"),31,633,94);
        button(EKeys::T,TEXT("T  补充"),133,633,100);
        button(EKeys::R,TEXT("R  重写"),241,633,100);
        if(A.issue==Issue::Complete)button(EKeys::M,TEXT("返回复原台"),349,633,206,true);
        else button(EKeys::E,Turning(S,Q)?TEXT("等待停稳"):Q.triptych&&Q.stage<2?TEXT("E  确认，下一题"):TEXT("E  确认复原"),349,633,206,!Turning(S,Q));
    }else{
        button(EKeys::J,TEXT("J   证词"),31,633,99);
        button(EKeys::G,TEXT("G   提示"),138,633,99);
        if(A.turns)button(EKeys::R,TEXT("R   重写"),245,633,99);
        button(EKeys::T,!Draft.IsEmpty()?TEXT("T   继续书写"):A.turns?TEXT("T   接着说"):TEXT("T / Enter    陈述理由"),A.turns?352:245,633,A.turns?203:310,true);
    }
}

#if !UE_BUILD_SHIPPING
bool FTheoryDesk::SimulateText(const FString& Value,bool Commit,const RainWalk::Instrument& Q){
    if(!bSim||View!=Page::Writing||!Edit)return false;
    Edit->SetText(FText::FromString(Value));
    if(Commit){
        FString Message=Edit->GetText().ToString();
        ClearEditor(nullptr);
        Speak(Message,Q);
    }
    return true;
}
#endif
