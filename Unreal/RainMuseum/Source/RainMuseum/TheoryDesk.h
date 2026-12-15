#pragma once
#include "CoreMinimal.h"
#include "StudyRig.h"
class APlayerController;
class ARainHUD;
class URainInterview;
class SWidget;
class SMultiLineEditableTextBox;

// One desk per play session. The actor and the linguistic reader cannot
// grant evidence, change the pose, or accept the player's conclusion.
struct FTheoryDesk : public TSharedFromThis<FTheoryDesk> {
    enum class Page : uint8 { Outside, Notes, Writing, Reading, Testimony };
    Page View=Page::Outside;
    bool Active() const{return View!=Page::Outside;}
    float Attention=0;
    TSharedPtr<struct FEastActor> LocalActor;
    static FString Title(const RainWalk::Instrument& Q);
    static FString Question(const RainWalk::Instrument& Q);
    static FString QuestionAt(const RainWalk::Walk& S,const RainWalk::Instrument& Q);
    static FString Guidance(const RainWalk::Walk& S,const RainWalk::Instrument& Q,bool Location=false);
    // Walk.seen and the player's book inventory are owned by the save game.
    // Restore them before the desk so unsupported proof pairs can be rejected.
    void SaveProgress(FArchive& Ar,RainWalk::Instrument& Q,RainWalk::Walk& S);
    void Open(APlayerController* PC,RainWalk::Walk& S,RainWalk::Instrument& Q,bool Sim=false);
    void Update(APlayerController* PC,RainWalk::Walk& S,RainWalk::Instrument& Q,float Seconds);
    void Draw(ARainHUD* Hud,const RainWalk::Walk& S,const RainWalk::Instrument& Q,
              const URainInterview* Witness,float Width,float Height)const;
    void Exit(APlayerController* PC);
    void Speak(const FString& Words,const RainWalk::Instrument& Q,bool Offline=false);
    void Type(APlayerController* PC,bool Rewrite=false,const FString& Prefill=FString());
    void Read(RainWalk::Walk& S,RainWalk::Instrument& Q);
    void InspectTestimony(){if(View==Page::Notes)View=Page::Testimony;}
#if !UE_BUILD_SHIPPING
    bool SimulateText(const FString& Value,bool Commit,const RainWalk::Instrument& Q);
#endif
    bool Assisted()const{return Last.assisted;}
    bool HelpVisible()const{return bShowHelp;}
    FString DraftText()const;
    bool InFlight()const{return View==Page::Reading;}
private:
    uint32 Revision=0;
    int Sequence=0,Selection=0,Orientation=0,ClueDepth=0;
    float SecondsIn=0,Guard=0;
    double ReadingStarted=0;
    bool bAtTable=false;
    bool bSim=false,bPending=false,bReturn=false,bSubmitted=false,bRewrite=false,bShowHelp=false,bTooLong=false;
    // Each pair has its own notes. A turn changes the pose, never the writer.
    struct FRecord { FString Draft,LastLine; bool Rewrite=false; };
    FRecord Saved[RainWalk::Instrument::Slots];
    int SavedStage=-1;
    void SyncStage(int Stage);
    FString Draft,Words,PrevLine;
    bool bResumeTyping=false;
    void SaveDraft();
    void Store();
    bool Turning(const RainWalk::Walk& S,const RainWalk::Instrument& Q)const;
    TSharedPtr<SWidget> Overlay;
    TSharedPtr<SMultiLineEditableTextBox> Edit;
    RainWalk::Inquiry::Reading Last;
    void ClearEditor(APlayerController* PC);
    void Reply(int Active,RainWalk::Inquiry::Reading Reading);
    FString Host(const RainWalk::Walk& S,const RainWalk::Instrument& Q)const;
};
