#pragma once
#include "CoreMinimal.h"
#include "TraceList.h"

class AActor;
class UPointLightComponent;
class UStaticMeshComponent;

// All components are registered on the owning pawn. They never follow its root.
// The caller owns input, the inspection clock, the subtitles and notebook entries.
struct FTraceScene {
    void Load(AActor* Owner);
    void Frame(int32 Index,float Progress,bool bWalkVisible,FVector& ViewAt,FRotator& Aim,float& Fov);
    static bool Contact(int32 Index,float Progress,FVector& Point);
    static bool Surface(int32 Index,float Progress,FVector& Point,FVector& Right,FVector& Up,FVector& Normal);
private:
    UStaticMeshComponent* Fittings[RainWalk::Traces::Count]={};
    UStaticMeshComponent* Hinges[RainWalk::Traces::Count]={};
    UPointLightComponent* Bounce=nullptr;
    int32 Last=INDEX_NONE;
    bool bVisible=true;
};
