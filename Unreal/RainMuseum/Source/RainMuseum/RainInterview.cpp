#include "RainInterview.h"
#include "StoryThreads.h"
#include "RainPlayer.h"
#include "RainInput.h"
#include "RainWitness.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/UserInterfaceSettings.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "EastActor.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Base64.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#include "Serialization/Archive.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundWaveProcedural.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Styling/CoreStyle.h"

namespace EastInterview {
#include "IslandLines.inl"
#include "Articulation.inl"
static_assert(UE_ARRAY_COUNT(IslandArticulation::Records)==UE_ARRAY_COUNT(Takes));
float Ease(float P){P=FMath::Clamp(P,0.f,1.f);return P*P*(3.f-2.f*P);}
}
using namespace EastInterview;
#include "RainRecall.inl"

void URainInterview::Load(ARainPlayer* Pawn,ARainWitness* Visitor,bool Quiet){
    Player=Pawn;Actor=Visitor;bMuted=Quiet;
    if(!Quiet)for(int i=0;i<int(UE_ARRAY_COUNT(Takes));i++){
        FString Path=FString::Printf(TEXT("/Game/Archive/Sound/%s.%s"),Takes[i].Tag,Takes[i].Tag);
        if(auto Sound=LoadObject<USoundBase>(nullptr,*Path))Cues.Add(i,Sound);
    }
}
int URainInterview::Option(int i)const{
    return RainWalk::Conversation::next(i,SceneSeen,Answered,RecentGesture);
}
void URainInterview::Controls(bool FreeCursor){
    if(bSimulated||!IsValid(Player))return;
    if(Player->Interface)
        Player->Interface->Mode(Cast<APlayerController>(Player->GetController()),FreeCursor,Edit,true);
}
void URainInterview::Enter(int seen,bool bSim){
    if(!IsValid(Actor)||!Actor->Ready()||Listening())return;
    SceneSeen=seen&((1<<ExhibitCount)-1);bSimulated=bSim;RecentGesture=Actor->RecentGesture;
    Time=0;Hover=-1;Choice=RainWalk::Conversation::unasked(Answered);Guard=.04f;Line=-1;
    Subject=SubjectChoice=0;LastSubjectReply.Reset();
    bUnavailable=false;bExhibits=bHistory=false;State=EBeat::Choose;Buttons.Reset();
    Controls(true);
}
void URainInterview::DropEditor(){
    if(Overlay&&GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
    Edit.Reset();Overlay.Reset();bCancel=false;bCommit=false;
}
void URainInterview::EndTake(){
    ++Turn;
    bHaveText=false;Link=Exhibit=0;PendingMenu=-1;NextMemory.Reset();TextZh.Reset();TextEn.Reset();
    PendingReplies.Reset();HeardFirst.Reset();bRehearsal=false;
    BufferedWave.Empty();BufferedZh.Reset();BufferedEn.Reset();bNoReply=false;
    if(IsValid(Actor)&&Actor->Voice)Actor->Voice->Stop();
    Speech=nullptr;AudioEnvelope.Reset();SpeechMotion.Reset();Line=-1;Time=0;
    Hover=-1;Buttons.Reset();Guard=.16f;
}
void URainInterview::Leave(){
    DropEditor();EndTake();
    bHistory=bExhibits=false;Subject=SubjectChoice=0;LastSubjectReply.Reset();
    if(Listening())Controls(false);
    State=EBeat::Outside;
}
void URainInterview::OpenEditor(){
    if(!GEngine||!GEngine->GameViewport||!FSlateApplication::IsInitialized()||Overlay)return;
    bCancel=bCommit=false;CommitText.Empty();State=EBeat::Type;
    const TWeakObjectPtr<URainInterview> Weak(this);
    FVector2D Size(1280,720);GEngine->GameViewport->GetViewportSize(Size);
    const float Dpi=FMath::Max(.1f,GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(FIntPoint(int32(Size.X),int32(Size.Y))));
    float MarginY=FMath::Clamp(float(Size.Y)*.078f,25.f,98.f)/Dpi;
    Overlay=SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(0,0,0,MarginY))
    [
        SNew(SBox).WidthOverride(FMath::Clamp(float(Size.X)*.54f,270.f,846.f)/Dpi)
        [
            SAssignNew(Edit,SEditableTextBox)
              .HintText(FText::FromString(Subject?FString::Printf(TEXT("关于「%s」，我想问……"),Leaves[Subject-1]):FString(TEXT("我想问你……"))))
              .Font(FCoreStyle::GetDefaultFontStyle("Regular",FMath::Clamp(FMath::RoundToInt(Size.Y/(54.*Dpi)),14,28)))
              .Padding(FMargin(18.f,10.f)).AllowContextMenu(false).ClearKeyboardFocusOnCommit(false)
              .ForegroundColor(FLinearColor(.986f,.94f,.831f))
              .FocusedForegroundColor(FLinearColor(.986f,.94f,.831f))
              .BackgroundColor(FLinearColor(.012f,.022f,.028f,.37f))
              .OnKeyDownHandler_Lambda([Weak](const FGeometry&,const FKeyEvent& Ev){
                if(Weak.IsValid()&&Ev.GetKey()==EKeys::Escape){
                    Weak->bCancel=true;return FReply::Handled();
                }
                return FReply::Unhandled();
              })
              .OnTextCommitted_Lambda([Weak](const FText& Text,ETextCommit::Type Why){
                if(Weak.IsValid()&&Weak->State==EBeat::Type&&Why==ETextCommit::OnEnter)
                    Weak->CommitEditor(Text);
              })
        ]
    ];
    GEngine->GameViewport->AddViewportWidgetContent(Overlay.ToSharedRef(),71);
    Controls(true);
    // A headless screenshot run has no native input-method window.
    if(!bSimulated||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
        FSlateApplication::Get().SetKeyboardFocus(Edit,EFocusCause::SetDirectly);
}
void URainInterview::CommitEditor(const FText& Text){
    CommitText=Text.ToString().TrimStartAndEnd().Left(188);
    bCommit=true;
}
#if !UE_BUILD_SHIPPING
bool URainInterview::TypeForCapture(const FString& Value,bool Submit){
    if(!bCapture||!bSimulated||State!=EBeat::Type||!Edit.IsValid())return false;
    Edit->SetText(FText::FromString(Value));
    if(Submit)CommitEditor(Edit->GetText());
    return true;
}
#endif
void URainInterview::StartClip(USoundBase* Clip,float Gain){
    if(!IsValid(Actor)||!Actor->Voice||bMuted)return;
    auto Source=Actor->Voice.Get();
    Source->Stop();
    if(!Clip)return;
    Source->SetSound(Clip);Source->SetVolumeMultiplier(Gain*(Player?Player->DialogueGain():1.f));
    Source->Play();
}
void URainInterview::PlayLine(int Index){
    const auto& W=Takes[Index];
    Line=Index;Time=0;Length=W.Length;
    Chinese=W.Zh;English=W.En;
    Phrases.measure(Length,FCStringAnsi::Strlen(W.Envelope),[&W](int i){
        char c=W.Envelope[i];return float(c>='a'?10+c-'a':c-'0')/15.f;
    });
    State=RainWalk::Conversation::question(Index)?EBeat::Question:EBeat::Reply;
    if(State==EBeat::Question)Question=Chinese;
    if(!bMuted)StartClip(Cues.FindRef(Index).Get(),State==EBeat::Question?.716f:.917f);
}
void URainInterview::MenuAction(int Pick){
    if(State!=EBeat::Choose)return;
    if(Pick>6)return;
    if(Pick==5||Pick==6){ShowRecords(Pick==6);return;}
    if(Pick<0||Pick==4){Leave();return;}
    if(Pick==3){OpenEditor();return;}
    ReturnToTopics();Choice=Pick;
    const auto& Opener=RainWalk::Conversation::Openers[Pick];
    CueExchange(UTF8_TO_TCHAR(Opener.ask),UTF8_TO_TCHAR(Opener.first),UTF8_TO_TCHAR(Opener.second),
                Option(Pick),RainWalk::Conversation::asked(Answered,Pick));
}
void URainInterview::FreeQuestion(const FString& text,int Show){
    if(Show<0||Show>ExhibitCount||(Show&&!(SceneSeen&(1<<(Show-1)))))return;
    if(text.IsEmpty()){State=EBeat::Choose;return;}
    PendingReplies.Reset();HeardFirst.Reset();bRehearsal=false;PendingMenu=-1;
    Question=text.Left(188);bUnavailable=false;bHaveText=false;WaitingForVoice=0;
    Link=0;Exhibit=Show;NextMemory.Reset();TextZh.Reset();TextEn.Reset();
    State=EBeat::Thinking;Time=0;Length=0;Line=-1;LivePose=-1;
    const int Active=++Turn;
    BufferedWave.Empty();BufferedZh.Reset();BufferedEn.Reset();bNoReply=false;OwnLength=0;
    // The question is read in Tower's voice. Only the original user wording
    // goes to the witness, so translations never affect intent or case state.
    // Cached questions can be heard immediately, including when offline.
    auto clean=[](FString Line){
        Line.TrimStartAndEndInline();
        Line.ReplaceInline(TEXT("，"),TEXT(""));
        Line.ReplaceInline(TEXT(" "),TEXT(""));
        while(!Line.IsEmpty()&&FString(TEXT("。？?!！.")).Contains(Line.Right(1)))Line.LeftChopInline(1);
        return Line.ToLower();
    };
    FString ordinary=clean(Question);
    for(const auto& Cue:Questions)if(ordinary==clean(Cue.Zh)||ordinary==clean(Cue.En)){
        if(Cached(Cue.Zh,Cue.En,Cue.File,true)){AskWitness(Active);return;}
        break;
    }
    auto Text=MakeShared<FJsonObject>();
    Text->SetNumberField(TEXT("id"),2);
    Text->SetStringField(TEXT("question"),Question);
    auto ReadQuestion=[this,Active,Weak=TWeakObjectPtr<URainInterview>(this)](const FEastReply& R){
        if(!Weak.IsValid())return;
        if(Turn!=Active||State!=EBeat::Thinking)return;
        if(!R.OK()){LocalFallback();return;}
        TSharedPtr<FJsonObject> Reading;
        FString Zh,En,Encoded;TArray<uint8> PCM;
        if(R.OK()&&R.Bytes.Num()<=1400000&&
           FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(R.Text()),Reading)&&Reading.IsValid()&&
           Reading->TryGetStringField(TEXT("zh"),Zh)&&Reading->TryGetStringField(TEXT("en"),En)&&
           Reading->TryGetStringField(TEXT("wav"),Encoded)&&!Zh.IsEmpty()&&Zh.Len()<=188&&!En.IsEmpty()&&En.Len()<=240&&
           FBase64::Decode(Encoded,PCM)){
            Receive(Zh,En,PCM,true);
        }
        // A missing reading should not prevent a valid interview from continuing.
        AskWitness(Active);
    };
    if(!Player->LocalActor->Request(TEXT("/question"),Text,39.f,ReadQuestion))LocalFallback();
}
void URainInterview::AskWitness(int Active){
    if(Turn!=Active||!Waiting())return;
    auto J=MakeShared<FJsonObject>();
    J->SetNumberField(TEXT("id"),1);J->SetNumberField(TEXT("chapter"),1);
    J->SetNumberField(TEXT("observed"),SceneSeen);
    J->SetNumberField(TEXT("gesture"),RecentGesture);
    J->SetStringField(TEXT("question"),Question);J->SetStringField(TEXT("scene"),TEXT("archive"));
    TArray<TSharedPtr<FJsonValue>> Found,Log;
    if(SceneSeen&8)Found.Add(MakeShared<FJsonValueString>(TEXT("1.3")));
    J->SetArrayField(TEXT("found"),Found);
    J->SetNumberField(TEXT("exhibit"),Exhibit);
    J->SetNumberField(TEXT("subject"),Subject);
    TArray<TSharedPtr<FJsonValue>> Stamps;
    for(const auto& Key:Heard)Stamps.Add(MakeShared<FJsonValueString>(Key));
    J->SetArrayField(TEXT("heard"),Stamps);
    for(int h=FMath::Max(0,History.Num()-HistoryLimit);h<History.Num();h++){
        const auto& Item=History[h];
        TArray<TSharedPtr<FJsonValue>> Pair={MakeShared<FJsonValueString>(Item.Key),MakeShared<FJsonValueString>(Item.Value)};
        Log.Add(MakeShared<FJsonValueArray>(Pair));
    }
    J->SetArrayField(TEXT("history"),Log);
    auto AnswerText=[this,Active,Weak=TWeakObjectPtr<URainInterview>(this)](const FEastReply& R){
        if(!Weak.IsValid())return;
        if(Turn!=Active||!Waiting())return;
        TSharedPtr<FJsonObject> Answer;
        FString Zh,En;
        if(!R.OK()||R.Bytes.Num()>15000||
           !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(R.Text()),Answer)||
           !Answer.IsValid()||!Answer->TryGetStringField(TEXT("reply"),Zh)||!Answer->TryGetStringField(TEXT("en"),En)||
           Zh.IsEmpty()||Zh.Len()>185||En.IsEmpty()||En.Len()>800){AnswerFailed();return;}
#if !UE_BUILD_SHIPPING
        if(bCapture){
            FString Mode;
            if(Answer->TryGetStringField(TEXT("mode"),Mode)){
                const TCHAR* Kind=Mode==TEXT("memory")?TEXT("memory"):Mode==TEXT("local")?TEXT("local"):TEXT("record");
                UE_LOG(LogTemp,Display,TEXT("RAIN_DIALOGUE_SOURCE %s"),Kind);
            }
        }
#endif
        FString Topic;
        if(Answer->TryGetStringField(TEXT("intent"),Topic)){
            if(Topic==TEXT("rail")||Topic==TEXT("gloves"))LivePose=47;
            else if(Topic==TEXT("compass")||Topic==TEXT("house"))LivePose=45;
            else if(Topic==TEXT("pacing"))LivePose=49;
            else if(Topic==TEXT("familiar")||Topic==TEXT("reflection"))LivePose=51;
            else if(Topic==TEXT("past"))LivePose=23;
            else if(Topic==TEXT("wish"))LivePose=52;
            else if(Topic==TEXT("company")||Topic==TEXT("greet"))LivePose=53;
            else if(Topic==TEXT("player"))LivePose=25;
            else if(Topic==TEXT("together")||Topic==TEXT("time"))LivePose=9;
            else if(Topic==TEXT("door"))LivePose=7;
            else if(Topic==TEXT("missing")||Topic==TEXT("fear")||Topic==TEXT("storm"))LivePose=21;
            else if(Topic==TEXT("name")||Topic==TEXT("unknown"))LivePose=55;
            else if(Topic==TEXT("floor")||Topic==TEXT("attire"))LivePose=31;
            else if(Topic==TEXT("safe")||Topic==TEXT("report"))LivePose=39;
            else LivePose=13;
        }
        FString Key,Source;
        Answer->TryGetStringField(TEXT("mode"),Source);
        if(Source==TEXT("memory")){
            if(Answer->TryGetStringField(TEXT("token"),Key)&&Key.Len()<=48)ResolveRecall(Key,Zh,En);
            // Old local workers may still know five exhibits or an earlier
            // timeline. Never speak or quote an unmatched testimony.
            if(NextMemory.IsEmpty()||(Exhibit&&Link!=Exhibit)){AnswerFailed();return;}
            if(LivePose==13)LivePose=PerformanceOf(Key);
        }else if(Exhibit||(Source!=TEXT("local")&&Source!=TEXT("record"))){
            AnswerFailed();return;
        }
        TextZh=Zh;TextEn=En;bHaveText=true;WaitingForVoice=0;
        if(!NextMemory.IsEmpty())for(const auto& Beat:Replies)if(Key==Beat.Id&&Cached(Zh,En,Beat.File))return;
        ListenForAnswer(Zh,En);
    };
    if(!Player->LocalActor->Request(TEXT("/talk"),J,39.f,AnswerText)&&Waiting())AnswerFailed();
}
void URainInterview::ListenForAnswer(const FString& Zh,const FString& En){
    auto J=MakeShared<FJsonObject>();J->SetStringField(TEXT("en"),En);J->SetNumberField(TEXT("id"),1);
    J->SetNumberField(TEXT("pose"),LivePose);
    int Active=Turn;
    auto AnswerVoice=[this,Active,Zh,En,Weak=TWeakObjectPtr<URainInterview>(this)](const FEastReply& R){
        if(!Weak.IsValid())return;
        if(Active!=Turn||!Waiting())return;
        if(!R.OK()||R.Bytes.Num()>4*1024*1024){AnswerFailed();return;}
        if(State==EBeat::OwnLine){
            // A quick answer must not interrupt the player's question.
            BufferedZh=Zh;BufferedEn=En;BufferedWave=R.Bytes;
            if(BufferedWave.IsEmpty())AnswerFailed();
        }else if(!Receive(Zh,En,R.Bytes))AnswerFailed();
    };
    if(!Player->LocalActor->Request(TEXT("/voice"),J,24.f,AnswerVoice)&&Waiting())AnswerFailed();
}
void URainInterview::AnswerFailed(){
    if(State==EBeat::OwnLine){bNoReply=true;return;}
    if(State==EBeat::Thinking){if(bHaveText)Written(TextZh,TextEn);else LocalFallback();}
}
void URainInterview::FinishOwnLine(){
    State=EBeat::Thinking;Time=0;Length=0;
    if(NextCue())return;
    if(bNoReply){AnswerFailed();return;}
    if(BufferedWave.IsEmpty())return;
    bool ok=Receive(BufferedZh,BufferedEn,BufferedWave);
    BufferedWave.Empty();BufferedZh.Reset();BufferedEn.Reset();
    if(!ok)AnswerFailed();
}
bool URainInterview::Receive(const FString& Zh,const FString& En,const TArray<uint8>& Wave,bool Tower){
    const int Size=Wave.Num();const uint8* p=Wave.GetData();
    auto eq=[&](int off,const char* s){return FMemory::Memcmp(p+off,s,4)==0;};
    auto word=[&](int off)->int{return int(p[off])+(int(p[off+1])<<8);};
    if(Size<44||Size>4*1024*1024||!eq(0,"RIFF")||!eq(8,"WAVE"))return false;
    int offset=0,n=0,keys=0,motion=0;
    bool mono=false;
    for(int i=12;i<=Size-8;){
        int64 bytes=word(i+4)+65536LL*word(i+6);
        if(bytes>Size-i-8)break;
        if(eq(i,"fmt ")&&bytes>=16)mono=word(i+8)==1&&word(i+10)==1&&word(i+12)==24000&&word(i+14)==0&&word(i+22)==16;
        if(eq(i,"data")&&!offset){offset=i+8;n=int(bytes);}
        if(eq(i,"VSME")&&bytes>=4&&bytes<=32000&&bytes%4==0){motion=i+8;keys=int(bytes)/4;}
        i+=int(bytes+8+(bytes&1));
    }
    if(!mono||n<2600||n%2||!offset)return false;
    AudioEnvelope.Reset();
    SpeechMotion.Reset();
    if(motion&&keys==n/800+2){
        SpeechMotion.Append(p+motion,4*keys);
        UE_LOG(LogTemp,Display,TEXT("RAIN_LIPS 60 Hz · %d articulations"),keys);
    }
    float peak=2000;
    for(int first=offset;first<offset+n;first+=1600){
        double run=0;const int end=FMath::Min(first+1600,offset+n);
        for(int j=first;j<end;j+=2){double amp=int16(word(j));run+=amp*amp;}
        float v=FMath::Sqrt(run*2/(end-first));
        peak=FMath::Max(v,peak);AudioEnvelope.Add(v);
    }
    for(auto& v:AudioEnvelope)v=FMath::Sqrt(FMath::Clamp((v-114.f)/(peak*.67f),0.f,1.f));
    Chinese=Zh;English=En;Time=0;Length=float(n)/48000.f;
    State=Tower?EBeat::OwnLine:EBeat::Answer;Line=-1;
    Phrases.measure(Length,AudioEnvelope.Num(),[this](int i){return AudioEnvelope[i];});
    if(Tower)OwnLength=Length;
#if !UE_BUILD_SHIPPING
    if(bCapture&&bSimulated)CapturePCM=Wave;
#endif
    if(!bMuted){
        Speech=NewObject<USoundWaveProcedural>(this);
        Speech->SetSampleRate(24000);Speech->NumChannels=1;Speech->Duration=Length;
        Speech->SoundGroup=SOUNDGROUP_Voice;Speech->bLooping=false;
        Speech->QueueAudio(p+offset,n);
        StartClip(Speech,Tower?.716f:.887f);
    }
    if(Tower){UE_LOG(LogTemp,Display,TEXT("RAIN_LOCAL_QUESTION bilingual %d · TTS %.3fs"),Zh.Len(),Length);}
    else{UE_LOG(LogTemp,Display,TEXT("RAIN_LOCAL_REPLY bilingual %d · TTS %.3fs / %d mouth samples"),Zh.Len(),Length,AudioEnvelope.Num());}
    return true;
}
void URainInterview::LocalFallback(){
    bUnavailable=true;
    if(OfflineBeat())return;
    // Recorded answers for the most common follow-ups. Never introduce locked evidence.
    auto has=[this](std::initializer_list<const TCHAR*> items){
        for(auto s:items)if(Question.Contains(s))return true;
        return false;
    };
    int k=has({TEXT("铜环"),TEXT("摸什么"),TEXT("扶手"),TEXT("brass"),TEXT("handrail")})?47:
          has({TEXT("罗盘"),TEXT("指北"),TEXT("compass")})?45:
          has({TEXT("走来走去"),TEXT("来回走"),TEXT("pacing")})?49:
          has({TEXT("发呆"),TEXT("托腮"),TEXT("下巴"),TEXT("chin")})?51:
          has({TEXT("刚才在干什么"),TEXT("你在做什么"),TEXT("你在看什么"),TEXT("were you doing")})?45+RecentGesture*2:
          (SceneSeen&16)&&has({TEXT("船舱"),TEXT("同船"),TEXT("同行"),TEXT("who else")})?37:
          (SceneSeen&16)&&has({TEXT("甲板"),TEXT("上船"),TEXT("船上"),TEXT("boat")})?35:
          (SceneSeen&4)&&has({TEXT("回去"),TEXT("折返"),TEXT("go back")})?33:
          (SceneSeen&4)&&has({TEXT("窗"),TEXT("看清"),TEXT("手电"),TEXT("window")})?31:
          (Answered&RainWalk::Conversation::flag(4))&&has({TEXT("男孩"),TEXT("哪里像"),TEXT("哪里像我"),TEXT("boy")})?25:
          (Answered&RainWalk::Conversation::flag(24))&&has({TEXT("告诉他"),TEXT("对他说"),TEXT("say to him")})?27:
          (SceneSeen&8)&&has({TEXT("几点"),TEXT("时间"),TEXT("一起"),TEXT("时候"),TEXT("time")})?9:
          has({TEXT("眼熟"),TEXT("记得我"),TEXT("见过"),TEXT("认识"),TEXT("熟悉"),TEXT("before"),TEXT("know me"),TEXT("remember me")})?5:
          has({TEXT("门"),TEXT("door")})?((SceneSeen&1)?7:1):
          has({TEXT("过去"),TEXT("以前")})?5:
          has({TEXT("画"),TEXT("房子"),TEXT("喜欢"),TEXT("爱好"),TEXT("draw"),TEXT("house")})?3:
          has({TEXT("名字"),TEXT("记得"),TEXT("记忆"),TEXT("name")})?15:
          has({TEXT("听"),TEXT("你好"),TEXT("hello")})?18:
          (LastSpoken==14?12:14);
    PlayLine(k);LastSpoken=k;
    UE_LOG(LogTemp,Display,TEXT("RAIN_LOCAL_RECORDED %d"),k);
}
const FIslandLine& URainInterview::Take(int Index){
    check(Index>=0&&Index<int(UE_ARRAY_COUNT(Takes)));
    return Takes[Index];
}
FRainArticulation URainInterview::SpokenLevel(int Index,float Seconds){
    const auto& record=Take(Index);
    if(Seconds<0||Seconds>=record.Length)return 0;
    const auto& face=IslandArticulation::Records[Index];
    if(face.Data)return FRainArticulation::At(face.Data,face.Keys,Seconds);
    const char* str=record.Envelope;
    int length=FCStringAnsi::Strlen(str);
    float sample=FMath::Max(0.f,Seconds-.025f)*30.f;
    auto value=[str,length](int i){
        if(i<0||i>=length)return 0.f;
        char c=str[i];return (c>='a'?c-'a'+10:c-'0')/15.f;
    };
    int i=int(sample);
    return .891f*FMath::Lerp(value(i),value(i+1),sample-i);
}
FRainArticulation URainInterview::Mouth()const{
    if(Time>Length)return 0;
    if(State==EBeat::Reply&&Line>=0)return SpokenLevel(Line,Time);
    if(State==EBeat::Answer&&!SpeechMotion.IsEmpty())return FRainArticulation::At(SpeechMotion.GetData(),SpeechMotion.Num()/4,Time);
    float sample=FMath::Max(0.f,Time-.025f)*30.f;
    int i=int(sample);
    auto at=[this](int k)->float{
        if(State==EBeat::Answer)return AudioEnvelope.IsValidIndex(k)?AudioEnvelope[k]:0.f;
        return 0.f;
    };
    return .891f*FMath::Lerp(at(i),at(i+1),sample-i);
}

