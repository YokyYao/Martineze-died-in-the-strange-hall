#pragma once
#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"

class APlayerController;
class ARainHUD;
class SWidget;

// Slate receives keys before PlayerInput, and an editor must keep its IME.
// Only intercept the actions owned by the active game window and current layer.
struct FRainInput final : IInputProcessor {
    static TSharedPtr<FRainInput> For(APlayerController* PC);
    static bool Hit(APlayerController* PC,const FKey& Key);
    void Mode(APlayerController* PC,bool Show,const TSharedPtr<SWidget>& Focus=nullptr,bool Place=false);
    void EndFrame(){Pressed.Reset();Moved=false;}
    void ClearTargets(){Targets.Reset();}
    bool Target(FKey Shortcut,float X,float Y,float W,float H);
    void Pointer(ARainHUD* Hud,float W,float H)const;
    bool Visible=false,Moved=false;
    FVector2D Point=FVector2D(-1,-1);
    bool Inside=false;
    virtual void Tick(float,FSlateApplication&,TSharedRef<ICursor>) override;
    virtual bool HandleKeyDownEvent(FSlateApplication&,const FKeyEvent&) override;
    virtual bool HandleMouseMoveEvent(FSlateApplication&,const FPointerEvent&) override;
    virtual bool HandleMouseButtonDownEvent(FSlateApplication&,const FPointerEvent&) override;
    virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication&,const FPointerEvent&,const FPointerEvent*) override;
private:
    struct Region {FKey Key;FBox2D Bounds;};
    TWeakObjectPtr<APlayerController> Owner;
    TWeakPtr<SWidget> Editor;
    TSet<FKey> Pressed;
    TArray<Region> Targets;
    bool Foreground(FSlateApplication&) const;
    bool UpdatePointer(const FVector2D& Position);
    bool Reactivate=false;
};
