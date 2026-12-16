    auto& V=D.Route;
#if !UE_BUILD_SHIPPING
    if(D.Chapter.bVoyageTest&&FParse::Param(FCommandLine::Get(),TEXT("RainGestureSlow")))return true;
#endif
    if(D.Chapter.bVoyageTest&&V.CloseFrame>0&&FParse::Param(FCommandLine::Get(),TEXT("RainPlate")))return true;
    // The clock is drawn by the same HUD pass during both chapters.
    if(V.active()){
        using St=Voyage::Stage;
        float y=H;
        if(V.film()){
            float matte=FMath::Clamp(.5f*(H-W/2.27f),.056f*H,.125f*H);
            // Release the matte with the camera, revealing the deck underneath.
            // No flash to a black card when the player takes the first step.
            if(V.State==St::Inlet&&V.LineId==7)matte*=1.f-RainWalk::fade((V.Read-Voyage::Lines[7].Duration+.853f)/1.13f);
            if(V.State==St::Land&&V.LineId==42)matte*=1.f-RainWalk::fade((V.Read-Voyage::Lines[42].Duration+.616f)/.861f);
            if(V.leaving())matte*=RainWalk::fade(V.Departure/.676f);
            if(V.emerging())matte*=RainWalk::fade(V.FerryExit/.676f);
            DrawRect(base,0,0,W,matte);DrawRect(base,0,H-matte,W,matte);y-=matte;
            const bool doorDay=V.LineId<6&&(V.LineId>3||(V.LineId==3&&V.stepIn()>=0.f));
            const bool pier=V.LineId==6&&V.Read<Voyage::Beats::ReportAt;
            const TCHAR* place=V.onPrint()?TEXT("数周前    /    塞瓦林公报"):V.inGallery()?TEXT("中心岛    /    八角馆"):
                V.State==St::Inlet?(V.LineId<1?TEXT("塞瓦林群岛    /    中心岛"):V.LineId<6?TEXT("登岛当日    /    八角馆门前"):
                    pier?TEXT("中心岛    /    八角馆门厅"):TEXT("东行客船")):
                V.leaving()?TEXT("第一晚    /    离馆"):V.emerging()?TEXT("东岛    /    靠岸"):V.State==St::Land?TEXT("东岛    /    巨人第四馆"):V.State==St::Light?TEXT("第三天    /    晨雾"):TEXT("第二夜    /    失踪");
            const float time=V.onPrint()?V.T-Voyage::Passage::HeadlineAt:V.inGallery()?V.Read-Voyage::Passage::WalkGallery:
                V.emerging()?V.FerryExit:V.leaving()?V.Departure:V.State==St::Inlet&&V.LineId>=6?
                    V.T-Voyage::RunTo(6)-(pier?0.f:Voyage::Beats::ReportAt):V.State==St::Inlet&&V.LineId>=1?(doorDay?V.T-Voyage::RunTo(3)-Voyage::Passage::PorticoAt():99.f):V.T;
            const float badge=1.f-RainWalk::fade((time-(V.State==St::Inlet?4.9f:4.1f))/1.4f);
            if(V.State==St::Inlet&&V.LineId==0&&V.Read<4.4f){
                LoadTimepiece();
                const float alpha=RainWalk::fade((V.Read-.42f)/.86f)*(1.f-RainWalk::fade((V.Read-3.03f)/1.17f));
                const float bw=436.f*k,bh=.3125f*bw,bx=55*k,by=H-matte-bh-63*k;
                if(Timepiece[5]&&alpha>.003f){
                    DrawTexture(Timepiece[5],bx+1.2*k,by+2.3*k,bw,bh,0,0,1.f,480.f/1152.f,FLinearColor(.003,.002,0,.82f*alpha),EBlendMode::BLEND_Translucent);
                    DrawTexture(Timepiece[5],bx,by,bw,bh,0,0,1.f,480.f/1152.f,FLinearColor(1.f,1.f,1.f,alpha),EBlendMode::BLEND_Translucent);
                }
            }
            FLinearColor tint=gold;tint.A*=badge;
            if(badge>0.f&&matte>34.f*k)write(place,52*k,matte*.5f,1.119f,tint);
            if(V.Holding||D.bHelp||V.T<4.3f||V.islandRide()){
                FLinearColor ink=paper;
                ink.A*=V.Holding||D.bHelp?1.f:1.f-RainWalk::fade((V.T-3.4f)/.9f);
                if(ink.A>.002f&&matte>34.f*k)write(V.Holding?TEXT("空格   继续      回车   跳过      Esc   菜单"):V.islandRide()?TEXT("鼠标   环视      滚轮   变焦      回车   跳过"):TEXT("空格   暂停      回车   跳过      Esc   菜单"),W-54*k,.5f*matte,1.03f,ink,1);
            }
        }else{
            if(V.Exam==Voyage::Spyglass){
                if(!Aperture)Aperture=Wayfinding::Eyecup();
                // Do not let the field stop float on the backdrop. First get
                // onto the axis of the glass, then close within its brass rim.
                const float approach=RainWalk::fade((V.Fade-.405f)/.153f);
                const float relief=RainWalk::fade((V.Fade-PacketHull::OcularCut)/.36f);
                if(approach>.0001f&&Aperture){
                    const float radius=H*(FMath::Lerp(.254f,.311f,approach)+.16f*relief);
                    const float dx=.5f*W/radius,dy=.5f*H/radius;
                    DrawTexture(Aperture,0,0,W,H,.5f*(1.f-dx),.5f*(1.f-dy),dx,dy,
                              FLinearColor(.0018f,.0025f,.0033f,approach));
                    // Brief darkening at the pupil on both the inward and outward trip.
                    const float shade=.42f*RainWalk::fade((V.Fade-.416f)/.164f)*
                                      (1.f-RainWalk::fade((V.Fade-.624f)/.144f));
                    if(shade>.002f)DrawRect(FLinearColor(.004f,.006f,.009f,shade),0,0,W,H);
                }
                if(relief>.001f)for(int i=-6;i<=6;i++){
                    const float x=W*.5f+i*27*k;
                    DrawLine(x,H*.5f+76*k,x,H*.5f+(i%3?83:89)*k,FLinearColor(.856,.738,.449,relief*.674f),1);
                }
            }
            const bool walk=V.Exam<0;
            if(walk&&D.bClean&&!V.speaking()&&!V.Log){
                if(C.Black>0)DrawRect(FLinearColor(0,0,0,C.Black),0,0,W,H);
                return true;
            }
            if(walk&&!V.Log){
                FString goal;
                if(V.ship()){
                    if(!V.visited(Voyage::Woman))goal=TEXT("答复窗边的恋人");
                    else if(!V.visited(Voyage::Invitation))goal=TEXT("看看休息厅桌上的邀请函");
                    else if(!V.visited(Voyage::Man))goal=TEXT("沿侧甲板去船头，找金面具的旅客");
                    else if(!V.visited(Voyage::Spyglass))goal=TEXT("用船头的望远镜看向东岛");
                    else goal=V.X>1050?TEXT("回车   抵达东岛    ·    也可以继续探索"):TEXT("准备好后，回到船头");
                }else if(V.State==St::Tour){
                    goal=V.Windows?TEXT("回车    返回酒店，进入第二夜"):!S.door[0].opening?TEXT("走近大门，按 E 推开"):
                        TEXT("穿过中厅向左转，去第一间书房找节制");
                }else if(V.State==St::Patrol){
                    goal=!(V.Windows&16)?TEXT("试试门是否能打开"):(V.Windows&15)!=15?
                        FString::Printf(TEXT("沿外廊查看四扇高窗      %d / 4"),int(__builtin_popcount(unsigned(V.Windows&15)))):
                        TEXT("折回大门左手边第一扇窗");
                }else{goal=TEXT("回到昨夜最后站过的位置");}
                if(LastObjective!=goal||V.T<.07f){LastObjective=goal;ObjectiveTime=GetWorld()->GetTimeSeconds();}
                const double elapsed=GetWorld()->GetTimeSeconds()-ObjectiveTime;
                const bool arrived=V.ship()?V.enough()&&V.X>1050:V.State==St::Tour&&V.Windows;
                const bool force=arrived||D.bHelp||V.Guide>0||S.guideTime>0;
                const float linger=force?1.f:RainWalk::fade(float(elapsed-1.24)/.55f)*(1.f-RainWalk::fade(float(elapsed-5.75)/.81f));
                if(linger>.01f&&!V.speaking()&&S.held<0){
                    Etch(goal,W*.5f,H-(D.bHelp?129:57)*k,1.093f*k,FLinearColor(.914,.927,.907,linger),.5f,.74f*W);
                }
                if(S.held<0){
                    int target=V.TargetId;
                    if(!V.speaking())Pinpoint(W*.5f,H*.5f,k);
                    if(target>=0&&!V.speaking()&&V.Grip<0){
                        if(V.ship()){
                            const bool talk=target<3;
                            FVector at=Voyage::Origin+Voyage::mark(target);
                            if(talk)at.Z-=17.;
                            if(target==Voyage::Woman)at+=FVector(0.,-8.,6.);
                            if(target==Voyage::Hatch)at+=FVector(10,34,3);
                            FString prompt=talk?FString::Printf(TEXT("与%s交谈"),Voyage::Stations[target]):FString(Voyage::Stations[target]);
                            PromptAt(at,200+target,prompt,talk);
                        }else if(V.State==St::Tour){
                            if(target==5)PromptAt(Site(-5.58,1.31,1.71),105,TEXT("与节制交谈"),true);
                            else if(target==0)PromptAt(Site(.244,2,4.263),0,TEXT("推开大门"));
                            else PromptAt(Site(RainWalk::rooms[target-1]+.444,1.294,-4.222),target,TEXT("推开书房门"));
                        }else if(target==4)PromptAt(Site(.244,2,4.263),104,TEXT("试试把手"));
                        else PromptAt(Site(RainWalk::rooms[target],1.69,4.143),90+target,
                            V.State==St::Patrol&&(V.Windows&(1<<target))?TEXT("再看一眼"):TEXT("撑上窗台"));
                    }
                }
                if(!V.speaking()&&D.bHelp){
                    Glyph(6,0,H-159*k,W,159*k,FLinearColor(.001,.003,.007,.55));
                    Etch(TEXT("H   收起帮助       Tab   怀表       按住 Option   显示鼠标       V   隐藏界面       右键   聚焦"),W*.5f,H-77*k,1.05f*k,paper,.5f);
                    const TCHAR* controls=V.ship()?TEXT("WASD   行走      Shift   快走      E   调查      T   交谈      N   航行手记      G   看向目标      Esc   菜单"):
                        TEXT("WASD   行走      E   互动      F   手电      G   辨认方向      Esc   菜单");
                    Etch(controls,W*.5f,H-38*k,1.043f*k,paper,.5f,.91f*W);
                }else if(!V.speaking()&&V.T<9.f){
                    Etch(TEXT("Tab    怀表       H    操作"),W-48*k,H-38*k,1.018f*k,FLinearColor(.89,.901,.85,.868f*(1.f-RainWalk::fade(V.T-8.f))),1);
                }
            }else if(V.ship()&&V.Exam<=2&&!V.Dropping&&!V.speaking()){
                const bool lounge=V.Exam==Voyage::Woman;
                const float x=(lounge?.746f:.655f)*W,w=(lounge?.234f:.302f)*W,cy=H*.505f;
                const float f=RainWalk::fade((V.Fade-.218f)/.497f);
                Glyph(5,W*.51f,0,W*.49f,H,FLinearColor(.002,.005,.006,.282f*f));
                Glyph(4,x-209*k,cy-318*k,748*k,658*k,FLinearColor(.003,.005,.007,.207f*f));
                const auto warm=FLinearColor(.99,.769,.393,f),ivory=FLinearColor(.985,.967,.905,f);
                Etch(Voyage::Stations[V.Exam],x+1*k,cy-140*k,1.857f*k,ivory);
                const TCHAR* roles[]={TEXT("T H E   L O V E R S"),TEXT("T E M P E R A N C E"),TEXT("C A P T A I N")};
                Etch(roles[V.Exam],x+1*k,cy-105*k,.828f*k,warm);
                DrawLine(x,cy-82*k,x+57*k,cy-82*k,FLinearColor(.936,.643,.263,.8f*f),1.15*k);
                for(int n=0;n<3;n++){
                    const float top=cy+(-68+62*n)*k,mid=top+29*k;
                    const bool over=UI&&UI->Target(Archive::Numbers[n],x-14*k,top,w,58*k);
                    if(over&&UI->Moved)V.Selection=n;
                    const bool done=V.Spoken&(1<<(V.Exam*3+n));
                    const bool on=V.Selection==n;
                    const auto tint=done?FLinearColor(.491,.515,.514,.91f*f):on?warm:ivory;
                    ChoiceMark(n+1,x+14*k,mid,k,on?warm:tint,on);
                    Etch(Voyage::Topics[V.Exam][n],x+52*k,mid,1.34f*k,tint,0,w-143*k);
                    if(done)Etch(TEXT("已问"),x+w-41*k,mid,.952f*k,tint,1);
                }
                Etch(TEXT("E     结束交谈"),x+9*k,cy+165*k,1.109f*k,FLinearColor(.852,.889,.891,f));
                if(UI)UI->Target(EKeys::E,x-5*k,cy+140*k,177*k,49*k);
            }else if(!V.Dropping){
                strip(H,H-109*k,.719f,false);
                FString keys=V.speaking()?TEXT("空格    下一句      "):TEXT("");
                const bool ending=V.Start==Voyage::Four.First||V.Start==Voyage::Empty.First||V.Start==Voyage::Stay.First;
                if(!ending&&!(V.ship()&&V.Exam<=2))keys+=V.Exam==Voyage::Spyglass?TEXT("鼠标    环视      滚轮    变焦      E    放下"):V.patrol()?TEXT("鼠标    环视       E    放下"):TEXT("E    收起");
                write(keys,W*.5f,H-34*k,1.044f,gold,.5f);
            }
        }
        if(V.speaking()){
            const auto& ln=Voyage::Lines[V.LineId];
            const TCHAR *zh=ln.Zh,*en=ln.En;
            bool split=false,visible=false;
            for(const auto& part:Voyage::Beats::Lines)if(part.Id==V.LineId){
                split=true;
                if(V.Read>=part.From&&V.Read<part.Until){zh=part.Zh;en=part.En;visible=true;break;}
            }
            if(visible||!split){
                if(!V.film())strip(y,y-237*k,.729f,false);
                // Keep both languages clear of the paper and the pencil.
                // Let the height of the lower matte change without moving the baseline.
                const float yy=V.film()?H-66*k:y-121*k;
                if(V.film()){
                    const float darken=V.State==St::Inlet&&V.LineId==6&&V.Read<Voyage::Beats::RosterEnd?.956f:.63f;
                    strip(y,y-123*k,darken,false);
                }
                if(V.State==St::Inlet&&V.LineId==6&&V.Read<Voyage::Beats::RosterEnd){
                    const TCHAR* names=TEXT("南岛    世界、命运之轮、恶魔、审判      /      西岛    倒吊人、愚者");
                    write(names,W*.5f,yy-42*k,1.297f,gold,.5f,W*.90f);
                }else if(V.State==St::Inlet&&V.LineId==1)
                    write(TEXT("马丁内斯   ·   数周前的公告"),W*.5f,yy-37*k,1.091f,gold,.5f);
                else if(V.State!=St::Inlet||V.LineId==4||V.LineId==5||V.LineId==7||(V.LineId==6&&V.Read<Voyage::Beats::ReportAt))
                    write(ln.Name,W*.5f,yy-37*k,1.091f,gold,.5f);
                write(zh,W*.5f,yy,V.film()?1.633f:1.51f,paper,.5f,W*.906);
                write(en,W*.5f,yy+35*k,V.film()?1.183f:1.142f,cool,.5f,W*.917);
            }
        }
        if(V.leaving()||V.emerging()){
            const float f=V.leaving()?FMath::Max(1.f-RainWalk::fade(FMath::Abs(V.Departure-.91f)/.83f),
                                  RainWalk::fade((V.Departure-4.38f)/.978f)):RainWalk::fade((V.FerryExit-1.55f)/.735f);
            if(f>0.f)DrawRect(FLinearColor(.001,.002,.003,f),0,0,W,H);
        }
        if(V.Log){
            const float x=W*.5f-279*k,top=H*.5f-286*k;
            DrawRect(FLinearColor(.012,.021,.026,.961),x,top,558*k,572*k);
            DrawRect(gold,x,top,558*k,2*k);
            write(TEXT("航行手记   /   EASTBOUND"),x+41*k,top+49*k,1.466f,gold);
            const TCHAR* piers[]={TEXT("南岛     世界、命运之轮、恶魔、审判"),TEXT("西岛     倒吊人、愚者"),TEXT("东岛     塔、恋人、节制")};
            for(int i=0;i<3;i++)write(piers[i],x+41*k,top+(98+31*i)*k,1.185f,i==2?gold:paper);
            DrawLine(x+41*k,top+189*k,x+517*k,top+189*k,FLinearColor(.941,.762,.442,.332),k);
            const int ids[]={3,4,6,7,0,1,2,8};
            const TCHAR* notes[]={TEXT("邀请函    九位来客，一位继承人"),TEXT("报纸    东岛档案馆封存"),TEXT("行李    衬里藏着反抗军的纸条"),TEXT("海图    中心岛到东岛一小时"),
                TEXT("恋人    靠窗画画的女客"),TEXT("节制    在船头望向远处"),TEXT("船长    在上层驾驶台"),TEXT("望远镜    四扇窗和一座铁廊")};
            for(int j=0;j<8;j++)write(V.visited(ids[j])?notes[j]:TEXT("—"),x+41*k,top+(223+35*j)*k,1.17f,V.visited(ids[j])?paper:cool);
            write(TEXT("N   合上"),x+41*k,top+529*k,1.031f,gold);
        }
        if(C.Black>0)DrawRect(FLinearColor(0,0,0,C.Black),0,0,W,H);
        return true;
    }
