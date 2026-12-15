#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "RainPlayer.generated.h"

class UCameraComponent;
class USpotLightComponent;
class UPointLightComponent;
class USoundBase;
class USoundAttenuation;
class ARainWitness;
class URainInterview;
class UMaterialInstanceDynamic;
class UTexture;
class UAudioComponent;
class UPoseableMeshComponent;
class UStaticMeshComponent;
struct FRainRuntime;

UCLASS()
class RAINMUSEUM_API ARainPlayer : public APawn
{
    GENERATED_BODY()
public:
    ARainPlayer();
    virtual void BeginPlay() override;
    virtual void Tick(float Seconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> View;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USpotLightComponent> Flash;
    UPROPERTY(Transient) TMap<FName,TObjectPtr<USoundBase>> Cues;
    UPROPERTY(Transient) TObjectPtr<ARainWitness> Guest;
    UPROPERTY(Transient) TObjectPtr<URainInterview> Interview;
    TSharedPtr<struct FRainInput> Interface;
    TSharedPtr<struct FEastActor> LocalActor;
    void LocalAI(bool Enabled);
    FString ActorStatus()const;
    bool CanSpeak() const;
    float DialogueGain() const;
    void ApplyOptions();
    void SettingsKeys(APlayerController* PC);
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Binding;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Turning;
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture>> Leaves;
    UPROPERTY(Transient) TArray<TObjectPtr<UAudioComponent>> Atmos;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Replay;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> ThoughtVoice;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> ThresholdVoice;
    void Threshold(float dt,bool interrupt);
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> ReadingVoice;
    UPROPERTY(Transient) TObjectPtr<class USoundWaveProcedural> ReadingWave;
    void ReadEntry(float Seconds);
    void VoiceAction(bool Repeat);
    void StopEntry();
    void BindVolume();
    void DisplayVolume(FVector& Cam, FRotator& Look, float& Fov);
    bool WorkbenchKeys(APlayerController* PC,float dt);
    UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> ReadingGlow;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> TransitKey;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> TransitRim;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> TransitVoice;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> TransitSurfaces;
    void SetFlight(bool Start,bool After=false,bool Seat=false);
    void SetSeat(bool Inside);
    void PlaceCabin(FVector& Cam, FRotator& Look, float& Fov);
    void TransitAudio();
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPoseableMeshComponent> RightGlove;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPoseableMeshComponent> LeftGlove;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> RightSleeve;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LeftSleeve;
    void FitGloves();
    void PushLever(FVector& Eye,FRotator& Gaze,float& Field);
    void CameraCut();
    void AnimateStructure(FVector& Cam, FRotator& Look, float& Fov);
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Tablet;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Section;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Post;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Letter;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Pencil;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Inscription;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> QuietCast;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Traveller;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> Examination;
    void InstallInserts();
    void StartCase(bool Continue);
    void OpenTitle();
    void FinishFilm();
    void StartClosing();
    bool ChapterTick(float dt);
    bool ObservationKeys(APlayerController* PC);
    void ChapterScene(FVector& Eye,FRotator& Aim,float& Lens);
    void ChapterSave(bool Force);
    bool ChapterLoad(bool Apply);
    void VisitSlice();
    void SearchCase(FVector& Eye,FRotator& Look,float& Field);
    void EndReplay(bool Notes);
    FRainRuntime* Play=nullptr;
    UPROPERTY(Transient) TObjectPtr<USoundAttenuation> HeelFalloff;
    void Sound(FName Name,float Level,float Pitch=1);
    void StepAt(const FVector& Listener,const FRotator& Look);
    void UpdateSet();
    void CheckShot();
    void KeyboardVisit();
};
UCLASS()
class RAINMUSEUM_API ARainHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    bool DrawChapter(ARainPlayer* User,float W,float H);
    void DrawSettings(ARainPlayer* User,float W,float H);
    void Caption(ARainPlayer* User,float W,float H);
    void ReviewText(ARainPlayer* User,float W,float H);
    void InviteReplay(ARainPlayer* User,float W,float H);
};
UCLASS()
class RAINMUSEUM_API ARainMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARainMode();
};
