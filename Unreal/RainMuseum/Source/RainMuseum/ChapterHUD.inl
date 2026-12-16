// Draw the chapter in the same viewport as the moving island. Reuse the
// game's Slate input layer so clicking and keyboard focus always agree.
bool ARainHUD::DrawChapter(ARainPlayer* User,float W,float H){
    auto& D=*User->Play;auto& C=D.Chapter;auto& Q=D.Study;auto& S=D.Room;
    auto UI=User->Interface;
    const float k=FMath::Min(W/1440.f,H/810.f);
    const auto gold=FLinearColor(.95f,.633f,.266f),paper=FLinearColor(.968f,.932f,.828f);
    const auto cool=FLinearColor(.669f,.766f,.823f),base=FLinearColor(.003f,.006f,.009f);
    UFont* font=GEngine->GetMediumFont();
    auto write=[&](const FString& word,float x,float y,float scale,FLinearColor tint,float align=0,float maxW=0){
        float width=0,height=0;scale*=k;
        GetTextSize(word,width,height,font,scale);
        if(maxW>0&&width>maxW){scale*=maxW/width;GetTextSize(word,width,height,font,scale);}
        x-=align*width;y-=height*.5f;
        DrawText(word,FLinearColor(.001,.002,.004,.88*tint.A),x+1.12*k,y+1.46*k,font,scale);
        DrawText(word,tint,x,y,font,scale);
    };
    auto strip=[&](float first,float last,float opacity,bool across){
        int prior=FMath::RoundToInt(first);
        for(int i=1;i<=112;i++){
            float t=float(i)/112;
            int end=FMath::RoundToInt(first+(last-first)*t);
            const float alpha=opacity*(1-RainWalk::fade(t));
            const float length=FMath::Abs(end-prior);
            if(length>0){
                FLinearColor tint(.002,.005,.010,alpha);
                if(across)DrawRect(tint,FMath::Min(end,prior),0,length,H);
                else DrawRect(tint,0,FMath::Min(end,prior),W,length);
            }
            prior=end;
        }
    };
    if(D.Prefs.open){DrawSettings(User,W,H);return true;}
    if(C.menu()){
        const bool question=C.Confirm!=FEastChapter::None;
        const bool paused=C.Mode==FEastChapter::Pause,done=C.Mode==FEastChapter::Credits;
        DrawRect(FLinearColor(.001,.004,.008,question?.65:paused?.49:.155),0,0,W,H);
        strip(0,W*.725f,.952f,true);strip(H,H-168*k,.62f,false);
        const float x=W*.084f,y=H*.5f,wide=(C.Chapters||question?497.f:393.f)*k;
        const auto copper=FLinearColor(.78,.466,.186,.69);
        const float rule=y-238*k;
        DrawLine(x,rule,x+53*k,rule,copper,1.52*k);
        write(done?TEXT("E A S T    I S L A N D      /      E P I L O G U E"):TEXT("S E V A L I N      /      E A S T    I S L A N D"),
              x+69*k,rule,1.011f,gold);
        FString name=C.Confirm==FEastChapter::Transfer?(C.Chosen==8?TEXT("清晨调查"):TEXT("抵达东岛")):
             question?(C.Confirm==FEastChapter::Quit?TEXT("退出游戏？"):TEXT("重新开始？")):
             C.Chapters?TEXT("章节选择"):paused?TEXT("暂  停"):done?TEXT("东岛卷终"):TEXT("巨  人  馆");
        if(!question&&!C.Chapters&&User->Inscription)ChapterTitle(this,User->Inscription,paused?2:done?1:0,x,y-158*k,(paused||done?86.f:99.f)*k,1.f);
        else write(name,x-3*k,y-158*k,question||done?3.93f:4.81f,paper);
        FString status;
        if(C.Confirm==FEastChapter::Quit)status=C.PrologueSeen&&C.Mode!=FEastChapter::Title?TEXT("保留本次调查进度，返回桌面。"):TEXT("返回桌面。");
        else if(question&&C.Chosen==8)status=TEXT("重新调查会先备份原手记。航程和东岛书签都会保留。");
        else if(question&&C.Chosen==0)status=TEXT("重新启航只重置船上进度。东岛和清晨手记都会保留。");
        else if(question)status=TEXT("重新开始会替换初访和夜查的书签，清晨调查会保留。");
        else if(C.Chapters)status=TEXT("船上航程、东岛探访与清晨调查分别保存。");
        else if(paused&&D.Route.active())status=D.Route.ship()?TEXT("序章   ·   无名之客"):TEXT("第一章   ·   第二扇窗");
        else if(done)status=FString::Printf(TEXT("建筑之谜已解开     ·     收录 %d 份手记"),S.count()+int(Q.keepsake)+Q.Pop(int(Q.scraps)));
        else if(paused)status=FString::Printf(TEXT("已核对 %d / 3 个疑点      ·      物证 %d / 8"),Q.stage,S.count());
        else if(C.HasSave&&!D.Route.started())status=TEXT("已有清晨手记。可从序章开始，补玩初访和夜查。");
        else status=TEXT("序章   无名之客     /     第一章   第二扇窗");
        write(status,x,y-87*k,1.298f,cool,0,W*.74f);
        DrawLine(x,y-51*k,x+wide,y-51*k,copper,1.03f*k);
        const float step=C.options()>6?50.f:C.options()>5?56.f:61.f;
        const float row=FMath::Min(step,56.f)*k;
        for(int i=0;i<C.options();i++){
            float top=y+(-35+step*i)*k,mid=top+row*.5f;
            bool over=UI&&UI->Target(Menu::key(i),x-8*k,top,wide+8*k,row);
            if(over&&UI->Moved&&C.Guard<=0&&!question)C.Selection=i;
            bool lit=i==C.Selection;
            if(lit){
                DrawRect(FLinearColor(.674,.451,.213,.167),x-9*k,top,wide+9*k,row);
                DrawRect(gold,x-9*k,top,2.6f*k,row);
                DrawLine(x+wide-37*k,mid,x+wide-17*k,mid,gold,k);
                DrawLine(x+wide-24*k,mid-7*k,x+wide-17*k,mid,gold,k);
                DrawLine(x+wide-24*k,mid+7*k,x+wide-17*k,mid,gold,k);
            }else if(over)DrawRect(FLinearColor(.674,.451,.213,.086f),x-9*k,top,wide+9*k,row);
            write(FString::Printf(TEXT("%02d"),i+1),x+15*k,mid,.933f,lit||over?gold:cool);
            write(Menu::name(C,D.Route,i),x+64*k,mid,1.418f,lit||over?paper:cool,0,wide-114*k);
        }
        if(done&&!question&&!C.Chapters){
            write(TEXT("我知道他们是怎么消失的了。"),W*.921f,H*.67f,1.352f,paper,1);
            write(TEXT("还有一个人，知道我们会从哪儿往里看。"),W*.921f,H*.67f+41*k,1.214f,cool,1);
        }
        write(C.Warning?C.Status:TEXT("↑  ↓    选择        回车    确认        鼠标    点击"),
              x,H-62*k,1.032f,C.Warning?gold:cool);
        write(TEXT("巨人馆     /     试玩版   0.3"),W*.932f,H-62*k,.991f,cool,1);
        return true;
    }
#include "PassageHUD.inl"
    auto speech=[&](float yy,bool voice,bool boxed){
        const int line=D.Reader.Line();
        if(line<0||!D.Reader.Playing)return;
        const auto& phrase=Journal::VoiceLines[line];
        const int seg=D.Reader.Segment();
        const bool she=(D.Reader.Current==35&&seg==8)||(D.Reader.Current==36&&(seg==0||seg==2))||D.Reader.Current==37;
        if(boxed)strip(H,H-241*k,.877f,false);
        if(voice)write(she?TEXT("恋   人"):TEXT("塔"),W*.5,yy-36*k,1.04f,gold,.5f);
        write(phrase.Text,W*.5,yy,1.536f,paper,.5f,W*.87f);
        write(phrase.English,W*.5,yy+36*k,1.144f,cool,.5f,W*.85f);
    };
    if(C.film()){
        const int shot=C.Shot;
        const float matte=FMath::Clamp(.5f*(H-W/2.29f),.058f*H,.136f*H);
        DrawRect(base,0,0,W,matte);DrawRect(base,0,H-matte,W,matte);
        strip(H-matte,H-matte-164*k,.672f,false);
        float seconds=D.Reader.Time;
        FString time=C.Mode==FEastChapter::Closing?TEXT("东岛     /     天亮以后"):
            shot<3?TEXT("塞瓦林群岛     /     抵达东岛"):
            shot<4?TEXT("第二夜     /     失踪"):
            shot<7?TEXT("23  :  20      /      昨夜"):
            TEXT("06  :  20      /      今晨");
        write(time,56*k,matte*.52f,1.052f,gold);
        write(C.FilmPaused?TEXT("空格    继续     ·     回车    跳过"):TEXT("空格    暂停     ·     回车    跳过"),
              W-55*k,matte*.52f,1.001f,cool,1);
        speech(H-matte-31*k,true,false);
        float duration=Journal::Pages[C.filmIndex()].Duration;
        DrawRect(FLinearColor(.97,.622,.27,.61),0,H-2*k,W*RainWalk::sat(seconds/duration),2*k);
        float alpha=FMath::Max(C.Black,1.f-RainWalk::fade((duration-seconds)/.883f));
        if(C.Mode==FEastChapter::Opening&&shot==6){
            float until=Journal::VoiceLines[Journal::Pages[35].Offset+6].End-seconds;
            alpha=FMath::Max(alpha,1.f-RainWalk::fade(until/1.19f));
        }
        if(C.Mode==FEastChapter::Opening&&shot==7){
            float now=seconds-Journal::VoiceLines[Journal::Pages[35].Offset+7].Start;
            alpha=FMath::Max(alpha,1.f-RainWalk::fade(now/.832f));
        }
        if(alpha>.001f)DrawRect(FLinearColor(.001,.002,.003,alpha),0,0,W,H);
        return true;
    }
    if(C.Black>.005f){DrawRect(FLinearColor(.001,.002,.003,C.Black),0,0,W,H);return true;}
    if(D.bClean||D.Bridge.Time<.824f||S.notes||S.survey||D.bAerial||S.target>=0||
       (User->Interview&&User->Interview->InConversation()))return false;
    if(C.Look.at>=0){
        auto& L=C.Look;
        if(L.returning||!L.noted)return true;
        const int card=RainWalk::Observations::clue(L.at);
        const FString kind=card>=0?FString::Printf(TEXT("物证  %02d"),card+1):TEXT("现场手记");
        strip(0,179*k,.78f,false);
        write(kind,64*k,62*k,1.067f,gold);write(UTF8_TO_TCHAR(RainWalk::Observations::title(L.at)),64*k,105*k,1.6f,paper);
        strip(H,H-265*k,.874f,false);
        speech(H-130*k,false,false);
        FString keys=L.at==12?TEXT("按住右键  查看针脚      "):TEXT("");
        keys+=D.Reader.Paused?TEXT("空格  继续      "):TEXT("空格  朗读 / 暂停      ");
        keys+=TEXT("T  重听      N  翻看手记      E  起身");
        write(keys,W*.5f,H-37*k,1.038f,gold,.5f,W*.9f);
        return true;
    }
    if(C.Cue>=0&&D.Reader.Playing){speech(H-122*k,true,true);return false;}
    if(C.Badge>0||C.Autosaved>0){
        FString badge=C.Badge>0?C.Status:TEXT("调查已保存");
        write(badge,W-45*k,43*k,.966f,C.Warning?gold:cool,1);
    }
    if(!D.bHelp&&S.held<0){
        if(C.Prompt>0&&S.time>9.f){
            Etch(FTheoryDesk::QuestionAt(S,Q),W*.5f,H-63*k,1.235f*k,paper,.5f,W*.73f);
        }else if(!D.bClean&&S.guideTime>0){
            write(TEXT("G    再次辨认方向"),46*k,H-89*k,1.16f,gold);
        }
    }
    return false;
}
