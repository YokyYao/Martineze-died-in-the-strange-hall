#include "RainPlayer.h"
#include "RainWitness.h"
#include "RainInterview.h"
#include "RainInput.h"
#include "EastActor.h"
#include "Fieldbook.h"
#include "Sound/SoundWaveProcedural.h"
#include "Misc/Compression.h"
#include "Engine/Texture2D.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/ScopeExit.h"
#include "Async/Async.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"
#include "GenericPlatform/ICursor.h"
#include "RoomMotion.h"
#include "EastChapter.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkyLightComponent.h"
#include "Engine/TextureCube.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/SkyLight.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Passage.h"
#include "NightFittings.h"
#include "Misc/Crc.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "StudyRig.h"
#include "TheoryDesk.h"
#include "GazeChange.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/MorphTarget.h"
#include "Shore.h"
#include "Winding.h"
#include "Transit.h"
#include "Components/PointLightComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Camera/PlayerCameraManager.h"
#include "IslandSettings.h"
#include "StoryThreads.h"
#include "HAL/IConsoleManager.h"
#include "Visit.h"
#include "Arrival.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Components/AudioComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/DirectionalLight.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "PrimitiveSceneProxy.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RotationMatrix.h"
#include "Misc/App.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "Sound/SoundBase.h"
#include "UnrealClient.h"

namespace Archive {
    // Metal room (east, height, south) in metres -> UE (+X inland, +Y east, Z up) in cm.
    FVector Site(double East,double Height,double South){return FVector(-South*100.,East*100.,Height*100.);}
    FQuat Orient(double Yaw,double Pitch,double Bank){
        return FRotator(FMath::RadiansToDegrees(Pitch),-FMath::RadiansToDegrees(Yaw),-FMath::RadiansToDegrees(Bank)).Quaternion();
    }
    const FVector Evidence[]={
        Site(.827,2,3.32),Site(1.94,2.049,-.091),Site(-5,.087,-1.675),Site(-5.125,1.276,3.612),Site(-4.721,1.37945,-5.958),Site(-3.387,.321,-2.11)
    };
    const FVector Camera[]={
        Site(.043,1.813,3.87),Site(-.335,1.917,.123),Site(-5.01,.592,-2.244),Site(-5.09,1.554,3.009),Site(-4.781,1.763,-5.232)
    };
    const TCHAR* Actions[]={TEXT("推开大门"),TEXT("打开书房门"),TEXT("打开书房门"),TEXT("打开书房门"),TEXT("打开书房门"),
        TEXT("察看把手"),TEXT("观察表盘"),TEXT("蹲下查看"),TEXT("捡起纸页"),TEXT("拿起纸页"),TEXT("翻找杂物箱")};
    const TCHAR* StudyGrips[]={TEXT("Handle0"),TEXT("Handle1"),TEXT("Handle2"),TEXT("Handle3")};
    struct FEcho {float Time; const TCHAR* Zh; const TCHAR* En;};
    const FEcho Memory[3][3]={
        {{0,TEXT("门足有四米高。"),TEXT("Four metres high.")},
         {1.37f,TEXT("把手刚好在正中。"),TEXT("The handles are right in the middle.")},
         {3.31f,TEXT("昨夜我和恋人都往下压过，两边都没动。"),TEXT("The Lovers and I both tried pressing down last night. Neither handle moved.")}},
        {{0,TEXT("八只表盘。"),TEXT("Eight dials.")},
         {1.06f,TEXT("偏偏只有第四只会转。"),TEXT("Only the fourth one turns.")},
         {2.47f,TEXT("我记得，东岛也只剩下第四馆了。"),TEXT("On East Island, only the fourth hall is left.")}},
        {{0,TEXT("这块吸水板能挪动。"),TEXT("This blotting board can slide.")},
         {2.02f,TEXT("四边都有痕迹。"),TEXT("There are marks along all four edges.")},
         {4.54f,TEXT("昨夜隔着窗子，怎么一道也没看见？"),TEXT("Why could I see none of them through the window last night?")}}
    };
    const TCHAR* Studies[]={TEXT("SM_Study0"),TEXT("SM_Study1"),TEXT("SM_Study2"),TEXT("SM_Study3")};
}
struct FRainRuntime
{
    RainWalk::Walk Room;
    FEastChapter Chapter;
    Voyage::Passage Route;
    FTraceScene Traces;
    FGazeChange Bridge;
    RainWalk::Arrival Arrival;
    int HeelIndex=0,StrideIndex=0;
    RainWalk::Shore Coast;
    RainWalk::Winding Review;
    RainWalk::Transit Ride;
    bool bSaloon=false,bCrossing=false,bNightPass=false;
    RainWalk::Options Prefs;
    Journal::FReader Reader;
    float ThoughtTail=0,FocusPlane=0,BlurFraction=0;
    RainWalk::Instrument Study;
    TSharedPtr<FTheoryDesk> Desk=MakeShared<FTheoryDesk>();
    float Invite=0;
    TSet<FName> Dark;
    struct FLamp {
        TWeakObjectPtr<APointLight> Light;
        FVector RestPos;
        bool Outside;
    };
    TArray<FLamp> Lamps;
    TWeakObjectPtr<ADirectionalLight> Offshore;
    float NightLight=1.62f;
    bool bFaced=false;
    void Lighting(bool exterior,FQuat rotation=FQuat::Identity){
        if(!bFaced&&!exterior)return;
        const FVector origin(127.,0.,200.);
        for(auto& entry:Lamps)if(auto lamp=entry.Light.Get()){
            if(entry.Outside)lamp->SetActorLocation(origin+rotation.RotateVector(entry.RestPos-origin));
            else if(exterior!=bFaced)lamp->GetLightComponent()->SetVisibility(!exterior);
        }
        bFaced=exterior;
    }
    void HideInside(){
        for(auto& Pair:Actors){
            FString key=Pair.Key.ToString();
            if(!key.StartsWith(TEXT("SM_"))||key.StartsWith(TEXT("SM_Cliff"))||key.StartsWith(TEXT("SM_Rain"))||
               key.StartsWith(TEXT("SM_Squall"))||key.StartsWith(TEXT("SM_Outcrops"))||key.StartsWith(TEXT("SM_Drive"))||
               key.StartsWith(TEXT("SM_Cabin"))||key.StartsWith(TEXT("SM_Sea"))||key.StartsWith(TEXT("SM_Rail"))||
               key.StartsWith(TEXT("SM_Giant"))||key.StartsWith(TEXT("SM_Atelier"))||key.StartsWith(TEXT("SM_Folio"))||
               key.StartsWith(TEXT("SM_Observations"))||key.StartsWith(TEXT("SM_NewLeaf"))||key.StartsWith(TEXT("SM_Maquette"))||key.StartsWith(TEXT("SM_BlackPlate")))continue;
            if(auto A=Pair.Value.Get())if(!A->IsHidden()){A->SetActorHiddenInGame(true);Dark.Add(Pair.Key);}
        }
    }
    void RestoreInside(){for(auto Key:Dark)Visible(Key,true);Dark.Reset();}
    TMap<FName,TWeakObjectPtr<AStaticMeshActor>> Actors;
    TMap<FName,FTransform> Rest;
    bool bHelp=false,bInputReady=false,bClean=false,bSilent=false,bAerial=false;
    float Flight=0,Clock=0,Recall=0;
    struct FCabinSound{
        bool Looking=false,Sailing=false,Stroke=false;
        float Track[3]={},Transfer=0,Sketch=0;
        int64 TickSecond=-1;
        int Cue=-1,Visit=-1;
    } CabinSound;
    struct FSoundSpot {
        static constexpr int Tracks=16;
        float Mix[Tracks]={},Playtime[Tracks]={},Duck=1.f,LastT=-1.f,Read=-1.f;
        int Started[Tracks]={},Line=-1,Exam=-1,Serial=-1;
        bool Paused=false,Dropping=false,Live[Tracks]={},Parked[Tracks]={};
        int Focus=-1;
        float Dwell=0.f;
    } Spot;
    struct FWatch {
        bool Open=false,Pointing=false,SuppressAlt=false;
#if !UE_BUILD_SHIPPING
        bool TestPointer=false;
#endif
        float Zoom=0.f;
        int Title=-1;
        float Age=0.f;
    } Watch;
    int Test=-1,Frames=0,Step=0,Stride=1,Shot=-1;
    FString ShotDir;
    FDelegateHandle ReviewHandle;
    int SavedFrames=0;
    bool bVisit=false;
#if !UE_BUILD_SHIPPING
    bool bPortrait=false,bInquiryVisit=false,bChapterTake=false,bCaptureSound=false,bMixLog=false;
    int ExtraFrames=0,AfterTitle=0;
    FKey RollKey;int RollClock=0,RollWait=0,RollState=-1,RollWarm=0;
    bool RollWalk=false;
    TArray<TFuture<bool>> Printing;
    void CollectFrames(int32 remain){
        while(Printing.Num()>remain){
            const bool saved=Printing[0].Get();
            if(!saved)UE_LOG(LogTemp,Error,TEXT("CROSS_FAIL saving a frame"));
            Printing.RemoveAt(0);
        }
    }
    int PromptCount=0,PromptAt=-1,WaveCount=0;
#endif
    int Measure=-1,VisitStart=0,VisitEnd=2040;
    double LastSample=0.;
    TArray<double> Timing;
    bool bValidation=false,bKeyVisit=false;
    int KeyAge=0,KeyStep=0,KeyDelay=9,LostFocus=0;
    float AtPause=0;
    double WaitStart=0;
    bool ActorCheckFinished=false,ActorCheckValid=false;
    int GoodMeshes=0,SoundCount=0;
    float ReceivedSeconds=0,AskSeconds=0;
    void saveCheck(const TCHAR* Key,const FString& Note)const{
        if(!bValidation)return;
        auto dir=FPaths::ProjectSavedDir()/TEXT("RainQA");
        IFileManager::Get().MakeDirectory(*dir,true);
        FFileHelper::SaveStringToFile(Note,*(dir/FString(Key)),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
    int VisitFrame=-63,LastLine=-1;
    int Mark()const{return Test==202?Step+202:Test==187?Step+187:Test==175?Step+175:Test==169?Step+169:Test==157?Step+157:Test==131?Step+131:Test==151?Step+151:Test==101?Step+101:Test==121?Step+121:Test==89?Step+84:Test==90?Step+76:Test==91?Step+66:Test==92?Step+59:Test==93?Step+49:Test==94?Step+40:Test==95?Step+35:Test==96?Step+28:Test==97?Step+1:Test==98?Step+19:Test==99?Step+11:Test?Test:Step+1;}
    AStaticMeshActor* Get(FName Name) const{
        if (auto A=Actors.Find(Name))return A->Get();
        return nullptr;
    }
    void Place(FName Name,const FVector& Position,const FQuat& Aim=FQuat::Identity){
        if(auto A=Get(Name))A->SetActorLocationAndRotation(Position,Aim);
    }
    void Visible(FName Name,bool b){
        if(auto A=Get(Name))A->SetActorHiddenInGame(!b);
    }
};
#if !UE_BUILD_SHIPPING
#include "Film.inl"
#include "Portrait.inl"
#include "InquiryVisit.inl"
#include "ChapterVisit.inl"
#endif
using namespace Archive;
#include "Refit.inl"
#include "TraceScene.inl"
#include "Lever.inl"
#include "Transit.inl"
#include "Fieldbook.inl"
#include "Review.inl"
#include "SearchCase.inl"
#include "Workbench.inl"
#include "Controls.inl"
#include "KeyVisit.inl"
#include "CaseFile.inl"
#include "FerrySound.inl"
#include "ChannelScore.inl"
#include "PassageFlow.inl"
#include "Companion.inl"
#include "PassageScene.inl"
#include "ChapterScene.inl"
#include "ChapterFlow.inl"
#include "WindowType.inl"
#include "Wayfinding.inl"
#include "PocketWatch.inl"
#include "ChapterHUD.inl"
#include "VisitSlice.inl"
#include "PassageCheck.inl"
ARainMode::ARainMode(){
    DefaultPawnClass=ARainPlayer::StaticClass();
    HUDClass=ARainHUD::StaticClass();
}
ARainPlayer::ARainPlayer(){
    PrimaryActorTick.bCanEverTick=true;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Survey origin"));
    RightGlove=CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Glove right"));
    LeftGlove=CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Glove left"));
    RightSleeve=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sleeve right"));
    LeftSleeve=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sleeve left"));
    UMeshComponent* pieces[]={RightGlove.Get(),LeftGlove.Get(),RightSleeve.Get(),LeftSleeve.Get()};
    for(auto* part:pieces){
        part->SetupAttachment(RootComponent);part->SetAbsolute(true,true,true);
        part->SetMobility(EComponentMobility::Movable);
        part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        part->SetGenerateOverlapEvents(false);part->SetCastShadow(true);part->SetVisibility(false);
    }
    View=CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    View->SetupAttachment(RootComponent);
    View->bUsePawnControlRotation=false;
    View->bConstrainAspectRatio=false;
    View->SetFieldOfView(88);
    Flash=CreateDefaultSubobject<USpotLightComponent>(TEXT("Hand lamp"));
    Flash->SetupAttachment(View);
    Flash->SetRelativeLocation(FVector(8.,16.,-13.));
    Flash->SetLightColor(FLinearColor(1,.812f,.61f));
    Flash->SetIntensityUnits(ELightUnits::Candelas);
    Flash->SetIntensity(436.0f);
    Flash->SetAttenuationRadius(1640);
    Flash->SetInnerConeAngle(8);
    Flash->SetOuterConeAngle(22);
    Flash->SetSourceRadius(2.4);
    Flash->SetCastShadows(true);
    Flash->SetVisibility(false);
    auto practical=[this](const TCHAR* Name,FLinearColor Color,float Lumens){
        auto Light=CreateDefaultSubobject<UPointLightComponent>(Name);
        Light->SetupAttachment(View);
        Light->SetAbsolute(true,true,true);
        Light->SetIntensityUnits(ELightUnits::Lumens);
        Light->SetIntensity(Lumens);
        Light->SetLightColor(Color);
        Light->SetAttenuationRadius(281);
        Light->SetCastShadows(true);
        Light->SetSourceRadius(21);
        Light->SetVisibility(false);
        return Light;
    };
    TransitKey=practical(TEXT("Cabin lamp"),FLinearColor(1.,.532,.271),32.f);
    TransitRim=practical(TEXT("Cabin window"),FLinearColor(.31,.671,1.),18.f);
    SetActorEnableCollision(false);
}
void ARainPlayer::BeginPlay(){
    Super::BeginPlay();Play=new FRainRuntime;
    Play->Desk->LocalActor=LocalActor=MakeShared<FEastActor>();
    int clusterCount=0;
    for(TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It){
        auto A=*It;
        if(A->Tags.Num()==0)continue;
        FName Id=A->Tags[0];
        Play->Actors.Add(Id,A);Play->Rest.Add(Id,A->GetActorTransform());
        if(auto Proxy=A->GetStaticMeshComponent()->GetSceneProxy())if(Proxy->IsNaniteMesh())++clusterCount;
    }
    UE_LOG(LogTemp,Display,TEXT("RAIN_SURFACES %d virtualized meshes"),clusterCount);
    RefitInteriors(*Play,GetWorld());
    NightFittings::Install(*Play);
    FitGloves();InstallInserts();
    Play->Traces.Load(this);
    Examination=NewObject<UPointLightComponent>(this);
    Examination->SetAbsolute(true,true,true);
    Examination->SetMobility(EComponentMobility::Movable);
    Examination->SetLightColor(FLinearColor(.936f,.861f,.677f));
    Examination->SetIntensityUnits(ELightUnits::Lumens);
    Examination->SetSourceRadius(22.f);Examination->SetCastShadows(false);
    Examination->SetVisibility(false);Examination->RegisterComponent();
    for(TActorIterator<APointLight> It(GetWorld());It;++It){
        auto lamp=*It;
        if(lamp->Tags.Num()==0||lamp->GetActorLocation().Z < -840.)continue;
        FString id=lamp->Tags[0].ToString();
        Play->Lamps.Add({lamp,lamp->GetActorLocation(),id.StartsWith(TEXT("Gable"))||id==TEXT("Arch")});
    }
    for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It){
        auto source=*It;
        if(!source->Tags.IsEmpty()&&source->Tags[0].ToString().StartsWith(TEXT("Moon"))){
            Play->Offshore=source;Play->NightLight=source->GetLightComponent()->Intensity;break;
        }
    }
    for(FName key:{FName("SM_Squall"),FName("SM_CabinGlassFilm"),FName("SM_CabinPaneR"),FName("SM_CabinPaneL"),FName("SM_GiantPane")}){
        if(auto object=Play->Get(key))
            if(auto dynamic=object->GetStaticMeshComponent()->CreateDynamicMaterialInstance(0))TransitSurfaces.Add(dynamic);
    }
    // Light the deep shelving within the travelling model. These are local to the model
    // and must never illuminate the real rooms at the time of the search.
    for(int j=0;j<4;j++){
        auto lamp=NewObject<UPointLightComponent>(this);
        lamp->SetAbsolute(true,true,true);
        lamp->SetMobility(EComponentMobility::Movable);
        lamp->SetLightColor(j==1?FLinearColor(1.,.512,.241):FLinearColor(.362,.665,.938));
        lamp->SetIntensityUnits(ELightUnits::Lumens);
        lamp->SetIntensity(j==1?89.f:71.f);
        lamp->SetAttenuationRadius(223.);
        lamp->SetSourceRadius(31.f);
        lamp->SetCastShadows(false);
        lamp->SetVisibility(false);
        lamp->RegisterComponent();
        ReadingGlow.Add(lamp);
    }
    Play->Ride.available=Play->Get(TEXT("SM_CabinSaloon"))&&Play->Get(TEXT("SM_CabinGlassFilm"));
    Play->bValidation=FParse::Param(FCommandLine::Get(),TEXT("RainVerify"));
    Play->bKeyVisit=Play->bValidation&&FParse::Param(FCommandLine::Get(),TEXT("RainInputTest"));
#if UE_BUILD_SHIPPING
    // A retail test run can only write the game's own proof and timing files below Saved.
    if(Play->bValidation){
        FParse::Value(FCommandLine::Get(),TEXT("RainInspect="),Play->Test);
        Play->Test=FMath::Clamp(Play->Test,-1,215);
        Play->ShotDir=FPaths::ProjectSavedDir()/TEXT("Screenshots");
        IFileManager::Get().MakeDirectory(*Play->ShotDir,true);
        if(FParse::Value(FCommandLine::Get(),TEXT("RainMeasure="),Play->Measure)){
            Play->Measure=FMath::Clamp(Play->Measure,0,2);
            Play->bVisit=true;Play->Test=-1;
            Play->Prefs.resolution=Play->Measure;ApplyOptions();
            FApp::SetFixedDeltaTime(1./30.);FApp::SetUseFixedTimeStep(true);
            if(auto VSync=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync")))VSync->Set(0,ECVF_SetByGameOverride);
            GEngine->SetMaxFPS(0.f);
        }
    }
#else
    FParse::Value(FCommandLine::Get(),TEXT("RainInspect="),Play->Test);
    FParse::Value(FCommandLine::Get(),TEXT("RainOutput="),Play->ShotDir);
    Play->bClean=FParse::Param(FCommandLine::Get(),TEXT("RainClean"));
    if(FParse::Param(FCommandLine::Get(),TEXT("RainVisit"))){
        Play->bVisit=true;Play->Test=-1;Play->bClean=false;
        Play->bCrossing=FParse::Param(FCommandLine::Get(),TEXT("RainCrossing"));
        if(Play->bCrossing)Play->VisitEnd=546;
        Play->bPortrait=!Play->bCrossing&&FParse::Param(FCommandLine::Get(),TEXT("RainPortrait"));
        Play->bInquiryVisit=!Play->bCrossing&&!Play->bPortrait&&FParse::Param(FCommandLine::Get(),TEXT("RainInquiry"));
        Play->bChapterTake=!Play->bCrossing&&!Play->bPortrait&&!Play->bInquiryVisit&&FParse::Param(FCommandLine::Get(),TEXT("RainChapter"));
        const int MaxVisit=Play->bChapterTake?5300:Play->bInquiryVisit?3900:Play->bPortrait?2520:RainWalk::Visit::Duration;
        if(Play->bPortrait||Play->bInquiryVisit||Play->bChapterTake)Play->VisitEnd=MaxVisit;
        FParse::Value(FCommandLine::Get(),TEXT("RainFrom="),Play->VisitStart);
        FParse::Value(FCommandLine::Get(),TEXT("RainTo="),Play->VisitEnd);
        Play->VisitEnd=FMath::Clamp(Play->VisitEnd,1,MaxVisit);
        if(FParse::Value(FCommandLine::Get(),TEXT("RainMeasure="),Play->Measure)){
            Play->Prefs.resolution=FMath::Clamp(Play->Measure,0,2);ApplyOptions();
        }
        FParse::Value(FCommandLine::Get(),TEXT("RainStride="),Play->Stride);
        Play->Stride=FMath::Clamp(Play->Stride,1,120);
        FApp::SetFixedDeltaTime(1./30.);FApp::SetUseFixedTimeStep(true);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("RainFilm")))Play->Test=-1;
#endif
    if(Play->Test>=0){
        // A packaged Mac application can use a different default screenshot location.
        Play->ReviewHandle=UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,[this](int32 W,int32 H,const TArray<FColor>& Data){
            if(!Play||W*H==0||Data.Num()!=W*H)return;
            int N=Play->Mark();
            FString Filename=Play->ShotDir/FString::Printf(TEXT("UE_%02d.png"),N);
            TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(W,H,Data,PNG);
            bool saved=PNG.Num()>0&&FFileHelper::SaveArrayToFile(PNG,*Filename);
            if(saved)Play->SavedFrames++;
            UE_LOG(LogTemp,Display,TEXT("RAIN_PROOF %d %dx%d · PNG %lld · wrote %d"),N,W,H,(long long)PNG.Num(),(int)saved);
        });
    }
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("RainFilm"))){
        Play->bClean=true;Play->Test=-1;
        Play->Shot=0; Play->Frames=-Warm;
        FParse::Value(FCommandLine::Get(),TEXT("RainStride="),Play->Stride);
        FParse::Value(FCommandLine::Get(),TEXT("RainTake="),Play->Shot);
        Play->Shot=FMath::Clamp(Play->Shot,0,3); Play->Stride=FMath::Clamp(Play->Stride,1,60);
        FApp::SetFixedDeltaTime(1./30.);
        FApp::SetUseFixedTimeStep(true);
    }
