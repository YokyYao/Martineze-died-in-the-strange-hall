// The reflection camera sees only the actors bordering water. No HUD, interiors,
// rain from East Island or recursive view of the water is rendered in this pass.
// Its lens mirrors the game's camera across the vessel's load line. The animated
// surface then refracts this image according to the local normal.
void ARainPlayer::SetReflection(const FVector& Eye,const FRotator& Gaze,float Degrees,const FVector& Harbor,bool Track){
    auto& V=Play->Route;
    auto* surface=V.Stream[0];
    if(!surface)return;
    const FVector off=Harbor-Voyage::Origin;
    double age=V.State==Voyage::Stage::Inlet?V.T:Voyage::RunTo(8)+V.Time;
    const float leg=float(age);
    surface->SetVectorParameterValue(TEXT("SeaFrame"),FLinearColor(0.f,1250.f,V.ShoreView?-1.f:1.f,1.f));
    surface->SetVectorParameterValue(TEXT("Island"),FLinearColor(.01*off.X,.01*off.Y,V.Coastline.Active?1.f:0.f,1.));
    // The horizon is far from the sea during inspection. Allocate the capture
    // only when a close-held deck or harbour is intentionally shown in water.
    const bool reflect=Track&&Play->Prefs.resolution!=0;
    if(reflect&&!V.WaterMirror){
        auto* rt=NewObject<UTextureRenderTarget2D>(this);
        rt->ClearColor=FLinearColor(0.,0.,0.,1.);
        rt->RenderTargetFormat=RTF_RGBA16f;rt->bAutoGenerateMips=false;
        rt->InitAutoFormat(768,432);
        rt->UpdateResourceImmediate(true);
        auto* capture=NewObject<USceneCaptureComponent2D>(this);
        capture->SetMobility(EComponentMobility::Movable);
        capture->SetAbsolute(true,true,true);
        capture->bCaptureEveryFrame=false;
        capture->bCaptureOnMovement=false;
        capture->bAlwaysPersistRenderingState=false;
        capture->TextureTarget=rt;
        capture->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDR;
        capture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
        capture->ShowFlags.SetAtmosphere(false);
        capture->ShowFlags.SetFog(false);
        capture->ShowFlags.SetVolumetricFog(false);
        capture->ShowFlags.SetMotionBlur(false);
        capture->ShowFlags.SetTemporalAA(false);
        capture->ShowFlags.SetBloom(false);
        capture->ShowFlags.SetDynamicShadows(false);
        capture->ShowFlags.SetScreenSpaceReflections(false);
        capture->ShowFlags.SetDepthOfField(false);
        capture->ShowFlags.SetPostProcessing(false);
        capture->MaxViewDistanceOverride=58000.f;
        for(int j:{Voyage::PacketExterior,Voyage::Joinery,Voyage::Burgee,Voyage::Octagon,
                   Voyage::Port,Voyage::PorchDoors,Voyage::Cupola,Voyage::ReadingRoom,Voyage::SeaRocks,Voyage::Temperance,Voyage::Tower})
            if(auto* mesh=V.Mesh[j])capture->ShowOnlyComponent(mesh);
        for(auto* body:V.Coastline.Mesh)if(body)capture->ShowOnlyComponent(body);
        if(V.Mesh[Voyage::Stacks])capture->ShowOnlyComponent(V.Mesh[Voyage::Stacks]);
        capture->RegisterComponent();
        V.WaterMirror=capture;surface->SetTextureParameterValue(TEXT("KeelView"),rt);
    }
    if(reflect&&V.WaterMirror){
        auto* capture=V.WaterMirror;
        FVector camera=Eye;
        camera.Z=2.*(Voyage::Origin.Z+PacketHull::Water)-camera.Z;
        auto angle=FRotator(-Gaze.Pitch,Gaze.Yaw,-Gaze.Roll);
        capture->SetWorldLocationAndRotation(camera,angle);capture->FOVAngle=Degrees;
        capture->CaptureSceneDeferred();
    }
    // In the shore cut the world frame no longer translates with the boat.
    FLinearColor travel(leg,(V.ShoreView?14.1f:leg)*4.65f,reflect?1.:0.,1.);
    for(auto* lens:V.FresnelLenses)if(lens)lens->SetVectorParameterValue(TEXT("OpticTime"),travel);
    for(auto* flow:V.Stream)if(flow)flow->SetVectorParameterValue(TEXT("PassageTime"),travel);
}

