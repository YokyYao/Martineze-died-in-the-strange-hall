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
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace Ledger {
using namespace RainWalk::Inquiry;
const TCHAR* Cards[]={TEXT("大门把手"),TEXT("门厅表盘"),TEXT("书房地板"),TEXT("检查报告"),TEXT("航行记录")};
const TCHAR* Record[]={
    TEXT("把手在门的正中。那晚两人一起试过，左右两边都压不动。"),
    TEXT("八只表盘并排，只有第四只还在走。"),
    TEXT("板的四边留有擦痕。昨夜站在窗外，屋里没看见人。"),
    TEXT("推定时间在晚九点四十五至十一点之间。报告写着高处坠落。"),
    TEXT("几班船都在中心岛换乘。船票只写下了航程。")};
struct Layout {
    float W,H,K,X,Y,Wide,High;
    Layout(float Width,float Height):W(Width),H(Height){
        K=FMath::Min(W/1440.f,H/810.f);
        X=W-637*K;Y=(H-700*K)*.5f;Wide=586*K;High=700*K;
    }
};
FString Retell(int pair,unsigned bits){
    TArray<FString> rows;
    if(bits&Frame)rows.Add(TEXT("馆内上下对调"));
    if(bits&Screen)rows.Add(TEXT("板材遮住了人"));
    if(pair&1){if(bits&Grip)rows.Add(TEXT("把手要反向用力"));}
    else if(bits&Earlier)rows.Add(TEXT("事发在夜访之前"));
    else if(bits&Drop)rows.Add(TEXT("通道给出了落差"));
    return FString::Join(rows,TEXT("  ·  "));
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
    if(Selection>0&&Selection<32)Saved[Selection]={Draft,PrevLine,bRewrite};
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
    if(Q.prepared(S)!=RainWalk::Instrument::Check::Explain){
        Q.feedback=Q.prepared(S);Q.soundTick=true;return;
    }
    if(Active())Exit(PC);
    if(Selection!=Q.picked){Last={};}
    const auto& Record=Saved[Q.picked];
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
    Object->SetNumberField(TEXT("focus"),bRewrite?0:Q.argument.focus);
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
            const auto Local=RainWalk::Inquiry::Meaning::interpret(TCHAR_TO_UTF8(*Words),bRewrite?0:Q.argument.focus);
            const unsigned SoftOnly=(Local.plausible&~Local.certain)&RainWalk::Inquiry::Exchange::need(Q.picked);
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
    for(const auto& Digit:{EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five}){
        if(Hit(Digit)&&(S.seen&(1<<i))){
            Exit(PC);Q.mark(S,i);
            if(Q.prepared(S)==RainWalk::Instrument::Check::Explain)Open(PC,S,Q);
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
        Q.submitCase(S);S.paperSound=true;Exit(PC);return;
    }
    if(Hit(EKeys::T)||Hit(EKeys::Enter)||(Hit(EKeys::E)&&Q.argument.issue!=State::Complete))
        Type(PC);
    else if(Hit(EKeys::R)&&Q.argument.turns)Type(PC,true);
}

FString FTheoryDesk::Host(const RainWalk::Instrument& Q)const{
    using namespace RainWalk::Inquiry;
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
    label(View==Page::Testimony?TEXT("证  人  笔  录"):TEXT("复  原  陈  述"),32,27,1.65f,paper);
    label(FString::Printf(TEXT("东 岛    /    第 %02d 轮"),A.turns+(View==Page::Reading||!A.turns?1:0)),386,37,1.f,gold,168);
    rule(85);
    int n=0;
    for(int i=0;i<5;i++)if(Q.picked&(1<<i)){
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
        para(TEXT("等板子落稳，再从窗外看一眼。刚才的话还记在这里。"),31,230,514,3,1.24f,paper,35);
    }else if(View==Page::Reading){
        para(TEXT("让我听听，你是怎么把这两件事连起来的……"),31,230,514,3,1.24f,paper,35);
    }else para(Host(Q),31,230,514,3,1.24f,paper,35);
    FString said=Ledger::Retell(Q.picked,A.known);
    if(!said.IsEmpty()&&!(View==Page::Writing&&bRewrite)){
        label(TEXT("已记下的判断"),31,347,.97f,teal);
        label(said,31,377,1.14f,paper,522);
    }else {
        label(TEXT("当晚窗前"),31,347,.97f,quiet);
        label(TEXT("我们明明看过那间屋子，却没有看见人。"),31,377,1.1f,paper,518);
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
        else button(EKeys::E,Turning(S,Q)?TEXT("等待停稳"):TEXT("E  确认复原"),349,633,206,!Turning(S,Q));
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
