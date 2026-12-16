#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LipMotion.h"
#include "Acting.h"
#include "RainInterview.generated.h"

class ARainWitness;
class ARainPlayer;
class APlayerController;
class SWidget;
class SEditableTextBox;
class USoundBase;
class USoundWaveProcedural;
struct FIslandLine {const TCHAR *Tag,*Zh,*En;float Length;const char* Envelope;};


UCLASS()
class RAINMUSEUM_API URainInterview : public UObject
{
    GENERATED_BODY()
public:
    enum class EBeat : uint8 { Outside, Choose, Question, Reply, Type, Thinking, OwnLine, Answer };
    EBeat State=EBeat::Outside;
    UPROPERTY(Transient) TObjectPtr<ARainWitness> Actor;
    UPROPERTY(Transient) TObjectPtr<ARainPlayer> Player;
    UPROPERTY(Transient) TMap<int32,TObjectPtr<USoundBase>> Cues;
    UPROPERTY(Transient) TObjectPtr<USoundWaveProcedural> Speech;
    void Load(ARainPlayer* Pawn,ARainWitness* Visitor,bool Quiet);
    bool Listening()const{return State!=EBeat::Outside;}
    bool InConversation()const{return Listening()||Blend>.003;}
    void Enter(int seen,bool bSim=false);
    void Advance(float Seconds);
    void MenuAction(int Pick);
    void FreeQuestion(const FString& text,int Show=0);
    void ShowRecords(bool Past);
    void Present(int Number);
    int FocusedExhibit()const{return Subject;}
    void FollowUp();
    static constexpr int ExhibitCount=8;
    const FString& Quote(int Index)const{
        static const FString None;
        return Index>=0&&Index<ExhibitCount?Testimony[Index]:None;
    }
    void SaveProgress(FArchive& Ar);
    void ResetProgress();
    int SpokenCount()const{return History.Num();}
    bool InspectingNotes()const{return bExhibits||bHistory;}
    void Leave();
    void DropEditor();
    void OpenEditor();
    FRainArticulation Mouth()const;
    static const FIslandLine& Take(int Index);
    static FRainArticulation SpokenLevel(int Index,float Seconds);
    void Aim(FVector& Cam,FRotator& Gaze,float& Fov);
    void Draw(class ARainHUD* Hud,float Width,float Height);
    FString Chinese,English,Question;
    float Blend=0,Time=0,Length=0,OwnLength=0;
    int Performance()const;
    float ActingTime()const{
        return (SpeakingAsTower()||State==EBeat::Answer||State==EBeat::Reply)?Phrases.at(Time):Time;
    }
#if !UE_BUILD_SHIPPING
    bool TypeForCapture(const FString& Value,bool Submit);
    bool bCapture=false;
    TArray<uint8> CapturePCM;
#endif
    bool Waiting()const {return State==EBeat::Thinking||State==EBeat::OwnLine;}
    bool SpeakingAsTower()const {return State==EBeat::Question||State==EBeat::OwnLine;}
    int SceneSeen=0,Turn=0,Line=-1,Choice=0,RecentGesture=0;
    uint64 Answered=0;
    bool bSimulated=false,bMuted=false,bUnavailable=false;
    int Option(int Index)const;
private:
    TArray<TPair<FString,FString>> History;
    TArray<FString> Heard;
    FString Testimony[ExhibitCount],NextMemory;
    int PendingMenu=-1;
    int Subject=0,SubjectChoice=0;
    FString HeardFirst,LastSubjectReply;
    TArray<FString> PendingReplies;
    bool bRehearsal=false;
    void CueExchange(const FString& Ask,const FString& First,const FString& Second,int Menu,bool Replay);
    bool NextCue();
    bool PlayHistory(int Index,bool Play);
    void EndTake();
    void SubjectAction(int Action);
    void ReturnToTopics();
    int Exhibit=0,Link=0,LogOffset=0,RecordChoice=0;
    bool bExhibits=false,bHistory=false;
    void RecordExchange();
    void ResolveRecall(const FString& Token,const FString& Zh,const FString& En);
    void Written(const FString& Zh,const FString& En);
    bool OfflineBeat();
    bool Cached(const FString& Zh,const FString& En,const TCHAR* File,bool Speaker=false);
    FString TextZh,TextEn;
    bool bHaveText=false;
    float WaitingForVoice=0;
    TSharedPtr<SWidget> Overlay;
    TSharedPtr<SEditableTextBox> Edit;
    RainWalk::Phrasing Phrases;
    TArray<float> AudioEnvelope;
    TArray<uint8> SpeechMotion;
    TArray<FBox2D> Buttons;
    int Hover=-1;
    float Guard=0;
    FString CommitText;
    bool bCommit=false,bCancel=false;
    void CommitEditor(const FText& Text);
    int LastSpoken=-1;
    void Controls(bool FreeCursor);
    void StartClip(USoundBase* Clip,float Gain);
    void ListenForAnswer(const FString& Zh,const FString& En);
    bool DisplayingChoice()const {return State==EBeat::Choose&&Blend>.9f;}
    void PlayLine(int Index);
    bool Receive(const FString& Zh,const FString& En,const TArray<uint8>& Wave,bool Tower=false);
    void AskWitness(int Active);
    void AnswerFailed();
    void FinishOwnLine();
    FString BufferedZh,BufferedEn;
    TArray<uint8> BufferedWave;
    bool bNoReply=false;
    float LensLead=0,Framing=0;
    int LivePose=-1;
    void LocalFallback();
};
