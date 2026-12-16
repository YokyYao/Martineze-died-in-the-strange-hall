void ARainPlayer::CameraCut(){
    if(auto PC=Cast<APlayerController>(Controller))if(PC->PlayerCameraManager)
        PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}
void ARainPlayer::SetSeat(bool Inside){
    auto& D=*Play;auto& R=D.Ride;
    if(!D.bAerial||D.Study.playback||!R.available)return;
    CameraCut();
    R.select(Inside);
    if(!D.bSilent&&R.memory){
        float gain=(R.seated?.023f:.0084f)*D.Prefs.coast;
        if(!Replay)if(auto Cue=Cues.Find(TEXT("Carriage"))){
            Replay=UGameplayStatics::SpawnSound2D(this,Cue->Get(),gain,1.f,D.Flight,nullptr,false,false);
            if(Replay)Replay->SetPaused(D.Room.hold);
        }
        if(Replay)Replay->SetVolumeMultiplier(gain);
    }
}
void ARainPlayer::TransitAudio(){
    auto& D=*Play;auto& R=D.Ride;
    int line=R.memory?R.line(D.Flight):-1;
    if(line==R.lastLine)return;
    if(TransitVoice){TransitVoice->Stop();TransitVoice->DestroyComponent();TransitVoice=nullptr;}
    R.lastLine=line;
    if(line<0)return;
    float seek=FMath::Max(0.f,D.Flight-R.Start[line-40]);
    UE_LOG(LogTemp,Display,TEXT("RAIN_TRAVEL_VOICE %d Island_%02d %.3f"),D.VisitFrame,line,seek);
    if(Interview&&!D.bSilent){
        if(auto Wave=Interview->Cues.Find(line)){
            TransitVoice=UGameplayStatics::SpawnSound2D(this,Wave->Get(),.96f*DialogueGain(),1.f,seek,nullptr,false,false);
            if(TransitVoice)TransitVoice->SetPaused(D.Room.hold);
        }
    }
}
void ARainPlayer::PlaceCabin(FVector& Cam,FRotator& Look,float& Fov){
    auto& D=*Play;auto& Q=D.Ride;
    bool active=Q.available&&D.bAerial&&!D.Study.playback&&!D.Route.alighted();
    const bool inside=active&&Q.seated;
    const bool embarked=D.Chapter.Enabled&&D.Route.islandRide();
    const bool fair=D.Chapter.Enabled&&D.Route.active()&&D.Chapter.Mode!=FEastChapter::Title&&(D.Route.bright()||D.Route.ship());
    if(auto Shell=D.Get(TEXT("SM_GiantExterior"))){
        bool show=D.bAerial&&!Shell->IsHidden();
        bool reveal=show&&D.Study.playback&&D.Review.view(D.Flight)==RainWalk::Winding::Elevation;
        for(int i=0;i<ReadingGlow.Num();++i){
            auto lamp=ReadingGlow[i].Get();
            if(reveal)lamp->SetWorldLocation(Shell->GetActorTransform().TransformPosition(FVector(-364.,RainWalk::rooms[i]*100.,223.)));
            if(lamp->IsVisible()!=reveal)lamp->SetVisibility(reveal);
        }
        D.Visible(TEXT("SM_GiantPane"),show);
        D.Visible(TEXT("SM_GiantRecess"),show&&D.Study.playback);
        if(show){
            FVector origin=Shell->GetActorLocation();
            FQuat attitude=Shell->GetActorQuat();
            D.Place(TEXT("SM_GiantPane"),origin,attitude);
            D.Place(TEXT("SM_GiantRecess"),origin,attitude);
        }
    }
    bool watching=D.Study.playback&&D.bAerial&&D.Review.view(D.Flight)==RainWalk::Winding::Elevation;
    if(active||watching||D.bNightPass){
        auto lift=[&](float t,float width){return FMath::Exp(-FMath::Square((D.Flight-t)/width));};
        float flare=fair?0.f:active?Q.storm(embarked?D.Route.T+10.2f-Voyage::FCrossingRide::NightLead:D.Flight):watching?.61f*lift(3.56f,.79f)+.43f*lift(9.324f,1.87f)+.62f*lift(11.69f,.62f)+.81f*lift(19.06f,.83f):0.f;
        bool scene=active||watching;
        for(auto instance:TransitSurfaces)if(instance)
            instance->SetVectorParameterValue(TEXT("Transit"),FLinearColor(flare,scene&&!fair?1.f:0.f,embarked?D.Route.T:D.Flight));
        if(auto moon=D.Offshore.Get();moon&&!fair)moon->GetLightComponent()->SetIntensity(D.NightLight*(scene?(inside?1.493f:2.438f)+4.23f*flare:1.f));
        D.bNightPass=scene;
    }
    if(active!=D.bSaloon){
        D.bSaloon=active;
        D.Visible(TEXT("SM_Cabin"),!active);
        for(const auto key:{TEXT("SM_CabinSaloon"),TEXT("SM_CabinGlassFilm"),TEXT("SM_CabinPaneR"),TEXT("SM_CabinPaneL"),
                           TEXT("SM_CabinDoorR"),TEXT("SM_CabinDoorL"),TEXT("SM_CabinGrip")})D.Visible(key,active);
        TransitKey->SetVisibility(active);
        TransitRim->SetVisibility(active);
    }
    bool portrait=D.Chapter.Mode==FEastChapter::Opening&&D.Chapter.Shot==1;
    const bool dressed=D.Chapter.Enabled&&Traveller&&Traveller->GetStaticMesh();
    if(Traveller)Traveller->SetVisibility(dressed&&active&&(!inside||portrait));
    D.Visible(TEXT("SM_CabinTower"),!dressed&&active&&!inside);
    // Drops outside the carriage are drawn on the glazing in its local texture space.
    D.Visible(TEXT("SM_Rain"),!fair&&!inside);
    D.Visible(TEXT("SM_WetGlass"),!fair);
    D.Visible(TEXT("SM_Droplets"),!fair);
    if(D.Route.alighted())D.Visible(TEXT("SM_Cabin"),false);
    D.Visible(TEXT("RainLoop"),!fair&&!inside);
    if(!active||embarked)return;
    float t=D.Flight;
    float east=Q.position(t);
    FVector centre=Site(east,Q.height(east),6.7);
    FQuat rot=FRotator(Q.sway(t),0,.14f*Q.grip(t)).Quaternion();
    auto point=[&](const FVector& offset){return centre+rot.RotateVector(offset);};
    D.Place(TEXT("SM_CabinSaloon"),centre,rot);
    D.Place(TEXT("SM_CabinGlassFilm"),centre,rot);
    for(int j=0;j<2;j++){
        FVector offset=point(FVector(0,(j?100.:-100.)*Q.door(t,j),0));
        D.Place(j?TEXT("SM_CabinPaneR"):TEXT("SM_CabinPaneL"),offset,rot);
        D.Place(j?TEXT("SM_CabinDoorR"):TEXT("SM_CabinDoorL"),offset,rot);
    }
    D.Place(TEXT("SM_CabinGrip"),point(FVector(0,0,38.1)),rot*FRotator(0,0,Q.grip(t)).Quaternion());
    TransitKey->SetIntensity(inside?42.f:141.f);
    TransitRim->SetIntensity(inside?22.f:89.f);
    TransitKey->SetWorldLocation(point(FVector(-47.,-28.,18.)));
    TransitRim->SetWorldLocation(point(FVector(59.,91.,-17.)));
    FVector eye(-42.7+1.06*FMath::Cos(1.349*t),-53.6+1.02*FMath::Sin(2.161*t),-25.6+.62*FMath::Sin(2.333*t));
    FVector tower(-42.7,-53.6,-194.83);
    float frame=Q.frameGuest(t);
    D.Place(TEXT("SM_CabinTower"),point(tower),rot*FRotator(0,-141.+64.*frame+41.*Q.blend(t,8.31f,15.97f),.81*FMath::Sin(1.54*t)).Quaternion());
    if(dressed){
        // The actor stands in saloon space. The suspended cabin has its own
        // pitch and sway, so a second rocking transform would slide his feet.
        double pivot=43.+9.1*frame+3.3*FMath::Sin(.71*t);
        auto torso=FRotator(-.32+.23*FMath::Cos(1.72*t),pivot,.15*FMath::Sin(1.44*t)).Quaternion();
        Traveller->SetWorldLocationAndRotation(point(tower),rot*torso);
    }
    int line=D.Chapter.film()||D.Chapter.menu()?-1:Q.line(t);
    if(IsValid(Guest)&&Guest->Ready()){
        bool her=line==41||line==43;
        float at=line>=40?t-Q.Start[line-40]:0.f;
        auto mouth=her?URainInterview::SpokenLevel(line,at):FRainArticulation{};
        float delta=D.Room.hold?0.f:FMath::Clamp(GetWorld()->DeltaTimeSeconds,.001f,.075f);
        Guest->Perform(delta,eye,line>=40,mouth,t,her?line:(line>=40?-3:-1),at,true);
        auto p=Guest->GetActorLocation();auto a=Guest->GetActorQuat();
        Guest->SetActorLocationAndRotation(point(p),rot*a);
    }
    if(!inside)return;
    if(D.Chapter.Mode==FEastChapter::Opening&&(D.Chapter.Shot==2||(portrait&&dressed))){
        int index=Journal::Pages[35].Offset+D.Chapter.Shot;
        auto& phrase=Journal::VoiceLines[index];
        double u=RainWalk::fade((D.Reader.Time-phrase.Start)/(phrase.End-phrase.Start));
        FVector target;
        if(portrait){
            target=Traveller->GetComponentTransform().TransformPosition(FVector(14.46,.006,169.04));
            Cam=point(FVector(68.1-7.6*u,-2.9+18.6*u,-24.4-3.4*u));
        }else{
            target=Guest&&Guest->Ready()?Guest->LookAt():point(FVector(33.,47.,-29.));
            Cam=point(FVector(-47.7+6.16*u,-44.01-9.24*u,-25.6+.43*FMath::Sin(2.333*t)));
        }
        D.FocusPlane=FVector::Distance(target,Cam)-1.24f;D.BlurFraction=.0068f;
        Look=(target-Cam-FVector(0.,0.,portrait?7.61:6.26)).Rotation();
        Look.Yaw+=portrait?4.1:-5.6;Look.Roll=.39*Q.sway(t);
        Fov=portrait?60.7f-3.f*u:48.7f+2.06f*u;
        return;
    }
    float yaw=Q.dragging?Q.yaw:Q.bearing(t);
    float pitch=Q.dragging?Q.tilt:Q.elevation(t);
    float step=Q.blend(t,15.56f,18.16f);
    eye+=FVector(47.6*step,38.91*step,1.77*FMath::Sin(step*PI*2.));
    Cam=point(eye);
    Look=(rot*FRotator(pitch,yaw,-.46*FMath::Sin(t*1.134)).Quaternion()).Rotator();
    Fov=(Q.dragging?80.2f:81.47f-29.77f*frame-13.14f*Q.blend(t,12.16f,17.1f)-7.6f*(1.f-Q.blend(t,1.3f,3.1f)))*FMath::Pow(.619f,Q.zoom);
    auto face=Guest&&Guest->Ready()?Guest->LookAt():point(FVector(33.,45.,-35.));
    double alignment=FVector::DotProduct(Look.Vector(),(face-Cam).GetSafeNormal());
    float hold=Q.blend(float(alignment),.901f,.973f);
    D.FocusPlane=FMath::Lerp(523.f,float(FVector::Dist(face,Cam)-2.9),hold);
    D.BlurFraction=.0077f*hold;
}
