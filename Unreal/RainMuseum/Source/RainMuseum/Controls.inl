// Local options are deliberately excluded from NPC, clue and model interactions.
void ARainPlayer::LocalAI(bool Enabled){
    if(!Play||!LocalActor)return;
    LocalActor->Enable(Enabled);
    Play->Prefs.actor=LocalActor->Enabled();
}
FString ARainPlayer::ActorStatus()const{
    return LocalActor?LocalActor->Label():FString(TEXT("已关闭"));
}
float ARainPlayer::DialogueGain()const{
    return Play?.1f*Play->Prefs.dialogue:1.f;
}
void ARainPlayer::ApplyOptions(){
    auto& Opt=Play->Prefs;
    if(LocalActor&&Opt.actor!=LocalActor->Enabled())LocalAI(Opt.actor);
    auto& Lens=View->PostProcessSettings;
    Lens.bOverride_AutoExposureBias=Opt.brightness!=0;
    Lens.AutoExposureBias=-.08f+Opt.brightness*.192f;
    if(auto Quality=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))){
        Quality->Set(Opt.percent(),ECVF_SetByGameOverride);
    }
    for(int i=0;i<Atmos.Num();i++)if(IsValid(Atmos[i]))
        Atmos[i]->SetVolumeMultiplier(Play->Coast.track[i]*.1f*Opt.coast);
}
void ARainPlayer::SettingsKeys(APlayerController* PC){
    auto& Opt=Play->Prefs;
    auto Press=[PC](FKey K){return FRainInput::Hit(PC,K);};
    if(!Opt.open){
        Threshold(0.f,true);
        Opt.open=true;
        Play->bHelp=Play->bClean=false;Play->Room.stop();Play->Room.guideTime=0;
        Opt.previousX=Opt.previousY=-1;
        if(Interface)Interface->Mode(PC,true,nullptr,true);
        return;
    }
    float x=0,y=0;
    int32 w=0,h=0;
    PC->GetViewportSize(w,h);
    RainWalk::Options::Layout L(w,h);
    int hover=-1;
    if(Interface&&Interface->Inside){
        x=Interface->Point.X;y=Interface->Point.Y;
        hover=L.hit(x,y);
        if(hover>=0&&(x!=Opt.previousX||y!=Opt.previousY))Opt.focus=hover;
        Opt.previousX=x;Opt.previousY=y;
    }
    bool click=Press(EKeys::LeftMouseButton);
    bool back=click&&x>=L.x-18*L.scale&&x<L.x+230*L.scale&&y>h*.86f&&y<h*.96f;
    if(Press(EKeys::I)||(Opt.focus==5&&(Press(EKeys::Enter)||Press(EKeys::SpaceBar)))||(click&&hover==5)){
        Opt.focus=5;LocalAI(!Opt.actor);return;
    }
    if(Press(EKeys::Escape)||Press(EKeys::Enter)||Press(EKeys::RightMouseButton)||back){
        Opt.open=false;
        if(Interface)Interface->Mode(PC,false);
        PC->FlushPressedKeys();return;
    }
    if(Press(EKeys::Up)||Press(EKeys::W))Opt.focus=(Opt.focus+Opt.Count-1)%Opt.Count;
    if(Press(EKeys::Down)||Press(EKeys::S))Opt.focus=(Opt.focus+1)%Opt.Count;
    int dir=(Press(EKeys::Right)||Press(EKeys::D)||Press(EKeys::MouseScrollUp))-
            (Press(EKeys::Left)||Press(EKeys::A)||Press(EKeys::MouseScrollDown));
    if(click&&hover>=0){
        Opt.focus=hover;
        float slider=(x-L.x)/L.scale;
        int k=Opt.ticks(hover);
        if(slider>=201&&slider<=384){
            dir=FMath::RoundToInt((slider-201.f)*k/183.f)-Opt.bars(hover);
        }else dir=slider>292?1:-1;
    }
    if(Press(EKeys::R)){Opt=RainWalk::Options();Opt.open=true;ApplyOptions();}
    else if(dir){Opt.adjust(dir);ApplyOptions();}
}
void ARainHUD::DrawSettings(ARainPlayer* User,float W,float H){
    auto& P=User->Play->Prefs;
    RainWalk::Options::Layout L(W,H);
    float sc=L.scale;
    FLinearColor paper(.946,.897,.787),gold(.863,.512,.183),dim(.507,.532,.536),ink(.006,.012,.018);
    UFont* font=GEngine->GetMediumFont();
    auto text=[&](const FString& word,float x,float y,float size,FLinearColor color){
        DrawText(word,color,x,y,font,size*sc);
    };
    for(int i=0;i<108;++i){
        float q=float(i)/108.f;
        DrawRect(FLinearColor(.0028,.005,.009,.973f-.91f*RainWalk::fade((q-.405f)/.44f)),
                 q*W,0,W/108.f+1.f,H);
    }
    float x=L.x;
    text(TEXT("E A S T    I S L A N D      /      I V"),x,H*.104,1.04,gold);
    text(TEXT("调查选项"),x,H*.151,2.42,paper);
    DrawRect(gold,x,H*.245,62*sc,1.5f*sc);
    text(TEXT("仅在本次游戏中生效"),x+84*sc,H*.233,.982f,dim);
    const TCHAR* items[]={TEXT("渲染比例"),TEXT("亮度"),TEXT("人声"),TEXT("环境声"),TEXT("复盘配乐"),TEXT("本地 AI 对话")};
    for(int i=0;i<P.Count;++i){
        float y=L.y+i*L.row;
        bool here=i==P.focus;
        if(here){
            DrawRect(FLinearColor(.304,.204,.086,.213),x-21*sc,y-12*sc,535*sc,51*sc);
            DrawRect(gold,x-22*sc,y-12*sc,2.4*sc,51*sc);
        }
        text(items[i],x,y,1.373f,here?gold:paper);
        auto shade=here?gold:dim;
        if(i==5){
            DrawRect(P.actor?FLinearColor(.083,.254,.201):FLinearColor(.063,.075,.08),x+201*sc,y-3*sc,77*sc,32*sc);
            DrawRect(P.actor?paper:dim,x+(P.actor?251:206)*sc,y+2*sc,22*sc,22*sc);
            text(User->ActorStatus(),x+302*sc,y+sc,1.12,shade);
            text(TEXT("I   切换"),x+423*sc,y+sc,1.017,gold);
            continue;
        }
        float track=x+201*sc,extent=183*sc;
        float t=y+14*sc;
        DrawRect(FLinearColor(.08,.097,.108),track,t-1*sc,extent,2*sc);
        float bar=extent*P.bars(i)/P.ticks(i);
        if(bar>.1f)DrawRect(shade,track,t-1.f*sc,bar,2.f*sc);
        for(int j=0;j<=P.ticks(i);j++){
            float u=track+extent*j/P.ticks(i);
            DrawRect(j<=P.bars(i)?shade:ink,u-sc,t-2.6f*sc,2*sc,5.2f*sc);
        }
        DrawRect(shade,track+bar-2.3f*sc,t-7.5f*sc,4.6f*sc,15*sc);
        FString value=i==1?(P.brightness==0?FString(TEXT("标准")):FString::Printf(TEXT("%+d"),P.brightness)):
            FString::Printf(TEXT("%d%%"),i==0?int(P.percent()):P.bars(i)*10);
        text(value,x+423*sc,y+sc,1.182,shade);
    }
    FString guide=P.focus!=5?TEXT("↑ ↓   选择       ← →   调整       R   还原默认"):
        User->LocalActor->Status==FEastActor::State::Missing?TEXT("缺少可选模型。可继续试玩。安装步骤见项目首页。"):
        User->LocalActor->Status==FEastActor::State::Failed?TEXT("模型未能启动，已切回录音。按 I 重试。"):
        P.actor?TEXT("仅在本机处理交谈和举证。关闭后释放模型。"):TEXT("关闭时仍可打字提问，使用已录对白与本地规则。");
    text(guide,x,H*.829,1.016,dim);
    text(User->Play->Chapter.Enabled?TEXT("Esc     返回菜单"):TEXT("Esc     继续调查"),x,H*.887,1.2,gold);
}