#endif
    Play->bSilent=FParse::Param(FCommandLine::Get(),TEXT("NoSound"));
#if !UE_BUILD_SHIPPING
    Play->bMixLog=Play->bValidation&&FParse::Param(FCommandLine::Get(),TEXT("RainMixLog"));
    Play->bCaptureSound=Play->bMixLog||FParse::Param(FCommandLine::Get(),TEXT("RainChannelTake"));
#endif
    LoadFerrySound();LoadChannel();
    if(!Play->bSilent){
        for(const auto* Material:{TEXT("Wet"),TEXT("Slate"),TEXT("Wood"),TEXT("Cloth"),TEXT("Heel"),TEXT("Run")}){
            for(int i=0;i<6;++i){
                FString Name=FString::Printf(TEXT("Step%s%d"),Material,i);
                FString Url=FString::Printf(TEXT("/Game/Archive/Sound/%s.%s"),*Name,*Name);
                if(auto Wave=LoadObject<USoundBase>(nullptr,*Url))Cues.Add(FName(*Name),Wave);
            }
        }
        for(const auto& Name:{TEXT("door"),TEXT("paper"),TEXT("stop"),TEXT("storm"),TEXT("Surf"),TEXT("OnGlass"),TEXT("Inside"),TEXT("insight0"),TEXT("insight1"),TEXT("insight2"),TEXT("mech1"),TEXT("Carriage")}){
            FString Url=FString::Printf(TEXT("/Game/Archive/Sound/%s.%s"),Name,Name);
            if(auto Audio=LoadObject<USoundBase>(nullptr,*Url))Cues.Add(FName(Name),Audio);
        }
        for(FName Name:{FName("Surf"),FName("OnGlass"),FName("Inside")}){
            if(auto Bed=Cues.Find(Name)){
                if(auto Track=UGameplayStatics::SpawnSound2D(this,Bed->Get(),.003f,1.f,0.f,nullptr,false,false))Atmos.Add(Track);
            }
        }
        if(Atmos.Num()!=3){
            for(auto Track:Atmos)if(IsValid(Track))Track->Stop();
            Atmos.Reset();
            Sound(TEXT("storm"),.221f);
        }
        UE_LOG(LogTemp,Display,TEXT("RAIN_ACOUSTICS %d simultaneous stereo beds"),Atmos.Num());
    }
    if(Play->Shot<0||FParse::Param(FCommandLine::Get(),TEXT("RainCast"))){
        FActorSpawnParameters params;params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Guest=GetWorld()->SpawnActor<ARainWitness>(ARainWitness::StaticClass(),Site(-1.51,0,-1.767),FRotator::ZeroRotator,params);
        if(Guest&&Guest->Ready()){
            Interview=NewObject<URainInterview>(this);
            Interview->Load(this,Guest,Play->bSilent);
        }
    }
    if(!Play->bSilent){
        HeelFalloff=NewObject<USoundAttenuation>(this);
        HeelFalloff->Attenuation.bSpatialize=true;
        // Environmental distance and the door state are applied in StepAt.
        HeelFalloff->Attenuation.bAttenuate=false;
    }
    if(Play->Shot<0&&!Play->bVisit&&FSlateApplication::IsInitialized()){
        Interface=MakeShared<FRainInput>();
        FSlateApplication::Get().RegisterInputPreProcessor(Interface,0);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("RainLocalAI")))LocalAI(true);
    Play->SoundCount=Cues.Num()+(Interview?Interview->Cues.Num():0);
    BindVolume();
    if(Play->bCrossing)SetFlight(true,false,true);
    if(GEngine)GEngine->Exec(GetWorld(),TEXT("DisableAllScreenMessages"));
    UE_LOG(LogTemp,Display,TEXT("RAIN_PLAY loaded %d tagged objects and %d sounds"),Play->Actors.Num(),Cues.Num()+(Interview?Interview->Cues.Num():0));
    auto& C=Play->Chapter;
    C.bRun=Play->bValidation&&FParse::Param(FCommandLine::Get(),TEXT("RainSlice"));
    C.bRun|=Play->bValidation&&FParse::Param(FCommandLine::Get(),TEXT("RainPassage"));
    C.Enabled=C.bRun||(Play->Test<0&&Play->Shot<0&&!Play->bVisit&&!Play->bValidation);
    if(C.Enabled){
        Inscription=Lettering();
        C.bVoyageTest=Play->bValidation&&FParse::Param(FCommandLine::Get(),TEXT("RainPassage"));
#if !UE_BUILD_SHIPPING
        if(C.bVoyageTest&&!Play->ShotDir.IsEmpty()&&FParse::Param(FCommandLine::Get(),TEXT("RainPrintFrames"))){
            // Lossless editorial output only. Bounded PNG workers keep the
            // GPU free to draw the next frame without consuming endless RAM.
            Play->ReviewHandle=UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,[this](int32 W,int32 H,const TArray<FColor>& Data){
                if(!Play||W*H==0||Data.Num()!=W*H)return;
                const auto filename=Play->ShotDir/FPaths::GetCleanFilename(FScreenshotRequest::GetFilename());
                Play->CollectFrames(3);
                Play->Printing.Add(Async(EAsyncExecution::ThreadPool,[W,H,filename,pixels=Data](){
                    TArray64<uint8> png;FImageUtils::PNGCompressImageArray(W,H,pixels,png);
                    return png.Num()>0&&FFileHelper::SaveArrayToFile(png,*filename);
                }));
            });
        }
