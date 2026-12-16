#include "RainInput.h"
#include "RainPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/ICursor.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"

TSharedPtr<FRainInput> FRainInput::For(APlayerController* PC){
    if(IsValid(PC))if(auto* Player=Cast<ARainPlayer>(PC->GetPawn()))return Player->Interface;
    return nullptr;
}
bool FRainInput::Hit(APlayerController* PC,const FKey& Key){
    auto Local=For(PC);
    if(Local&&Local->Visible)return Local->Pressed.Contains(Key);
    return PC&&PC->WasInputKeyJustPressed(Key);
}
bool FRainInput::Foreground(FSlateApplication& App)const{
    if(!Visible||!Owner.IsValid()||!App.IsActive())return false;
    auto* VC=Owner->GetWorld()->GetGameViewport();
    auto Active=App.GetActiveTopLevelWindow();
    return VC&&VC->GetWindow().IsValid()&&VC->GetWindow()==Active;
}
bool FRainInput::UpdatePointer(const FVector2D& Position){
    Inside=false;
    if(!Owner.IsValid())return false;
    auto* VC=Owner->GetWorld()->GetGameViewport();
    if(!VC)return false;
    auto View=VC->GetGameViewportWidget();
    if(!View)return false;
    const FGeometry& Geo=View->GetCachedGeometry();
    const FVector2D Area=Geo.GetLocalSize(),P=Geo.AbsoluteToLocal(Position);
    if(Area.X<1||Area.Y<1)return false;
    FVector2D Pixels;VC->GetViewportSize(Pixels);
    FVector2D Coord(P.X*Pixels.X/Area.X,P.Y*Pixels.Y/Area.Y);
    Moved|=!Point.Equals(Coord,.3f);
    Point=Coord;
    return Inside=P.X>=0&&P.Y>=0&&P.X<Area.X&&P.Y<Area.Y;
}
void FRainInput::Mode(APlayerController* PC,bool Show,const TSharedPtr<SWidget>& Focus,bool Place){
    if(!IsValid(PC)||!FSlateApplication::IsInitialized())return;
    auto* VC=PC->GetWorld()->GetGameViewport();
    if(!VC||!VC->GetGameViewportWidget())return;
    auto& App=FSlateApplication::Get();
    const bool Opening=!Visible&&Show;
    if(Visible==Show&&Focus==Editor.Pin()&&!Reactivate&&Owner.Get()==PC)return;
    Reactivate=false;
    EndFrame();ClearTargets();Owner=PC;Editor=Focus;Visible=Show;
    PC->FlushPressedKeys();
    PC->bShowMouseCursor=Show;
    PC->CurrentMouseCursor=EMouseCursor::Default;
    if(!Show){
        // macOS emits the pointer's trip back to the centre as a relative delta.
        // Prevent that synthetic motion from tilting the first-person camera.
        SettleFrames=3;
        PC->SetInputMode(FInputModeGameOnly());
        return;
    }
    TSharedPtr<SWidget> TargetWidget=VC->GetGameViewportWidget();
    if(Focus)TargetWidget=Focus;
    if(Foreground(App))App.ReleaseAllPointerCapture();
    PC->SetInputMode(FInputModeGameAndUI().SetWidgetToFocus(TargetWidget)
        .SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    // GameAndUI still captures a button-down. Release the viewport itself on macOS.
    VC->SetMouseCaptureMode(EMouseCaptureMode::NoCapture);
    VC->SetHideCursorDuringCapture(false);
    VC->SetMouseLockMode(EMouseLockMode::DoNotLock);
    if(!Foreground(App)){Reactivate=true;return;}
    if(auto Cursor=App.GetPlatformCursor()){
        Cursor->Lock(nullptr);
        Cursor->SetType(EMouseCursor::Default);
        Cursor->Show(true);
    }
    App.SetKeyboardFocus(TargetWidget,EFocusCause::SetDirectly);
    if((Opening&&Place)||!UpdatePointer(App.GetCursorPos())){
        FVector2D Extent;VC->GetViewportSize(Extent);
        PC->SetMouseLocation(int32(Extent.X*.52),int32(Extent.Y*.55));
    }
    UpdatePointer(App.GetCursorPos());
}
void FRainInput::Tick(float,FSlateApplication& App,TSharedRef<ICursor> Cursor){
    if(!Visible)return;
    if(!Foreground(App)){Reactivate=true;return;}
    if(Reactivate)Mode(Owner.Get(),true,Editor.Pin());
    if(UpdatePointer(App.GetCursorPos())&&Cursor->GetType()==EMouseCursor::None){
        Cursor->SetType(EMouseCursor::Default);Cursor->Show(true);
    }
    if(auto Field=Editor.Pin()){
        if(!Field->HasKeyboardFocus()&&!Field->HasFocusedDescendants())
            App.SetKeyboardFocus(Field,EFocusCause::SetDirectly);
    }
}
bool FRainInput::HandleKeyDownEvent(FSlateApplication& App,const FKeyEvent& Ev){
    if(!Foreground(App))return false;
    FKey K=Ev.GetKey();
    const bool Cmd=Ev.IsCommandDown()||Ev.IsControlDown();
    if(K.IsModifierKey()||(Ev.IsCommandDown()&&K==EKeys::Q))return false;
    if(Editor.IsValid()){
        // A plain J/G/Q/R is text, including Chinese phonetic input.
        if(K==EKeys::F1)K=EKeys::G;
        else if(K==EKeys::F2)K=EKeys::J;
        else if(K==EKeys::Tab&&!Ev.IsAltDown())K=EKeys::Tab;
        else if(K==EKeys::Escape)K=EKeys::Escape;
        else if(Cmd&&(K==EKeys::J||K==EKeys::G||K==EKeys::Q||K==EKeys::R||K==EKeys::Enter||K==EKeys::E||K==EKeys::One||K==EKeys::Two||
                      K==EKeys::Three||K==EKeys::Four||K==EKeys::Five||K==EKeys::Six||K==EKeys::Seven||K==EKeys::Eight||K==EKeys::N||K==EKeys::SpaceBar)){}
        else return false;
    }else if(Ev.IsCommandDown()||(Ev.IsAltDown()&&K!=EKeys::Tab&&K!=EKeys::Escape))return false;
    if(!Ev.IsRepeat())Pressed.Add(K);
    return true;
}
bool FRainInput::HandleMouseMoveEvent(FSlateApplication& App,const FPointerEvent& Ev){
    if(Foreground(App))UpdatePointer(Ev.GetScreenSpacePosition());
    return false;
}
bool FRainInput::HandleMouseButtonDownEvent(FSlateApplication& App,const FPointerEvent& Ev){
    if(!Foreground(App)||!UpdatePointer(Ev.GetScreenSpacePosition()))return false;
    auto K=Ev.GetEffectingButton();
    if(K==EKeys::LeftMouseButton){
        if(PressAt(Point))return true;
        if(auto Field=Editor.Pin())if(Field->GetCachedGeometry().IsUnderLocation(Ev.GetScreenSpacePosition()))return false;
    }
    Pressed.Add(K);return true;
}
bool FRainInput::HandleMouseWheelOrGestureEvent(FSlateApplication& App,const FPointerEvent& Ev,const FPointerEvent*){
    if(!Foreground(App)||Editor.IsValid()||!UpdatePointer(Ev.GetScreenSpacePosition())||FMath::IsNearlyZero(Ev.GetWheelDelta()))return false;
    Pressed.Add(Ev.GetWheelDelta()>0?EKeys::MouseScrollUp:EKeys::MouseScrollDown);return true;
}
bool FRainInput::PressAt(FVector2D At){
    if(!Visible)return false;
    for(const auto& T:Targets)if(T.Contains(At)){Pressed.Add(T.Key);return true;}
    return false;
}
bool FRainInput::Target(FKey Key,float X,float Y,float W,float H){
    FBox2D Bounds(FVector2D(X,Y),FVector2D(X+W,Y+H));
    Targets.Add({Key,Bounds});
    return Visible&&Inside&&Bounds.IsInsideOrOn(Point);
}
bool FRainInput::RoundTarget(FKey Key,float X,float Y,float Radius){
    Targets.Add({Key,FBox2D(FVector2D(X-Radius,Y-Radius),FVector2D(X+Radius,Y+Radius)),Radius});
    return Visible&&Inside&&Targets.Last().Contains(Point);
}
void FRainInput::Pointer(ARainHUD* Hud,float W,float H)const{
    if(!Visible||!Inside||!FSlateApplication::IsInitialized()||!Foreground(FSlateApplication::Get()))return;
    // A fine brass halo remains visible even if a platform hides the hardware cursor.
    for(const auto& T:Targets)if(T.Contains(Point)){
        float r=FMath::Clamp(FMath::Min(W/1440,H/810),.8f,1.85f)*10.f;
        for(int i=0;i<12;i++){
            const double a=i*UE_PI/8.,b=(i+1)*UE_PI/8.;
            Hud->DrawLine(Point.X+r*cos(a),Point.Y-r*sin(a),Point.X+r*cos(b),Point.Y-r*sin(b),FLinearColor(.97,.61,.22,.79),1.6f);
        }
        break;
    }
}