// Streamed mip levels alone do not prime a first-use Metal material. Render
// just the next insert into a small transient target during the preceding
// shot. No viewport readback, blocking flush, or change of the player's eye.
namespace Voyage {
inline void PrepareInsert(AActor* Owner,Passage& V,UMeshComponent* What,int& Pass,
                          const FVector& Eye,const FVector& At){
    if(Pass>=3||!IsValid(What)||!What->IsVisible())return;
    if(Pass==0){
        What->PrestreamTextures(14.f,true);
        What->PrecachePSOs();
    }
    if(!V.InsertView){
        auto* rt=NewObject<UTextureRenderTarget2D>(Owner);
        rt->RenderTargetFormat=RTF_RGBA16f;rt->bAutoGenerateMips=false;
        rt->InitAutoFormat(160,96);
        rt->UpdateResourceImmediate(true);
        auto* shot=NewObject<USceneCaptureComponent2D>(Owner);
        shot->SetMobility(EComponentMobility::Movable);
        shot->SetAbsolute(true,true,true);
        shot->bCaptureEveryFrame=false;shot->bCaptureOnMovement=false;
        shot->bAlwaysPersistRenderingState=false;
        shot->TextureTarget=rt;
        shot->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDR;
        shot->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
        shot->ShowFlags.SetAtmosphere(false);shot->ShowFlags.SetFog(false);
        shot->ShowFlags.SetDynamicShadows(false);shot->ShowFlags.SetPostProcessing(false);
        shot->ShowFlags.SetScreenSpaceReflections(false);
        shot->MaxViewDistanceOverride=600.f;
        shot->RegisterComponent();
        V.InsertView=shot;
    }
    auto* view=V.InsertView;
    view->ClearShowOnlyComponents();view->ShowOnlyComponent(What);
    view->SetWorldLocationAndRotation(Eye,(At-Eye).Rotation());
    view->FOVAngle=55.f;
    view->CaptureSceneDeferred();
    ++Pass;
#if !UE_BUILD_SHIPPING
    if(Pass==3)UE_LOG(LogTemp,Display,TEXT("INSERT_VIEW prepared %s %.3f"),*What->GetName(),V.T);
#endif
}
}

// The glass is an exit pupil for the same objective ray as the zoomed view.
// Update only while the physical eyepiece passes the eye. Once the player
// looks through the tube the main camera takes over at full resolution.
namespace Voyage {
inline FVector Objective(){return Origin+FVector(1394.,12.,149.27);}
inline float Field(const Passage& V){
    return FMath::RadiansToDegrees(FMath::Atan2(2960.f,V.Coastline.Distance-1790.f));
}
inline float ZoomFov(const Passage& V,float reveal){
    return (2.536f-.462f*reveal)*Field(V)*FMath::Pow(.57f,V.Focus);
}
inline void UpdatePupil(AActor* Owner,Passage& V,bool onDeck){
    if(!V.EyeGlass)return;
    const bool active=onDeck&&V.Coastline.Active&&V.Coastline.Ready&&V.Exam==Spyglass;
    if(!active){
        if(V.InLens){
            V.InLens=false;
            V.EyeGlass->SetVectorParameterValue(TEXT("Picture"),FLinearColor::Black);
        }
        return;
    }
    if(V.AtOcular&&(!V.Dropping||V.Fade>.79f))return;
    if(!V.GlassCapture){
        auto* rt=NewObject<UTextureRenderTarget2D>(Owner);
        rt->ClearColor=FLinearColor::Black;
        rt->RenderTargetFormat=RTF_RGBA16f;rt->bAutoGenerateMips=false;
        rt->InitAutoFormat(640,640);
        rt->UpdateResourceImmediate(true);
        auto* capture=NewObject<USceneCaptureComponent2D>(Owner);
        capture->SetMobility(EComponentMobility::Movable);
        capture->SetAbsolute(true,true,true);
        capture->bCaptureEveryFrame=false;capture->bCaptureOnMovement=false;
        capture->bAlwaysPersistRenderingState=false;
        capture->TextureTarget=rt;
        capture->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDR;
        capture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
        capture->ShowFlags.SetAtmosphere(false);capture->ShowFlags.SetFog(false);
        capture->ShowFlags.SetVolumetricFog(false);capture->ShowFlags.SetMotionBlur(false);
        capture->ShowFlags.SetTemporalAA(false);capture->ShowFlags.SetBloom(false);
        capture->ShowFlags.SetDynamicShadows(false);capture->ShowFlags.SetScreenSpaceReflections(false);
        capture->ShowFlags.SetDepthOfField(false);capture->ShowFlags.SetPostProcessing(false);
        for(auto* body:V.Coastline.Mesh)if(body)capture->ShowOnlyComponent(body);
        capture->RegisterComponent();
        V.GlassCapture=capture;
        V.EyeGlass->SetTextureParameterValue(TEXT("Pupil"),rt);
    }
    auto* capture=V.GlassCapture;
    if(!V.InLens){
        V.InLens=true;
        V.EyeGlass->SetVectorParameterValue(TEXT("Picture"),FLinearColor(1.f,0.f,0.f,1.f));
        UE_LOG(LogTemp,Display,TEXT("OPTICAL objective live at %.1f m"),.01f*V.Coastline.Distance);
    }
    const auto lens=Objective();
    capture->SetWorldLocationAndRotation(lens,(V.Coastline.Bear()-lens).Rotation());
    // Equate the width of one pixel in both pinhole projections at the cut.
    // 47.8 mm of clear glass, .992 UV span. Glass curvature and the
    // camera-vector term in M_Ocular affect the derivative near the axis.
    const float sight=1274.32f-PacketHull::LookScope.eye.x;
    const float radius=2.39f/sight;
    const float width=radius/FMath::Tan(FMath::DegreesToRadians(PacketHull::LookScope.fov*.5f));
    // The useful cone is the middle two-thirds of the curved lens.
    // Fit the window rails across it as well as the paraxial centre.
    const float scale=.986f*width/(.992f*(.988f-.35f*radius));
    capture->FOVAngle=2.f*FMath::RadiansToDegrees(FMath::Atan(
        scale*FMath::Tan(FMath::DegreesToRadians(.5f*ZoomFov(V,0.f)))));
    capture->CaptureSceneDeferred();
}
}
