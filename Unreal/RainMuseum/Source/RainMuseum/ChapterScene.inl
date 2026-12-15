bool ARainPlayer::ObservationKeys(APlayerController* PC){
    auto& D=*Play;auto& C=D.Chapter;auto& L=C.Look;auto& S=D.Room;
    if(!C.active()||D.bAerial||S.survey||S.notes||S.target>=0||S.held>=0)return false;
    auto Key=[&](FKey K){return FRainInput::Hit(PC,K);};
    bool act=Key(EKeys::E)||Key(EKeys::LeftMouseButton);
    if(L.at>=0){
        if(Key(EKeys::Escape)||Key(EKeys::RightMouseButton)||(act&&L.noted))L.release();
        else if(Key(EKeys::N)&&L.noted)L.release(true);
        else if(L.noted&&(Key(EKeys::T)||Key(EKeys::SpaceBar)))VoiceAction(Key(EKeys::T));
        else if(Key(EKeys::F))S.torch=!S.torch;
        return true;
    }
    if(!act)return false;
    int id=RainWalk::Observations::find(S);
    if(id<0)return false;
    D.bHelp=D.bClean=false;C.Cue=-1;L.start(S,id);return true;
}

void ARainPlayer::ChapterScene(FVector& Eye,FRotator& Aim,float& Lens){
    auto& D=*Play;auto& C=D.Chapter;auto& S=D.Room;auto& L=C.Look;
    const bool room=C.Enabled&&!D.bAerial&&!S.survey&&!S.notes;
    const bool present=room&&(C.Mode!=FEastChapter::Opening||C.Shot>=8);
    const bool study=room&&L.at>=12;
    QuietCast->SetVisibility(present);
    D.Traces.Frame(L.at<12?L.at:-1,L.progress,room,Eye,Aim,Lens);
    if(room&&L.at>=0&&L.at<12)
        Archive::FHandwork::Trace(L.at,L.progress,RightGlove.Get(),RightSleeve.Get(),Eye,Aim);
    Examination->SetVisibility(study);
    auto place=[&](FVector p,FVector target,float f,float blur=0.f){
        Eye=p;Aim=(target-p).Rotation();Lens=f;
        D.FocusPlane=FVector::Distance(p,target);
        D.BlurFraction=blur;
    };
    if(study){
        const float u=RainWalk::fade(L.progress/.971f),v=RainWalk::fade(L.progress/.812f);
        const float w=RainWalk::fade((L.progress-.437f)/.563f);
        const float t=S.time;
        FVector end,look;
        float f=61.f;
        switch(L.at){
            case 12:{
                // First the mask, then the stitched seam. A small inspection
                // motion thereafter is controlled with the focus button.
                float seam=RainWalk::fade((L.progress-.53f)/.47f);
                end=FMath::Lerp(Site(-5.835,1.09,.52),Site(-5.727,.912,.833),seam);
                look=FMath::Lerp(Site(-5.878,.284,1.326),Site(-5.741,.289,1.305),seam);
                f=51.f;
                break;}
            case 13:end=Site(-5.752,.797,-.525);look=Site(-6.198,.255,-.571);f=59.f;break;
            case 14:end=Site(-5.18,1.086,.218);look=Site(-4.48,.185,.488);f=57.f;break;
            default:end=Site(-4.833,.844,-.579);look=Site(-4.506,.269,-1.064);f=60.f;break;
        }
        if(L.at==12){
            float detail=RainWalk::fade(C.AtRest);
            end=FMath::Lerp(end,Site(-5.571,.632,1.023),detail);
            look=FMath::Lerp(look,Site(-5.587,.311,1.251),detail);
        }
        end+=FVector(.28*FMath::Cos(1.31*t),.47*FMath::Sin(t),.31*FMath::Sin(1.62*t));
        Eye=FMath::Lerp(Eye,end,double(u));
        Eye.Z+=9.1*FMath::Sin(PI*u);
        auto desired=(look-Eye).Rotation();
        Aim=FQuat::Slerp(Aim.Quaternion(),desired.Quaternion(),v).Rotator();
        Lens=FMath::Lerp(Lens,f,w);
        Examination->SetWorldLocation(FMath::Lerp(look,end,.71)+FVector(-13.,11.,8.));
        Examination->SetIntensity(11.4f*w);Examination->SetAttenuationRadius(103.f);
        D.FocusPlane=FVector::Dist(Eye,look);D.BlurFraction=.0031f*w;
    }
    if(!C.Enabled)return;
    if(C.Mode==FEastChapter::Title||C.Mode==FEastChapter::Credits){
        double slow=FMath::Sin(.119*C.Clock);
        place(Site(18.68+slow*2.04,6.46+1.1*slow,25.12-1.4*slow),
              Site(-1.72,1.84,-.28),62.7f);
        Aim.Roll=-1.41*slow;return;
    }
    if(!C.film())return;
    const int shot=FMath::Max(0,C.Shot);
    const auto& P=Journal::Pages[C.filmIndex()];
    const auto& words=Journal::VoiceLines[P.Offset+shot];
    const float t=D.Reader.Time;
    const float u=RainWalk::sat((t-words.Start)/FMath::Max(.1f,words.End-words.Start));
    const double a=.38*u+.62*RainWalk::fade(u);
    auto portrait=[&](float shift){
        if(!Guest||!Guest->Ready())return;
        const FVector eyes=Guest->LookAt();
        auto camera=eyes+FVector(-132.+16.*a,shift+9.*a,3.5-3.7*a);
        place(camera,eyes+FVector(0.,3.61,-6.13),46.4f-3.5f*u,.0077f);
    };
    if(C.Mode==FEastChapter::Closing){
        if(shot==0||shot==2)portrait(shot?11:47);
        else if(shot==1){
            place(Site(-5.51+.47*a,1.18+1.03*a,3.251),Site(-5,.074,.104),69.f-7*u,.0015f);
        }else {
            place(Site(11.2+10.3*a,3.3+4.1*a,18.1+13.3*a),Site(0.,1.81,1.68),62.f);
        }
        return;
    }
    switch(shot){
        case 0: // An unbroken low pass along the sea, up to the headland.
            place(Site(-29+23.44*a,-21.23+24.72*a,48.1-19.85*a),Site(5,1.21-.4*a,3.49),72.f-14.f*u);
            Aim.Roll=3.04*(1.-a);break;
        case 1:case 2:break; // Real travelling cabin, passengers and rain on the glass.
        case 3:place(Site(24.77-14.62*a,4.49+1.56*a,23.-8.2*a),Site(2.61-4.73*a,2.,3.58),51.f-4.31f*u);break;
        case 4:place(Site(-.368+.739*a,2.128-.138*a,5.47-.608*a),Site(.213+.068*a,2.,4.191),48.f-5.f*u,.007f);break;
        case 5:place(Site(-6.57+1.63*a,2.092+.161*a,3.171),Site(-5.53+1.19*a,1.17+.91*a,-1.82),72.f+6.f*u);break;
        case 6:case 8:{
            // Same lens and position, on the two sides of the time cut.
            const double b=shot==6?1.-a:a;
            place(Site(-4.818+.087*b,2.32-.154*b,3.222-.356*b),
                  Site(-5.,.26-.17*b,-.17),74.f-6.5f*b);break;}
        case 7:place(Site(-16.12+11.75*a,8.44-5.18*a,23.71-6.42*a),Site(-2.6,1.71,.83),56.f-7*u);break;
        default:
            place(Site(-5.03+.43*a,2.43+.067*a,-2.586-.304*a),Site(-5.06,.142,.084),84.f-3.f*u);
            break;
    }
}