#endif
        LoadPassage();
        // The articulated actors update BoneSpaceTransforms directly. Keep
        // their shadows live without redrawing every fixed wall lamp per frame.
        for(TActorIterator<AActor> it(GetWorld());it;++it){
            TInlineComponentArray<UPoseableMeshComponent*> bodies;
            it->GetComponents(bodies);
            for(auto* body:bodies)if(IsValid(body)){
                body->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Always;
                body->MarkRenderStateDirty();
            }
        }
        SavePassage(true);
        if(C.bVoyageTest)ChangePassage(0);
        else if(C.bRun)StartCase(false);
        else if(ChapterLoad(false)||Play->Route.started())OpenTitle();
        else ChangePassage(0);
    }else UpdateSet();
}
void ARainPlayer::EndPlay(const EEndPlayReason::Type Reason){
    ChapterSave(true);
#if !UE_BUILD_SHIPPING
    if(Play)Play->CollectFrames(0);
#endif
    if(Play&&Play->ReviewHandle.IsValid())UGameViewportClient::OnScreenshotCaptured().Remove(Play->ReviewHandle);
    if(Play&&Play->Desk)Play->Desk->Exit(nullptr);
    if(Interview)Interview->Leave();
    if(Interface&&FSlateApplication::IsInitialized())FSlateApplication::Get().UnregisterInputPreProcessor(Interface);
    Interface.Reset();
    if(Play)StopEntry();
    if(LocalActor)LocalActor->Enable(false);
    LocalActor.Reset();
    if(Replay)Replay->Stop();
    if(IsValid(TransitVoice))TransitVoice->Stop();
    for(auto Track:Atmos)if(IsValid(Track))Track->Stop();
    Atmos.Reset();
    for(auto track:Ferry)if(IsValid(track))track->Stop();
    Ferry.Reset();
    for(auto track:ChannelBeds)if(IsValid(track))track->Stop();
    ChannelBeds.Reset();ChannelSources.Reset();
    if(IsValid(ThoughtVoice))ThoughtVoice->Stop();
    if(IsValid(ThresholdVoice))ThresholdVoice->Stop();
    if(IsValid(Guest)&&Reason==EEndPlayReason::Destroyed)Guest->Destroy();
    delete Play;Play=nullptr;Super::EndPlay(Reason);
}
void ARainPlayer::Sound(FName Name,float Level,float Pitch){
    if(!Play)return;
#if !UE_BUILD_SHIPPING
    if(Play->Shot>=0&&Play->Shot<4&&Play->Frames>=0)
        UE_LOG(LogTemp,Display,TEXT("RAIN_FOLEY %d %s %.4f %.4f"),Cuts[Play->Shot]+Play->Frames,*Name.ToString(),Level,Pitch);
#endif
#if !UE_BUILD_SHIPPING
    if(Play->bCaptureSound&&Play->Chapter.bVoyageTest)
        UE_LOG(LogTemp,Display,TEXT("CHANNEL_FX %d %s %.6f %.6f"),Play->Chapter.Visits-1,*Name.ToString(),Level,Pitch);
#endif
    if(Play->bVisit)UE_LOG(LogTemp,Display,TEXT("VISIT_SOUND %d %s %.3f %.3f"),Play->VisitFrame,*Name.ToString(),Level,Pitch);
    bool privateVoice=Name.ToString().StartsWith(TEXT("insight"));
    if(privateVoice){
        Play->Recall=0;
        Play->ThoughtTail=Name==FName("insight0")?8.292f:Name==FName("insight1")?6.339f:7.606f;
        if(IsValid(ThoughtVoice))ThoughtVoice->Stop();
        ThoughtVoice=nullptr;Level*=DialogueGain();
    }
    if(Play->bSilent)return;
    if(auto Found=Cues.Find(Name)){
        if(privateVoice)ThoughtVoice=UGameplayStatics::SpawnSound2D(this,Found->Get(),Level,Pitch);
        else UGameplayStatics::PlaySound2D(this,Found->Get(),Level,Pitch);
    }
}
void ARainPlayer::Threshold(float dt,bool interrupt){
    if(!Play||!Guest||!Interview||Play->Shot>=0)return;
    auto& A=Play->Arrival;
    auto& S=Play->Room;
    constexpr int line=RainWalk::Arrival::Line;
    auto change=A.step(dt,S.door[0].t,URainInterview::Take(line).Length,
        interrupt||Play->bAerial||S.target>=0||S.notes||S.survey||Interview->InConversation());
    if(change==RainWalk::Arrival::Change::End){
        if(IsValid(ThresholdVoice))ThresholdVoice->FadeOut(.086f,0.f);
        ThresholdVoice=nullptr;
    }else if(change==RainWalk::Arrival::Change::Start){
        FVector at=Guest->LookAt();
        float gain=.792f*DialogueGain();
        if(Play->bVisit){
            FVector rel=at-View->GetComponentLocation();
            float side=FMath::Clamp(float(View->GetComponentRotation().UnrotateVector(rel).Y/FMath::Max(1.,rel.Size())),-.87f,.87f);
            UE_LOG(LogTemp,Display,TEXT("VISIT_ARRIVAL %d Island_%02d %.4f %.4f"),Play->VisitFrame,line,gain,side);
        }
        if(!Play->bSilent)if(auto wave=Interview->Cues.Find(line)){
            ThresholdVoice=UGameplayStatics::SpawnSoundAtLocation(this,wave->Get(),at,FRotator::ZeroRotator,gain,1.f,0.f,HeelFalloff);
        }
    }
}
void ARainPlayer::StepAt(const FVector& Listener,const FRotator& Look){
    int i=Guest->LastStep;
    if(i<0||i>5)return;
    Guest->LastStep=-1;
    auto& D=*Play;
    if(D.bAerial||D.Room.notes||D.Room.survey||D.Room.target>=0)return;
    FVector foot=Guest->Footfall;
    FVector rel=foot-Listener;
    const float range=rel.Size();
    if(range>890.f)return;
    float volume=.143f*(1.f-RainWalk::fade((range-126.f)/761.f));
    if(FMath::Abs(D.Room.x)>2.43f)volume*=.169f;
    else if(D.Room.z>4.f)volume*=.111f+.889f*RainWalk::fade(D.Room.door[0].t);
    else if(D.Room.z< -4.f)volume*=.68f;
    static constexpr int Choices[]={1,4,2,0,5,3,4,2,5,1,0,3,5,2,0,4,3,1};
    int variation=Choices[D.HeelIndex++%UE_ARRAY_COUNT(Choices)];
    FName Shoe(*FString::Printf(TEXT("StepHeel%d"),variation));
    float pitch=.984f+(i%2?.011f:-.008f)+.004f*variation;
    if(i==0||i==3)volume*=.764f;
    if(i>=4){volume*=.42f;pitch-=.042f;}
    volume*=D.Prefs.coast*.1f;
    if(volume<.003f)return;
    if(D.bVisit){
        float side=FMath::Clamp(float(Look.UnrotateVector(rel).Y/range),-.94f,.94f);
        UE_LOG(LogTemp,Display,TEXT("VISIT_HEEL %d %.4f %.4f %.4f %s"),D.VisitFrame,volume,pitch,side,*Shoe.ToString());
    }
    if(!D.bSilent&&HeelFalloff)if(auto Wave=Cues.Find(Shoe))
        UGameplayStatics::PlaySoundAtLocation(this,Wave->Get(),foot,volume,pitch,0.f,HeelFalloff);
}
bool ARainPlayer::CanSpeak()const{
    return Play&&Play->Chapter.Look.at<0&&!Play->Chapter.menu()&&!Play->Chapter.film()&&Interview&&IsValid(Guest)&&!Play->bAerial&&Play->Room.held<0&&!Play->Room.notes&&!Play->Room.survey&&Play->Room.target<0&&
        Guest->WithinReach(View->GetComponentLocation(),View->GetForwardVector());
}
void ARainPlayer::Tick(float DeltaSeconds){
    Super::Tick(DeltaSeconds);
    if(!Play)return;
    ON_SCOPE_EXIT {
        if(Interface)Interface->EndFrame();
    };
    if(Play->bKeyVisit)KeyboardVisit();
    if(LocalActor){
        LocalActor->Tick();
        Play->Prefs.actor=LocalActor->Enabled();
    }
    auto& S=Play->Room;
    float dt=Play->bKeyVisit?1.f/30.f:FMath::Min(DeltaSeconds,.075f);
    if(Play->Chapter.bRun){dt=1.f/30.f;if(Play->Chapter.bVoyageTest)CheckPassage();else VisitSlice();}
    ON_SCOPE_EXIT { if(Play){FerryMix(dt);ChannelMix(dt);} };
    // One sample for all routes, including the magnified dial. Wall time is
    // independent of physics substeps, frame rate and the camera's capped dt.
    if(Play->Chapter.Enabled){
        auto& V=Play->Route;
        const auto& C=Play->Chapter;
        const bool running=C.active()&&!V.Holding&&!Play->Prefs.open&&Play->Watch.Title<0;
        V.Time+=V.Movement.advance(FPlatformTime::Seconds(),running,C.bRun);
    }
    if(TimepieceInput(dt))return;
    if(ChapterTick(dt))return;
    if(Play->bVisit){
        auto& D=*Play;
        dt=1.f/30.f;
        if(D.Measure>=0&&D.VisitFrame>=0){
            double now=FPlatformTime::Seconds();
            if(D.LastSample>0)D.Timing.Add(now-D.LastSample);
            D.LastSample=now;
            if(D.Timing.Num()==RainWalk::Visit::Duration){
                D.Timing.Sort();
                double run=0.;for(double q:D.Timing)run+=q;
                int n=D.Timing.Num();
                auto extent=FIntPoint::ZeroValue;
                if(GEngine&&GEngine->GameViewport&&GEngine->GameViewport->Viewport)extent=GEngine->GameViewport->Viewport->GetSizeXY();
                D.saveCheck(*FString::Printf(TEXT("Profile-%d.txt"),D.Measure),
                    FString::Printf(TEXT("%dx%d %.0f%% %d updates %.3f s %.2f fps %.2f ms median %.2f ms p95 %.2f ms p99 evidence %d model %d"),
                    extent.X,extent.Y,D.Prefs.percent(),n,run,n/run,D.Timing[n/2]*1000.,D.Timing[95*n/100]*1000.,D.Timing[99*n/100]*1000.,S.seen,int(S.survey)));
                UE_LOG(LogTemp,Display,TEXT("RAIN_BENCH %.0f pct · %d updates · %.3fs · %.2f fps · %.2f ms median · %.2f ms p95 · %.2f ms p99"),D.Prefs.percent(),n,run,n/run,
                   D.Timing[n/2]*1000.,D.Timing[95*n/100]*1000.,D.Timing[99*n/100]*1000.);
            }
        }
        if(D.VisitFrame>=D.VisitEnd){
            if(!FScreenshotRequest::IsScreenshotRequested()){
                UE_LOG(LogTemp,Display,TEXT("VISIT_COMPLETE %d · evidence %d · model %d"),D.VisitFrame,S.seen,int(S.survey));
                FPlatformMisc::RequestExit(false);
            }
            return;
        }
#if !UE_BUILD_SHIPPING
        if(D.bChapterTake)ChapterVisit(D,this);
        else if(D.bInquiryVisit)PracticeInquiry(D,Guest,Interview,CanSpeak());
        else if(D.bPortrait)StartPortrait(D,Guest,Interview,CanSpeak());
        else
#endif
        if(!D.bCrossing){
        auto Keys=RainWalk::Visit::buttons(S,D.Study,D.VisitFrame);
        if(Keys.interaction!=-100){
            UE_LOG(LogTemp,Display,TEXT("VISIT_EVENT %d %d %d %d"),D.VisitFrame,Keys.interaction,S.target,S.seen);
        }
        if(Interview){
            if(Keys.chat){
                if(CanSpeak())Interview->Enter(S.seen,true);
                else UE_LOG(LogTemp,Error,TEXT("VISIT_FAILED actor outside reach"));
            }
            if(Keys.ask)Interview->MenuAction(2);
            if(Keys.leave)Interview->Leave();
        }
        }
    }
#if !UE_BUILD_SHIPPING
    if(Play->Shot>=4){
        if(!FScreenshotRequest::IsScreenshotRequested()){
            UE_LOG(LogTemp,Display,TEXT("RAIN_RECORD COMPLETE"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(Play->Shot>=0){dt=1.f/30.f;Operate(*Play);}
#endif
    Play->Clock+=dt;Play->Recall+=dt;
    if(IsValid(ThoughtVoice)&&(S.withdrawing||(!S.notes&&S.target<0))){
        ThoughtVoice->FadeOut(.143f,0);ThoughtVoice=nullptr;
    }
    bool talking=Interview&&Interview->InConversation();
    if(Interview)Interview->Advance(dt);
    const bool inDesk=Play->Desk->Active();
    Play->Desk->Update(Cast<APlayerController>(Controller),S,Play->Study,dt);
    if(Play->Study.offer&&S.survey&&Interface&&!Interface->Visible)
        Interface->Mode(Cast<APlayerController>(Controller),true,nullptr,true);
#if !UE_BUILD_SHIPPING
    if(Play->bPortrait||Play->bInquiryVisit)RecordLine(*Play,Interview);
#endif
    if(Play->bVisit&&Interview&&Interview->Line!=Play->LastLine){
        Play->LastLine=Interview->Line;
        if(Play->LastLine>=0)UE_LOG(LogTemp,Display,TEXT("VISIT_SOUND %d Island_%02d 0.95 1.00"),Play->VisitFrame,Play->LastLine);
    }
    if(Play->Shot<0&&!talking&&!inDesk&&!Play->bVisit&&!S.grasping())if(auto PC=Cast<APlayerController>(Controller)){
        if(!Play->bInputReady&&PC->PlayerInput){
            PC->SetInputMode(FInputModeGameOnly());
            PC->bShowMouseCursor=false;
            Play->bInputReady=true;
        }
        if(Play->Prefs.open&&Play->Test<0){SettingsKeys(PC);return;}
        auto Down=[PC](FKey K){return PC->IsInputKeyDown(K);};
        auto Hit=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
        if(Hit(EKeys::V))Play->bClean=!Play->bClean;
        if(Hit(EKeys::H)){Play->bHelp=!Play->bHelp;Play->bClean=false;}
        if(!ObservationKeys(PC)&&!WorkbenchKeys(PC,dt)){
        if(Hit(EKeys::Escape)){
            if(S.reading>=0)S.finishRead();
            else if(Play->bAerial)Play->bAerial=false;
            else if(Play->bHelp)Play->bHelp=false;
            else if(S.target<0&&Play->Test<0){
                if(Play->Chapter.Enabled){
                    S.stop();S.guideTime=0;Play->Chapter.Cue=-1;StopEntry();
                    Play->Chapter.go(FEastChapter::Pause);ChapterSave(true);
                    if(Interface)Interface->Mode(PC,true,nullptr,true);
                }else SettingsKeys(PC);
                return;
            }else if(S.target>=0&&!S.withdrawing)S.finishRead();
        }
        if((Hit(EKeys::C)||Hit(EKeys::B))&&S.target<0){SetFlight(true,false,Hit(EKeys::B));}
        if(Hit(EKeys::F))S.torch=!S.torch;
        if(!Play->bAerial&&Play->Test<0){
            float MX=0,MY=0;if(!Interface||Interface->MayTurn())PC->GetInputMouseDelta(MX,MY);
            if(FMath::Abs(MX)+FMath::Abs(MY)>.0001f)S.turn(MX*.89f,MY*.89f);
            S.w=Down(EKeys::W);S.a=Down(EKeys::A);S.s=Down(EKeys::S);S.d=Down(EKeys::D);
            S.left=Down(EKeys::Left);S.right=Down(EKeys::Right);S.up=Down(EKeys::Up);S.down=Down(EKeys::Down);
            S.inspect=Down(EKeys::Z)||Down(EKeys::RightMouseButton);S.fast=Down(EKeys::LeftShift);
            if(Hit(EKeys::G)){
                RainWalk::Observations::guide(S,Play->Study);
                if(Play->Chapter.Enabled&&S.guideTime<=0&&S.target<0&&S.held<0){
                    auto& C=Play->Chapter;
                    C.Status=Play->Study.solved?TEXT("复原完成     P   回看当夜"):
                        Play->Study.needed(S)?TEXT("退回通道再按 G，或打开复原台查看笔录。"):TEXT("已有可供核对的记录     M   复原台");
                    C.Badge=4.48f;
                }
            }
            if((S.reading>=3||(Play->Chapter.Enabled&&S.reading>=0))&&(Hit(EKeys::T)||Hit(EKeys::SpaceBar)))VoiceAction(Hit(EKeys::T));
            if(!Play->Chapter.Enabled&&Hit(EKeys::T)&&S.reading>=0&&S.reading<3)Sound(FName(*FString::Printf(TEXT("insight%d"),S.reading)),.79f);
            bool act=Hit(EKeys::E)||Hit(EKeys::LeftMouseButton);
            if(CanSpeak()&&(Hit(EKeys::T)||(act&&S.interaction()<0))){
                S.stop();S.guideTime=0;Play->bHelp=Play->bClean=false;
                Interview->Enter(S.seen);
            }else if(act)S.action();
        }
        }
    }
    if(Play->bAerial){
        if(Play->bCrossing)Play->Flight=FMath::Max(0.f,Play->VisitFrame/30.f);
        else if(!S.hold){
            const float last=Play->Flight;Play->Flight+=dt;
            if(Play->Study.playback){
                for(float In:{14.92f,28.69f})if(last<In&&Play->Flight>=In)Sound(TEXT("door"),.162f,.735f);
                for(float At:{RainWalk::Winding::FirstImpact,RainWalk::Winding::SecondImpact})
                    if(last<At&&Play->Flight>=At)Sound(TEXT("stop"),.69f,.641f);
            }
        }
        if(Play->Flight>(Play->Study.playback?RainWalk::Winding::Duration:Play->Ride.memory?RainWalk::Transit::Duration:16.44f))
            EndReplay(Play->Study.playback);
        if(Play->Ride.memory)TransitAudio();
    }else {
        float oldX=S.x,oldZ=S.z;
        auto& C=Play->Chapter;
        C.Look.tick(S,Play->Study,dt);
        bool detail=false;
        if(C.Look.at==12&&C.Look.noted&&!C.Look.returning)if(auto PC=Cast<APlayerController>(Controller))
            detail=PC->IsInputKeyDown(EKeys::Z)||PC->IsInputKeyDown(EKeys::RightMouseButton);
        C.AtRest=FMath::Clamp(C.AtRest+dt*(detail?1.58f:-2.46f),0.f,1.f);
        S.update(dt);
        if(S.seen!=Play->Study.lastSeen&&S.count()>=2)Play->Invite=5.24f;
        if(!talking&&!S.notes&&!S.survey&&S.target<0&&S.reading<0)Play->Invite=FMath::Max(0.f,Play->Invite-dt);
        Play->Study.tick(S,dt);
        if(Play->Study.soundTick){
            Play->Study.soundTick=false;Sound(TEXT("stop"),.152f,1.321f);
        }
        if(Play->Study.soundBoard){
            Play->Study.soundBoard=false;Sound(TEXT("stop"),.321f,.744f);
        }
        if(Guest&&Guest->Ready()&&S.target<0&&Play->Test<0){
            float newD=Guest->Distance(Site(S.x,0,S.z));
            if(newD<63.f&&newD<Guest->Distance(Site(oldX,0,oldZ))){S.x=oldX;S.z=oldZ;}
        }
    }
#if !UE_BUILD_SHIPPING
    if(Play->Shot>=0&&(S.stepSound||S.paperSound||S.doorSound))
        UE_LOG(LogTemp,Display,TEXT("RAIN_SFX %d %d %d %d"),Cuts[Play->Shot]+Play->Frames,S.stepSound,(int)S.paperSound,S.doorSound);
#endif
    if(S.doorSound){Sound(S.doorSound==1?TEXT("door"):TEXT("stop"),.541f);S.doorSound=0;}
    if(S.stepSound){
        // Six dry variations for each surface. Use distance-travel contacts,
        // so walking into a closed door cannot play a stationary loop.
        static constexpr int Choices[]={4,1,5,3,2,0,3,4,1,2,5,0,2,1,4,5,0,3};
        int index=Choices[(Play->StrideIndex++)%UE_ARRAY_COUNT(Choices)];
        bool room=FMath::Abs(S.x)>2.48f && S.z> -3.91f;
        const TCHAR* floorTag=S.z>4.02f?TEXT("Wet"):room?TEXT("Cloth"):
            S.fast?TEXT("Run"):S.z< -4.f?TEXT("Wood"):TEXT("Slate");
        float weight=(S.fast?.287f:.242f)*(S.beat%2?.957f:1.022f);
        if(S.inspect||S.grasping())weight*=.813f;
        if(Play->Arrival.active())weight*=.688f;
        Sound(FName(*FString::Printf(TEXT("Step%s%d"),floorTag,index)),
              weight*Play->Prefs.coast*.1f,.982f+.0066f*index);
        S.stepSound=0;
    }
    if(S.paperSound){Sound(TEXT("paper"),.44f);S.paperSound=false;}
    if(S.thought>=0){
        Play->Recall=0;
        if(!Play->Chapter.Enabled)Sound(FName(*FString::Printf(TEXT("insight%d"),S.thought)),.79f);
        S.thought=-1;
    }
    if(!Play->Chapter.Enabled)Threshold(dt,false);
    CheckShot();ReadEntry(dt);UpdateSet();
    if(Play->ThoughtTail>0)Play->ThoughtTail=(S.withdrawing||(!S.notes&&S.target<0))?0.f:Play->ThoughtTail-dt;
    bool voice=(Interview&&(Interview->Line>=0||Interview->State==URainInterview::EBeat::Answer||Interview->State==URainInterview::EBeat::OwnLine))||Play->ThoughtTail>0||Play->Reader.Playing||Play->Ride.lastLine>=0||Play->Arrival.active();
    auto& water=Play->Coast;
    water.advance(S,dt,Play->bAerial,Play->Study.playback,voice,Play->Ride.seated);
    for(int i=0;i<Atmos.Num();i++)if(IsValid(Atmos[i]))Atmos[i]->SetVolumeMultiplier(water.track[i]*.1f*Play->Prefs.coast);
#if !UE_BUILD_SHIPPING
    if(Play->bVisit&&Play->VisitFrame>=0&&(Play->VisitFrame%6==0||Play->VisitFrame==Play->VisitEnd-1))
        UE_LOG(LogTemp,Display,TEXT("VISIT_BED %d %.5f %.5f %.5f"),Play->VisitFrame,water.track[0],water.track[1],water.track[2]);
#endif
#if !UE_BUILD_SHIPPING
    if(Play->Shot>=0)Capture(*Play);
#endif
    if(Play->bVisit){
        auto& D=*Play;
        int n=D.VisitFrame++;
        if(D.Measure<0&&n>=D.VisitStart&&(n%D.Stride==0||n==D.VisitEnd-1)){
            if(D.ShotDir.IsEmpty())D.ShotDir=FPaths::ProjectSavedDir()/TEXT("Screenshots");
            FString Path=D.ShotDir/FString::Printf(TEXT("%04d.png"),n);
            FScreenshotRequest::RequestScreenshot(Path,true,false,false);
            if(n%60==0)UE_LOG(LogTemp,Display,TEXT("VISIT_FRAME %d %.3f %.3f %d %d"),n,S.x,S.z,S.target,int(CanSpeak()));
        }
    }
}
void ARainPlayer::UpdateSet(){
    FRainRuntime& D=*Play;
    auto& S=D.Room;
    for(int n=0;n<2;n++){
        // Keep the gate closed in the cable-car memory, independently
        // of any progress the player has made in the present.
        const bool locked=D.bAerial&&!D.Study.playback;
        const FLever handle(S.door[0],0,n?1:-1,locked?0.f:S.door[0].t);
        D.Place(n?TEXT("SM_GateR"):TEXT("SM_GateL"),handle.Hinge,handle.Swing);
        D.Place(n?TEXT("SM_LeverR"):TEXT("SM_LeverL"),handle.Stem,handle.rotation());
    }
    for(int i=0;i<4;i++){
        const FLever handle(S.door[i+1],i+1,1,S.door[i+1].t);
        D.Place(FName(Studies[i]),handle.Hinge,handle.Swing);
        D.Place(FName(StudyGrips[i]),handle.Stem,handle.rotation());
    }
    double shuttle=D.bAerial?41.-40.9*RainWalk::fade((D.Flight-2.4f)/13.72f):24.47+18.27*FMath::Cos(.137*D.Clock);
    if(D.Study.playback)shuttle=8.+32.*RainWalk::fade((D.Flight-2.17f)/7.62f);
    D.Place(TEXT("SM_Cabin"),Site(shuttle,2-2.42*FMath::Sin(PI*shuttle/88),6.7),FRotator(.684*FMath::Sin(D.Clock*1.8),0,0).Quaternion());
    double wet=FMath::Fmod(1431.*D.Clock,8900.);
    D.Place(TEXT("SM_Rain"),FVector(0.,-.173*wet,-wet));
    D.Place(TEXT("RainLoop"),FVector(0.,-.173*(wet-8900.),8900.-wet));
    const bool Cutout=D.Study.playback&&D.Review.view(D.Flight)==RainWalk::Winding::Section;
    Section->SetVisibility(Cutout);
    Tablet->SetVisibility(D.Study.solved&&(D.Study.playback||S.survey));
    D.Visible(TEXT("SM_Maquette"),!Cutout);
    D.Visible(TEXT("SM_Atelier"),!Cutout);
    D.Visible(TEXT("SM_BlackPlate"),!D.Study.solved);
    D.Visible(TEXT("SM_Porch"),!D.Chapter.Enabled&&!D.bAerial);
    D.Visible(TEXT("SM_GiantExterior"),D.bAerial);
    D.Visible(TEXT("SM_Investigation"),!D.bAerial);
    D.Visible(TEXT("SM_Glove"),false);D.Visible(TEXT("SM_Cuff"),false);
    D.Visible(TEXT("SM_Logbook"),!(S.seen&8)||S.target==3);
    D.Visible(TEXT("SM_Seal"),!(S.seen&16)||S.target==4);
    if(auto anchor=D.Rest.Find(TEXT("SM_HandIV"))){
        float t=D.Clock;
        float inspect=S.target==1?S.approach*(S.withdrawing?1-S.back:1):0;
        float active=RainWalk::fade((inspect-.45f)/.53f);
        double turn=.026*FMath::Sin(2.13*t)+active*(.641+.085*FMath::Sin(6.37*t))+.167*FMath::Sin(t*.653);
        D.Place(TEXT("SM_HandIV"),anchor->GetLocation(),FQuat(FVector::RightVector,turn));
    }
    D.FocusPlane=0.f;D.BlurFraction=0.f;
    FVector cam=Site(S.x,1.693+S.bob,S.z);
    FRotator gaze(FMath::RadiansToDegrees(S.pitch),FMath::RadiansToDegrees(S.yaw),FMath::RadiansToDegrees(S.bank));
    float fov=90.-44.*RainWalk::fade(S.focus);
    PushLever(cam,gaze,fov);
    SearchCase(cam,gaze,fov);
    if(S.survey||S.notes)DisplayVolume(cam,gaze,fov);
    else if(D.bAerial&&D.Study.playback)AnimateStructure(cam,gaze,fov);
    else if(D.bAerial){
        float t=D.Flight;
        float a=RainWalk::fade(t/13.67f),b=RainWalk::fade((t-7.51f)/8.93f);
        double R=62.-45.*a+4*b;
        double arc=-.87+1.93*a-.33*b;
        cam=Site(R*FMath::Sin(arc),-31.+47.*a-12.*b,7.+R*FMath::Cos(arc));
        FVector at=Site(6.+4*FMath::Sin(PI*a)-5.*b,-10.+14.*a-2.*b,1.96+2*b);
        // Skim the wave crests first. The view then sweeps across the headland into the cable.
        float start=1.f-RainWalk::fade((t-.32f)/5.32f);
        float pan=1.f-RainWalk::fade(t/4.47f);
        cam=FMath::Lerp(cam,Site(-35.3+2.04*t,-53.79+.616*t*t-.387*FMath::Sin(t*1.46),65.4-3.96*t),start);
        at=FMath::Lerp(at,Site(48.,-52.81+1.071*t,69.-6.27*t),pan);
        gaze=(at-cam).Rotation();gaze.Roll=1.46*FMath::Sin(t*.452)-4.37*start*FMath::Sin(t*.943);
        fov=68.f+11.f*a-6.f*b+5.81f*pan;
    }else if(S.target>=0&&S.target<RainWalk::Walk::Caddy){
        int j=S.target;
        bool bPaper=j>=3;
        float t=S.approach,u=S.withdrawing?RainWalk::fade(S.back):0;
        float view=RainWalk::fade(t/(bPaper?.318f:.828f))*(1-u);
        float take=j==4?RainWalk::fade((t-.57f)/.348f):RainWalk::fade((t-.545f)/.344f);
        float study=(j==1&&t>.712f)?RainWalk::fade((D.Recall-.064f)/1.41f):0.f;
        FVector C=Camera[j];
        if(j==1)C=FMath::Lerp(C,Site(.771,2.127,.594),study);
        FVector mark=j==1?FMath::Lerp(Evidence[1],Site(1.896,2.32,.79),study):Evidence[j];
        FVector to=mark-C;
        FRotator aim=to.Rotation();
        if(bPaper)aim=FMath::Lerp(aim,FRotator(j==3?-14.8:-5.84,j==3?180:0,0),take);
        else aim.Yaw+=j==1?1.64+10.03*study:11.6;
        if(!bPaper){
            C.Z+=.554*FMath::Sin(1.77*S.time);
            aim.Yaw+=.377*FMath::Sin(S.time*1.46);
            aim.Pitch+=.183*FMath::Cos(S.time*.94);
        }
        gaze=FQuat::Slerp(gaze.Quaternion(),aim.Quaternion(),view).Rotator();
        cam=FMath::Lerp(cam,C,view);if(j==2)cam.Z+=8.7*FMath::Sin(PI*view);
        fov=FMath::Lerp(fov,bPaper?79.f-7.5f*take:75.f,view);
        if(bPaper)Archive::FHandwork::Paper(D,RightGlove.Get(),RightSleeve.Get(),cam,gaze,fov);
    }
#if !UE_BUILD_SHIPPING
    if(D.Shot>=0)Travel(D,cam,gaze,fov);
#endif
    const bool separateCast=D.Chapter.Enabled&&D.Route.active()&&D.Route.State!=Voyage::Stage::Tour;
    // The saloon and companion sequences manage their own actor visibility.
    // Avoid unregistering and revealing the same mesh once per render frame.
    if(separateCast&&Guest&&!D.Route.islandRide()&&((!D.Route.ship()&&!D.Route.patrol())||
       D.Chapter.Mode==FEastChapter::Title))Guest->SetActorHiddenInGame(true);
    if(!separateCast&&Guest&&Guest->Ready()){
        Guest->SetActorHiddenInGame((D.bAerial&&(D.Study.playback||!D.Ride.available))||S.survey||S.notes);
        const int proof=D.Mark();
        const bool portrait=proof>=76&&proof<=83;
        const bool reaction=proof>=121&&proof<=126;
        float sample=-1.f;int test=D.Test>=97?proof:D.Test;
        if(portrait)test=proof<=80?11:proof<=82?12:13;
        if(test==100)test=17;
        if(reaction)test=11;
        if(test==3)sample=.93f;
        if(test>=11&&test<=14)sample=test==11?6.89f:test==12?9.224f:test==13?4.39f:18.93f;
        if(test>=15&&test<=18)sample=7.35f+FMath::Fmod(.017f*D.Frames,.581f);
        FRainArticulation lips=test==11?FRainArticulation(.192f,.046f,.152f):Interview?Interview->Mouth():FRainArticulation{};
        if(portrait){
            // Locked samples of the real blink, speech and arm animation.
            constexpr float sec[]={6.438f,6.556f,6.614f,6.685f,6.814f,8.925f,9.27f,9.326f};
            constexpr float jaw[]={0.f,.181f,.414f,.617f,.946f,0.f,0.f,0.f};
            sample=sec[proof-76];
            lips=FRainArticulation(jaw[proof-76],proof==79?.813f:0.f,proof==77?.686f:0.f,0.f);
        }
        const bool railStudy=proof>=84&&proof<=88;
        if(railStudy){
            constexpr float times[]={.37f,.59f,.98f,1.49f,19.74f};
            sample=times[proof-84];
            cam=FVector(-301.,7.,169.);
        }
        // Fixed samples of the actual conversation beats at an identical angle.
        constexpr int beats[]={-3,23,47,54,21,51};
        constexpr float beatTime[]={.618f,1.42f,2.033f,.331f,1.563f,3.696f};
        const int sampleBeat=reaction?proof-121:0;
        if(reaction){sample=6.49f;lips=FRainArticulation();}
        const bool hello=D.Arrival.active();
        bool speaking=D.Chapter.Enabled&&D.Reader.Playing&&
            ((D.Reader.Current==36&&(D.Reader.Segment()==0||D.Reader.Segment()==2))||D.Reader.Current==37);
        if(speaking){
            const auto& keys=D.Chapter.Lips[D.Reader.Current-35];
            lips=FRainArticulation::At(keys.GetData(),keys.Num()/4,D.Reader.Time);
        }
        if(D.Chapter.Mode==FEastChapter::Closing){
            // The companion faces the same side of the compass as the lens.
            // Keep the head on a quiet, forward-moving part of her idle.
            sample=7.033f+FMath::Min(3.42f,.16f*D.Reader.Time);
            cam=FVector(-69.,-109.,157.);
        }
        if(hello)lips=URainInterview::SpokenLevel(RainWalk::Arrival::Line,D.Arrival.time);
        if(!S.notes&&!S.survey&&!D.bAerial)Guest->Perform(D.Shot>=0?1.f/30.f:FMath::Clamp(GetWorld()->DeltaTimeSeconds,0.001f,.075f),cam,hello||speaking||D.Chapter.Mode==FEastChapter::Closing||test==11||(Interview&&Interview->Listening()),lips,sample,
                reaction?beats[sampleBeat]:hello||speaking?54:(Interview?Interview->Performance():-1),reaction?beatTime[sampleBeat]:speaking?D.Reader.Time:hello?D.Arrival.time:(Interview?Interview->ActingTime():0.f));
#if !UE_BUILD_SHIPPING
        if(D.bPortrait)PortraitCamera(D,Guest,cam,gaze,fov);
#endif
        if(Interview)Interview->Aim(cam,gaze,fov);
        StepAt(cam,gaze);
        if(railStudy){
            bool wide=proof==84||proof==88;
            cam=wide?FVector(323.,-118.,144.):FVector(251.,-199.,147.);
            FVector study=wide?FVector(179.,-178.,135.):FVector(192.4,-211.,138.3);
            gaze=(study-cam).Rotation();fov=wide?63.f:33.f;
            D.FocusPlane=FVector::Dist(cam,study);D.BlurFraction=wide?.0036f:.0023f;
        }
        if(test>=11&&test<=14){
            auto focus=Guest->LookAt();
            cam=focus+(test==11?FVector(-102.,53.,4.):test==12?FVector(-154.,35.,-9.):test==13?FVector(-99.,214.,-39.):FVector(-68.,105.,-11.));
            if(test==13)focus.Z-=49.;
            if(test==12)focus.Z-=19.;
            gaze=(focus-cam).Rotation();
            fov=test==11?30.3f:test==13?78.f:54.f;
        }
    }
    if(D.Mark()>=101&&D.Mark()<=118){
        // Inspection lenses at player height, and two low views to examine
        // the cloth edges and contact shadows. Never used by walking controls.
        struct ViewMark {FVector Eye,Point;float Fov;};
        static const ViewMark roomMarks[]={
            {{332.,-503.,166.},{-325.,-480.,62.},87.},
            {{266.,-518.,156.},{-256.,-411.,73.},78.},
            {{-66.,-512.,164.},{-282.,-372.,93.},65.},
            {{-202.,-454.,155.},{-295.,-356.,94.},63.},
            {{-242.,-429.,128.},{-301.,-347.,92.},48.},
            {{272.,-461.,143.},{182.,-330.,19.},64.},
            {{233.,-487.,68.},{148.,-508.,10.},84.},
            {{191.,-421.,86.},{79.,-342.,23.},86.},
            {{-73.,-544.,155.},{-292.,-655.,86.},65.},
            {{-90.,-560.,156.},{54.,-671.,139.},61.},
            {{-301.,-509.,162.},{340.,-505.,94.},80.},
            {{413.,-454.,169.},{-294.,-480.,77.},79.},
            {{-168.,-616.,109.},{-281.,-664.,46.},58.},
            {{-251.,-441.,129.},{-284.,-426.,86.},41.},
            {{-223.,-562.,171.},{-277.,-710.,163.},65.},
            {{151.,-997.,162.},{-281.,-991.,79.},78.},
            {{145.,503.,161.},{-290.,511.,88.},77.},
            {{149.,1005.,166.},{-279.,970.,79.},74.}
        };
        const auto& v=roomMarks[D.Mark()-101];
        cam=v.Eye;gaze=(v.Point-cam).Rotation();fov=v.Fov;
    }
    if(D.bAerial&&!D.Study.playback)D.Lighting(true);
    PlaceCabin(cam,gaze,fov);
    ChapterScene(cam,gaze,fov);
    if(D.Chapter.Enabled)DrawPassageView(D.Chapter.bRun?1.f/30.f:FMath::Min(.075f,GetWorld()->GetDeltaSeconds()),cam,gaze,fov);
    if(Guest&&Interview&&Interview->InConversation()){
        D.FocusPlane=FMath::Max(35.,FVector::Dist(cam,Guest->LookAt())-2.7);
        D.BlurFraction=.0107f*RainWalk::fade((Interview->Blend-.121f)/.798f);
    }
    if(Guest&&(D.Mark()==11||(D.Mark()>=76&&D.Mark()<=80))){
        D.FocusPlane=FVector::Dist(cam,Guest->LookAt())-3.3;
        D.BlurFraction=.0086f;
    }
    // Hold the focal plane on the eyes, the paper or the pitch point. Scale the lens
    // opening with focal length to protect text and facial detail at long focal lengths.
    auto& Lens=View->PostProcessSettings;
    const bool fine=S.held>=0||S.target>=3||D.Chapter.Look.at>=0;
    Lens.bOverride_MotionBlurAmount=fine||D.Chapter.Enabled;
    // The prologue cuts between a moving deck and a fixed shore. A shutter
    // spanning that change projects the just-departed rig into the sky.
    // Use the same shutter while the ship passes to first person. On Metal,
    // switching motion-vector passes at the title could flash green tiles.
    Lens.MotionBlurAmount=D.Route.active()?0.f:fine?.057f:D.Chapter.film()?.211f:.123f;
    bool distant=D.bAerial&&(D.Study.playback?(D.Review.view(D.Flight)==RainWalk::Winding::Elevation):!D.Ride.seated);
    float bias=distant?(D.Study.playback?.874f:.695f):0.f;
    Lens.bOverride_AutoExposureBias=distant||D.Prefs.brightness!=0;
    if(D.Chapter.Mode==FEastChapter::Opening){
        Lens.bOverride_AutoExposureBias=true;
        if(D.Chapter.Shot==5||D.Chapter.Shot==6)bias-=1.31f;
        if(D.Chapter.Shot>=7)bias+=.37f;
    }
    if(D.Route.active()&&D.Chapter.Mode!=FEastChapter::Title){Lens.bOverride_AutoExposureBias=true;bias+=D.Route.ship()?-.154f:D.Route.bright()?(D.Route.islandRide()?-.201f:.085f):D.Route.inverted()?-1.37f:.54f;}
    if(D.Chapter.Mode!=FEastChapter::Title){
        if(D.Route.leaving()&&D.Route.Departure>=.91f)bias=-.452f;
        if(D.Route.State==Voyage::Stage::Storm){
            if(D.Route.T<Voyage::FCrossingRide::NightLead)bias=.192f;
            else if(D.Route.alighted())bias=-.581f;
        }
        if(D.Route.State==Voyage::Stage::Land&&D.Route.alighted())bias+=.073f;
    }
    Lens.AutoExposureBias=-.08f+.192f*D.Prefs.brightness+bias;
    bool optical=D.FocusPlane>3.f&&D.BlurFraction>.00015f;
    Lens.bOverride_DepthOfFieldFocalDistance=optical;
    Lens.bOverride_DepthOfFieldSensorWidth=optical;
    Lens.bOverride_DepthOfFieldFstop=optical;
    if(optical){
        float focal=18.f/FMath::Tan(FMath::DegreesToRadians(fov*.5f));
        Lens.DepthOfFieldFocalDistance=D.FocusPlane;
        Lens.DepthOfFieldSensorWidth=36.f;
        Lens.DepthOfFieldFstop=FMath::Clamp(focal*focal/(36.f*D.FocusPlane*10.f*D.BlurFraction),1.87f,32.f);
    }
    if(!D.Route.active()&&D.Test<0&&D.Shot<0&&!D.Chapter.film()&&!D.Chapter.menu()){
        int mode=S.notes?FGazeChange::Book:S.survey?FGazeChange::Model:!D.bAerial?FGazeChange::Room:
                 D.Study.playback?FGazeChange::Replay+D.Review.view(D.Flight):
                 D.Ride.seated?FGazeChange::Boat:FGazeChange::Air;
        float dt=D.bVisit?1.f/30.f:FMath::Clamp(GetWorld()->GetDeltaSeconds(),.001f,.075f);
        if(D.Bridge.step(mode,dt,cam,gaze,fov))CameraCut();
    }
    SetActorLocationAndRotation(cam,gaze);
    View->SetFieldOfView(fov);
    // Hold the torch low against the reveal. Rain stays lit by the exterior
    // lanterns, never by a near-field cone striking its own glass.
    const bool through=D.Route.patrol()&&D.Route.Exam>=0&&D.Route.Exam<4;
    Flash->SetAffectTranslucentLighting(!through);
    Flash->SetVolumetricScatteringIntensity(through?.096f:.354f);
    Flash->SetSpecularScale(through?.21f:.784f);
    Flash->SetIntensity(D.Route.inverted()?(D.Route.Grip>=0?18.f:through?54.f:70.f):436.f);
    Flash->SetVisibility(((S.torch&&!D.Chapter.film())||(D.Chapter.Mode==FEastChapter::Opening&&D.Chapter.Shot>=5&&D.Chapter.Shot<=6))&&!D.bAerial&&!S.survey&&!S.notes&&!(Interview&&Interview->InConversation()));
}

void ARainPlayer::CheckShot(){
    auto& R=*Play;
    if(R.Test<0)return;
    int Shot=R.Mark();
    auto& S=R.Room;
    ++R.Frames;
    if(R.Frames==72&&R.Step==0){
        int n=0,valid=0,all=0;
        for(auto& item:R.Actors)if(auto Obj=item.Value.Get()){
            UStaticMeshComponent* Mesh=Obj->GetStaticMeshComponent();
            if(Mesh->HasValidNaniteData())++valid;
            if(auto Proxy=Mesh->GetSceneProxy()){++all;if(Proxy->IsNaniteMesh())++n;}
        }
        R.GoodMeshes=valid;
        UE_LOG(LogTemp,Display,TEXT("RAIN_GEOMETRY %d active Nanite primitives / %d total · %d assets with clusters"),n,all,valid);
    }
    if(R.Frames==1){
        R.RestoreInside();R.Lighting(false);
        if(Interview&&Interview->Listening()){Interview->Leave();Interview->Blend=0.f;}
        R.Desk->Exit(nullptr);R.Desk->Attention=0;
        S=RainWalk::Walk();R.Study=RainWalk::Instrument();
        R.bAerial=false;R.Ride.begin(false);
        if(Shot==2){S.z=5.17f;S.yaw=.19;S.pitch=.015;}
        if(Shot>=3&&Shot!=7&&Shot!=8){S.door[0].t=1;S.door[0].opening=true;S.x=0;S.z=2.68;S.pitch=-.082;}
        if(Shot==4){S.z=-5.117;S.yaw=-1.485;S.pitch=-.053;}
        if(Shot==5){S.z=-2.92;S.x=-5;S.yaw=3.11;S.door[2].t=1;S.torch=true;}
        if(Shot==6){S.z=-5.114;S.x=-5;S.yaw=.12;S.seen=7;S.door[2].t=1;S.action();}
        if(Shot>=11){S.x=-.91;S.z=.87;S.yaw=-.516;}
        if(Shot==12||Shot==14||(Shot>=81&&Shot<=83)){S.x=2.044;S.z=2.53;S.pitch=-.21;}
        if(((Shot>=15&&Shot<=18)||Shot==100)&&Interview){
            if(Interview->Listening())Interview->Leave();
            S.x=-.24;S.z=1.22;S.yaw=-.735;
            Interview->Enter(Shot==16?1:0,true);
            if(Shot==16){Interview->MenuAction(0);}
            if(Shot==100){R.bClean=false;Interview->FreeQuestion(TEXT("刚才你为什么把手放在铜环上？"));}
            if(Shot==17)Interview->FreeQuestion(TEXT("我从门口就觉得你很眼熟。你还记得我吗？"));
            if(Shot==18)Interview->OpenEditor();
        }
        if(Shot==7){R.bAerial=true;R.Flight=5.77f;}
        if(Shot==8){R.bAerial=true;R.Flight=14.56f;}
        if(Shot==9){S.x=-4.91f;S.z=-2.979f;S.yaw=3.14;S.door[2].t=1;S.seen=3;S.action();}
        if(Shot==10){S.x=-4.99f;S.z=2.71f;S.yaw=3.14;S.door[2].t=1;S.seen=7;S.action();}
        R.bClean=(Shot!=1&&Shot<15)||(Shot>=28&&Shot!=100);
        if(Shot>=28&&Shot<=34){
            S.seen=7;S.door[2].t=1;S.door[2].opening=true;
            S.x=-5.;S.z=Shot==28?.874f:Shot==29?3.217f:Shot==30?2.71f:Shot==33?3.239f:2.748f;
            S.yaw=PI;S.pitch=Shot==28?.129f:Shot==33?-.28f:.01f;
            if(Shot==30){S.x=5.44f;S.yaw=3.42f;}
            if(Shot==34){S.action();S.approach=1;S.reading=S.target;}
        }
        if(Shot>=157&&Shot<=160&&Interview){
            R.bClean=false;S.seen=7;S.x=-.24;S.z=1.22;S.yaw=-.735;
            Interview->Enter(S.seen,true);Interview->Blend=1;
            if(Shot==158)Interview->ShowRecords(false);
            if(Shot==159)Interview->Present(1);
            if(Shot==160)Interview->ShowRecords(true);
        }
        if(Shot>=175&&Shot<=186){
            auto& Q=R.Study;
            StopEntry();R.bClean=false;S.seen=Q.lastSeen=31;
            Q.solved=Q.afterword=Q.keepsake=true;
            if(Shot<185){
                S.notes=true;Q.index=Q.previous=(Shot-175);Q.entered=2;
                Q.autoRead=Q.index>=6&&Q.index<=8;
            }else{
                S.reading=S.target=Shot==185?3:4;S.approach=1;S.x=-5;
                S.z=Shot==185?2.71f:-5.114f;S.yaw=Shot==185?PI:.12f;
            }
        }
        if(Shot>=169&&Shot<=174){
            auto& Q=R.Study;
            R.bClean=false;S.seen=Q.lastSeen=7;Q.model(S);Q.entered=2;
            Q.sightline(S);Q.lean=1;
            Q.body=S.goal=S.swing=(Shot==173?0:Shot==174?PI:(Shot-169)*PI/2.f);
            Q.level=Shot>=173?-5.54f:0.f;
            if(Shot==171||Shot==174)Q.board=Q.stopAt;
        }
        if(Shot>=161&&Shot<=168){
            R.bClean=false;
            auto& Q=R.Study;
            S.seen=Q.lastSeen=(Shot==167?12:Shot==168?18:Shot==161?3:7);
            Q.model(S);Q.entered=1.8f;
            if(Shot>=163&&Shot<=167){Q.body=S.goal=S.swing=PI;Q.board=Q.stopAt;}
            Q.mark(S,Shot==167?2:Shot==168?1:0);
            Q.mark(S,Shot==167?3:Shot==168?4:Shot<=162?1:2);
            if(Shot>161){
                R.Desk->Open(nullptr,S,Q,true);R.Desk->Attention=1;
                if(Shot==162)R.Desk->Type(nullptr,false,TEXT("我记得那晚我们试过两边的把手。门始终没开，所以我先猜是锁坏了。"));
                if(Shot==163)R.Desk->Speak(TEXT("我们试过门，可两边都压不动。我觉得门肯定从里面反锁了。"),Q);
                if(Shot==164)R.Desk->InspectTestimony();
                if(Shot==165)R.Desk->Speak(TEXT("整座馆倒悬着，机关让门柄朝上才灵，人被黑垫掩在底下。"),Q);
                if(Shot==166)R.Desk->Speak(TEXT("房间上下颠倒，地板遮住了人，门把手应该上提。"),Q,true);
                if(Shot==167)R.Desk->Speak(TEXT("报告中的死亡时间早于我们到馆。"),Q);
                if(Shot==168)R.Desk->Speak(TEXT("我认为船票和表盘已经说明了当晚的事。"),Q,true);
            }
        }
        if(Shot>=19&&Shot<=27){
            auto& Q=R.Study;
            S.seen=Q.lastSeen=Shot==19?0:31;
            if(Shot==21||Shot==22){Q.book(S);Q.index=3;Q.previous=2;}
            else if(Shot<=24){
                Q.model(S);
                if(Shot==20){Q.body=S.swing=S.goal=PI/2;Q.heading=.172f;Q.lift=.41f;}
                if(Shot==23){Q.mark(S,0);Q.mark(S,2);Q.explain(S,"馆上下颠倒，把手上提，地板挡住人。");}
                if(Shot==24){Q.body=S.swing=S.goal=PI;Q.board=11.68f;Q.mark(S,2);Q.mark(S,3);Q.explain(S,"事发早于夜访，馆上下颠倒，板子挡住人。");Q.submitCase(S);}
            }else {Q.solved=true;SetFlight(true,true);}
            Q.entered=1.5;
        }
    }
    if(Shot>=202&&Shot<=215){
        R.bClean=false;
        S.door[2].t=1;S.door[2].opening=true;
        S.x=-4.201;S.z=-2.661;S.yaw=2.063;S.pitch=-.974f;
        S.seen=R.Study.lastSeen=3;
        if(Shot==202){
            if(S.interaction()!=10)UE_LOG(LogTemp,Error,TEXT("RAIN_CADDY not reachable"));
        }else{
            constexpr float Reach[]={.177,.301,.399,.454,.544,.612,.714,.778,.831,.932,1,1,1};
            S.searchAgain=Shot==215;S.target=RainWalk::Walk::Caddy;S.approach=Reach[Shot-203];
            if(Shot>=213){S.collectedLetter=true;S.reading=S.target;}
            if(Shot==214){S.withdrawing=true;S.reading=-1;S.back=.347f;}
        }
    }
    if(Shot>=187&&Shot<=201){
        R.bClean=false;
        constexpr float Key[]={1.12f,7.15f,9.346f,12.85f,14.16f,15.63f,17.84f,19.117f,20.88f,23.73f,26.12f,28.631f,30.423f,32.124f,34.16f};
        R.bAerial=R.Study.solved=R.Study.playback=true;R.Flight=Key[Shot-187];R.Review.select(0);
    }
    if(Shot==7||Shot==8){R.bAerial=true;R.Flight=Shot==7?5.77f:14.56f;}
    if(Shot>=60&&Shot<=65&&Interview){
        R.bClean=false;R.Prefs.open=false;
        S.x=-.24;S.z=1.22;S.yaw=-.735;
        if(R.Frames==1){
            constexpr int discoveries[]={0,0,7,23,31,0};
            constexpr int choice[]={2,2,0,1,0,0};
            constexpr int expected[]={4,4,0,2,0,0};
            const int j=Shot-60;
            Interview->Answered=j<2?RainWalk::Conversation::flag(4):j==5?RainWalk::Conversation::flag(0):0;
            Interview->Enter(discoveries[j],true);
            int topic=Interview->Option(choice[j]);
            UE_LOG(LogTemp,Display,TEXT("RAIN_FOLLOWUP %d expected %d"),topic,expected[j]);
            if(topic!=expected[j])UE_LOG(LogTemp,Error,TEXT("Unreachable character reply"));
            if(j)Interview->MenuAction(choice[j]);
        }
        Interview->Blend=1.f;
        if(Interview->State==URainInterview::EBeat::Question)Interview->Time=Interview->Length+1;
        if(Interview->State==URainInterview::EBeat::Reply)Interview->Time=FMath::Min(.943f,Interview->Time);
    }
    if(Shot>=66&&Shot<=75){
        constexpr float times[]={.41f,2.4f,4.695f,5.69f,9.35f,11.5f,14.13f,15.09f,17.98f,14.81f};
        R.bAerial=true;R.Flight=times[Shot-66];R.Ride.select(Shot!=75);R.bClean=Shot!=68&&Shot!=71;
        if(Shot==69)R.Ride.look(8,-5,.49f,R.Flight);
        if(Shot==71)R.Ride.look(85,1,0,R.Flight);
        if(Shot==69||Shot==71){R.Ride.zoom=Shot==69?.49f:.11f;R.Ride.yaw=Shot==69?49.:46.;R.Ride.tilt=-5.;}
    }
    if(Shot==59){R.Prefs.open=true;R.Prefs.focus=3;R.bClean=false;S.x=0;S.z=2.87;S.yaw=.27;}
    if(Shot>=49&&Shot<=58){
        constexpr float seconds[]={6.1f,7.349f,8.35f,14.49f,15.33f,9.41f,9.41f,9.41f,9.41f,16.475f};
        R.bClean=true;
        R.bAerial=R.Study.playback=R.Study.solved=true;
        R.Flight=seconds[Shot-49];
        R.Review.select(Shot<54||Shot==58?0:Shot-53);
    }
    if(Shot>=131&&Shot<=148){
        R.bClean=true;
        constexpr float Pose[]={.146f,.206f,.253f,.297f,.345f,.429f,.534f,.603f,.711f};
        const int id=Shot<140?0:2;
        S.held=id;S.x=S.standX(id);S.z=S.standZ(id);
        S.yaw=id?PI:0.;S.pitch=id?-.185f:.061f;
        S.door[id].opening=true;S.door[id].t=Pose[(Shot-131)%9];
    }
    if(Shot>=151&&Shot<=156){
        R.bClean=true;S.notes=true;S.seen=31;
        R.Study.leaf=1;R.Study.previous=R.Study.index=Shot-151;
        R.Study.entered=1.;
    }
    if(Shot>=40&&Shot<=48){
        R.bClean=true;S.seen=7;
        if(Shot<43){
            S.x=-4.934f;S.z=-5.28f;S.yaw=2.811;S.pitch=-.389f;
            S.door[2].t=Shot==40?0.f:Shot==41?.429f:.893f;
            if(Shot==41){S.held=2;S.door[2].opening=true;S.x=S.standX(2);S.z=S.standZ(2);}
            S.focus=Shot==42?.173f:.849f;
        }else{
            constexpr float Reach[]={0,.254f,.381f,.481f,.659f,.925f};
            S.x=-4.99f;S.z=-5.114f;S.yaw=.164f;S.pitch=-.216f;
            S.target=4;S.reading=-1;S.withdrawing=false;S.approach=Reach[Shot-43];
        }
    }
    if(Shot>=101&&Shot<=118){
        R.bClean=true;S.x=-5.;S.z=-3.;S.seen=3;
        S.door[2].t=1.f;S.door[2].opening=true;
    }
    if(Shot>=35&&Shot<=39){
        R.bClean=false;
        if(Shot==39)S.seen=7;
        S.target=S.reading=Shot==35?0:Shot==39?2:1;
        S.approach=1;S.withdrawing=false;R.Recall=Shot==36?.024:Shot==37?1.71:5.21;
    }
    if(Shot==31||Shot==32){R.bAerial=true;R.Flight=Shot==31?.41:2.91;}
    if(Shot==22)R.Study.leaf=.418f;
    if(Shot>=25&&Shot<=27){R.bAerial=R.Study.playback=true;R.Flight=Shot==25?13.71f:Shot==26?9.424f:16.24f;}
    if(Shot==6||Shot==9||Shot==10){S.approach=1;S.reading=S.target;}
    int FrameCount=(R.Step==0?90:37);
    if(Shot>=175&&Shot<=186&&R.Reader.Current>=0&&R.Frames==FrameCount-10)
        R.Reader.Time=(Shot==181?.328f:Shot==182?.721f:Shot>=183?.928f:.33f)*Journal::Pages[R.Reader.Current].Duration;
    if(Shot==159&&Interview){
        using Beat=URainInterview::EBeat;
        if(Interview->State==Beat::OwnLine&&R.Frames>5)Interview->Time=Interview->Length+.37f;
        if(Interview->Waiting()&&R.Frames>=FrameCount-15)R.Frames=FrameCount-15;
        if(Interview->State==Beat::Answer){
            if(R.Frames<=FrameCount)Interview->Time=FMath::Min(.71f,Interview->Time);
            else Interview->Time=Interview->Length+.91f;
            R.ReceivedSeconds=Interview->Length;R.AskSeconds=Interview->OwnLength;
        }
    }
    if(Shot>=162&&Shot<=168){
        if(R.Desk->InFlight()&&R.Frames>=FrameCount-12)R.Frames=FrameCount-12;
        if(Shot==166&&!R.Desk->InFlight()&&R.Desk->Active()){
            R.Study.submitCase(S);R.Desk->Exit(nullptr);
        }
        if(R.Frames==FrameCount)UE_LOG(LogTemp,Display,TEXT("RAIN_ASSERT %d assisted %d solved %d known %u objection %u"),
            Shot,int(R.Desk->Assisted()),int(R.Study.solved),R.Study.argument.known,R.Study.argument.contrary);
    }
    if(((Shot>=15&&Shot<=18)||Shot==100)&&Interview){
        if(Shot==16&&Interview->State==URainInterview::EBeat::Question&&R.Frames<FrameCount-8)
            Interview->Time=Interview->Length+.19f;
        if(((Shot==17&&Interview->Waiting())||(Shot==100&&Interview->State==URainInterview::EBeat::Thinking))&&R.Frames>=FrameCount-15)
            R.Frames=FrameCount-15;
        if(Shot==100&&Interview->State==URainInterview::EBeat::OwnLine)Interview->Time=FMath::Min(.819f,Interview->Time);
        if(R.Frames<FrameCount){
            if(Shot==15||Shot==18)Interview->Blend=1;
            if((Shot==16||Shot==17)&&(Interview->State==URainInterview::EBeat::Reply||Interview->State==URainInterview::EBeat::Answer))Interview->Time=FMath::Min(Interview->Time,.814f);
        }
    }
    if(R.Frames==FrameCount){
        if(Shot==17&&Interview&&Interview->State==URainInterview::EBeat::Answer)R.ReceivedSeconds=Interview->Length;
        if((Shot==17||Shot==100)&&Interview)R.AskSeconds=Interview->OwnLength;
        if(R.ShotDir.IsEmpty())R.ShotDir=FPaths::ProjectSavedDir()/TEXT("Screenshots");
        FString Path=R.ShotDir/FString::Printf(TEXT("UE_%02d.png"),Shot);
        UE_LOG(LogTemp,Display,TEXT("RAIN_CAPTURE %d %s | target %d | Position %s"),Shot,*Path,S.target,*GetActorLocation().ToString());
        FScreenshotRequest::RequestScreenshot(Path,Shot==1||Shot>=15,false,false);
    }
    if(R.Frames>FrameCount+2&&!FScreenshotRequest::IsScreenshotRequested()){
        ++R.Step; R.Frames=0;
        if(R.Test==202?R.Step>=14:R.Test==187?R.Step>=15:R.Test==175?R.Step>=12:R.Test==169?R.Step>=6:R.Test==157?R.Step>=12:R.Test==131?R.Step>=18:R.Test==151?R.Step>=6:R.Test==101?R.Step>=18:R.Test==121?R.Step>=6:R.Test==89?R.Step>=5:R.Test==90?R.Step>=8:R.Test==91?R.Step>=10:R.Test==92?R.Step>=7:R.Test==93?R.Step>=10:R.Test==94?R.Step>=9:R.Test==95?R.Step>=5:R.Test==96?R.Step>=7:R.Test==97?R.Step>=27:R.Test==98?R.Step>=9:(R.Test==99)?R.Step>=6:(R.Test||R.Step>=10)){
            UE_LOG(LogTemp,Display,TEXT("RAIN_VALIDATION COMPLETE · %d images"),R.SavedFrames);
            R.saveCheck(*FString::Printf(TEXT("Check-%d.txt"),R.Test),
                FString::Printf(TEXT("view %d frames %d meshes %d nanite %d sounds %d beds %d actor %d notebook %d carriage %d livevoice %.3f tower %.3f"),
                    R.Test,R.SavedFrames,R.Actors.Num(),R.GoodMeshes,R.SoundCount,Atmos.Num(),int(Guest&&Guest->Ready()),Leaves.Num(),int(R.Ride.available),R.ReceivedSeconds,R.AskSeconds));
            FPlatformMisc::RequestExit(false);
        }
    }
}
void ARainHUD::DrawHUD(){
    Super::DrawHUD();
    if(!PlayerOwner||!Canvas)return;
    auto Player=Cast<ARainPlayer>(PlayerOwner->GetPawn());
    if(!Player||!Player->Play)return;
    if(Player->Interface)Player->Interface->ClearTargets();
    ON_SCOPE_EXIT {
        if(Canvas&&Player->Play->Watch.Title>=0)Frontispiece(Player,Canvas->SizeX,Canvas->SizeY);
        else if(Canvas&&Player->CanReadTime())ShowTimepiece(Player,Canvas->SizeX,Canvas->SizeY);
        if(Player->Interface&&Canvas)Player->Interface->Pointer(this,Canvas->SizeX,Canvas->SizeY);
    };
    if(Player->Play->Watch.Title>=0||Player->Play->Watch.Zoom>.001f)return;
    if(Player->Play->Chapter.Enabled&&!Timepiece.Num())LoadTimepiece();
    if(Player->Play->Chapter.Enabled&&DrawChapter(Player,Canvas->SizeX,Canvas->SizeY))return;
    if(Player->Play->Bridge.Shade>.001f){
        DrawRect(FLinearColor(.001f,.002f,.003f,Player->Play->Bridge.Shade),0,0,Canvas->SizeX,Canvas->SizeY);
        return;
    }
    if(Player->Play->bClean||Player->Play->Bridge.Time<.824f)return;
    if(Player->Play->bAerial&&!Player->Play->bHelp&&!Player->Play->Ride.memory&&!Player->Play->Study.playback)return;
    if(Player->Play->Prefs.open){DrawSettings(Player,Canvas->SizeX,Canvas->SizeY);return;}
    const auto& S=Player->Play->Room;
    FLinearColor cream(.93,.86,.69,.941),brass(.94,.62,.27,.921),night(.008,.014,.021,.591);
    const float W=Canvas->SizeX,H=Canvas->SizeY,sc=FMath::Clamp(W/1440.f,.78f,1.6f);
    if(Player->Interview&&Player->Interview->InConversation()){
        Player->Interview->Draw(this,W,H);return;
    }
    UFont* font=GEngine->GetMediumFont();
    auto label=[&](const FString& s,float x,float y,float size,FLinearColor c,bool center=false){
        float tw=0,th=0;
        GetTextSize(s,tw,th,font,size*sc);
        if(center)x-=tw*.5;
        DrawText(s,FLinearColor(.0,.0,.0,.88),x+1,y+1,font,sc*size);
        DrawText(s,c,x,y,font,sc*size);
    };
    if(Player->Play->bAerial){
        auto& d=*Player->Play;
        if(d.Study.playback)ReviewText(Player,W,H);
        int k=d.Ride.memory?d.Ride.line(d.Flight):-1;
        if(k>=0){
            const auto& text=URainInterview::Take(k);
            float lineY=H-(d.bHelp?178.f:93.f)*sc;
            int top=FMath::RoundToInt(lineY-167*sc);
            for(int j=0;j<142;j++){
                float v=RainWalk::fade((j+.5f)/98.f);
                int bottom=FMath::RoundToInt(lineY+((j+1)*1.85f-167.f)*sc);
                if(bottom>top)DrawRect(FLinearColor(.002,.003,.006,.825*v),0,top,W,bottom-top);
                top=bottom;
            }
            label(k%2?TEXT("恋    人"):TEXT("塔"),W*.5f,lineY-38*sc,1.117f,FLinearColor(1.,.692,.341),true);
            label(text.Zh,W*.5f,lineY-4*sc,1.566f,FLinearColor(.99,.963,.894),true);
            label(text.En,W*.5f,lineY+38*sc,1.189f,FLinearColor(.881,.891,.913),true);
        }
        if(!d.bHelp)return;
        DrawRect(FLinearColor(.002,.008,.017,.81),0,H-98*sc,W,98*sc);
        FString choice=d.Study.playback?TEXT("1   自动      2   馆外      3   机房      4   长廊      5   复原台      6   剖面      7   窗外"):TEXT("1    海岸环绕       2    昨夜的缆车");
        label(choice,W*.5f,H-71*sc,1.184f,brass,true);
        FString guide=d.Study.playback?TEXT("空格   暂停      ← →   前后半秒      拖动   环视      滚轮   拉近      右键   还原      H   隐藏      Esc   返回"):TEXT("空格   暂停      左键拖动   环顾车厢      滚轮   拉近      右键   还原      H   隐藏      Esc   返回");
        label(guide,W*.5f,H-35*sc,1.008f,cream,true);return;
    }
    if(S.notes||S.survey){
        const auto& Q=Player->Play->Study;
        auto control=[&](const FString& line,float y,float sz,FLinearColor c){
            label(line,W*.5f,H-y*sc,sz,c,true);
        };
        if(S.notes){
            const auto& read=Player->Play->Reader;
            float k=FMath::Min(W/1440.f,H/810.f);
            DrawRect(night,0,H-56*k,W,56*k);
            if(Q.triptych){
                int turn=Q.index>=10&&Q.index<=12?Q.index-5:Q.index-1;
                bool proof=(Q.index>0&&Q.index<=5)||(Q.index>=10&&Q.index<=12);
                FString section=proof?FString::Printf(TEXT("物证  %02d    /    %s"),turn+1,Cards[turn]):
                    Q.index==0?FString(TEXT("东岛    /    塔的手记")):Q.index>=6&&Q.index<=8?
                    FString::Printf(TEXT("复盘    %d / 3"),Q.index-5):FString(TEXT("随记    /    现场见闻"));
                float span=0,cap=0;GetTextSize(section,span,cap,font,1.06f*k);
                DrawRect(FLinearColor(.003,.007,.011,.86),21*k,22*k,span+36*k,cap+19*k);
                label(section,39*k,31*k,1.06f*k/sc,cream,false);
            }
            FString guide=read.Paused?TEXT("空格   继续"):read.Playing?TEXT("空格   暂停"):TEXT("空格   朗读");
            guide=TEXT("←   →    翻页        ")+guide+TEXT("        T   重听        N   合上手记        M   复原台");
            if(Q.solved&&Q.afterword){
                if(Q.index==8)guide+=TEXT("       E   终场");
                else guide+=TEXT("       K   终场");
            }
            label(guide,W*.5f,H-40*k,1.02f*k/sc,cream,true);
            Caption(Player,W,H);
            return;
        }
        if(Player->Play->Desk->Active()){
            Player->Play->Desk->Draw(this,S,Q,Player->Interview,W,H);
            return;
        }
        if(Q.offer&&Q.solved){InviteReplay(Player,W,H);return;}
        auto count=S.count();
        label(TEXT("东 岛     /     复 原 台"),42*sc,31*sc,1.29,brass);
        label(FString::Printf(TEXT("巨人馆      1 : 16      ·      %d°"),Q.dial(S)*90),42*sc,65*sc,1.06,cream);
        label(FString::Printf(TEXT("调查手记     %d / %d"),count,Q.clueCount()),W-211*sc,32*sc,1.1,cream);
        if(Q.triptych){
            label(FTheoryDesk::Title(Q),W*.5f,29*sc,1.21,brass,true);
            label(FTheoryDesk::QuestionAt(S,Q),W*.5f,68*sc,1.295,cream,true);
        }
        if(Q.window){
            DrawRect(night,0,H-84*sc,W,84*sc);
            control(TEXT("窗外视角     ·     观察同一扇窗，比较视线能到达的地方。"),73,1.14,cream);
            control(TEXT("鼠标    探身观察        Q / R    转动        空格    回到全景        右键    复位"),36,1.01,brass);
            return;
        }
        DrawRect(night,0,H-(count>=2?151:91)*sc,W,(count>=2?151:91)*sc);
        if(count<2){
            control(Q.triptych?FTheoryDesk::Guidance(S,Q,Player->Play->Chapter.Advice>0):FString(TEXT("挑两份能互相印证的手记，再试着摆出昨晚的馆。")),77,1.19,cream);
            control(TEXT("鼠标    环视        滚轮    拉近        N    手记        M    回到现场"),39,1.01,brass);
        }else{
            using Result=RainWalk::Instrument::Check;
            FString thought=Q.Pop(Q.picked)==2?TEXT("按昨夜所见摆好模型。准备好后，向主持人解释这两份手记。"):
                TEXT("昨夜站在窗外，为什么没看见人？选两份手记来解释。");
            if(Q.feedback==Result::Missing)thought=TEXT("先挑出两份可以互相印证的记录。");
            if(Q.feedback==Result::Busy&&Q.prepared(S)==Result::Busy)thought=TEXT("等它停稳，再看一次。");
            if(Q.feedback==Result::Evidence)thought=TEXT("这两份记录还无法解释窗前所见。换一页，或再到现场看看。");
            if(Q.feedback==Result::Inconsistent)thought=TEXT("再摆一次，看看模型是否符合你刚才的解释。");
            if(Q.feedback==Result::Review)thought=TEXT("陈述待确认。     E    核对笔录");
            if(Q.feedback==Result::Proven||Q.solved)thought=TEXT("复原已确认。      P    回看当夜        B    翻开复盘手记");
            if(Q.triptych)thought=FTheoryDesk::Guidance(S,Q,Player->Play->Chapter.Advice>0);
            control(thought,134,1.28,Q.feedback==Result::Proven?brass:cream);
            for(int i=0;i<Q.clueCount();i++){
                bool chosen=(Q.picked&(1<<i))!=0;
                float x=W*.5f+(i-.5f*(Q.clueCount()-1))*FMath::Min(186.f*sc,W*.946f/Q.clueCount());
                bool recorded=(S.seen&(1<<i))!=0;
                FString clue=FString::Printf(TEXT("%d    %s"),i+1,recorded?Cards[i]:TEXT("未记录"));
                label(clue,x,H-89*sc,Q.triptych?1.073:1.165,chosen?brass:recorded?cream:FLinearColor(.312f,.364f,.369f,.92f),true);
                if(chosen)DrawLine(x-51*sc,H-56*sc,x+51*sc,H-56*sc,brass,2*sc);
            }
            control((S.seen&4)?TEXT("Q / R    转动       空格    窗外视角       1 – 8    选择手记       E    向主持人举证       N    翻阅       M    回到现场"):
                TEXT("Q / R    转动        1 – 8    选择手记        E    向主持人举证        N    翻阅        M    回到现场"),39,1.02,brass);
        }
        return;
    }
    if(S.target>=0){
        if(S.withdrawing)return;
        if(S.target<3&&S.approach>.712f){
            FVector2D p;
            float t=Player->Play->Recall;
            auto point=Evidence[S.target];
            if(S.target==1)point=FMath::Lerp(point,Site(1.896,2.32,.79),RainWalk::fade((t-.064f)/1.41f));
            if(PlayerOwner->ProjectWorldLocationToScreen(point,p)){
                const auto& lines=Memory[S.target];
                float x=W*.611f,y=H*(S.target==2?.28f:.432f);
                const int strips=163;
                int prior=FMath::FloorToInt(W*.44f);
                for(int j=1;j<=strips;j++){
                    float u=j/float(strips);
                    int end=FMath::CeilToInt(W*(.44f+.56f*u));
                    auto shade=RainWalk::fade(u*2.42f);
                    DrawRect(FLinearColor(.0026,.005,.008,.69f*shade),prior,0,end-prior,H);
                    prior=end;
                }
                DrawLine(p.X,p.Y,x-33*sc,y+16*sc,FLinearColor(.78,.49,.172,.927),1.51f*sc);
                DrawLine(x-33*sc,y+16*sc,x-9*sc,y+16*sc,brass,1.51f*sc);
                DrawRect(cream,p.X-2.5*sc,p.Y-2.5*sc,5*sc,5*sc);
                const auto& words=lines[t<lines[1].Time?0:t<lines[2].Time?1:2];
                const auto& read=Player->Play->Reader;
                bool synced=read.Current==32+S.target;
                int phrase=synced?Journal::Pages[read.Current].Offset+read.Segment():0;
                FString zh=synced?Journal::VoiceLines[phrase].Text:words.Zh;
                float space=0,hgt=0;GetTextSize(zh,space,hgt,font,1.48f*sc);
                label(zh,x,y,1.48f*FMath::Min(1.f,W*.374f/FMath::Max(1.f,space)),cream);
                FString en=synced?Journal::VoiceLines[phrase].English:words.En;
                int divide=INDEX_NONE;
                if(en.Len()>49){
                    divide=en.Find(TEXT(". "));
                    if(divide<0)divide=en.Find(TEXT(" "),ESearchCase::CaseSensitive,ESearchDir::FromStart,en.Len()/2);
                    if(divide>=0)++divide;
                }
                if(divide>0){
                    label(en.Left(divide).TrimEnd(),x,y+39*sc,1.119,brass);
                    label(en.Mid(divide).TrimStart(),x,y+65*sc,1.119,brass);
                }else label(en,x,y+39*sc,1.119,brass);
            }
        }
        if(S.reading==RainWalk::Walk::Caddy){
            Caption(Player,W,H);
            label(S.searchAgain?TEXT("E   起身      T   重听"):TEXT("E   翻开日记      T   重听      Esc   收进手记"),W*.5,H-39*sc,1.081,brass,true);
        }else if(S.reading>=3){
            Caption(Player,W,H);
            label(Player->Play->Reader.Paused?TEXT("空格   继续      T   重听      E   收进手记"):TEXT("空格   朗读 / 暂停      T   重听      E   收进手记"),W*.5,H-41*sc,1.035,brass,true);
        }else if(S.reading>=0)label(TEXT("E    继续调查        T    再听一次        空格    朗读 / 暂停        N    手记"),W*.5,H-62*sc,1.17,brass,true);
        return;
    }
    if(S.grasping()&&!Player->Play->Arrival.active())return;
    float cx=W*.5,cy=H*.5;
    Pinpoint(cx,cy,sc);
    if(S.guideTime>0){
        FVector2D p;
        if(PlayerOwner->ProjectWorldLocationToScreen(Site(S.guideX,S.guideY,S.guideZ),p)){
            float y=p.Y-13*sc+FMath::Sin(S.time*5)*5*sc;
            DrawLine(p.X-10*sc,y-10*sc,p.X,y,brass,2*sc);
            DrawLine(p.X+10*sc,y-10*sc,p.X,y,brass,2*sc);
        }
    }
    const auto& greeting=Player->Play->Arrival;
    if(greeting.active()&&!Player->Play->bHelp){
        const auto& speech=URainInterview::Take(RainWalk::Arrival::Line);
        float alpha=RainWalk::fade(greeting.time/.136f)*RainWalk::fade((speech.Length+.126f-greeting.time)/.174f);
        float y=H-110.f*sc;
        int top=FMath::RoundToInt(y-134*sc);
        for(int j=0;j<104;j++){
            float strength=RainWalk::fade((j+.5f)/75.f);
            int end=FMath::RoundToInt(y+((j+1)*2.42f-134.f)*sc);
            if(end>top)DrawRect(FLinearColor(.002,.004,.007,.757f*alpha*strength),0,top,W,end-top);
            top=end;
        }
        label(TEXT("恋    人"),cx,y-32*sc,1.08,FLinearColor(1.,.716,.392,alpha),true);
        label(speech.Zh,cx,y,1.47,FLinearColor(1.,.964,.887,alpha),true);
        label(speech.En,cx,y+39*sc,1.23,FLinearColor(.834,.879,.916,alpha),true);
    }
    if(S.time<9&&!Player->Play->bVisit&&!greeting.active()&&Player->Play->Chapter.Cue<0&&!Player->Play->bHelp)
        Etch(TEXT("H    操作"),W-48*sc,H-38*sc,1.018f*sc,cream,1);
    if(Player->Play->bHelp){
        label(TEXT("Tab   查看怀表       按住 Option   显示鼠标"),177*sc,31*sc,1.14,brass);
        label(TEXT("WASD   行走       鼠标   环顾       E   观察       T   交谈       F   手电       G   指引       N   手记       M   复原台       H   帮助       Esc   菜单"),34*sc,H-46*sc,1.08,cream);
        label(TEXT("Shift   快走      右键   聚焦      B   乘坐缆车      C   环绕外景      V   隐藏界面      Esc   暂停      ⌘ Q   退出"),34*sc,H-79*sc,1.01,brass);
        if(Player->Play->Chapter.Enabled){
            const auto& task=Player->Play->Study;
            const FString goalLine=FTheoryDesk::QuestionAt(S,task);
            label(goalLine,177*sc,105*sc,1.12f,brass);
        }
        label(FString::Printf(TEXT("物证    %d / %d       随记    %d       已复原    %d / 3"),S.count(),Player->Play->Study.clueCount(),
            int(Player->Play->Study.keepsake)+RainWalk::Instrument::Pop(int(Player->Play->Study.scraps)),Player->Play->Study.stage),177*sc,63*sc,1.10,cream);
    }
    if(S.focus>.54f||greeting.active()||S.held>=0)return;
    int item=S.interaction();
    // Keep the invitation beside the thing that can be touched. If it is
    // behind the player only an explicit request for directions can point to it.
    FVector2D reserved(-W,-H);
    if(Player->CanSpeak()&&Player->Guest)
        PromptAt(Player->Guest->LookAt()-FVector(0,0,23),107,TEXT("与恋人交谈"),true,&reserved);
    int extra=RainWalk::Observations::find(S);
    if(extra>=0){
        auto v=RainWalk::Observations::location(extra);
        if(!PromptAt(Site(v.x,v.h,v.z),20+extra,UTF8_TO_TCHAR(RainWalk::Observations::title(extra)),false,&reserved)){
            Keycap(TEXT("E"),cx-62*sc,H-69*sc,16*sc,cream);
            Etch(TEXT("俯身观察"),cx-36*sc,H-69*sc,1.15f*sc,cream);
        }
    }else if(item>=0&&item<=10){
        FVector anchor=item==0?Site(.244,2,4.263):
                       item<5?Site(RainWalk::rooms[item-1]+.444,1.294,-4.222):Evidence[item-5];
        if(item==5&&FMath::Sin(S.yaw)<0)anchor.Y*=-1;
        if(!PromptAt(anchor,item,Actions[item],false,&reserved)&&item==5){
            anchor.Y*=-1;PromptAt(anchor,item,Actions[item],false,&reserved);
        }
    } else if(!Player->Play->bHelp&&!Player->Play->bVisit&&S.time>9&&
              (Player->Play->Invite>0||S.guideTime>0||Player->Play->Study.solved)&&S.count()>=2)
        label(Player->Play->Study.solved?TEXT("东岛调查完成      ·      P    回看当夜      M    复原台"):TEXT("已有手记可供比对      ·      M    复原台"),cx,H-61*sc,1.08,brass,true);
}
