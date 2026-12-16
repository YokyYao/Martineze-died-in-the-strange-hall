// A watch is accessible only while walking. Its cursor mode has no overlap with
// the interview editor, notes or the deduction desk. The three hands use one timeline.
namespace Fob {
    // Match the cursor, loop at the top of the crown and the visible dial.
    constexpr float X=63.f,Y=72.f,R=36.f,Halo=43.f;
}
bool ARainPlayer::CanReadTime()const{
    if(!Play)return false;
    const auto& D=*Play;const auto& C=D.Chapter;const auto& V=D.Route;const auto& S=D.Room;
    return C.Enabled&&C.active()&&!D.bVisit&&!D.bAerial&&!D.bClean&&!D.Prefs.open&&
        !S.notes&&!S.survey&&S.held<0&&S.target<0&&C.Look.at<0&&!C.film()&&C.Cue<0&&
        D.Watch.Title<0&&!V.film()&&V.Exam<0&&!V.Log&&!V.speaking()&&V.Grip<0&&
        !(Interview&&Interview->InConversation())&&!(D.Desk&&D.Desk->Active())&&!D.Arrival.active();
}
bool ARainPlayer::TimepieceInput(float dt){
    auto& D=*Play;auto& W=D.Watch;auto& C=D.Chapter;auto& V=D.Route;
    APlayerController* pc=Cast<APlayerController>(Controller);
    if(!pc||!C.Enabled||!C.active())return false;
    auto hit=[&](FKey key){
#if !UE_BUILD_SHIPPING
        if(C.bVoyageTest&&key==EKeys::Tab&&D.RollKey==key)return true;
#endif
        return FRainInput::Hit(pc,key);
    };
    if(W.Title>=0){
        W.Age+=dt;
        if(hit(EKeys::Escape)){W.Title=-1;C.Black=0;return false;}
        if(W.Age>3.32f||hit(EKeys::Enter)||hit(EKeys::SpaceBar)||hit(EKeys::LeftMouseButton)){
            W.Title=-1;C.Black=0;C.Guard=.07f;return true;
        }
        // Let the light, water and actors move while the letters dissolve. The
        // player's arrival clock starts when control passes to them.
        V.World+=dt;D.Clock+=dt;D.Room.time+=dt;
        D.Room.stop();UpdateSet();
        return true;
    }
    if(!CanReadTime()){
        if(W.Pointing&&!C.menu()&&!D.Prefs.open&&Interface&&!V.Log&&V.Exam<0&&
            !(Interview&&Interview->InConversation())&&!D.Room.survey&&!D.Room.notes)Interface->Mode(pc,false);
        W.Open=W.Pointing=W.SuppressAlt=false;W.Zoom=0;
        return false;
    }
    bool alt=FSlateApplication::IsInitialized()&&FSlateApplication::Get().IsActive()&&
                   FSlateApplication::Get().GetModifierKeys().IsAltDown();
#if !UE_BUILD_SHIPPING
    if(W.TestPointer&&C.bVoyageTest)alt=true;
#endif
    if(!alt)W.SuppressAlt=false;
    const bool click=hit(EKeys::LeftMouseButton);
    bool direct=false;
    if(!W.Pointing&&!W.Open&&click&&pc->bShowMouseCursor){
        float x=0,y=0;int ww=0,hh=0;pc->GetViewportSize(ww,hh);
        const float k=FMath::Min(ww/1440.f,hh/810.f);
        if(pc->GetMousePosition(x,y))direct=FMath::Square(x-Fob::X*k)+FMath::Square(y-Fob::Y*k)<FMath::Square(Fob::Halo*k);
    }
    const bool release=hit(EKeys::Escape)||hit(EKeys::RightMouseButton);
    if(W.Open&&(release||click||hit(EKeys::Tab))){
        W.Open=false;W.SuppressAlt=alt;
    }else if(!W.Open&&W.Zoom<=0&&(hit(EKeys::Tab)||direct)){
        W.Open=true;D.bHelp=false;
    }else if(W.Pointing&&(release||click))W.SuppressAlt=alt;
    const bool taken=W.Pointing||W.Zoom>.001f;
    W.Zoom=FMath::Clamp(W.Zoom+dt*(W.Open?2.56f:-3.29f),0.f,1.f);
    const bool freePointer=(alt&&!W.SuppressAlt)||W.Open||W.Zoom>0;
    if(freePointer!=W.Pointing){
        W.Pointing=freePointer;
        if(Interface){
            Interface->Mode(pc,freePointer);
            if(freePointer&&!W.Open&&!D.bValidation){
                int ww=0,hh=0;pc->GetViewportSize(ww,hh);
                float k=FMath::Min(ww/1440.f,hh/810.f);
                if(k>0)pc->SetMouseLocation(FMath::RoundToInt(Fob::X*k),FMath::RoundToInt(Fob::Y*k));
            }
        }
    }
    if(!freePointer&&!taken)return false;
    D.Room.stop();V.Walk=0;V.Guide=0;D.Room.guideTime=0;
    V.World+=dt;V.T+=dt;D.Room.time+=dt;D.Clock+=dt;C.Clock+=dt;
    C.Black=FMath::Max(0.f,C.Black-1.51f*dt);
    C.Guard=FMath::Max(0.f,C.Guard-dt);
    UpdateSet();return true;
}
void ARainHUD::LoadTimepiece(){
    if(Timepiece.Num())return;
    Timepiece.SetNum(6);
    const FString location=FPaths::ProjectContentDir()/TEXT("Archive/Recall");
    const TCHAR* parts[]={TEXT("pocket"),TEXT("dial"),TEXT("hour"),TEXT("minute"),TEXT("seconds")};
    for(int i=0;i<5;i++){
        TArray<uint8> png;
        const FString file=location/FString::Printf(TEXT("chrono-%s.png"),parts[i]);
        if(FFileHelper::LoadFileToArray(png,*file)){
            Timepiece[i]=FImageUtils::ImportBufferAsTexture2D(png);
            if(Timepiece[i])Timepiece[i]->NeverStream=true;
        }
        if(!Timepiece[i])UE_LOG(LogTemp,Error,TEXT("CHRONO_MISSING %s"),parts[i]);
    }
    constexpr int WW=1536,HH=1152;
    TArray<uint8> encoded,types;types.SetNumUninitialized(WW*HH*4);
    if(FFileHelper::LoadFileToArray(encoded,*(location/TEXT("frontispiece.type")))&&
       FCompression::UncompressMemory(NAME_Zlib,types.GetData(),types.Num(),encoded.GetData(),encoded.Num())){
        auto ink=UTexture2D::CreateTransient(WW,HH,PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(types.GetData(),types.Num()));
        if(ink){ink->SRGB=true;ink->NeverStream=true;ink->Filter=TF_Bilinear;ink->UpdateResource();Timepiece[5]=ink;}
    }
    if(!Timepiece[5])UE_LOG(LogTemp,Error,TEXT("CHRONO_MISSING opening type"));
}
void ARainHUD::ShowTimepiece(ARainPlayer* User,float W,float H){
    auto& D=*User->Play;auto& M=D.Watch;auto& V=D.Route;
    const float opacity=RainWalk::fade((1.f-D.Chapter.Black)*2);
    if(opacity<.01f)return;
    LoadTimepiece();
    const float k=FMath::Min(W/1440.f,H/810.f),t=RainWalk::fade(M.Zoom);
    const float x0=Fob::X*k,y0=Fob::Y*k;
    bool bright=false;
    if(User->Interface&&M.Pointing&&!M.Open&&M.Zoom==0){
        bright=User->Interface->RoundTarget(EKeys::Tab,x0,y0,Fob::Halo*k);
        bright|=User->Interface->RoundTarget(EKeys::Tab,x0,y0-43*k,10*k);
    }
    const float x=FMath::Lerp(x0,.50f*W,t),y=FMath::Lerp(y0,.557f*H,t);
    const float r=FMath::Lerp(k*(bright?Fob::R+2.f:Fob::R),FMath::Min(.322f*H,.411f*W),t),size=3*r;
    const float base=opacity*FMath::Lerp(bright?.965f:.847f,1.f,t);
    const double clock=V.localTime();
    if(t>.001f){
        DrawRect(FLinearColor(.001,.004,.006,.58f*t),0,0,W,H);
        Glyph(4,x-r*1.76f,y-r*1.76f,3.52f*r,3.52f*r,FLinearColor(.0,.0,.0,.43f*t));
    }
    if(!Timepiece[0]||!Timepiece[1]){
        Etch(V.clock(),x,y,(1.1f+1.3f*t)*k,FLinearColor::White,.5f);
        return;
    }
    auto layer=[&](int index,float theta,FLinearColor color,float dx=0,float dy=0){
        if(!Timepiece[index]||color.A<.002f)return;
        DrawTexture(Timepiece[index],x+dx-size/2,y+dy-size/2,size,size,0,0,1,1,color,
                    EBlendMode::BLEND_Translucent,1,false,theta,FVector2D(.5,.5));
    };
    float large=RainWalk::fade((M.Zoom-.54f)/.31f);
    layer(0,0,FLinearColor(.002,.003,.004,.67f*base),0,.026f*r+1.f);
    // Dim the enamel and case of the corner watch, not its hands or
    // enlarged engraving. An alpha-only fade loses contrast against sea fog.
    const float sheen=FMath::Lerp(bright?.68f:.405f,1.f,t);
    if(large<1)layer(0,0,FLinearColor(sheen,.98f*sheen,.934f*sheen,base));
    layer(1,0,FLinearColor(1.,1.,1.,base*large));
    if(large>.001f&&Timepiece[5]){
        // The travel calendar is engraved into the nine o'clock aperture.
        const FString digits=FString::FromInt(V.storyDay());
        // Letterpress "day" and a sequential number, no calendar invented for the story.
        const float h=FMath::Min(.093f,.226f/(1.57f+digits.Len()*.71f))*r;
        const float start=x-.327f*r-.5f*h*(1.57f+digits.Len()*.71f);
        const FLinearColor brown(.033,.018,.011,large);
        DrawTexture(Timepiece[5],start,y-h*.77f,h*1.56f,h*1.56f,0.f,960.f/1152.f,2.f/12,192.f/1152.f,brown,BLEND_Translucent);
        for(int i=0;i<digits.Len();i++){
            int code=digits[i]-'0'+2;
            DrawTexture(Timepiece[5],start+h*(1.57f+.71f*i),y-h*.80f,h*.71f,h*1.53f,
                code/12.f,960.f/1152.f,1.f/12,192.f/1152.f,brown,BLEND_Translucent);
        }
    }
    const auto hands=Voyage::WatchMovement::read(clock);
    const float angles[]={float(hands.Hour),float(hands.Minute),float(hands.Second)};
    for(int i=0;i<3;i++){
        layer(i+2,angles[i],FLinearColor(.013,.009,.003,(i<2?.39f:.24f)*base),.005f*r,.011f*r);
        layer(i+2,angles[i],FLinearColor(1.,1.,1.,base));
    }
    if(M.Pointing&&M.Zoom<=.001f)
        Etch(TEXT("查看怀表"),x0+49*k,y0,1.19f*k,bright?FLinearColor(.998,.751,.36):FLinearColor(.94,.917,.822));
    if(M.Zoom>.71f)
        Etch(TEXT("点击收起     ·     Tab"),W*.5f,H-43*k,1.086f*k,FLinearColor(.944,.906,.799,.85f*RainWalk::fade((M.Zoom-.71f)/.29f)),.5f);
}
void ARainHUD::Frontispiece(ARainPlayer* User,float W,float H){
    auto& watch=User->Play->Watch;
    LoadTimepiece();
    const float t=watch.Age;
    const float out=1.f-RainWalk::fade((t-2.51f)/.81f);
    const float in=RainWalk::fade((t-.108f)/.67f);
    const float a=in*out;
    const float opacity=.768f*RainWalk::fade(t/.746f)*out;
    if(opacity<=.0001f)return;
    DrawRect(FLinearColor(.002,.005,.007,opacity),0,0,W,H);
    if(a<=.0001f)return;
    const float k=FMath::Min(W/1440.f,H/810.f);
    const float width=(772.f+21.f*RainWalk::fade(t/3.5f))*k,height=width*480.f/1536.f;
    const float x=.5f*(W-width),y=.5f*(H-height);
    if(Timepiece[5]){
        DrawTexture(Timepiece[5],x+1.2*k,y+2.3*k,width,height,0,watch.Title*480.f/1152.f,1.f,480.f/1152.f,FLinearColor(.003,.002,.0,.82f*a),EBlendMode::BLEND_Translucent);
        DrawTexture(Timepiece[5],x,y,width,height,0,watch.Title*480.f/1152.f,1.f,480.f/1152.f,FLinearColor(1,1,1,a),EBlendMode::BLEND_Translucent);
    }
}
