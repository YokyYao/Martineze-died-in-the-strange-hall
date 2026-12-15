// The explanation lives entirely behind the confirmed solution.
void ARainHUD::InviteReplay(ARainPlayer* User,float W,float H){
    auto UI=User->Interface;
    float k=FMath::Min(W/1440.f,H/810.f);
    const auto paper=FLinearColor(.965,.911,.787),gold=FLinearColor(.945,.609,.231),ink=FLinearColor(.006,.013,.021);
    const float x=.5f*W,y=H-232*k;
    UFont* font=GEngine->GetMediumFont();
    auto text=[&](const FString& title,float dx,float dy,float size,FLinearColor color){
        float sw=0,sh=0;GetTextSize(title,sw,sh,font,k*size);
        DrawText(title,color,x+dx*k-sw*.5f,y+dy*k-sh*.5f,font,k*size);
    };
    DrawRect(FLinearColor(.001,.002,.004,.216),0,0,W,H);
    for(int i=0;i<90;i++){
        float t=(i+.5f)/90;
        DrawRect(FLinearColor(.003,.008,.012,.956*RainWalk::fade(t*1.78f)),0,H-(1-t)*355*k,W,4*k+1);
    }
    const float wide=414*k,bx=x-wide*.5f,by=y+37*k;
    text(TEXT("东岛书房    /    复原已确认"),0,1,1.34f,paper);
    DrawLine(x-299*k,y,x-190*k,y,gold,1.27f*k);DrawLine(x+190*k,y,x+299*k,y,gold,1.27f*k);
    bool lit=UI&&UI->Target(EKeys::P,bx,by,wide,78*k);
    DrawRect(lit?paper:gold,bx,by,wide,78*k);
    FLinearColor rim(gold.R,gold.G,gold.B,lit?.86:.47);
    DrawLine(bx,by-5*k,bx+wide,by-5*k,rim,k);
    DrawLine(bx,by+83*k,bx+wide,by+83*k,rim,k);
    for(int j=0;j<17;j++)DrawLine(x-(142-j)*k,y+(65+j*.63f)*k,x-(142-j)*k,y+(87-j*.63f)*k,ink,k*1.24f);
    text(TEXT("回看当夜"),-9,76,1.893,ink);
    DrawRect(ink,x+108*k,y+54*k,49*k,43*k);
    text(TEXT("P"),132,75,1.31,lit?paper:gold);
    bool note=UI&&UI->Target(EKeys::N,x-270*k,y+146*k,276*k,49*k);
    bool back=UI&&UI->Target(EKeys::Escape,x+25*k,y+146*k,227*k,49*k);
    text(TEXT("N    直接看复盘手记"),-133,169,1.134,note?gold:paper);
    text(TEXT("Esc    留在模型前"),139,169,1.134,back?gold:paper);
}
void ARainHUD::ReviewText(ARainPlayer* User,float W,float H){
    const auto& D=*User->Play;
    using Film=RainWalk::Winding;
    int n=Film::chapter(D.Flight);
    const TCHAR* Beats[]={TEXT("东岛    /    夜访之前"),TEXT("机房    /    传动轴"),TEXT("馆内    /    第一次翻转"),
        TEXT("缩尺模型    /    书房"),TEXT("慢放    /    四角导轨"),TEXT("慢放    /    活动板下落"),
        TEXT("慢放    /    落定"),TEXT("昨夜    /    23:20"),TEXT("离开之后    /    回转"),
        TEXT("慢放    /    活动板归位"),TEXT("今晨    /    06:20")};
    const TCHAR* Lines[]={
        TEXT("先认准书房的窗。两次往里看，我们站的是同一个位置。"),
        TEXT("齿轮带动整座馆，四间书房随长廊一起转动。"),
        TEXT("长廊转过九十度，东西两端就有了二十五米的落差。"),
        TEXT("看这间书房。黑色吸水板沿着四根导轨移动。"),
        TEXT("看红色束带。四个人都固定在板子的同一面。"),
        TEXT("馆继续转，板子在重力下滑向原来的天花板。"),
        TEXT("板子落定，四个人都被挡在了下面。"),
        TEXT("馆已倒置。把手要向上提，压下去像是锁住了。窗外只看见板的背面。"),
        TEXT("我们走后，馆体转回原位。留意同一块板子。"),
        TEXT("板子滑回来，原来朝下的那一面翻了上来。"),
        TEXT("同一扇窗。现在，我们能看见四个人了。")};
    float k=FMath::Min(W/1440.f,H/810.f);
    UFont* Font=GEngine->GetMediumFont();
    FLinearColor paper(.975,.936,.847),gold(.961,.643,.28),black(.002,.006,.012,.88);
    auto strip=[&](FString Words,float cx,float cy,float size,FLinearColor tint,bool center){
        float w=0,h=0;GetTextSize(Words,w,h,Font,k*size);
        float left=center?cx-w/2:cx;
        DrawRect(black,left-19*k,cy-10*k,w+38*k,h+20*k);
        DrawText(Words,tint,left,cy,Font,size*k);
    };
    strip(Beats[n],W*.045f,H*.063f,1.11,gold,false);
    if(D.Room.hold)strip(TEXT("已暂停"),W*.854f,H*.063f,1.1f,paper,false);
    float y=H-(D.bHelp?176.f:103.f)*k;
    strip(Lines[n],W*.5f,y,1.412f,paper,true);
    float x=W*.5f-332*k,by=H-(D.bHelp?122.f:45.f)*k,span=664*k;
    DrawRect(FLinearColor(.011,.018,.022,.87),x,by,span,k*4);
    DrawRect(gold,x,by,span*RainWalk::sat(D.Flight/Film::Duration),k*4);
    for(float t:{13.60f,21.66f,25.36f,32.70f})
        DrawRect(paper,x+span*t/Film::Duration,by-2*k,1.8f*k,8*k);
    if(!D.bHelp){
        DrawText(TEXT("空格   暂停 / 继续     ←  →   前后半秒"),paper,W*.045f,H-52*k,Font,.96*k);
        DrawText(TEXT("N   复盘手记      H   镜头"),paper,W-302*k,H-52*k,Font,.96*k);
    }
}