int URainInterview::Performance()const{
    if(SpeakingAsTower())return -3;
    if(State==EBeat::Thinking)return -2;
    if(State==EBeat::Answer)return LivePose;
    return Line;
}
void URainInterview::Advance(float dt){
    // A question draws the eye from the choices to the witness. Come closer
    // on the answer, then leave room for the next set of choices before it appears.
    bool responding=State==EBeat::Reply||State==EBeat::Answer;
    float goal=responding?(Time<Length-.105f||!PendingReplies.IsEmpty()?1.f:0.f):SpeakingAsTower()?.53f:State==EBeat::Thinking?.46f:0.f;
    float step=1.f-FMath::Exp(-dt*(goal<LensLead?7.9f:3.66f));
    LensLead+=(goal-LensLead)*step;
    Framing+=(LensLead-Framing)*step;
    Blend=FMath::Clamp(Blend+dt*(Listening()?1.65f:-2.19f),0.f,1.f);
    if(!Listening())return;
    Time+=dt;Guard-=dt;
    if(State==EBeat::Type){
        if(!bSimulated)if(auto PC=Cast<APlayerController>(Player->GetController())){
            if(FRainInput::Hit(PC,EKeys::Escape)||FRainInput::Hit(PC,EKeys::RightMouseButton))bCancel=true;
            if(Edit&&!bCancel&&FRainInput::Hit(PC,EKeys::Enter))CommitEditor(Edit->GetText());
        }
        if(!bCancel&&!bCommit)return;
        if(!bCancel&&CommitText.IsEmpty()){bCommit=false;return;}
        bool Go=bCommit&&!bCancel;DropEditor();Controls(true);Guard=.17f;
        State=EBeat::Choose;
        if(Go)FreeQuestion(CommitText);
        return;
    }
    bool skip=false;
    if(!bSimulated)if(auto PC=Cast<APlayerController>(Player->GetController())){
        auto Hit=[PC](FKey k){return FRainInput::Hit(PC,k);};
        if(Hit(EKeys::Escape)||Hit(EKeys::RightMouseButton)){
            if(State!=EBeat::Choose){
                EndTake();State=EBeat::Choose;
                if(Subject&&!Heard.Contains(UTF8_TO_TCHAR(RainWalk::Conversation::Items[Subject-1].first)))ReturnToTopics();
                return;
            }
            if(InspectingNotes()){bExhibits=bHistory=false;Guard=.1f;Buttons.Reset();Hover=-1;return;}
            if(Subject){ReturnToTopics();return;}
            Leave();return;
        }
        skip=Hit(EKeys::SpaceBar)||Hit(EKeys::Enter)||Hit(EKeys::LeftMouseButton);
        if(State==EBeat::Choose&&Guard<=0){
            if(Hit(EKeys::I)){Player->LocalAI(!Player->LocalActor->Enabled());return;}
            auto Mouse=Player->Interface;
            if(Mouse&&(Mouse->Moved||Hit(EKeys::LeftMouseButton))){
                Hover=-1;
                if(Mouse->Inside)for(int k=0;k<Buttons.Num();k++)
                    if(Buttons[k].IsInside(Mouse->Point)){Hover=k;break;}
            }
            if(Hit(EKeys::Up)||Hit(EKeys::Down)||Hit(EKeys::S)||Hit(EKeys::W))Hover=-1;
            if(Hit(EKeys::J)&&!History.IsEmpty()){
                if(bHistory){bHistory=false;Buttons.Reset();Hover=-1;}else ShowRecords(true);
                return;
            }
            if(Hit(EKeys::F)&&SceneSeen){
                if(bExhibits){bExhibits=false;Buttons.Reset();Hover=-1;}else ShowRecords(false);
                return;
            }
            if(bHistory){
                if(Hit(EKeys::Up)||Hit(EKeys::MouseScrollUp))LogOffset=FMath::Clamp(LogOffset+1,0,FMath::Max(0,History.Num()-1));
                if(Hit(EKeys::Down)||Hit(EKeys::MouseScrollDown))LogOffset=FMath::Max(0,LogOffset-1);
                const int selected=History.Num()-1-LogOffset;
                if(Hit(EKeys::LeftMouseButton)&&Hover>=0){
                    int index=FMath::Max(0,selected-3)+Hover;
                    if(History.IsValidIndex(index)){LogOffset=History.Num()-1-index;PlayHistory(index,true);}
                }else if(Hit(EKeys::R)||Hit(EKeys::Enter)||Hit(EKeys::SpaceBar))PlayHistory(selected,true);
                return;
            }
            if(bExhibits){
                const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
                for(int i=0;i<ExhibitCount;i++)if(Hit(Digits[i])){Present(i+1);return;}
                int Dir=(Hit(EKeys::Down)||Hit(EKeys::S))-(Hit(EKeys::Up)||Hit(EKeys::W));
                if(Dir)for(int i=0;i<ExhibitCount;i++){
                    RecordChoice=(RecordChoice+ExhibitCount+Dir)%ExhibitCount;
                    if(SceneSeen&(1<<RecordChoice))break;
                }
                if(Hit(EKeys::LeftMouseButton)&&Hover>=0){if(Hover==ExhibitCount){bExhibits=false;Guard=.1f;}else Present(Hover+1);}
                else if(Hit(EKeys::Enter)||Hit(EKeys::SpaceBar)||Hit(EKeys::E))Present(RecordChoice+1);
                return;
            }
            if(Subject){
                if(Hit(EKeys::Up)||Hit(EKeys::W))SubjectChoice=(SubjectChoice+4)%5;
                if(Hit(EKeys::Down)||Hit(EKeys::S))SubjectChoice=(SubjectChoice+1)%5;
                if(Hit(EKeys::E))FollowUp();
                else if(Hit(EKeys::T))SubjectAction(1);
                else if(Hit(EKeys::R))SubjectAction(2);
                else if(Hit(EKeys::Enter)||Hit(EKeys::SpaceBar))SubjectAction(SubjectChoice);
                else if(Hit(EKeys::LeftMouseButton)&&Hover>=0)SubjectAction(Hover);
                return;
            }
            if(Hit(EKeys::Up)||Hit(EKeys::W))Choice=(Choice+4)%5;
            if(Hit(EKeys::Down)||Hit(EKeys::S))Choice=(Choice+1)%5;
            if(Hit(EKeys::One)||Hit(EKeys::NumPadOne))MenuAction(0);
            else if(Hit(EKeys::Two)||Hit(EKeys::NumPadTwo))MenuAction(1);
            else if(Hit(EKeys::Three)||Hit(EKeys::NumPadThree))MenuAction(2);
            else if(Hit(EKeys::T))MenuAction(3);
            else if(Hit(EKeys::E)||Hit(EKeys::Enter)||Hit(EKeys::SpaceBar))MenuAction(Choice);
            else if(Hit(EKeys::LeftMouseButton)&&Hover>=0&&(Hover<5||(Hover==5&&SceneSeen)||(Hover==6&&!History.IsEmpty())))MenuAction(Hover);
            return;
        }
    }
    if(State==EBeat::Thinking){
        if(bHaveText)WaitingForVoice+=dt;
        if(bHaveText&&(skip||WaitingForVoice>13.f)){++Turn;Written(TextZh,TextEn);}
        else if(Time>41||(skip&&Time>.33f)){++Turn;LocalFallback();}
        return;
    }
    if(State==EBeat::Choose)return;
    const bool more=!PendingReplies.IsEmpty();
    bool done=Time>Length+(SpeakingAsTower()?.163f:more?.069f:.639f);
    if(!done&&(!skip||Time<.21f))return;
    if(IsValid(Actor)&&Actor->Voice)Actor->Voice->Stop();
    Speech=nullptr;
    if(State==EBeat::OwnLine){FinishOwnLine();return;}
    if(State==EBeat::Question){
        if(Line==10){
            // Island_11 is from the later Octagon scene. Use the same on-site
            // doctor's report here as free questions and the notebook.
            Line=-1;State=EBeat::Thinking;
            if(!OfflineBeat())Written(TEXT("让我再看一眼初报。"),TEXT("Let me look at the first report again."));
        }else PlayLine(Line+1);
        return;
    }
    if(NextCue())return;
    if(!bRehearsal){
        RecordExchange();
        // A free question or an exhibit never consumes a numbered topic,
        // including a fallback that happens to use a legacy menu recording.
        if(PendingMenu>=0){
            Answered|=RainWalk::Conversation::flag(PendingMenu);
            Choice=RainWalk::Conversation::unasked(Answered,PendingMenu/2+1);
        }
    }
    EndTake();State=EBeat::Choose;
}
void URainInterview::Aim(FVector& Cam,FRotator& Gaze,float& Fov){
    if(!InConversation()||!IsValid(Actor))return;
    FVector eye=Actor->LookAt();
    FVector delta=eye-Cam;
    double dist=FMath::Max(delta.Size2D(),30.);
    float f=Ease(Blend);
    double back=FMath::Clamp(92.-dist,0.,32.);
    Cam-=delta.GetSafeNormal2D()*(f*back);
    dist=FMath::Max(40.,FVector::Dist2D(eye,Cam));
    FVector2D size(16,9);
    if(GEngine&&GEngine->GameViewport)GEngine->GameViewport->GetViewportSize(size);
    double ratio=FMath::Clamp(size.X/FMath::Max(1.,size.Y),1.2,3.2);
    double attention=Ease(Framing);
    double width=(131.-26.6*attention)*FMath::Max(1.,ratio/1.8);
    const float target=FMath::Clamp(float(FMath::RadiansToDegrees(2.*FMath::Atan2(width*.5,dist))),23.7f,86.f);
    auto head=eye-FVector(0.,0.,10.1-5.24*attention);
    FRotator look=(head-Cam).Rotation();
    look.Yaw+=FMath::RadiansToDegrees(FMath::Atan2((.141-.102*attention)*width,dist));
    look.Roll=-.27;
    Gaze=FQuat::Slerp(Gaze.Quaternion(),look.Quaternion(),f).Rotator();
    Fov=FMath::Lerp(Fov,target,f);
}
void URainInterview::Draw(ARainHUD* Hud,float W,float H){
    if(!InConversation()||W<50||H<50)return;
    const float K=Ease(Blend);
    const float sc=FMath::Clamp(FMath::Min(W/1390.f,H/771.f),.50f,3.2f);
    const FLinearColor paper(.985f,.967f,.905f,.996f*K),gold(.99f,.769f,.393f,.974f*K),dim(.688f,.737f,.733f,.941f*K);
    UFont* Font=GEngine->GetMediumFont();
    auto label=[&](const FString& s,float x,float y,float size,FLinearColor color,bool center=false,float maxWidth=0.f){
        float tw=0,th=0,mult=size*sc;
        Hud->GetTextSize(s,tw,th,Font,mult);
        if(maxWidth>0&&tw>maxWidth){mult*=maxWidth/tw;tw=maxWidth;}
        Hud->Etch(s,x,y+th*.5f,mult,color,center?.5f:0.f,maxWidth);
    };
    float height=H*.065f*K;
    Hud->DrawRect(FLinearColor(.002f,.004f,.007f,K),0,0,W,height);
    Hud->DrawRect(FLinearColor(.002f,.004f,.007f,K),0,H-height,W,height);
    if(!Listening())return;
    Buttons.Reset();
    bool picking=State==EBeat::Choose;
    // Soft shadows local to the caption and the active options; keep the room visible.
    const float bottom=H-height;
    Hud->Glyph(6,0,bottom-H*.284f,W,H*.284f,FLinearColor(.001,.004,.006,(picking?.19f:.66f)*K));
    if(picking){
        Hud->Glyph(5,W*.414f,height,W*.586f,H-2*height,FLinearColor(.002,.005,.006,.327f*K));
        Hud->Glyph(4,W*.42f,.036f*H,W*.73f,H*.943f,FLinearColor(.002,.004,.005,.218f*K));
    }
    if(picking){
        float x=W*.598f+(1-K)*W*.06f,y=H*.371f;
        float pad=sc*60;
        auto chip=[&](float X,float Y){
            bool bright=Player->Interface&&Player->Interface->Target(EKeys::I,X-13*sc,Y-10*sc,264*sc,48*sc);
            Hud->Keycap(TEXT("I"),X+8*sc,Y+11*sc,12.8f*sc,bright?gold:dim,bright);
            label(TEXT("本地 AI  ·  ")+Player->ActorStatus(),X+32*sc,Y,1.03f,bright||Player->LocalActor->Enabled()?gold:dim,false,213*sc);
        };
        auto footer=[&](FKey key,const TCHAR* msg,float X,float Y,float span){
            bool bright=Player->Interface&&Player->Interface->Target(key,X-11*sc,Y-10*sc,span+22*sc,43*sc);
            label(msg,X,Y,1.03f,bright?gold:dim,false,span);
        };
        if(bHistory){
            float left=W*.536f,span=W*.429f,start=H*.152f;
            const int selected=History.Num()-1-LogOffset,first=FMath::Max(0,selected-3);
            const int shown=FMath::Min(4,History.Num());
            Hud->Glyph(4,left-153*sc,start-151*sc,span+299*sc,(441+110*shown)*sc,FLinearColor(.001,.003,.006,.46f*K));
            label(TEXT("谈  话  回  顾"),left,start,1.54,paper);
            label(FString::Printf(TEXT("%02d    /    %02d"),selected+1,History.Num()),left+span-105*sc,start+5*sc,.98,gold);
            for(int n=0;n<shown;n++){
                int index=first+n;
                if(!History.IsValidIndex(index))continue;
                const auto& Row=History[index];
                float top=start+(65+110*n)*sc;
                bool marked=index==selected||Hover==n;
                const bool audio=PlayHistory(index,false);
                Buttons.Emplace(FVector2D(left-11*sc,top-9*sc),FVector2D(left+span,top+98*sc));
                if(marked)Hud->Glyph(7,left-24*sc,top+3*sc,13*sc,13*sc,gold);
                Hud->DrawLine(left,top-9*sc,left+span-13*sc,top-9*sc,FLinearColor(.53,.41,.24,.42*K),1.f);
                label(TEXT("塔"),left,top,.98,gold);
                if(audio)label(TEXT("R   重听"),left+span-99*sc,top,.93f,marked?gold:dim);
                label(Row.Key.Len()>32?Row.Key.Left(31)+TEXT("…"):Row.Key,left+53*sc,top,1.00f,dim,false,span-(audio?165:67)*sc);
                label(TEXT("恋人"),left,top+31*sc,.95,gold);
                int cut=Row.Value.Len();
                if(cut>30){
                    cut=FMath::Min(cut-3,26);
                    for(int i=cut;i>=14;--i)if(FString(TEXT("，。？！、…")).Contains(Row.Value.Mid(i-1,1))){cut=i;break;}
                }
                label(Row.Value.Left(cut),left+53*sc,top+30*sc,1.10f,paper,false,span-67*sc);
                if(Row.Value.Len()>cut)label(Row.Value.Mid(cut),left+53*sc,top+58*sc,1.1f,paper,false,span-67*sc);
            }
            float lower=start+(69+110*shown)*sc;
            label(TEXT("↑ ↓    翻看    ·    点击带录音的对话可重听"),left,lower,.96f,gold,false,span-155*sc);
            footer(EKeys::J,TEXT("J / Esc    返回"),left+span-127*sc,lower,119*sc);
            return;
        }
        if(bExhibits){
            y=H*.259f;
            label(TEXT("递给她看"),x,y-91*sc,1.72f,paper);
            label(TEXT("选一页你写下的手记"),x,y-49*sc,1.05f,dim);
            Hud->DrawLine(x,y-16*sc,x+61*sc,y-16*sc,gold,1.15f*sc);
            for(int n=0;n<ExhibitCount;n++){
                float top=y+pad*n*.833f;
                bool seen=(SceneSeen&(1<<n))!=0,lit=seen&&(Hover>=0?Hover:RecordChoice)==n;
                Buttons.Emplace(FVector2D(x-sc*25,top-5*sc),FVector2D(W*.966,top+pad*.73f));
                FLinearColor tint=seen?lit?gold:paper:FLinearColor(.35f,.40f,.42f,.84f*K);
                Hud->ChoiceMark(n+1,x+9*sc,top+17*sc,sc,tint,lit);
                label(seen?Leaves[n]:TEXT("尚未记录"),x+45*sc,top+3*sc,1.25f,tint);
                if(!Testimony[n].IsEmpty())label(TEXT("已谈过"),x+240*sc,top+8*sc,.94f,dim);
            }
            Buttons.Emplace(FVector2D(x-sc*25,y+399*sc),FVector2D(W*.966,y+448*sc));
            label(TEXT("Esc        收起手记"),x,y+412*sc,1.05f,dim);
            return;
        }
        if(Subject){
            const auto& follow=RainWalk::Conversation::Items[Subject-1];
            const bool discussed=Heard.Contains(UTF8_TO_TCHAR(follow.answer));
            const float left=W*.558f,span=W*.396f,start=H*.158f;
            Hud->Glyph(4,left-168*sc,start-134*sc,span+345*sc,807*sc,FLinearColor(.001,.003,.005,.49f*K));
            label(FString::Printf(TEXT("手记   %02d    /    追问恋人"),Subject),left,start,1.01f,gold,false,span-282*sc);
            chip(left+span-253*sc,start);
            label(Leaves[Subject-1],left,start+43*sc,1.68f,paper,false,span);
            Hud->DrawLine(left,start+93*sc,left+span,start+93*sc,FLinearColor(.64,.46,.27,.6*K),1.f);
            if(auto cue=Recording(LastSubjectReply,SceneSeen)){
                const FString said=cue->Zh;
                int cut=said.Len();
                if(cut>22){
                    cut=FMath::Min(cut-3,22);
                    for(int j=cut;j>=9;j--)if(FString(TEXT("。？！…，")).Contains(said.Mid(j-1,1))){cut=j;break;}
                }
                label(said.Left(cut),left,start+112*sc,1.18f,paper,false,span);
                if(cut<said.Len())label(said.Mid(cut),left,start+147*sc,1.18f,paper,false,span);
            }
            const TCHAR* keys[]={TEXT("E"),TEXT("T"),TEXT("R"),TEXT("F"),TEXT("Esc")};
            const FString rows[]={UTF8_TO_TCHAR(follow.prompt),FString::Printf(TEXT("输入关于「%s」的追问"),Leaves[Subject-1]),
                TEXT("重听这段证词"),TEXT("换一份手记"),TEXT("回到普通交谈")};
            for(int i=0;i<5;i++){
                float top=start+(203+55*i)*sc;
                const bool lit=(Hover>=0?Hover:SubjectChoice)==i;
                Buttons.Emplace(FVector2D(left-11*sc,top-3*sc),FVector2D(left+span+7*sc,top+47*sc));
                if(i==4)label(keys[i],left-3*sc,top+10*sc,.99f,lit?gold:dim);
                else Hud->Keycap(keys[i],left+12*sc,top+20*sc,13.6f*sc,lit?gold:dim,lit);
                label(rows[i],left+55*sc,top+6*sc,i<2?1.23f:1.12f,
                      i==0&&discussed?dim:lit?gold:paper,false,span-(i==0&&discussed?172:58)*sc);
                if(i==0&&discussed)label(TEXT("已问  ·  重听"),left+span-107*sc,top+12*sc,.89f,dim,false,101*sc);
            }
            if(!History.IsEmpty())footer(EKeys::J,TEXT("J    谈话回顾"),left,start+498*sc,149*sc);
            label(TEXT("↑ ↓   选择      Enter   确认"),left+span-225*sc,start+498*sc,.96f,dim,false,220*sc);
            return;
        }
        chip(x+176*sc,y-78*sc);
        label(TEXT("恋  人"),x,y-sc*87,1.91,paper);
        label(TEXT("T H E   L O V E R S"),x+sc*2,y-sc*47,.78,gold);
        Hud->DrawLine(x,y-sc*17,x+64*sc,y-sc*17,FLinearColor(.87,.49,.17,K),1.18*sc);
        const TCHAR* keys[]={TEXT("1"),TEXT("2"),TEXT("3"),TEXT("T"),TEXT("Esc")};
        for(int i=0;i<5;i++){
            bool lit=(Hover>=0?Hover:Choice)==i;
            bool used=i<3&&RainWalk::Conversation::asked(Answered,i);
            float top=y+(i>=3?10*sc:0);
            FString s=i<3?FString(UTF8_TO_TCHAR(RainWalk::Conversation::topic(Option(i)))):i==3?TEXT("输入自己的问题"):TEXT("继续调查");
            FLinearColor tint=used?FLinearColor(.43,.47,.48,K):lit?gold:i<3?paper:dim;
            Buttons.Emplace(FVector2D(x-sc*25,top-4*sc),FVector2D(W*.966,top+pad*.83f));
            if(i<3)Hud->ChoiceMark(i+1,x+10*sc,top+20*sc,sc,tint,lit);
            else if(i==3)Hud->Keycap(keys[i],x+10*sc,top+18*sc,13.5f*sc,tint,lit);
            else label(keys[i],x-4*sc,top+8*sc,.99f,tint);
            label(s,x+45*sc,top+4*sc,i<3?1.37f:1.17f,tint,false,W*.356f-(used?176:45)*sc);
            if(used)label(TEXT("已问  ·  重听"),W*.954f-112*sc,top+10*sc,.94f,lit?gold:dim,false,110*sc);
            y+=i>=3?pad*.801f:pad;
        }
        float row=H-height-44*sc;
        if(SceneSeen||History.Num())Hud->DrawLine(x,row-10*sc,x+296*sc,row-10*sc,FLinearColor(.78,.53,.26,.42*K),1.f);
        Buttons.Emplace(FVector2D(x-14*sc,row-8*sc),FVector2D(x+144*sc,row+34*sc));
        Buttons.Emplace(FVector2D(x+150*sc,row-8*sc),FVector2D(x+330*sc,row+34*sc));
        if(SceneSeen)label(TEXT("F    出示手记"),x,row,1.045f,Hover==5?gold:paper);
        if(History.Num())label(TEXT("J    回看对话"),x+160*sc,row,1.045f,Hover==6?gold:paper);
        if(!History.IsEmpty()){
            label(TEXT("她刚才说"),W*.066f,H-height-79*sc,.92f,gold);
            label(History.Last().Value,W*.066f,H-height-46*sc,1.06f,paper,false,W*.45f);
        }
        if(bUnavailable)label(Player->LocalActor->Enabled()?TEXT("这次使用已录对白"):TEXT("已录对白     ·     按 I 打开本地 AI"),W*.5,H-38*sc,.991,dim,true,W*.86f);
        return;
    }
    if(State==EBeat::Type){
        float bw=FMath::Clamp(W*.54f,270.f,846.f);
        float underline=H-FMath::Clamp(H*.078f,25.f,98.f)+1;
        Hud->DrawLine((W-bw)/2,underline,(W+bw)/2,underline,FLinearColor(.72,.47,.18,.67),1.12f*sc);
        if(Subject)label(FString::Printf(TEXT("追问恋人    /    %s"),Leaves[Subject-1]),W*.5f,underline-95*sc,1.13f,gold,true,W*.8f);
        auto action=[&](FKey Key,const TCHAR* Caption,float dx){
            float X=W*.5f+dx*sc,Y=H-37*sc;
            bool lit=Player->Interface&&Player->Interface->Target(Key,X-79*sc,Y-9*sc,158*sc,42*sc);
            if(lit)Hud->Glyph(7,X-67*sc,Y+6*sc,10*sc,10*sc,gold);
            label(Caption,X,Y,1.05f,lit?paper:gold,true);
        };
        action(EKeys::Enter,TEXT("Enter    提问"),-91);
        action(EKeys::Escape,TEXT("Esc    取消"),91);
        return;
    }
    if(State==EBeat::Thinking){
        label(Question,W*.5f,H-154*sc,1.34f,paper,true,W*.77f);
        float t=Time*3.41f;
        for(int k=-1;k<=1;k++)Hud->DrawRect(FLinearColor(.976,.627,.227,.59+.38*FMath::Sin(t-1.3*k)),W*.5f+k*16*sc,H-92*sc,4*sc,4*sc);
        if(Time>1.f)label(bHaveText?TEXT("Space    先读回答              Esc    返回"):TEXT("Space    使用录好的回答              Esc    返回"),W*.5f,H-38*sc,.96f,dim,true);
        return;
    }
    label(SpeakingAsTower()?TEXT("塔"):TEXT("恋  人"),W*.5f,H-176*sc,1.13f,gold,true);
    // Split longer replies at nearby punctuation and whitespace to keep both languages readable.
    int parts=FMath::Max(1,FMath::Max(FMath::DivideAndRoundUp(Chinese.Len(),38),FMath::DivideAndRoundUp(English.Len(),101)));
    int page=FMath::Clamp(int(parts*Time/FMath::Max(Length,.06f)),0,parts-1);
    auto segment=[&](const FString& words,bool zh){
        if(parts<=1)return words;
        auto edge=[&](int k){
            int n=words.Len()*k/parts;
            if(k==0||k>=parts)return n;
            FString marks=zh?TEXT("，。！？、"):TEXT(" ,.!?");
            for(int i=0;i<=FMath::Min(words.Len()/(3*parts),zh?6:13);i++)for(int j:{n-i,n+i})
                if(j>0&&j<words.Len()&&marks.Contains(words.Mid(j-1,1)))return j;
            return n;
        };
        int lo=edge(page);
        return words.Mid(lo,edge(page+1)-lo).TrimStartAndEnd();
    };
    label(segment(Chinese,true),W*.5f,H-144*sc,1.68f,paper,true,W*.831f);
    label(segment(English,false),W*.5f,H-101*sc,1.18f,dim,true,W*.861f);
    label(!PendingReplies.IsEmpty()?TEXT("Space    下一句             Esc    返回"):TEXT("Space    跳过             Esc    返回"),W*.5f,H-37*sc,.912f,dim,true);
}
