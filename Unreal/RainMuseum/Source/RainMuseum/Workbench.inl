// Cabinet links the physical notebook to the table-top reconstruction. The same orientation drives
// the cutaway and the full-scale replay without affecting the player's position in the level.
namespace Archive {
    const FVector Motor(-6730.,-6200.,-12450.);
    const FVector Bench(1580.,6300.,-12130.);
    const TCHAR* Cards[]={TEXT("把手"),TEXT("表盘"),TEXT("地板"),TEXT("报告"),TEXT("航行记录"),TEXT("衣袋门卡"),TEXT("长廊铭牌"),TEXT("夜窗证词")};
    const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
    float ViewRatio(){
        FVector2D extent(16,9);
        if(GEngine&&GEngine->GameViewport)GEngine->GameViewport->GetViewportSize(extent);
        return FMath::Clamp(float(extent.X/FMath::Max(extent.Y,1.)),1.14f,3.61f);
    }
    float GiantAngle(float t){
        return RainWalk::Winding::incline(t);
    }
}
void ARainPlayer::InstallInserts(){
    auto part=[this](const TCHAR* Name){
        auto* Comp=NewObject<UStaticMeshComponent>(this);
        Comp->SetMobility(EComponentMobility::Movable);
        Comp->SetAbsolute(true,true,true);
        Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Comp->SetCanEverAffectNavigation(false);
        Comp->SetVisibility(false);
        FString Ref=FString::Printf(TEXT("/Game/Archive/Meshes/SM_%s.SM_%s"),Name,Name);
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Ref);
        if(!Mesh)UE_LOG(LogTemp,Error,TEXT("Missing movable insert %s"),Name);
        Comp->SetStaticMesh(Mesh);Comp->RegisterComponent();
        return Comp;
    };
    QuietCast=part(TEXT("QuietCast"));Traveller=part(TEXT("TravellerTower"));
    Tablet=part(TEXT("ProofTablet"));Section=part(TEXT("ProofSection"));
    Post=part(TEXT("CasePost"));Letter=part(TEXT("Nora"));Pencil=part(TEXT("BlueStub"));
}
void ARainPlayer::EndReplay(bool Notes){
    const bool Review=Play->Study.playback;
    SetFlight(false);
    if(!Review)return;
    auto& Q=Play->Study;auto& S=Play->Room;
    Q.model(S);
    if(Notes)Q.beginSummary(S);
}
void ARainPlayer::BindVolume(){
    auto Sheet=[this](const FName& Key)->UMaterialInstanceDynamic*{
        if(auto A=Play->Get(Key))return A->GetStaticMeshComponent()->CreateDynamicMaterialInstance(0);
        return nullptr;
    };
    Binding=Sheet(TEXT("SM_Observations"));Turning=Sheet(TEXT("SM_NewLeaf"));
    // The original reading light sat directly over the returning left hand.
    // Move only the desk lamp higher and toward the spine. The new throw
    // holds the centre of the paper at nearly the same illuminance.
    for(TActorIterator<APointLight> It(GetWorld());It;++It){
        if(!It->ActorHasTag(TEXT("Ink"))||FVector::DistSquared(It->GetActorLocation(),Bench+FVector(-21.,158.,-17.))>4.)continue;
        if(auto* Light=Cast<UPointLightComponent>(It->GetLightComponent())){
            It->SetActorLocation(Bench+FVector(-4.,169.,9.2));
            Light->SetAttenuationRadius(137.f);
            Light->SetIntensity(79.f);
            Light->SetSpecularScale(.46f);
        }
        break;
    }
    if(auto A=Play->Get(TEXT("SM_NewLeaf"))){
        auto* Page=A->GetStaticMeshComponent();
        if(auto* Curl=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Archive/Workbench/M_CurledLeaf.M_CurledLeaf"))){
            Turning=Page->CreateDynamicMaterialInstance(0,Curl);
            Page->SetEvaluateWorldPositionOffset(true);
            Page->SetBoundsScale(1.58f);
            Page->ComponentTags.AddUnique(FName(TEXT("ArchiveCurl")));
        }
    }
    for(int i=0;i<=5;i++){
        FString path=FString::Printf(TEXT("/Game/Archive/Workbench/ArchiveSheet_%d.ArchiveSheet_%d"),i,i);
        Leaves.Add(LoadObject<UTexture2D>(nullptr,*path));
    }
    // Register the moving sheet once. Even on a stationary spread it must have both depth
    // and base-pass material state before the first visible turn on Metal.
    Play->Visible(TEXT("SM_NewLeaf"),true);
    if(Turning&&Leaves.Num()==6){
        Turning->SetTextureParameterValue(TEXT("Spread"),Leaves[0]);
        Turning->SetTextureParameterValue(TEXT("Memory"),Leaves[0]);
    }
    Journal::Bind(this,Play->Reader);
    UE_LOG(LogTemp,Display,TEXT("RAIN_BOOK %d textures · inner pages %d / outer leaf %d"),Leaves.Num(),int(Binding!=nullptr),int(Turning!=nullptr));
}
bool ARainPlayer::WorkbenchKeys(APlayerController* PC,float dt){
    auto& R=*Play;auto& S=R.Room;auto& Q=R.Study;
    if(R.Test>=0)return false;
    if(S.target>=0){
        if(R.Chapter.Enabled&&S.reading>=0&&FRainInput::Hit(PC,EKeys::N)){
            R.Chapter.NextLeaf=S.reading==RainWalk::Walk::Caddy?9:S.reading+1;
            S.finishRead();return true;
        }
        return false;
    }
    auto Hit=[PC](FKey key){return FRainInput::Hit(PC,key);};
    auto Down=[PC](FKey key){return PC->IsInputKeyDown(key);};
    if(Q.offer&&S.survey&&Q.solved){
        if(!Hit(EKeys::Enter)&&!Hit(EKeys::P)&&!Hit(EKeys::Escape)&&!Hit(EKeys::RightMouseButton)&&!Hit(EKeys::N)&&!Hit(EKeys::M))return true;
        const bool Start=Hit(EKeys::P)||Hit(EKeys::Enter),Notes=Hit(EKeys::N);
        Q.offer=false;
        if(Interface)Interface->Mode(PC,false);
        // The mode change consumes queued keys. The chosen action is handled below.
        if(Start)SetFlight(true,true);
        else if(Notes)Q.beginSummary(S);
        return true;
    }
    if(R.bAerial){
        if(Q.playback&&Hit(EKeys::N)){EndReplay(true);return true;}
        if(Hit(EKeys::Escape)||Hit(EKeys::C)||Hit(EKeys::P)||(!Q.playback&&Hit(EKeys::B)&&R.Ride.seated))EndReplay(false);
        else if(Hit(EKeys::SpaceBar)){
            S.hold=!S.hold;
            if(Replay)Replay->SetPaused(S.hold);
            if(TransitVoice)TransitVoice->SetPaused(S.hold);
        }else if(Q.playback){
            for(int i=0;i<7;i++)if(Hit(Numbers[i]))R.Review.select(i);
            int tick=Hit(EKeys::Right)-Hit(EKeys::Left);
            if(tick){
                R.Flight=FMath::Clamp(R.Flight+tick*(Down(EKeys::LeftShift)?2.f:.5f),0.f,RainWalk::Winding::Duration-.08f);
                if(Replay){Replay->Stop();if(R.Flight<22.98f){Replay->Play(R.Flight);Replay->SetPaused(S.hold);}}
            }
            float dx=0,dy=0;
            if(Down(EKeys::LeftMouseButton))PC->GetInputMouseDelta(dx,dy);
            R.Review.drag(dx*.00317f,-dy*.0041f,.141f*(Hit(EKeys::MouseScrollUp)-Hit(EKeys::MouseScrollDown)));
            if(Hit(EKeys::RightMouseButton))R.Review.select(R.Review.picked);
        }else{
            if(Hit(EKeys::Two)||Hit(EKeys::B))SetSeat(true);
            if(Hit(EKeys::One))SetSeat(false);
            if(R.Ride.seated){
                float dx=0,dy=0;
                if(Down(EKeys::LeftMouseButton))PC->GetInputMouseDelta(dx,dy);
                R.Ride.look(.181f*dx+dt*65.f*(Down(EKeys::Right)-Down(EKeys::Left)),
                            .183f*dy+dt*51.f*(Down(EKeys::Up)-Down(EKeys::Down)),
                            .144f*(Hit(EKeys::MouseScrollUp)-Hit(EKeys::MouseScrollDown)),R.Flight);
                if(Hit(EKeys::RightMouseButton))R.Ride.resetView();
            }
        }
        return true;
    }
    if(R.Chapter.Enabled&&Q.solved&&Q.afterword&&Hit(EKeys::K)){R.Chapter.Jump=true;return true;}
    if(Hit(EKeys::P)&&Q.solved){SetFlight(true,true);return true;}
    if(S.survey&&Hit(EKeys::G)&&Q.triptych&&Q.needed(S)){
        R.Chapter.Advice=R.Chapter.Advice>0?0:8.f;return true;
    }
    if(S.survey&&Q.solved&&Hit(EKeys::B)){Q.beginSummary(S);return true;}
    if(Hit(EKeys::M)||Hit(EKeys::N)){
        R.bClean=R.bHelp=false;
        if(Hit(EKeys::M))Q.model(S);else Q.book(S);
        return true;
    }
    if(!S.survey&&!S.notes)return false;
    if(Hit(EKeys::Escape)){
        if(S.survey&&Q.window)Q.sightline(S);
        else if(S.notes&&Q.resume)Q.book(S);else Q.close(S);
        return true;
    }
    bool up=Hit(EKeys::MouseScrollUp),dn=Hit(EKeys::MouseScrollDown);
    for(int i=0;i<Q.clueCount();i++)if(Hit(Numbers[i])){
        if(S.survey)Q.mark(S,i);else if(Q.unlocked(S,i+1)){Q.autoRead=false;Q.change(S,Q.pageFor(i));}
    }
    if(S.notes){
        if(R.Chapter.Enabled&&Q.solved&&Q.index==8&&(Hit(EKeys::Enter)||Hit(EKeys::E))){
            Q.autoRead=false;R.Chapter.Jump=true;return true;
        }
        if(Hit(EKeys::Left)||Hit(EKeys::A)||up){Q.autoRead=false;Q.turnPage(S,-1);}
        if(Hit(EKeys::Right)||Hit(EKeys::D)||Hit(EKeys::E)||Hit(EKeys::LeftMouseButton)||dn){
            Q.autoRead=false;Q.turnPage(S,1);
        }
        if(Hit(EKeys::T)||Hit(EKeys::SpaceBar))VoiceAction(Hit(EKeys::T));
    }else{
        if(Hit(EKeys::SpaceBar))Q.sightline(S);
        if(Hit(EKeys::Q))Q.step(S,-1);
        if(Hit(EKeys::R))Q.step(S,1);
        if(Hit(EKeys::E)||Hit(EKeys::Enter)){
            R.bClean=R.bHelp=false;
            R.Desk->Open(PC,S,Q);
            return true;
        }
        float x=0,y=0;PC->GetInputMouseDelta(x,y);
        if(Q.window){
            Q.aside=FMath::Clamp(Q.aside+x*.021f+(Down(EKeys::Right)-Down(EKeys::Left))*dt*5.f,-5.6f,5.6f);
            Q.level=FMath::Clamp(Q.level+y*.026f+(Down(EKeys::Up)-Down(EKeys::Down))*dt*8.f,-6.f,6.f);
            if(Hit(EKeys::RightMouseButton)){Q.aside=Q.level=0;}
            return true;
        }
        Q.heading+=x*.00312f+(Down(EKeys::Right)-Down(EKeys::Left))*dt*1.38f;
        Q.lift=FMath::Clamp(Q.lift-y*.0032f+(Down(EKeys::Up)-Down(EKeys::Down))*dt*1.16f,-.09f,1.492f);
        Q.goalZoom=FMath::Clamp(Q.goalZoom+float(up-dn)*.113f+(Down(EKeys::W)-Down(EKeys::S))*dt*.763f,.782f,1.985f);
        if(Hit(EKeys::RightMouseButton)){Q.heading=-.169f;Q.lift=.678f;Q.goalZoom=1.f;}
    }
    return true;
}
void ARainPlayer::DisplayVolume(FVector& Cam,FRotator& Look,float& Fov){
    auto& D=*Play;auto& S=D.Room;auto& Q=D.Study;
    float aspect=ViewRatio();
    float push=1-RainWalk::fade(Q.entered/.74f);
    if(S.notes){
        FVector point=Bench+FVector(.58,173,-83.74);
        float distance=(99.7f+6.3f*push)*FMath::Max(1.f,aspect/1.81f);
        Cam=point+FVector(-.1864,.0087,.9824)*distance;
        Look=(point-Cam).Rotation();Look.Roll=.57f+.86f*push;
        Fov=48.4f;
        bool turning=Q.leaf<1&&Q.previous!=Q.index;
        bool forward=Q.index>=Q.previous;
        const RainWalk::PageTurn Turn(Q.leaf,forward);
        const double lift=turning?FMath::Sin(PI*Turn.phase):0.;
        // A small lean reveals the lifted edge without letting a near corner
        // cross the upper crop at the high point of the turn.
        Cam+=FVector(-2.75,1.12*Turn.side,14.8)*lift;
        Fov+=float(9.12*lift);
        Look=(point+FVector(.0,1.74*Turn.side,2.18)*lift-Cam).Rotation();
        Look.Roll=.57f+.86f*push-.44f*lift*Turn.side;
        int left=turning&&forward?Q.previous:Q.index;
        int right=turning&&!forward?Q.previous:Q.index;
        Journal::Ensure(this,D.Reader,left,right);
        if(Binding){
            Binding->SetTextureParameterValue(TEXT("Spread"),Leaves[right]);
            Binding->SetTextureParameterValue(TEXT("Memory"),Leaves[left]);
        }
        if(Turning){
            Turning->SetTextureParameterValue(TEXT("Spread"),Leaves[left]);
            Turning->SetTextureParameterValue(TEXT("Memory"),Leaves[right]);
            const FVector spine=Bench+FVector(0.,173.,-84.8);
            auto* A=D.Get(TEXT("SM_NewLeaf"));
            const bool curled=A&&A->GetStaticMeshComponent()->ComponentHasTag(FName(TEXT("ArchiveCurl")));
            if(curled){
                Turning->SetScalarParameterValue(TEXT("TurnAngle"),float(Turn.angle));
                Turning->SetScalarParameterValue(TEXT("TurnSide"),float(Turn.side));
                Turning->SetScalarParameterValue(TEXT("Bow"),float(Turn.bend));
                Turning->SetScalarParameterValue(TEXT("CornerLift"),float(Turn.lift));
            }else Turning->SetScalarParameterValue(TEXT("Reverse"),Turn.rotation()>PI*.5?1.f:0.f);
            D.Visible(TEXT("SM_NewLeaf"),turning);
            if(turning){
                D.Place(TEXT("SM_NewLeaf"),spine+FVector(0,0,curled?0.:2.1),
                        FQuat(FVector::ForwardVector,Turn.rotation()));
                if(curled)FHandwork::Leaf(Turn,spine,RightGlove.Get(),RightSleeve.Get());
            }
        }
        return;
    }
    // The spread and the model share a table. Cancelling in the middle
    // of a turn must not leave a raised sheet beside the apparatus.
    D.Visible(TEXT("SM_NewLeaf"),false);
    FQuat roll(FVector::ForwardVector,-Q.body);
    D.Place(TEXT("SM_Maquette"),Bench,roll);
    D.Place(TEXT("SM_BlackPlate"),Bench+roll.RotateVector(FVector(0,0,Q.board)),roll);
    if(Q.solved)Tablet->SetWorldLocationAndRotation(Bench+roll.RotateVector(FVector(0,0,Q.board)),roll);
    float up=Q.lift,arc=Q.heading+push*.113;
    float widen=FMath::Abs(FMath::Cos(Q.body)*FMath::Sin(up)*FMath::Sin(arc)+FMath::Sin(Q.body)*FMath::Cos(up));
    float vertical=FMath::Abs(FMath::Sin(Q.body));
    float distance=(244.f+139.f*widen*widen+154.f*vertical+push*26.f)/Q.zoom;
    distance*=FMath::Max(1.f,aspect/1.87f);
    const FVector view(-FMath::Cos(up)*FMath::Cos(arc),FMath::Cos(up)*FMath::Sin(arc),FMath::Sin(up));
    float attention=RainWalk::fade(D.Desk->Attention);
    distance*=FMath::Lerp(1.f,1.58f*FMath::Clamp(Q.zoom,1.f,2.f),attention);
    // The desk is inside a finite workshop. Widen the lens once the dolly
    // approaches any panel instead of letting it cross the wall at 90/270°.
    float limit=441.f;
    if(view.X>.01)limit=FMath::Min(limit,float(180./view.X));
    if(view.Z>.01)limit=FMath::Min(limit,float(409./view.Z));
    float dolly=FMath::Min(distance,limit);
    Cam=Bench+view*dolly;
    Look=(Bench+FVector(0,0,-9.4+2.6*vertical)-Cam).Rotation();
    const float width=distance/dolly;
    const double offset=.209*attention*FMath::Min(1.f,1.78f/aspect)*width;
    // A local yaw pans along camera-right even at extreme pitch.
    Look=(Look.Quaternion()*FRotator(0.,FMath::RadiansToDegrees(FMath::Atan(offset)),0.).Quaternion()).Rotator();
    Fov=FMath::RadiansToDegrees(2.f*FMath::Atan(FMath::Tan(FMath::DegreesToRadians(26.55f))*width));
    // Keep the lens upright while following the same sash around the spindle.
    // The rail spacing and window centre are those of the physical 1:16 model.
    float peek=RainWalk::fade(Q.lean);
    if(peek>.0001f){
        const FVector sash=Bench+roll.RotateVector(FVector(0.,-32.,0.));
        const FVector eye=sash+FVector(-77.,Q.aside,4.1+Q.level);
        const auto direction=(sash+FVector(-8.,-Q.aside*.4,-6.8-Q.level*.3)-eye).Rotation();
        const FVector mid=FMath::Lerp(Cam,eye,peek);
        Cam=mid+FVector(-48.,0,11.)*FMath::Sin(PI*peek);
        Look=FQuat::Slerp(Look.Quaternion(),direction.Quaternion(),peek).Rotator();
        Fov=FMath::Lerp(Fov,42.9f,peek);
    }
}
void ARainPlayer::SetFlight(bool start,bool after,bool seat){
    auto& D=*Play;auto& S=D.Room;auto& Q=D.Study;
    if(Replay){Replay->Stop();Replay->DestroyComponent();Replay=nullptr;}
    if(TransitVoice){TransitVoice->Stop();TransitVoice->DestroyComponent();TransitVoice=nullptr;}
    D.Ride.begin(false);
    D.bAerial=start;D.Flight=0;S.hold=false;D.Review.select(0);Q.offer=false;D.bClean=false;
    CameraCut();
    D.bHelp=false;
    if(start){
        Q.playback=after&&Q.solved;
        Q.close(S);D.bHelp=false;
        if(!Q.playback&&seat)SetSeat(true);
        if(Q.playback&&!D.bSilent&&D.Prefs.score>0){
            if(auto cue=Cues.Find(TEXT("mech1")))Replay=UGameplayStatics::SpawnSound2D(this,cue->Get(),.0613f*D.Prefs.score,1.f,0,nullptr,false,false);
        }
    }else{
        Q.playback=false;D.RestoreInside();D.Lighting(false);
        D.Place(TEXT("SM_GiantExterior"),FVector::ZeroVector);
        S.stop();
    }
}
void ARainPlayer::AnimateStructure(FVector& Cam,FRotator& Look,float& Fov){
    auto& D=*Play;
    float t=D.Flight;
    auto f=[t](float a,float b){return RainWalk::fade((t-a)/(b-a));};
    const float angle=GiantAngle(t);
    FVector center(127,0,200);
    FQuat roll(FVector::ForwardVector,-angle);
    auto kind=D.Review.view(t);
    const bool passage=kind==RainWalk::Winding::Gallery;
    const bool table=kind==RainWalk::Winding::Miniature;
    const bool cut=kind==RainWalk::Winding::Section;
    const bool sash=kind==RainWalk::Winding::Sash;
    const bool machine=kind==RainWalk::Winding::Drive;
    const bool autoCut=D.Review.picked==0;
    auto finish=[&](){
        Look.Yaw+=D.Review.pan*22.f;
        Look.Pitch=FMath::Clamp(Look.Pitch+D.Review.tilt*19.,-88.,88.);
        Fov*=FMath::Pow(.587f,D.Review.zoom);
    };
    auto motor=RainWalk::Winding::train(t);
    for(const auto& hub:{TPair<FName,double>(TEXT("SM_DriveOutput"),motor.main),
                          TPair<FName,double>(TEXT("SM_DrivePinion"),motor.pinion),
                          TPair<FName,double>(TEXT("SM_DriveCounter"),motor.counter)}){
        if(auto zero=D.Rest.Find(hub.Key))D.Place(hub.Key,zero->GetLocation(),FQuat(FVector::ForwardVector,hub.Value));
    }
    D.Visible(TEXT("SM_GiantExterior"),!passage);
    D.Lighting(!passage,passage?FQuat::Identity:roll);
    if(passage){
        D.RestoreInside();
        float u=autoCut?f(8.06f,11.24f):f(1.5f,21.5f);
        Cam=Site(11.01-19.52*u,1.99+.13*FMath::Sin(PI*u),-5.03+.052*FMath::Sin(PI*2*u));
        Look=FRotator(-2.33+6.81*u,-90+3.77*FMath::Sin(u*5.),-FMath::RadiansToDegrees(angle));
        Fov=87.6f;finish();return;
    }
    D.HideInside();
    D.Place(TEXT("SM_GiantExterior"),center-roll.RotateVector(center),roll);
    if(machine){
        FVector follow;
        if(!autoCut){
            double a=.34*FMath::Sin(t*.379);
            Cam=Motor+FVector(-197.+14.*FMath::Sin(t*.491),43.+157.*a,16.+17.*FMath::Cos(t*.28));
            follow=Motor+FVector(0,38,2);
            Fov=76.;
        }else if(t<9.5f){
            double u=f(5.35,8.81);
            Cam=Motor+FVector(-118.+67.*u,31.+99.*u,46.-61.*u);
            follow=Motor+FVector(0.,69.+36.*u,11.-9.*u);
            Fov=72.-25.*u;
        }else{
            double u=f(13.74,15.71);
            Cam=Motor+FVector(-41.-37.*u,80.+76.*u,-17.+53.*u);
            follow=Motor+FVector(0,104.+17.*u,5.-9.*u);
            Fov=49.+7.*u;
        }
        Look=(follow-Cam).Rotation();
        Look.Roll=autoCut?6.86*FMath::Cos(t*1.189f):0.;
        finish();
        D.FocusPlane=FVector::Dist(follow,Cam)-3.6f;
        D.BlurFraction=autoCut?.0138f:.005f;
        return;
    }
    if(table||cut||sash){
        const float board=RainWalk::Winding::board(t);
        const FVector fixed(-6.4,-32.,0.);
        const FVector room=Bench+roll.RotateVector(fixed);
        const FVector pos=Bench+roll.RotateVector(FVector(0,0,board));
        D.Place(TEXT("SM_Maquette"),Bench,roll);
        D.Place(TEXT("SM_BlackPlate"),pos,roll);
        Tablet->SetWorldLocationAndRotation(pos,roll);
        Section->SetWorldLocationAndRotation(room,roll);
        if(cut){
            // Remove the outer shell only for this shot. The camera keeps a
            // world-space vertical while the rigid frame rolls under gravity.
            bool returning=t>25.f;
            float u=returning?f(25.36f,32.7f):f(13.6f,21.66f);
            float travel=FMath::Sin(u*PI);
            const FVector axis=roll.RotateVector(FVector(0,0,1));
            FVector aim=room+axis*board*(.11+.13*travel);
            Cam=room+FVector(-12.+17.*u,62.5-5.2*travel,returning?8.4-13.1*travel:-5.81-3.6*travel);
            Cam=room+(Cam-room)*FMath::Max(1.f,ViewRatio()/1.83f);
            Look=(aim-Cam).Rotation();Fov=61.4f-3.1f*travel;
        }else if(sash){
            // Keep the same window centre and eye height on both visits.
            const FVector window=Bench+roll.RotateVector(FVector(0,-32,0));
            Cam=window+FVector(-76.8,-.29,-1.55);
            Look=(window+FVector(-7.,.35,-5.71)-Cam).Rotation();Fov=39.2;
        }else if(autoCut){
            float u=f(10.7,13.8);
            Cam=Bench+FVector(-126.+46.*u,100.-38.*u,84.-29.*u);
            Look=(FMath::Lerp(Bench,room,.4+.6*u)-Cam).Rotation();Fov=55.-14.*u;
        }else{
            Cam=Bench+FVector(-181.,64.*FMath::Sin(.319*t),104.);
            Look=(Bench-Cam).Rotation();Fov=59.;
        }
        finish();return;
    }
    float u=f(0,7.794),v=f(10.47,15.21),z=f(17.57,23);
    double radius=46.-24.*u+15.*v+7.3*z+13.8*FMath::Sin(angle);
    double arc=-.96+1.52*u-1.006*v+1.173*z;
    Cam=Site(radius*FMath::Sin(arc),-9.+16*u-10.*v+14.*z,1+radius*FMath::Cos(arc));
    auto point=Site(6.7*(1.-u),1.31+1.6*u-4.2*v+4.3*z,.91);
    Look=(point-Cam).Rotation();Look.Roll=1.34*FMath::Sin(t*.73);
    Fov=65.+11.*u-13.*v+3.*z;finish();
}
