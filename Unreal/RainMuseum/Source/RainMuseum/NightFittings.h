#pragma once
#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"

// Call once, immediately after RefitInteriors(*Play, GetWorld()).
// Both parts are present at all hours. The existing SM_Specimens parent is
// already transformed by SetPassageLight, so the archive follows its actual
// movement and visibility without new level actors or a second flip.
namespace NightFittings {
template<class TRuntime>
inline bool Install(TRuntime& Runtime)
{
    auto* Archive = Runtime.Get(FName(TEXT("SM_Specimens")));
    if (!IsValid(Archive)) {
        UE_LOG(LogTemp, Warning, TEXT("RAIN_NIGHT_FIT no specimens actor"));
        return false;
    }
    const FName Tag(TEXT("SM_NFInlay"));
    if (Archive->template FindComponentByTag<UStaticMeshComponent>(Tag)) return true;
    auto* Stock = Archive->GetStaticMeshComponent();
    auto* Contents = LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/Archive/Meshes/SM_NFCollection.SM_NFCollection"));
    auto* Sleeves = LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/Archive/Meshes/SM_NFInlay.SM_NFInlay"));
    if (!IsValid(Stock) || !Contents || !Sleeves) {
        UE_LOG(LogTemp, Warning, TEXT("RAIN_NIGHT_FIT retaining existing specimens"));
        return false;
    }
    auto* Panel = NewObject<UStaticMeshComponent>(Archive);
    Panel->SetMobility(EComponentMobility::Movable);
    Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Panel->SetGenerateOverlapEvents(false);
    Panel->SetCanEverAffectNavigation(false);
    Panel->SetStaticMesh(Sleeves);
    Panel->ComponentTags.Add(Tag);
    if (Stock->Mobility != EComponentMobility::Movable) Stock->SetMobility(EComponentMobility::Movable);
    Stock->EmptyOverrideMaterials();
    Stock->SetStaticMesh(Contents);
    Panel->SetupAttachment(Stock);
    Panel->SetRelativeTransform(FTransform::Identity);
    Panel->RegisterComponent();
    UE_LOG(LogTemp, Display, TEXT("RAIN_NIGHT_FIT 4 reliefs, 24 trays, 24 book stops"));
    return true;
}
}
