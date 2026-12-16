// Install the fitted shell once, after indexing EastIsland's actors and before
// collecting the lights. All placements below are in EastIsland centimetres.
#include "Engine/StaticMesh.h"

static void RefitInteriors(FRainRuntime& D, UWorld* World)
{
    if (!World) return;

    // The tag identifies the original actor, not necessarily its mesh. In
    // particular all four doors originally share a single ObsidianLeaf.
    struct FFit { const TCHAR* Tag; const TCHAR* Asset; };
    static constexpr FFit Fits[] = {
        {TEXT("SM_GateL"),         TEXT("SM_CJGateL")},
        {TEXT("SM_GateR"),         TEXT("SM_CJGateR")},
        {TEXT("SM_LeverL"),        TEXT("SM_CJLeverL")},
        {TEXT("SM_LeverR"),        TEXT("SM_CJLeverR")},
        {TEXT("SM_PortalRibs"),    TEXT("SM_CJHall")},
        {TEXT("SM_LandingInlay"),  TEXT("SM_CJFloor")},
        {TEXT("SM_StackBays"),     TEXT("SM_CJGallery")},
        {TEXT("SM_Reveals"),       TEXT("SM_CJReveals")},
        {TEXT("SM_Study0"),        TEXT("SM_CJLeaf")},
        {TEXT("SM_Study1"),        TEXT("SM_CJLeaf")},
        {TEXT("SM_Study2"),        TEXT("SM_CJLeaf")},
        {TEXT("SM_Study3"),        TEXT("SM_CJLeaf")},
        {TEXT("Handle0"),          TEXT("SM_CJGrip")},
        {TEXT("Handle1"),          TEXT("SM_CJGrip")},
        {TEXT("Handle2"),          TEXT("SM_CJGrip")},
        {TEXT("Handle3"),          TEXT("SM_CJGrip")},
        {TEXT("SM_Casement0"),     TEXT("SM_CJSash")},
        {TEXT("SM_Casement1"),     TEXT("SM_CJSash")},
        {TEXT("SM_Casement2"),     TEXT("SM_CJSash")},
        {TEXT("SM_Casement3"),     TEXT("SM_CJSash")},
        {TEXT("SM_SurveyRoom"),    TEXT("SM_CRStudy1")},
        {TEXT("SM_WritingRoom"),   TEXT("SM_CRStudy2")},
        {TEXT("SM_MeridianRoom"),  TEXT("SM_CRStudy3")},
        {TEXT("SM_StormLuggage"),  TEXT("SM_OilskinSet")},
        {TEXT("SM_LampRoom"),      TEXT("SM_CRStudy4")}
    };

    // Check the complete set before altering a level. A partial cook should
    // leave a usable original room, never a second wall over the first one.
    TMap<FName,UStaticMesh*> Parts;
    auto RequireMesh = [&](const TCHAR* Name) {
        const FName Key(Name);
        if (Parts.Contains(Key)) return true;
        const FString Path = FString::Printf(TEXT("/Game/Archive/Meshes/%s.%s"), Name, Name);
        UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path);
        if (!Mesh) {
            UE_LOG(LogTemp, Warning, TEXT("RAIN_REFIT Missing %s, keeping original interior"), Name);
            return false;
        }
        Parts.Add(Key, Mesh);
        return true;
    };
    for (const auto& Fit : Fits) {
        auto* Owner = D.Get(FName(Fit.Tag));
        if (!Owner || !Owner->GetStaticMeshComponent()) {
            UE_LOG(LogTemp, Warning, TEXT("RAIN_REFIT No actor %s, keeping original interior"), Fit.Tag);
            return;
        }
        if (!RequireMesh(Fit.Asset)) return;
    }
    if (!RequireMesh(TEXT("SM_CJSurround"))) return;

    for (const auto& Fit : Fits) {
        auto* Surface = D.Get(FName(Fit.Tag))->GetStaticMeshComponent();
        // The night visit inverts these same components. Leave tags, rest
        // transforms, visibility, collision profiles and handles intact.
        if (Surface->Mobility != EComponentMobility::Movable)
            Surface->SetMobility(EComponentMobility::Movable);
        Surface->EmptyOverrideMaterials();
        Surface->SetStaticMesh(Parts.FindChecked(FName(Fit.Asset)));
    }
    if (auto* Old = D.Get(TEXT("SM_StudyWainscot"))) {
        Old->SetActorHiddenInGame(true);
        Old->GetStaticMeshComponent()->SetVisibility(false);
    }

    // Sharing the actor gives the jamb exactly GateL's visibility, including
    // replay cutaways. Absolute transform keeps it fixed while the leaf swings.
    // It is not a second tagged actor for SetPassageLight to turn upside down.
    auto* Gate = D.Get(TEXT("SM_GateL"));
    const FName FrameTag(TEXT("SM_CJSurround"));
    if (!Gate->FindComponentByTag<UStaticMeshComponent>(FrameTag)) {
        auto* Frame = NewObject<UStaticMeshComponent>(Gate);
        Frame->ComponentTags.Add(FrameTag);
        Frame->SetupAttachment(Gate->GetRootComponent());
        Frame->SetMobility(EComponentMobility::Movable);
        Frame->SetAbsolute(true, true, true);
        Frame->SetWorldTransform(FTransform::Identity);
        Frame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Frame->SetGenerateOverlapEvents(false);
        Frame->SetCanEverAffectNavigation(false);
        Frame->SetStaticMesh(Parts.FindChecked(FrameTag));
        Frame->RegisterComponent();
    }

    // Keep the original light actors (including the authored shadow budget).
    // Four room returns have the same tag, so disambiguate by their bay.
    TMap<FName,APointLight*> Fixtures;
    for (TActorIterator<APointLight> It(World); It; ++It) {
        if (It->Tags.IsEmpty()) continue;
        FName Key = It->Tags[0];
        if (Key == TEXT("Entry return")) {
            const int32 Bay = FMath::RoundToInt32(It->GetActorLocation().Y / 500.) * 500;
            Key = FName(*FString::Printf(TEXT("Entry return %d"), Bay));
        }
        Fixtures.Add(Key, *It);
    }
    int32 Adjusted = 0, Added = 0;
    auto Light = [&](const FString& Tag, const FVector& At, float Power, float Reach,
                     float Radius, FLinearColor Color, float Specular = .58f) {
        const FName Key(*Tag);
        auto* Lamp = Fixtures.FindRef(Key);
        if (!Lamp && Tag.StartsWith(TEXT("CJ "))) {
            FActorSpawnParameters Params;
            Params.ObjectFlags |= RF_Transient;
            Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            Lamp = World->SpawnActor<APointLight>(At, FRotator::ZeroRotator, Params);
            if (!Lamp) return;
            // The following BeginPlay scan puts these lights in D.Lamps.
            // Like the stock interior lights they go dark outside and at night.
            Lamp->Tags.Insert(Key, 0);
            Fixtures.Add(Key, Lamp);
            ++Added;
        }
        if (!Lamp) return;
        auto* Point = Cast<UPointLightComponent>(Lamp->GetLightComponent());
        if (!Point) return;
        if (Point->Mobility != EComponentMobility::Movable)
            Point->SetMobility(EComponentMobility::Movable);
        Lamp->SetActorLocation(At);
        if (Tag.StartsWith(TEXT("CJ "))) Point->SetCastShadows(false);
        Point->SetIntensityUnits(ELightUnits::Lumens);
        Point->SetLightColor(Color);
        Point->SetIntensity(Power);
        Point->SetAttenuationRadius(Reach);
        Point->SetSourceRadius(Radius);
        Point->SetSpecularScale(Specular);
        ++Adjusted;
    };
    const FLinearColor Amber(1.f,.547f,.268f), Ivory(1.f,.709f,.457f);
    const FLinearColor Frost(.386f,.646f,.924f), Sky(.297f,.591f,.861f);
    auto Number = [](const TCHAR* Label, int32 Suffix) {
        return FString::Printf(TEXT("%s %d"), Label, Suffix);
    };
    for (int32 S : {-1,1}) {
        // Lamp centres are inside the opal glass. Cast from just beyond the
        // metal cage and just below each dome to keep the fillets readable.
        Light(Number(TEXT("Portal"),S), {-479.1,184.2*S,200.}, 78,243,18,Amber);
        Light(Number(TEXT("Entry"),S), {-276.,142.*S,257.}, 286,446,31,Ivory);
        Light(Number(TEXT("Dial"),S), {-12.,151.*S,285.}, S>0?163.f:218.f,372,29,Amber,.46f);
        Light(Number(TEXT("Aisle"),S), {212.,147.*S,264.}, 256,391,34,Sky,.46f);
        Light(Number(TEXT("CJ Hall"),S), {130.*S,0.,331.}, 149,366,25,Ivory);

        // Five cross-ribs per wing, alternating milk glass and frosted glass.
        Light(Number(TEXT("CJ Crossing"),S), {501.1,246.2*S,321.6}, 113,284,21,Ivory);
        Light(Number(TEXT("Passage"),S), {501.1,374.3*S,321.6}, 156,323,23,Frost);
        Light(Number(TEXT("Passage"),2*S), {501.1,623.8*S,321.6}, 193,347,24,Amber);
        Light(Number(TEXT("CJ Return"),S), {501.1,873.3*S,321.6}, 174,346,22,Frost);
        Light(Number(TEXT("Passage"),3*S), {501.1,1122.8*S,321.6}, 156,328,23,Ivory);
    }
    Light(TEXT("Passage 0"), {495.,0.,268.}, 174,321,29,Ivory,.43f);
    Light(TEXT("Chart grazelight"), {-51.,-158.,258.}, 61,277,27,Frost,.42f);
    Light(TEXT("Watchmaker"), {-19.,117.,225.}, 55,278,18,Ivory);

    for (int32 Bay : {-1000,-500,500,1000}) {
        const double Side = Bay < 0 ? -1. : 1.;
        // Each room has two short sconces to either side of its entrance,
        // two on the opposite wall to the books and a cool sea-facing key.
        Light(Number(TEXT("Entry return"),Bay), {341.1,Bay-168.,200.}, 53,184,20,Ivory);
        Light(Number(TEXT("Bay"),Bay), {341.1,Bay+168.,200.}, 53,184,20,Ivory);
        Light(Number(TEXT("Light cell"),Bay), {-152.,Bay-Side*198.1,200.}, 44,167,19,Amber);
        Light(Number(TEXT("CJ Panel"),Bay), {152.,Bay-Side*198.1,200.}, 44,167,19,Amber);
        Light(Number(TEXT("Storm"),Bay), {-307.,double(Bay),243.}, 246,553,49,Sky);
        Light(Number(TEXT("Spines"),Bay), {8.,Bay+Side*89.7,276.}, 306,454,32,Ivory);
    }
    Light(TEXT("Late watch"), {-294.8,-318.9,127.8}, 42,161,11,Amber);
    Light(TEXT("Reading lamp"), {-210.2,832.,111.8}, 68,198,17,Amber);
    UE_LOG(LogTemp, Display, TEXT("RAIN_REFIT %d assets, %d existing actors, %d lights (%d added)"),
           Parts.Num(), int32(UE_ARRAY_COUNT(Fits)), Adjusted, Added);
}
