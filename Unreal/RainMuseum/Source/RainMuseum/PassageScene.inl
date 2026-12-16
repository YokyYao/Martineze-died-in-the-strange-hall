namespace Voyage {
const FVector Origin(0,125000,24000);
static constexpr const TCHAR* Names[]={
    TEXT("VP_PacketShip"),TEXT("LinerSalon"),TEXT("VP_PacketRails"),TEXT("PacketGlass"),TEXT("KeeperPort"),
    TEXT("LinerHatch"),TEXT("PLWheel"),TEXT("BrassOptic"),TEXT("SteamerLid"),TEXT("LateGazette"),TEXT("Dispatch"),TEXT("HydroChart"),
    TEXT("SwellField"),TEXT("ChannelSky"),TEXT("Landfall"),TEXT("LivingGuest"),TEXT("Captain"),TEXT("Visor"),
    TEXT("WelcomeHost"),TEXT("Porcelain"),TEXT("IronWalk"),TEXT("FerryCard"),TEXT("TravellerTower"),TEXT("SteamerTrunk"),TEXT("LidSilk"),TEXT("BodyLining"),TEXT("VP_HeritageHull"),TEXT("OctagonCut"),
    TEXT("VP_Shipwright"),TEXT("PacketFlag"),TEXT("CoalSteam"),TEXT("BowwashCurl"),TEXT("BowwashSpray"),TEXT("EntryCase"),TEXT("PortReef"),TEXT("GalleryCase"),TEXT("LanternCrown"),
    TEXT("FolioGoods"),TEXT("LegacyVolume"),TEXT("PierList"),TEXT("PacketCabin"),TEXT("PacketScope"),TEXT("PacketLid"),TEXT("EmptyLectern"),TEXT("PierOutside"),TEXT("PierInside"),TEXT("PacketOcular")
};
static_assert(UE_ARRAY_COUNT(Names)==Count);
}
#include "Harbour.inl"
void ARainPlayer::LoadPassage(){
    auto& V=Play->Route;
    for(int j=0;j<Voyage::Count;j++){
        if(j>=Voyage::PriorCabin&&j<=Voyage::PriorLid&&!Play->Chapter.bVoyageTest)continue;
        auto* part=NewObject<UStaticMeshComponent>(this);
        part->SetMobility(EComponentMobility::Movable);
        part->SetAbsolute(true,true,true);part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        part->SetCanEverAffectNavigation(false);part->SetVisibility(false);
        FString path=FString::Printf(TEXT("/Game/Archive/Meshes/SM_%s.SM_%s"),Voyage::Names[j],Voyage::Names[j]);
        auto asset=LoadObject<UStaticMesh>(nullptr,*path);
        part->SetStaticMesh(asset);
        if(asset&&(j<=Voyage::Glass||j==Voyage::Door||j==Voyage::Steer)){
            for(int s=0;s<asset->GetStaticMaterials().Num();s++){
                auto* initial=asset->GetMaterial(s);
                if(!initial)continue;
                FString name=initial->GetName();
                if(name!=TEXT("M_Gold")&&name!=TEXT("M_Oldgold")&&name!=TEXT("M_Burnished"))continue;
                name=TEXT("M_PS")+name.Mid(2);
                const FString aged=FString::Printf(TEXT("/Game/Archive/Materials/%s.%s"),*name,*name);
                if(auto* brass=LoadObject<UMaterialInterface>(nullptr,*aged))part->SetMaterial(s,brass);
            }
        }
        if(asset&&j==Voyage::Stacks)part->SetWorldScale3D(FVector(1.22,1.22,.862));
        if(asset&&j==Voyage::Sky)part->SetWorldScale3D(FVector(1.72));
        if(asset&&(j==Voyage::Cabin||j==Voyage::Door||j==Voyage::Hull)){
            for(int s=0;s<asset->GetStaticMaterials().Num();s++){
                auto* initial=asset->GetMaterial(s);
                if(!initial||initial->GetName()!=TEXT("M_Window"))continue;
                const TCHAR* pathGlass=TEXT("/Game/Archive/Materials/M_Fore_BottleGlass.M_Fore_BottleGlass");
                if(auto* glass=LoadObject<UMaterialInterface>(nullptr,pathGlass))part->SetMaterial(s,glass);
            }
        }
        if(j>=Voyage::Soot&&j<=Voyage::Drops){
            part->SetCastShadow(false);part->SetBoundsScale(3.1f);
            part->SetTranslucentSortPriority(j==Voyage::Soot?0:j==Voyage::Breakers?1:2);
        }
        if(j==Voyage::Sea||j==Voyage::Sky||j==Voyage::Glass)part->SetCastShadow(false);
        if(j==Voyage::Sea)part->SetBoundsScale(2.1f);
        part->RegisterComponent();V.Mesh[j]=part;
        if(asset&&j==Voyage::Ocular){
            part->SetBoundsScale(4.f);part->SetCastShadow(false);
            for(int s=0;s<asset->GetStaticMaterials().Num();++s){
                auto* initial=asset->GetMaterial(s);
                if(initial&&initial->GetName()==TEXT("M_Ocular")){
                    V.EyeGlass=part->CreateDynamicMaterialInstance(s);break;
                }
            }
            if(!V.EyeGlass)UE_LOG(LogTemp,Error,TEXT("OPTICAL glass slot missing"));
        }
        if(asset&&j==Voyage::Port){
            for(int s=0;s<asset->GetStaticMaterials().Num();s++){
                auto* initial=asset->GetMaterial(s);if(!initial)continue;
                const auto name=initial->GetName();
                if(name==TEXT("M_KP_Filament")||name==TEXT("M_KP_Lens")||name==TEXT("M_KP_Warm"))
                    V.FresnelLenses.Add(part->CreateDynamicMaterialInstance(s));
            }
        }
        if(j==Voyage::ReadingRoom||j==Voyage::News||j==Voyage::Cabin||j==Voyage::Door||j==Voyage::Roster||j==Voyage::Plot||j==Voyage::LegacyBook||j==Voyage::PacketExterior||j==Voyage::Octagon||j==Voyage::Joinery||j==Voyage::PorchDoors)part->PrestreamTextures(30.f,false);
    }
    int flow=0;
    for(int j:{Voyage::Sea,Voyage::Soot,Voyage::Breakers,Voyage::Drops}){
        V.Stream[flow++]=V.Mesh[j]->CreateDynamicMaterialInstance(0);
    }
    CrossingLight=LoadObject<UTextureCube>(nullptr,TEXT("/Game/Archive/Fittings/T_BreakLight.T_BreakLight"));
    for(TActorIterator<ASkyLight> it(GetWorld());it;++it){
        auto* sky=it->GetLightComponent();
        if(sky){V.Fill=sky;V.SkyPower=sky->Intensity;break;}
    }
    if(auto m=Play->Offshore.Get()){
        V.OldMoon=m->GetLightComponent()->GetLightColor();
        V.MoonAngle=m->GetActorRotation();
    }
    for(TActorIterator<AExponentialHeightFog> it(GetWorld());it;++it)V.Haze.Add(it->GetComponent());
    // A separate near-water layer preserves the rain scene's fog and night settings.
    auto mist=NewObject<UExponentialHeightFogComponent>(this);
    mist->SetAbsolute(true,true,true);
    mist->SetMobility(EComponentMobility::Movable);
    mist->SetWorldLocation(Voyage::Origin+FVector(0,0,PacketHull::Water));
    mist->SetFogInscatteringColor(FLinearColor(.204f,.264f,.337f));
    mist->SetDirectionalInscatteringColor(FLinearColor(.179f,.149f,.102f));
    mist->SetDirectionalInscatteringExponent(10.f);
    mist->SetDirectionalInscatteringStartDistance(5500.f);
    mist->SetFogDensity(.0162f);
    mist->SetFogHeightFalloff(.298f);
    mist->SetSecondFogDensity(.0314f);
    mist->SetSecondFogHeightOffset(97.f);
    mist->SetSecondFogHeightFalloff(1.38f);
    mist->SetStartDistance(6220.f);
    mist->SetFogMaxOpacity(.765f);
    mist->SetFogCutoffDistance(108000.f);
    mist->SetVolumetricFog(false);
    mist->SetVisibility(false);
    mist->RegisterComponent();
    V.SeaAir=mist;
    for(int i=0;i<33;i++){
        auto p=NewObject<UPointLightComponent>(this);
        p->SetMobility(EComponentMobility::Movable);p->SetAbsolute(true,true,true);
        p->SetVisibility(false);p->SetIntensityUnits(ELightUnits::Lumens);
        p->SetLightColor(i==10?FLinearColor(.71,.89,1.):i>=11?FLinearColor(.95,.674,.424):FLinearColor(1.,.665,.343));
        p->SetIntensity(i==10?185.f:i>=11?25.f:i<4?103.f:49.f);
        p->SetAttenuationRadius(i==10?432.f:i>=11?188.f:349.f);
        if(i>=15){
            p->SetLightColor(i==15?FLinearColor(.674,.831,1.):FLinearColor(1.,.836,.614));
            p->SetIntensity(i==15?17290.f:33570.f);
            p->SetAttenuationRadius(i==15?5010:6610);
            p->SetSourceRadius(485.f);
        }
        if(i>=17&&i<22){
            const float power[]={513.f,193.f,210.f,95.f,95.f};
            const float reach[]={460.f,226.f,226.f,281.f,281.f};
            p->SetLightColor(FLinearColor(1.f,.602f,.296f));
            p->SetIntensity(power[i-17]);p->SetAttenuationRadius(reach[i-17]);
            p->SetSourceRadius(i==17?47.f:19.f);
        }
        if(i>=22&&i<27){
            // Physical oil lamps in the lounge, desk, bridge and luggage compartment.
            const FVector points[]={{-400.,146.,111.},{-281.,-148.,109.},{-10.,193.,120.},{923.,173.,282.},{-876.,91.,136.}};
            constexpr float lm[]={35,25,19,27,22},reach[]={120,129,123,110,125};
            p->SetWorldLocation(Voyage::Origin+points[i-22]);p->SetLightColor(FLinearColor(1.f,.563f,.269f));
            p->SetIntensity(lm[i-22]);p->SetAttenuationRadius(reach[i-22]);
            p->SetSourceRadius(7.f);p->SetSpecularScale(.435f);
        }
        if(i>=27&&i<=31){
            // Pool of light at the desk, reflected light on the astrolabe,
            // the two cased returns, and light coming through the fanlight.
            const float lm[]={112.f,57.f,109.f,116.f,321.f};
            const float reach[]={245.f,209.f,237.f,237.f,442.f};
            p->SetLightColor(i==31?FLinearColor(.542f,.733f,1.f):
                             i==28?FLinearColor(.72f,.84f,1.f):FLinearColor(1.f,.587f,.293f));
            p->SetIntensity(lm[i-27]);p->SetAttenuationRadius(reach[i-27]);
            p->SetSourceRadius(i==31?47.f:18.f);p->SetSpecularScale(i==27?.426f:.684f);
        }
        if(i==32){
            // Amber floor bounce on the card. The lettering faces diagonally
            // down, outside the cone of the lamps above the entry.
            p->SetLightColor(FLinearColor(1.,.792,.476));p->SetIntensity(19.7f);
            p->SetAttenuationRadius(129.f);p->SetSourceRadius(11.f);p->SetSpecularScale(.641f);
        }
        p->SetCastShadows(i==1||i==2||i==0);if(i<15)p->SetSourceRadius(19);p->RegisterComponent();V.Bulbs.Add(p);
    }
    V.Coastline.Load(this);V.Crossing.Load(this);V.FirstVisit.Load(this);
    V.Offer.Load(this);
    V.RailGuest.Load(this);
    V.Helmsman.Install(this);V.Caller.Install(this,true);
}
void ARainPlayer::SetPassageLight(bool Deck,bool Invert){
    auto& D=*Play;auto& V=D.Route;
    if(Deck!=V.Sun){
        V.Sun=Deck;
        if(Deck)for(int j : {Voyage::PacketExterior,Voyage::Joinery,Voyage::Octagon,Voyage::PorchDoors,
                             Voyage::Host,Voyage::Hat,Voyage::Tower,Voyage::Temperance,Voyage::Roster,
                             Voyage::ReadingRoom,Voyage::Cabin,Voyage::Door,Voyage::LetterMesh,Voyage::News})
            if(auto* model=V.Mesh[j])model->PrestreamTextures(39.f,false);
        D.Visible(TEXT("SM_Squall"),!Deck);D.Visible(TEXT("SM_Sea"),!Deck);
        if(auto m=D.Offshore.Get()){
            auto light=m->GetLightComponent();
            m->SetActorRotation(Deck?FRotator(-17.73,-31.5,0.):V.MoonAngle);
            light->SetLightColor(Deck?FLinearColor(1.,.781,.567):V.OldMoon);
            light->SetIntensity(Deck?5.08f:D.NightLight);
        }
        if(auto* fill=V.Fill.Get();fill&&CrossingLight){
            if(Deck){
                fill->SetRealTimeCaptureEnabled(false);
                fill->SourceType=SLS_SpecifiedCubemap;
                fill->SetCubemap(CrossingLight);
                fill->SetSourceCubemapAngle(148.f);
                fill->SetIntensity(.868f);
            }else{
                fill->SourceType=SLS_CapturedScene;
                fill->SetCubemap(nullptr);
                fill->SetIntensity(V.SkyPower);
                fill->SetRealTimeCaptureEnabled(true);
            }
            fill->MarkRenderStateDirty();
        }
        if(!Deck&&V.SeaAir.IsValid())V.SeaAir->SetVisibility(false);
        for(auto haze:V.Haze)if(haze.IsValid())haze->SetVisibility(!Deck);
        if(Deck&&V.SeaAir.IsValid())V.SeaAir->SetVisibility(true);
    }
    if(V.OnGlass==Invert)return;
    V.OnGlass=Invert;
    D.Visible(TEXT("SM_Caretaker"),!Invert);
    if(!Invert){
        for(auto& pair:V.Inverted)if(IsValid(pair.Key))pair.Key->SetWorldTransform(pair.Value);
        V.Inverted.Reset();
        D.Lighting(false);
        return;
    }
    // Rotate the room contents in world space once. The platform, air,
    // cable, rainfall, player and the station stay in the mountain frame.
    const FQuat flip(FVector::ForwardVector,PI);
    const FVector pivot(0,0,200);
    auto invert=[&](UStaticMeshComponent* mesh){
        if(!IsValid(mesh)||V.Inverted.Contains(mesh))return;
        FTransform t=mesh->GetComponentTransform();V.Inverted.Add(mesh,t);
        if(mesh->Mobility!=EComponentMobility::Movable)mesh->SetMobility(EComponentMobility::Movable);
        t.SetLocation(pivot+flip.RotateVector(t.GetLocation()-pivot));
        t.SetRotation(flip*t.GetRotation());mesh->SetWorldTransform(t);
    };
    for(auto& pair:D.Actors){
        const FString key=pair.Key.ToString();
        if(!key.StartsWith(TEXT("SM_")))continue;
        bool omit=false;
        for(auto id:{TEXT("SM_Cliff"),TEXT("SM_Rail"),TEXT("SM_Outcrop"),TEXT("SM_Rain"),TEXT("SM_Cabin"),TEXT("SM_Squall"),TEXT("SM_Giant"),TEXT("SM_Porch"),TEXT("SM_Drive"),TEXT("SM_Gate"),TEXT("SM_Lever"),TEXT("SM_HandIV"),TEXT("SM_Cuff"),TEXT("SM_Glove"),TEXT("SM_Atelier"),TEXT("SM_Maquette"),TEXT("SM_Study0"),TEXT("SM_Study1"),TEXT("SM_Study2"),TEXT("SM_Study3")})
            if(key.StartsWith(id)){omit=true;break;}
        if(!omit&&key!=TEXT("SM_Sea")&&key!=TEXT("SM_Seal")&&key!=TEXT("SM_Investigation")&&key!=TEXT("SM_Logbook"))
            if(auto obj=pair.Value.Get())invert(obj->GetStaticMeshComponent());
    }
    D.Lighting(true);
}
void ARainPlayer::DrawPassageView(float dt,FVector& Eye,FRotator& Aim,float& Lens){
    auto& D=*Play;auto& V=D.Route;auto& C=D.Chapter;auto& S=D.Room;
    using St=Voyage::Stage;
    const bool playing=V.active()&&C.Mode!=FEastChapter::Title;
    const bool boat=playing&&V.ship();
    const bool quay=playing&&(V.State==St::Tour||V.patrol());
    const bool night=playing&&V.State==St::Patrol;
    const bool bright=playing&&V.bright();
    SetPassageLight(boat||bright,playing&&V.inverted());
    const float t=V.World;
    const float age=V.State==St::Inlet?FMath::Max(0.f,V.T):Voyage::RunTo(8)+V.Time;
    if(boat&&V.State==St::Inlet&&!V.WardrobeReady&&age>=.18f){
        V.Offer.PrepareEntry();
        Archive::OfferData::PrimeCostume(V.Caller.Uniform(),57.f);
        V.FirstVisit.PrepareReader();
        if(Guest&&Guest->Ready())Archive::OfferData::PrimeCostume(Guest->Body,70.f);
        V.WardrobeReady=true;
    }
    // Warm the brass and its normal map as soon as the player steps out
    // of the saloon. Release their residency on the way back or on landing.
    const bool foredeck=boat&&V.State==St::Sail&&V.X>64.f;
    if(V.AheadOfCabin!=foredeck){
        V.AheadOfCabin=foredeck;
        if(auto* tube=V.Mesh[Voyage::ScopeMesh])tube->SetTextureForceResidentFlag(foredeck);
    }
    const bool throughGlass=boat&&V.Exam==Voyage::Spyglass&&V.Fade>=PacketHull::OcularCut;
    if(V.AtOcular!=throughGlass){V.AtOcular=throughGlass;CameraCut();}
    const auto offshore=Voyage::Origin+FVector(0,0,PacketHull::Water);
    V.Coastline.Frame(boat&&(V.State!=St::Inlet||V.LineId>=6),offshore,t,age);
    Voyage::UpdatePupil(this,V,boat);
    if(V.DaySea!=bright){
        V.DaySea=bright;
        auto* front=V.Coastline.Mesh[Voyage::FSeaApproach::Bluff];
        // One silhouette for the bow, glass and the day ride. Leave the
        // original moonlit material and the player's investigation untouched.
        if(front&&V.Coastline.Ready){
            D.Visible(TEXT("SM_Cliff"),!bright);
            if(bright){
                front->SetWorldLocationAndRotation(Voyage::FSeaApproach::CragBase(),FRotator::ZeroRotator);
                front->SetVisibility(true);
            }else if(!V.Coastline.Active)front->SetVisibility(false);
        }
        if(auto* air=V.SeaAir.Get())air->SetWorldLocation(bright?FVector(0,0,-6000.):offshore);
    }
    const bool platform=V.Crossing.Station(D,playing&&V.islandRide()&&!V.alighted());
    auto draw=[&](int index,bool show,FVector at=FVector::ZeroVector,FRotator rot=FRotator::ZeroRotator){
        auto* item=V.Mesh[index];if(!item)return;
        if(item->IsVisible()!=show)item->SetVisibility(show);
        if(show)item->SetWorldLocationAndRotation(at,rot);
    };
    draw(Voyage::Walkway,!boat&&!platform);
    for(int i=0;i<4;i++){
        auto* l=V.Bulbs[11+i];l->SetVisibility(!boat&&!S.survey&&!S.notes);
        l->SetWorldLocation(Site(RainWalk::rooms[i],.963,5.944));
    }
    const float ferryAt=Voyage::RailCut();
    const bool atDock=boat&&V.State==St::Inlet&&V.LineId==6;
    const bool listing=atDock&&V.Read<Voyage::Beats::RosterEnd;
    const bool rollCall=atDock&&!listing&&V.Read<Voyage::Beats::ReportAt;
    const bool dry=atDock&&V.Read<Voyage::Beats::ReportAt;
    const bool lead=rollCall&&V.Read>=Voyage::Beats::TurnAt;
    const bool establishing=atDock&&V.Read>=Voyage::Beats::ReportAt&&V.Read<ferryAt;
    for(int i=0;i<10;i++){
        auto* l=V.Bulbs[i];l->SetVisibility(boat&&(!establishing||i<4));
        if(boat&&!establishing)l->SetWorldLocation(Voyage::Origin+Voyage::P(PacketHull::Lamps[i]));
    }
    V.Bulbs[10]->SetVisibility(false);V.Bulbs[10]->SetAttenuationRadius(432.f);
    if(!boat)for(int j=15;j<32;++j)V.Bulbs[j]->SetVisibility(false);
    if(!boat){for(int i=0;i<=Voyage::Stacks;i++)draw(i,false);
        for(int i=Voyage::Chest;i<Voyage::Count;i++)draw(i,false);
    }
    bool alive=playing&&(boat||V.State==St::Tour);
    if(!alive)draw(Voyage::Temperance,false);
    if(!boat)for(int i=Voyage::Skipper;i<=Voyage::Hat;i++)draw(i,false);
    draw(Voyage::Pass,false);draw(Voyage::Tower,false);
    if(!boat)V.RailGuest.Hide();
    if(!boat)V.Helmsman.Hide();
    if(!dry)V.Caller.Hide();
    V.Bulbs[32]->SetVisibility(false);
    const float guestsAt=Voyage::Passage::FacesAt;
    const bool portrait=V.State==St::Inlet&&(V.LineId==2||(V.LineId==3&&V.stepIn()<0.f));
    const bool gathering=boat&&V.inGallery();
    const bool guests=gathering||dry;
    const bool obverse=V.onLetter();
    const bool heading=V.onPrint();
    const bool waiting=V.State==St::Inlet&&V.LineId==1&&V.Read>Voyage::Lines[1].Duration-1.535f;
    if(!guests&&!waiting&&!portrait&&(!boat||V.State!=St::Inlet||V.LineId<3||V.LineId>5||V.CloseFrame!=0))V.Offer.Hide();
    if(gathering&&V.LastShot!=225&&V.LastShot!=211)V.Offer.Hide();
    if(!playing){V.FirstVisit.Hide();return;}
    if(bright){
        const FVector tide(0,0,-6000.);
        draw(Voyage::Sea,true,tide);
        draw(Voyage::Sky,true,tide);
        draw(Voyage::Stacks,true,tide+FVector(-36000.,0.,-24.),FRotator(0.,180.,0.));
        if(auto* sea=V.Stream[0]){
            sea->SetVectorParameterValue(TEXT("SeaFrame"),FLinearColor(0.f,0.f,0.f,1.f));
            sea->SetVectorParameterValue(TEXT("Island"),FLinearColor(-10000.f,0.f,0.f,1.f));
            sea->SetVectorParameterValue(TEXT("PassageTime"),FLinearColor(t,0.f,0.f,1.f));
        }
    }
    QuietCast->SetVisibility(V.State==St::Find||V.State==St::Light);
    D.Visible(TEXT("SM_Logbook"),false);D.Visible(TEXT("SM_Investigation"),false);D.Visible(TEXT("SM_Seal"),false);
    D.Visible(TEXT("SM_Porch"),false);
    if(quay){
        D.Visible(TEXT("SM_GiantExterior"),V.Exam<0||V.Exam>3||V.Fade<.53f);
        D.Visible(TEXT("SM_Cabin"),false);
        if(night){
            D.Lighting(true);
            for(int j=0;j<4;j++){
                const auto& g=S.door[j+1];FLever lever(g,j+1,1,0);
                FQuat q(FVector::ForwardVector,PI);
                FVector p(0,0,200);
                D.Place(Studies[j],p+q.RotateVector(lever.Hinge-p),q*lever.Swing);
                D.Place(StudyGrips[j],p+q.RotateVector(lever.Stem-p),q*lever.rotation());
            }
        }
    }
    const float mix=RainWalk::fade(V.Fade);
    const int line=V.LineId;
    float u=line>=0?RainWalk::sat(V.Read/(Voyage::Lines[line].Duration+.31f)):0;
    const float raw=u;
    const bool visit=!guests&&V.FirstVisit.Draw(V.State==St::Land,V.State==St::Tour,V.Windows!=0,V.Exam==5&&!V.Dropping,
                                       line,raw,t,Eye,V.T);
    u=.72f*u+.28f*RainWalk::fade(u);
    auto aim=[&](FVector p,FVector target,float f,float blur=0.f,float amount=1.f){
        Eye=FMath::Lerp(Eye,p,double(amount));
        auto rot=(target-Eye).Rotation();
        Aim=FQuat::Slerp(Aim.Quaternion(),rot.Quaternion(),amount).Rotator();
        D.FocusPlane=FVector::Distance(Eye,target);D.BlurFraction=blur*amount;
        Lens=FMath::Lerp(Lens,f,amount);
    };
    auto glow=[&](FVector at,float strength){
        auto* l=V.Bulbs[10];l->SetVisibility(true);l->SetIntensity(strength);l->SetWorldLocation(at);
    };
    const float gesture=V.greeting();
    const bool detail=line==5&&gesture<.739f;
    const bool drawing=line==7&&V.Read<FMath::Min(.844f,Voyage::Lines[7].Duration*.223f);
    const bool face=atDock&&V.Read>=Voyage::LoungeCut();
    const bool assembly=gathering&&V.Read>=guestsAt;
    const bool volume=line==1&&!heading&&!obverse;
    const bool walkingUp=V.State==St::Inlet&&line==3&&!portrait;
    const bool returning=V.State==St::Storm;
    const bool pack=returning&&V.T<Voyage::FCrossingRide::NightLead;
    const bool landed=V.alighted();
    const int beat=V.leaving()?V.Departure<.91f?400:401:V.emerging()?402:listing?221:lead?223:rollCall?222:establishing?206:face?216:
                   heading?2220:obverse?2221:detail?205:drawing?207:assembly?211:gathering?225:volume?212:portrait?213:walkingUp?4:pack?409:landed?line==42?405:404:V.islandRide()?403:line;
    if((V.film()||(V.Exam==5&&V.State==St::Tour&&!V.Dropping))&&V.LastShot!=beat){
        if(!(line==44&&V.LastShot==43))CameraCut();
        V.LastShot=beat;
    }
    if(boat){
        const FVector origin=Voyage::Origin;
        auto pos=[&](PacketHull::Point at){return origin+Voyage::P(at);};
        const bool intro=V.State==St::Inlet;
        const float voyageAge=age;
        const bool receiving=intro&&(walkingUp||line==4||(line==5&&!gathering));
        const float aside=RainWalk::sat((V.Read+(line==3?Voyage::Lines[2].Duration+.31f:0.f))/
            (Voyage::Lines[2].Duration+.31f+Voyage::Passage::PorticoAt()));
        V.ShoreView=intro&&((line>=0&&line<=5)||dry);
        if(listing&&V.Read<.09f)Archive::OfferData::PrimeCostume(V.Caller.Uniform(),18.f);
        // Cooked PSOs and materials may take a frame after the first visibility
        // change. Make the bridge live on the far side of the keeper's close-up.
        const bool bridgeReady=intro&&line==5&&V.Read>Voyage::Lines[5].Duration-2.006f;
        const bool printReady=intro&&((line==0&&V.Read>Voyage::Passage::HeadlineAt-.61f)||line==1);
        const bool fitting=(!V.ShoreView||listing||bridgeReady||printReady)&&!establishing;
        for(int j=22;j<27;++j) V.Bulbs[j]->SetVisibility(fitting&&!V.Comparison);
        const float displacement=V.ShoreView?14.1f:voyageAge;
        const FVector port=origin+FVector(-10600.-465.*FMath::Min(80.f,displacement),-4800.,0);
        const FRotator toward(0,180,0);
        const FVector atrium=port+toward.RotateVector(FVector(58.,0.,729.));
        const FVector luminaires[]={{-1070.,0.,458.},{-1184.,-315.,306.},{-1170.,335.,324.},{-1546.3,-144.,349.3},{-1546.3,144.,349.3}};
        const FVector inside[]={{660.,-81.,349.},{554.,102.,451.},{951.,-330.,429.},{931.,321.,408.},{1261.,-59.,468.}};
        for(int j=27;j<32;++j){
            auto* lamp=V.Bulbs[j];
            lamp->SetVisibility(V.ShoreView||establishing);
            lamp->SetWorldLocation(atrium+inside[j-27]);
        }
        if(V.ShoreView||establishing){
            for(int i=0;i<5;++i){
                auto lamp=V.Bulbs[17+i];lamp->SetVisibility(true);
                lamp->SetWorldLocation(atrium+toward.RotateVector(luminaires[i]));
            }
        }
        if(!V.ShoreView&&!establishing)for(int j=17;j<22;j++)V.Bulbs[j]->SetVisibility(false);
        V.Bulbs[15]->SetVisibility(establishing);
        V.Bulbs[15]->SetWorldLocation(origin+FVector(1050,-1670,1430));
        V.Bulbs[16]->SetVisibility(true);V.Bulbs[16]->SetWorldLocation(port+FVector(3010,1621,2910));
        const auto buoy=Voyage::Swell::Buoyancy(age);
        const float heave=buoy.HeaveCm;
        const FRotator heel(buoy.PitchDeg,0.,buoy.RollDeg);
        const FVector shipAt=origin+FVector(0.,0.,heave-19.);
        if(establishing){
            for(int i=0;i<4;i++)V.Bulbs[i]->SetWorldLocation(shipAt+heel.RotateVector(Voyage::P(PacketHull::Lamps[i])));
        }
        for(int j:{Voyage::PacketExterior,Voyage::Joinery,Voyage::Burgee,Voyage::Soot})
            draw(j,establishing||rollCall,rollCall?shipAt-FVector(0,0,2680.):shipAt,heel);
        // The ribbons and droplets follow the waves in the same coordinates as the hull.
        for(int j:{Voyage::Breakers,Voyage::Drops})
            draw(j,!V.ShoreView,origin+FVector(0,0,PacketHull::Water));
        // Do not bring the captain to the moving wheel to give directions.
        // The handle and glove share a trajectory, even during camera cuts.
        double leafSwing=0.;
        if(dry){
            const float at=V.Read-Voyage::Beats::RosterEnd;
            const auto voice=FRainArticulation::At(V.Keys.GetData(),V.Keys.Num()/4,V.Read);
            leafSwing=V.Caller.CallFromQuay(atrium,at,voice);
        }
        const FVector pin(1485.6,105.8,0.);
        const FRotator open(0.,leafSwing,0.);
        const auto leaf=atrium+pin-open.RotateVector(pin);
        draw(Voyage::PorchDoors,true,atrium,toward);
        draw(Voyage::OuterLeaf,true,leaf,FRotator(0.,180.+leafSwing,0.));
        draw(Voyage::InnerLeaf,true,leaf,FRotator(0.,180.+leafSwing,0.));
        draw(Voyage::SeaRocks,true,port,toward);
        draw(Voyage::Octagon,true,atrium,toward);
        draw(Voyage::Cupola,true,atrium,toward);
        draw(Voyage::ReadingRoom,true,atrium,toward);
        // The green book belongs to the announcement. On arrival the
        // lectern is empty. The passengers must still locate the book.
        const bool imagined=intro&&line<=1;
        draw(Voyage::LegacyBook,imagined,atrium,toward);
        draw(Voyage::EmptyLectern,!imagined,atrium,toward);
        for(int i : {0,2,3})draw(i,!establishing,origin);
        draw(Voyage::Port,true,port,toward);
        draw(Voyage::Door,fitting,pos(PacketHull::Door.position)+FVector(0.,PacketHull::DoorSlide*RainWalk::fade(V.Door),0));
        draw(Voyage::Steer,fitting,pos(PacketHull::Wheel.position),FRotator(0,0,12.*FMath::Sin(t*.38f)+(V.Exam==Voyage::Wheel?mix*28.:0)));
        const bool old=V.Comparison&&C.bVoyageTest;
        draw(Voyage::Cabin,!old&&fitting,origin);draw(Voyage::PriorCabin,old,origin);
        draw(Voyage::DeskThings,!old&&fitting,origin);
        draw(Voyage::ScopeMesh,!old,origin+FVector(1336,12,0));
        draw(Voyage::Ocular,!old&&!establishing,origin+FVector(1336,12,0));
        draw(Voyage::PriorLens,old,pos(PacketHull::Scope.position));
        const auto hinge=FRotator(0,0,102*RainWalk::fade(V.Lid));
        draw(Voyage::Trunk,!old,pos(PacketHull::Lid.position),hinge);
        draw(Voyage::Silk,!old,pos(PacketHull::Lid.position),hinge);
        draw(Voyage::PriorLid,old,pos(PacketHull::Lid.position),hinge);
        draw(Voyage::Chest,!old,origin+FVector(-899,129,0));
        draw(Voyage::Rim,!old,origin+FVector(-899,129,0));
        draw(Voyage::News,true,pos(PacketHull::News.position),FRotator(0,-90,0));
        draw(Voyage::LetterMesh,true,pos(PacketHull::Letter.position),FRotator(0,90,0));
        const FVector roster=pos(PacketHull::Chart.position)+FVector(0.,0.,1.29);
        draw(Voyage::Plot,true,pos(PacketHull::Chart.position));
        draw(Voyage::Roster,listing||bridgeReady,roster,FRotator(0.,-70.13,0.));
        if(bridgeReady)Voyage::PrepareInsert(this,V,V.Mesh[Voyage::Roster],V.PaperPrep,
                         roster+FVector(-11.3,1.25,52.),roster+FVector(4.7,.3,-1.14));
        // The fine rings belong under the camera. The wave phases and shore
        // distances stay in the original coordinate frame on both sides of a cut.
        const FVector seaCentre=V.ShoreView?port+FVector(3550.,-1350.,0.):origin;
        draw(Voyage::Sea,true,seaCentre+FVector(0.,0.,PacketHull::Water));
        draw(Voyage::Sky,true,origin);
        draw(Voyage::Stacks,true,origin+FVector(-FMath::Min(8300.f,displacement*72.f),0.,-26.),FRotator(0.,3.,0.));
        const FVector lady=pos(PacketHull::Lover.position);
        const FVector man=pos(PacketHull::Temperance.position);
        const FVector master=pos(PacketHull::Captain.position);
        const FVector feet=origin+FVector(V.X,V.Y,PacketHull::height(V.X,V.Y));
        // Share one optical centre between the end of her question, player
        // control and the reverse angle opened by T. A small pan leaves room
        // for topics without teleporting the listener to her other shoulder.
        const FVector playerEye=feet+FVector(0.,0.,165.+V.Walk*1.23*FMath::Sin(V.Step*.087)+.46*FMath::Sin(t*1.44));
        const FVector lineOfSight=playerEye-lady;
        const bool inChair=FMath::Abs(lineOfSight.Y+19.)<48.&&FMath::Abs(lineOfSight.X-121.)<35.;
        const FVector replyEye=inChair?playerEye:lady+FVector(128,-13,162.);
        const bool asking=!intro&&V.Exam==Voyage::Woman;
        const FVector listener=asking?FMath::Lerp(playerEye,replyEye,double(mix)):playerEye;
        auto turn=[&](int i,FVector foot,float base){
            float goal=base;
            float distance=FVector::Dist2D(feet,foot);
            if(!intro&&(V.Exam==i||distance<214.f)){
                float target=(feet-foot).Rotation().Yaw;
                goal+=FMath::UnwindDegrees(target-base)*RainWalk::fade((226.-distance)/94.);
                if(V.Exam==i)goal=target;
            }
            if(V.T<.09f)V.Angle[i-1]=base;
            float& angle=V.Angle[i-1];
            angle+=FMath::UnwindDegrees(goal-angle)*FMath::Min(dt*3.33f,1.f);
            return FRotator(.48*FMath::Sin(t*1.71+i),angle+2.18*FMath::Sin(t*.527+i),.41*FMath::Cos(t*.86+i));
        };
        const auto articulation=FRainArticulation::At(V.Keys.GetData(),V.Keys.Num()/4,V.Read);
        const auto captain=turn(2,master,125);
        const bool rig=V.Mesh[Voyage::Steer]&&V.Helmsman.Tick(fitting&&!dry,dt,t,master,feet,
                V.Mesh[Voyage::Steer]->GetComponentTransform(),V.Exam==Voyage::Helm?mix:0.f,
                line,V.Read,
                V.actressSpeaking()?FRainArticulation{}:articulation);
        draw(Voyage::Skipper,!rig&&fitting&&!dry,master,captain);
        draw(Voyage::Cap,!rig&&fitting&&!dry,master,captain);
        if(!establishing){
            if(fitting&&!dry&&V.RailGuest.Tick(dt,man,feet,V.Exam==Voyage::Man,t,intro&&line==6?V.Read:-1.f))
                draw(Voyage::Temperance,false);
            else{
                V.RailGuest.Hide();draw(Voyage::Temperance,fitting&&!dry,man,turn(1,man,33));
            }
        }
        const FVector host=atrium+toward.RotateVector(FVector(-1543.,-32.,106.8));
        const FVector arrival=atrium+toward.RotateVector(FVector(-1631.,33.,106.8));
        const bool audience=receiving&&V.CloseFrame==0;
        const double eyeLine=(arrival-host).Rotation().Yaw;
        const bool hands=audience&&(walkingUp?V.Offer.Arrive(host,arrival,RainWalk::sat(V.stepIn())):
                                                  V.Offer.Draw(host,arrival,gesture));
        draw(Voyage::Host,audience&&!hands,host,FRotator(0.,eyeLine,0.));
        draw(Voyage::Hat,audience&&!hands,host,FRotator(0.,eyeLine,0.));
        draw(Voyage::Tower,audience&&!hands,arrival,FRotator(0.,eyeLine+180.,0.));
        if(establishing){
            for(int j=Voyage::Door;j<=Voyage::Plot;j++)draw(j,false);
            for(int j=Voyage::Chest;j<=Voyage::Rim;j++)draw(j,false);
            draw(Voyage::Cap,false);draw(Voyage::Skipper,false);
            // One passenger per side, present at both ends of the moving cut.
            auto aboard=[&](int j,FVector where,double yaw){
                const FRotator body(-1.1+.68*FMath::Sin(t*1.08+j),yaw+4.1*FMath::Sin(.792*t+j),.34*FMath::Cos(.681*t));
                draw(j,true,shipAt+heel.RotateVector(where),(heel.Quaternion()*body.Quaternion()).Rotator());
            };
            if(V.RailGuest.Broadside(dt,shipAt,heel,t,V.Read))draw(Voyage::Temperance,false);
            else aboard(Voyage::Temperance,FVector(1155.153,-243.19,30.042),-69.2794);
            aboard(Voyage::Tower,FVector(326.,284.,8.),57.);
        }
        if(portrait||waiting){
            // He weighs the invitation outside, still two steps from the keeper.
            // In the next shot the actual approach joint starts here.
            if(waiting||line==3)V.Offer.Arrive(host,arrival,0.);
            if(!V.Offer.InLibrary(atrium+FVector(1664.,-147.,106.8),.74f+.26f*(waiting?0.f:aside),107.)){
                draw(Voyage::Tower,true,atrium+FVector(1664.,-147.,106.8),FRotator(0,107.,0));
            }
            if(waiting)Voyage::PrepareInsert(this,V,V.Offer.GuestBody(),V.PortraitPrep,
                          atrium+FVector(1735.,-32.,281.),atrium+FVector(1656.,-137.,275.));
            if(Guest&&Guest->Ready())Guest->SetActorHiddenInGame(true);
        }else if(guests){
            const double moment=V.Read-guestsAt+(dry?Voyage::Lines[5].Duration+.31:0.);
            const float walkTurn=RainWalk::fade((moment+.71)/1.32);
            const FVector tower=atrium+FVector(1093.,96.,114.);
            const FVector visitor=atrium+FVector(1044.,-14.,114.);
            auto* cardLight=V.Bulbs[32];
            cardLight->SetWorldLocation(atrium+FVector(1156.,114.,200.));
            cardLight->SetVisibility(gathering);
            draw(Voyage::Tower,!V.Offer.StudyBookmark(tower,moment,-24.),tower,FRotator(0,-24.,0));
            draw(Voyage::Temperance,!V.FirstVisit.InLibrary(visitor,moment,6.),visitor,FRotator(0,6.,0));
            if(Guest&&Guest->Ready()){
                // The lead passenger actually crosses the carpet. Both cameras
                // sample the same travelling stride from her ground distance.
                Voyage::FCompanion company;
                const double step=RainWalk::sat((moment+.685)/3.48);
                const double arrive=RainWalk::fade(step);
                const double distance=254.*arrive;
                const double glance=RainWalk::fade((moment-1.53)/1.07);
                const double boardCall=RainWalk::fade((moment-3.42)/.853);
                const double follow=RainWalk::fade((moment-9.53)/.94);
                company.Feet=atrium+FVector(1012.+distance,-92.+.063*distance,114.);
                company.Heading=17.5f-14.f*walkTurn+18.7f*glance-12.6f*boardCall-7.4f*follow;
                company.Placed=true;
                company.Distance=distance*1.002f;company.Speed=437.93*step*(1.-step);
                company.Weight=RainWalk::fade(company.Speed/66.f);
                const FVector stage=atrium+FVector(1421.+199.*boardCall,56.+219.*glance-267.*boardCall-123.*follow,271.);
                if(Guest->IsHidden())Guest->SetActorHiddenInGame(false);
                Guest->Perform(dt,stage,false,FRainArticulation{},t,-1,0.f,false,&company);
            }
        }else if(Guest&&Guest->Ready()){
            const bool sketch=fitting&&!V.ShoreView;
            // Prefetch before we cut away from the rail. Tight UV islands
            // need the actual coat and hair textures during the close-up.
            if(intro&&line==6&&V.Read<.12f)Guest->Body->PrestreamTextures(17.f,true);
            if(Guest->IsHidden()==sketch)Guest->SetActorHiddenInGame(!sketch);
            const bool stillListening=!intro&&V.Exam<0&&!V.Log&&
                ((V.FirstAnswer>0.f&&!V.LeftDesk)||(V.TargetId==Voyage::Woman&&lineOfSight.Size2D()<193.));
            // Keep watching the listener while the dialogue camera pulls out.
            // Dropping dismisses the UI. It does not mean he has walked away.
            const bool attends=asking||V.Exam==Voyage::Invitation||stillListening||
                (!intro&&V.Exam<0&&V.TargetId==Voyage::Invitation);
            if(sketch)Guest->Sketch(dt,lady,listener,attends,
                V.actressSpeaking()?articulation:FRainArticulation{},t,line,V.Read,intro&&line==7,
                intro&&line==6?FMath::Max(0.f,Voyage::Lines[6].Duration+.31f-V.Read):-1.f);
        }
        Eye=playerEye;
        Aim=FRotator(V.Pitch,V.Yaw,0);
        Lens=FMath::Lerp(FMath::Lerp(86.f,PacketHull::FirstLens,RainWalk::fade(V.FirstAnswer)),52.f,V.Focus);
        if(intro){
            switch(line){
            case 0:case 1:{
                if(heading){
                    const auto page=pos(PacketHull::News.position);
                    const double passed=line==0?V.Read-Voyage::Passage::HeadlineAt:
                        Voyage::Lines[0].Duration+.31-Voyage::Passage::HeadlineAt+V.Read;
                    const double q=RainWalk::sat(passed/(Voyage::Lines[0].Duration+.31-Voyage::Passage::HeadlineAt+Voyage::Passage::ColumnAt));
                    aim(page+FVector(-9.+14.*q,23.-6.*q,50.-6.*q),page+FVector(1.24-2.1*q,-12.81+6.55*q,.1),
                        53.f-3.f*q,.00093f);
                    glow(page+FVector(18.,13.,25.),5.7f);
                    V.Bulbs[10]->SetAttenuationRadius(106.f);
                }else if(volume){
                    // Descend past the chandelier and through the arch. The
                    // engraved volume stays visible between the two balusters.
                    const double v=RainWalk::sat((V.Read-Voyage::Passage::ColumnAt)/(Voyage::Passage::LetterAt-Voyage::Passage::ColumnAt));
                    const double q=1.-FMath::Pow(1.-v,1.645),swing=FMath::Sin(PI*q);
                    aim(atrium+FVector(1258.-520.*q,245.-291.*q+31.*swing,426.-73.*q-48.*swing),
                        atrium+FVector(671.-11.*q,3.-3.*q,368.-86.*q-21.*swing),72.f-25.f*q,.0019f);
                    glow(atrium+FVector(707.,45.,311.),17.f);
                    V.Bulbs[10]->SetAttenuationRadius(186.f);
                }else if(obverse){
                    const auto page=pos(PacketHull::Letter.position);
                    const double q=RainWalk::sat((V.Read-Voyage::Passage::LetterAt)/(Voyage::Lines[1].Duration+.31-Voyage::Passage::LetterAt));
                    aim(page+FVector(3.8-4.3*q,-18.+5.*q,43.+1.9*q),page+FVector(1.62,6.16-9.2*q,.22),
                        44.5f-1.48f*q,.00073f);
                    glow(page+FVector(-22.,11.,32.),5.f);
                    V.Bulbs[10]->SetAttenuationRadius(94.f);
                }else{
                    const double x=RainWalk::sat(V.Read/Voyage::Passage::HeadlineAt);
                    const double q=.703*x+.297*RainWalk::fade(x);
                    const double arc=FMath::Sin(PI*q);
                    aim(port+FVector(12318.-5270.*q,-6320.+3550.*q-690.*arc,324.+957.*q-155.*arc),
                        port+FVector(553.+734.*q,-703.-176.*q,1223.+389.*q),54.f);
                }
                break;}
            case 2:case 3:case 4:case 5:{
                if(portrait){
                    const double q=.47*aside+.53*RainWalk::fade(aside);
                    aim(atrium+FVector(1713.-46.*q,-20.-5.*q,281.-3.*q),
                        atrium+FVector(1656.-2.*q,-137.,275.+1.*q),40.8f-1.1f*q,.0043f);
                    glow(atrium+FVector(1620.,-111.,314.),18.f);
                    break;
                }
                if(gathering){
                    if(assembly){
                        const double q=RainWalk::sat((V.Read-guestsAt)/(Voyage::Lines[5].Duration+.31-guestsAt));
                        const double arc=FMath::Sin(PI*q);
                        // Keep the moving passenger inside the right edge.
                        // Compose by angles: at the doorway she is now much
                        // nearer the camera than the men beyond the runner.
                        const double retreat=RainWalk::fade((q+.067)/.943);
                        const FVector dolly(1298.+121.*retreat+5.*q,-90.+114.*q-21.*arc,272.-6.*q+1.3*arc);
                        const double dist=254.*RainWalk::fade((V.Read-guestsAt+.685f)/3.48f);
                        const auto toMan=(FVector(1093.,96.,0.)-dolly).GetSafeNormal2D();
                        const auto toWoman=(FVector(1012.+dist,-92.+dist*.063,0.)-dolly).GetSafeNormal2D();
                        FVector direction=(toMan*.511+toWoman*.489).GetSafeNormal2D();
                        FVector centre=dolly+direction*253.;
                        centre.Z=256.+6.51*q;
                        aim(atrium+dolly,atrium+centre,63.f+7.85f*retreat+3.41f*arc,.00127f);
                        const FVector crossing=atrium+FVector(1012.+254.*RainWalk::fade((V.Read-guestsAt+.685f)/3.48f),-78.,271.);
                        D.FocusPlane=FMath::Lerp(D.FocusPlane,float(FVector::Distance(Eye,crossing)),RainWalk::fade((q-.216)/.263));
                        glow(atrium+FVector(1177.+59.*q,28.,357.),39.f);
                    }else{
                        // Reverse the book's point of view. Above the landing
                        // the visitors appear under the lamp before we see faces.
                        const double v=RainWalk::sat((V.Read-Voyage::Passage::WalkGallery)/(guestsAt-Voyage::Passage::WalkGallery));
                        const double q=.69*v+.31*RainWalk::fade(v);
                        const double arch=FMath::Sin(PI*q);
                        aim(atrium+FVector(546.+325.*q,-8.+45.*q+48.*arch,337.-9.*q+121.*arch),
                            atrium+FVector(978.+172.*q,-74.+26.*q,436.-214.*q-27.*arch),
                            75.f+3.f*arch-1.5f*q,.0021f);
                        glow(atrium+FVector(1114.,-57.,388.),38.f);
                    }
                    break;
                }
                // Both characters, the prop insert and the reaction share one take
                // and one side of the line of action. Never re-pose on a lens cut.
                if(hands){
                    auto space=[&](double x,double y,double z){return V.Offer.Axis.TransformPosition(FVector(x,y,z));};
                    if(walkingUp){
                        const double p=RainWalk::sat(V.stepIn());
                        const double q=.578*p+.422*RainWalk::fade((p-.084)/.765);
                        const double r=FMath::Sin(PI*p);
                        aim(space(-38.+102.*q,116.+139.*q,148.),space(80.-37.*q+7.*r,-22.+22.*q,144.+3.*q+3.*r),
                            46.f+8.f*q,.0028f);
                    }else if(line==4){
                        aim(space(64.-13*u,255.-18*u,148.+2*u),space(43.+10*u,0.,147.-4*u),54.-1.5*u,.0028f);
                    }else if(detail){
                        float a=RainWalk::sat((gesture-.44f)/.30f);
                        aim(space(63.-8.*a,80.-6.*a,153.+3.*a),V.Offer.Mark,39.f-2.f*a,.0017f);
                    }else{
                        // Keep his eyes and the lower edge of the card above
                        // the subtitle line. Rise with his gaze towards the
                        // keeper, stopping before the cap slips to mid-frame.
                        const float a=RainWalk::fade((gesture-.739f)/.261f);
                        const float look=RainWalk::fade((gesture-.793f)/.177f);
                        const FVector at=FMath::Lerp(V.Offer.Mark,V.Offer.TowerEyes,.526+.242*look);
                        aim(space(-45.+17*a,136.-17.*a,173.-7*a),at+FVector(0.,0.,5.15),51.6f-10.6f*a,.0029f);
                    }
                    glow(space(43,52,180),detail?8.47f:12.f);
                }else aim(host+FVector(251.-32.*u,4.,148.),host+FVector(6,-5,154),44.f,.0047f);
                break;}
            case 6:{
                if(listing){
                    const float q=RainWalk::sat(V.Read/Voyage::Beats::RosterEnd);
                    aim(roster+FVector(-11.3,1.25-1.95*q,52.-3.*q),roster+FVector(4.7-8.4*q,.3,-1.14),
                        54.f-4.f*q,.0004f);
                    glow(roster+FVector(-13.,-29.,23.),5.5f);
                    V.Bulbs[10]->SetAttenuationRadius(111.f);
                }else if(rollCall){
                    if(!lead){
                        // Stand on the sheltered side of the landing. His back is
                        // three quarters to us as he pulls the door to the quay.
                        const double q=RainWalk::sat((V.Read-Voyage::Beats::RosterEnd)/
                                                 (Voyage::Beats::TurnAt-Voyage::Beats::RosterEnd));
                        const double u0=.51*q+.49*RainWalk::fade(q);
                        aim(atrium+FVector(1708.+171.*u0,96.-46.*RainWalk::fade(q/.78),256.+14.*u0),
                            atrium+FVector(1494.+39.*u0,1.+37.*u0,246.+3.*u0),58.3f-4.8f*u0,.00113f);
                        glow(atrium+FVector(1605.,-83.,310.),37.f);
                    }else{
                        // Keep both hands in silhouette. At the invitation we
                        // stand on the landing, past the swing of the leaf.
                        // Let his shoulder turn away without panning to his face.
                        const double progress=RainWalk::sat((V.Read-Voyage::Beats::TurnAt)/
                                                       (Voyage::Beats::ReportAt-Voyage::Beats::TurnAt));
                        const double q=RainWalk::fade(progress/.81);
                        aim(atrium+FVector(1639.-25.*q,223.+12.*q,259.+3.*q),
                            atrium+FVector(1603.+1.5*q,53.-4.*q,239.-1.9*q),77.f-3.8f*q,.00081f);
                        glow(atrium+FVector(1548.,-61.,278.),15.f);
                    }
                }else if(establishing){
                    const float q=.132f+.779f*RainWalk::sat((V.Read-Voyage::Beats::ReportAt)/(ferryAt-Voyage::Beats::ReportAt));
                    aim(origin+FVector(2284.-917.*q,-3940.+1639.*q,284.+311.*q-107.*FMath::Sin(PI*q)),
                        origin+FVector(79.+631.*q,-26.-72.*q,302.-60.*q),58.f+2.f*q);
                    glow(shipAt+heel.RotateVector(FVector(1098.,-271.,207.)),17.f);
                }else if(!face){
                    const float q=RainWalk::sat((V.Read-ferryAt)/(Voyage::LoungeCut()-ferryAt));
                    aim(origin+FVector(1412.-218.*q,-529.+117.*q,198.-42.*q-6.*FMath::Sin(PI*q)),
                        origin+FVector(1182.,-279.-4.*q,126.+32.*q),54.f-4.f*q,.002f);
                    glow(man+FVector(-62.,-30.,193.),27.f);
                }else{
                    const float q=RainWalk::sat((V.Read-Voyage::LoungeCut())/(Voyage::Lines[6].Duration+.31f-Voyage::LoungeCut()));
                    aim(origin+FVector(-46.-219.*q,-19.+44.*q,164.-18.*q),
                        origin+FVector(-418.-15.*q,103.,138.-19.*q),64.f-7.f*q,.0014f);
                }
                break;}
            default:{
                if(drawing){
                    aim(origin+FVector(-499.+4.*V.Read,116.,98.),origin+FVector(-439.,121.,92.),49,.001f);
                }else{
                    // Allow only a small head lift. No dolly back, scale
                    // change or focus rack as the letterbox gives way to play.
                    const float r=RainWalk::fade((V.Read-.82f)/1.03f);
                    Aim.Pitch=PacketHull::FirstPitch-6.65*(1.-r);
                    Aim.Yaw=PacketHull::PassengerStart.yaw-4.1*(1.-r);
                    D.FocusPlane=FVector::Distance(Eye,lady+FVector(13.,4.,158.));
                    D.BlurFraction=.0017f*RainWalk::fade((3.22f-V.Read)/.82f);
                }
                break;}
            }
        }else if(V.emerging()){
            const float q=RainWalk::fade(V.FerryExit/2.3f);
            aim(feet+FVector(0.,0.,165.+17.*q),V.Coastline.Bear(),49.f-7.f*q,.0004f,RainWalk::fade(V.FerryExit/1.62f));
        }else if(V.Exam>=0){
            auto shot=[&](PacketHull::Shot s){aim(pos(s.eye),pos(s.look),s.fov,.0015f,mix);};
            switch(V.Exam){
            case Voyage::Woman:aim(replyEye,lady+FVector(9,-17,151.5),55,.0023f,mix);break;
            case Voyage::Man:case Voyage::Helm:{
                bool atWheel=V.Exam==Voyage::Helm;
                FVector base=atWheel?master:man;float yaw=V.Angle[V.Exam-1];
                FVector lens=base+FRotator(0,yaw,0).RotateVector(FVector(127,-25,155));
                if(atWheel)lens=master+FVector(-132,95,163);
                FVector towardFace=base+FRotator(0,yaw,0).RotateVector(FVector(6,-25,157));
                if(!atWheel)V.RailGuest.Portrait(lens,towardFace,mix);
                else if(rig)towardFace=V.Helmsman.Frame();
                aim(lens,towardFace,54,.004f,mix);
                glow(lens+FVector(0,-19,30),50*mix);break;}
            case Voyage::Invitation:{
                const auto& frame=PacketHull::ReadLetter;
                const auto p=PacketHull::LetterEye({V.X,V.Y,float(Eye.Z-origin.Z)},mix);
                const auto next=pos(p);
                const FVector target=pos(frame.look);
                const float weight=RainWalk::fade(mix/.43f);
                const auto axis=(target-next).Rotation();
                const auto endAxis=(target-pos(frame.eye)).Rotation();
                // Ease the yaw early. Pointing straight at the page over the
                // last few centimetres would whip its writing through 80 degrees.
                const float frameUp=RainWalk::fade((mix-.406f)/.594f);
                const double paperYaw=axis.Yaw+FMath::UnwindDegrees(float(endAxis.Yaw-axis.Yaw))*frameUp;
                Aim.Pitch=FMath::Lerp(Aim.Pitch,axis.Pitch,double(weight));
                Aim.Yaw+=FMath::UnwindDegrees(paperYaw-Aim.Yaw)*weight;
                Eye=next;
                Lens=FMath::Lerp(Lens,frame.fov,RainWalk::fade((mix-.663f)/.337f));
                D.FocusPlane=float(FVector::Distance(Eye,target));D.BlurFraction=.0015f*mix;
                break;}
            case Voyage::Map:shot(PacketHull::ReadChart);break;
            case Voyage::Gazette:shot(PacketHull::ReadNews);break;
            case Voyage::Case:shot(PacketHull::InspectCase);break;
            case Voyage::Wheel:shot(PacketHull::TurnWheel);break;
            case Voyage::Spyglass:{
                if(!V.AtOcular){
                    // Work from the measured eye cup, 61.6 cm aft of the
                    // pedestal. Stop with 16 cm clear of the painted barrel.
                    const auto &tube=PacketHull::LookScope;
                    const float approach=RainWalk::fade(V.Fade/PacketHull::OcularCut);
                    const auto through=PacketHull::ScopeEye({V.X,V.Y,float(Eye.Z-origin.Z)},approach);
                    const FVector look=pos(tube.look);
                    Eye=pos(through);
                    const auto rot=(look-Eye).Rotation();
                    const double settle=RainWalk::fade((approach-.08f)/.92f);
                    Aim=FQuat::Slerp(Aim.Quaternion(),rot.Quaternion(),settle).Rotator();
                    Lens=FMath::Lerp(Lens,tube.fov,approach);
                    D.FocusPlane=float(FVector::Distance(look,Eye));
                    D.BlurFraction=.0017f*approach;
                }else{
                    // The optical ray originates in front of the objective.
                    // Reset occlusion history at this focal-plane transition.
                    const float reveal=RainWalk::fade((V.Fade-PacketHull::OcularCut)/(1.f-PacketHull::OcularCut));
                    const auto lens=Voyage::Objective();
                    aim(lens,V.Coastline.Bear(),Voyage::ZoomFov(V,reveal));
                    Aim.Yaw+=reveal*V.LookX*.25f;Aim.Pitch+=reveal*V.LookZ*.19f;
                }
                break;}
            }
        }
        if(C.bVoyageTest&&V.CloseFrame){
            // Opt-in lighting checks use the same world as the actual voyage.
            if(V.CloseFrame==1)aim(origin+FVector(3350.,2470.,260.),origin+FVector(186.,0,302),61.f);
            if(V.CloseFrame==2)aim(port+FVector(8821.,2783.,943.),port+FVector(142.,0.,1485.),56.f);
            if(V.CloseFrame==3)aim(port+FVector(4291.,-2178.,1802.),port+FVector(2571.,-1188.,1635.),51.4f);
            if(V.CloseFrame==4)aim(port+FVector(5065.,1487.,353.),port+FVector(2937.,598.,368.),58.f);
            if(V.CloseFrame==5)aim(origin+FVector(2010.,1038.,182.),origin+FVector(948.,133.,148.),58.f);
            if(V.CloseFrame==7)aim(atrium+FVector(2831.,206.,347.9),atrium+FVector(1456.,0,522.),47.f);
            if(V.CloseFrame==9)aim(atrium+FVector(1724.,-87.,184.),atrium+FVector(1479.,-7.,224.),36.f);
            if(V.CloseFrame==10)aim(atrium+FVector(2183.,432.,528.),atrium+FVector(1593.,318.,654.),34.f);
            if(V.CloseFrame==11)aim(atrium+FVector(4802.,1454.,1503.),atrium+FVector(.0,0.,1705.),53.f);
            if(V.CloseFrame==12)aim(atrium+FVector(3276.,238.,372.),atrium+FVector(1455.,0.,522.),53.f);
            if(V.CloseFrame==13)aim(port+FVector(12350.,-8220.,1640.),port+FVector(147.,0.,1330.),56.f);
            if(V.CloseFrame==8)aim(atrium+FVector(2136.,-331.,247.),atrium+FVector(1479.,-37.,340.),52.f);
            if(V.CloseFrame==6)aim(origin+FVector(-2420.,-1433.,380.),origin+FVector(-1030.,-94.,66.),65.f);
        }
        if(!V.ShoreView&&V.CloseFrame==0){
            const float movement=V.Exam==Voyage::Spyglass?1.f-.92f*mix:1.f;
            Aim.Roll+=movement*(.48*FMath::Sin(.744*t)+.131*FMath::Cos(1.337*t));
            Aim.Pitch+=movement*.219*FMath::Cos(.782*t);
        }
        SetReflection(Eye,Aim,Lens,port,establishing||(intro&&line<2)||V.emerging()||(!intro&&V.X>910&&V.Exam<0));
        return;
    }
    if(V.islandRide()){
        if(!landed)V.Crossing.Frame(D,Guest,TransitKey,TransitRim,dt,Eye,Aim,Lens,returning);
        if(pack){
            const float h=V.T/Voyage::FCrossingRide::NightLead;
            aim(Site(47.-24.*h,-14.6+19.*h,46.-24.*h),Site(8.+2.*h,1.41,4.68),54.f-6.f*h);
        }else if(landed){
            if(Guest)Guest->SetActorHiddenInGame(true);
            V.Crossing.Station(D,false);
            draw(Voyage::Walkway,true);
            const float since=V.T-Voyage::FCrossingRide::Duration(returning);
            if(!returning&&line==42){
                aim(Site(-.386+.331*u,1.613+.083*u,6.76-.409*u),Site(-1.392+1.43*RainWalk::fade(u*1.312f),1.487+.303*u,4.65),56.f+9.f*u,.0013f);
                const float release=RainWalk::fade((u-.688f)/.312f);
                Eye=FMath::Lerp(Eye,Site(0.,1.693,Voyage::FCrossingRide::ExitSouth),double(release));
                Aim=FQuat::Slerp(Aim.Quaternion(),FRotator(FMath::RadiansToDegrees(Voyage::FCrossingRide::ExitPitch),0.,0.).Quaternion(),release).Rotator();
                Lens=FMath::Lerp(Lens,90.f,release);D.BlurFraction*=1.f-release;
            }else{
                const float q=RainWalk::sat(since/3.475f);
                aim(Site(.135-.244*q,1.721-.063*q,9.16-.47*q),Site(-.31,1.332,4.833),76.f+.92f*q);
                // Repeat the exact roll call at night before walking to the door.
                if(returning){
                    const float approach=RainWalk::fade((q-.348f)/.637f);
                    Eye=FMath::Lerp(Eye,Site(0.,1.693,Voyage::FCrossingRide::ExitSouth),double(approach));
                    Aim=FQuat::Slerp(Aim.Quaternion(),FRotator(FMath::RadiansToDegrees(Voyage::FCrossingRide::ExitPitch),0.,0.).Quaternion(),approach).Rotator();
                    Lens=FMath::Lerp(Lens,90.f,approach);
                }
            }
        }
        return;
    }
    if(V.State==St::Light){
        if(line==60)aim(Site(-8.2+3.8*u,2.13,15.1-3.72*u),Site(-4.97,1.78,4.0),41.f);
        else if(line==59)aim(Site(-29+22*u,-7.1+13*u,40-16*u),Site(-2.,1.9,4.42),49.f);
        else aim(Site(2.8-4.3*u,.876+1.11*u,10.-1.73*u),Site(0.,1.93,4.38),59.f);
        return;
    }
    if(V.State==St::Tour&&visit){
        draw(Voyage::Temperance,false);
        if(V.leaving()&&V.Departure>=.91f){
            const float q=RainWalk::sat((V.Departure-.91f)/4.49f);
            aim(Site(.82-.691*q,1.574+.151*q,8.89+.88*q),Site(-.32,1.431,4.833),78.f-8.f*q);
            glow(Site(-.83,1.881,6.24),116.f);
        }else if(V.Exam==5){
            auto shot=[&](double x,double y,double z){return V.FirstVisit.Axis.TransformPosition(FVector(x,y,z));};
            if(line==45){
                const float flip=RainWalk::fade((raw-.45f)/.428f);
                const float lean=RainWalk::fade(raw/.456f);
                aim(shot(51.+24.*lean-7.*flip,-52.+4.*lean-5.*flip,133.+10.*lean+28.*flip),
                    V.FirstVisit.Card,40.f-2.f*lean-5.f*flip,.0008f,mix);
            }else if(line==46||V.Dropping){
                const float rest=V.Dropping?1.f:raw;
                aim(shot(30.-8.*rest,-122.+8.*rest,157.),shot(82.,0.,147.+4.*rest),53.f,.0026f,mix);
            }else{
                const float phase=line==43?raw*.45f:.45f+.55f*raw;
                aim(shot(50.-14.*phase,-167.+18.*phase,152.-6.*phase),shot(51.,0.,141.-4.*phase),61.f,.0018f,mix);
            }
            glow(shot(57.,-65.,183.),44*mix);
        }
    }else if(V.State==St::Tour){
        auto at=Site(-5.58,0,1.71);
        auto rot=FRotator(.468*FMath::Sin(t*1.2),18+2.*FMath::Sin(t*.61),0);
        draw(Voyage::Temperance,true,at,rot);
        if(V.Exam==5){
            aim(at+FVector(139,35,149),at+FVector(4,0,149),46.f,.006f,mix);
            glow(at+FVector(88,57,181),62*mix);
            draw(Voyage::Pass,line>=45,at+rot.RotateVector(FVector(12,9,128)),FRotator(0,180,0));
        }
    }else if(V.patrol()){
        V.Companion.Tick(Guest,dt,S.x,S.z,V.Exam,V.State==St::Find,t,V.Keys.Num()>0,
                         FRainArticulation::At(V.Keys.GetData(),V.Keys.Num()/4,V.Read));
        if(V.Exam>=0&&V.Exam<4){
            const float x=RainWalk::rooms[V.Exam];
            const float sway=V.State==St::Find?0:3.24f*FMath::Sin(.88f*V.T);
            auto near=Site(x-.058,(night?2.465:1.891)+.016*FMath::Sin(t*.9),4.271);
            auto spot=Site(x,night?.752:.658,-.235);
            aim(near,spot,night?82.f:77.f,0.f,mix);
            Aim.Yaw+=(V.LookX+sway)*mix;Aim.Pitch+=(V.LookZ+2.81f*FMath::Cos(.87f*t))*mix;
            Eye.Z+=10*FMath::Sin(PI*mix);
            if(night){
                glow(Site(x-.46,2.31,.24),258*mix);
                V.Bulbs[10]->SetAttenuationRadius(832.f);
            }
        }
    }
}
