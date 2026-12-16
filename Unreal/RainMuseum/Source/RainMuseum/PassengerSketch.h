#pragma once
// Only included by RainWitness.cpp. The deck, the window ledge and the
// paper are stationary in packet coordinates. Both contact constraints
// are evaluated against the artist's actual, imported shoulder pivots.
namespace PassengerArt {
struct FStrokePoint {
    double Time,U,V,Lift;
};
// Centimetres on the upper leaf in salon_goods.py. The two irregular edges
// of the jetty and the row of hatch marks exist in the physical prop.
// Lift the point between runs instead of drawing the return path.
inline constexpr FStrokePoint Trail[]={
    {0., -2.4,-5.8,0.},{.35,-1.3,-3.7,0.},{.57,-1.7,-2.3,0.},
    {.894,.3,-1.2,0.},{1.113,-.1,-.2,0.},{1.23,-.12,-.28,.921},
    {1.607,.66,-.09,1.56},{1.817,.6,-.2,0.},{2.014,1.,-1.2,0.},
    {2.367,-1.,-2.3,0.},{2.543,-.6,-3.7,0.},{2.966,-1.7,-5.8,0.},
    {3.107,-1.942,-5.37,.793},{3.516,-1.66,-5.19,.268},
    {3.618,-1.6,-5.3,0.},{3.789,-1.2,-5.241,0.},{3.943,-1.38,-4.927,.19},
    {4.021,-1.279,-4.738,0.},{4.139,-.879,-4.679,0.},{4.246,-1.131,-4.37,.223},
    {4.339,-1.073,-4.175,0.},{4.471,-.673,-4.116,0.},{4.669,-.917,-3.659,.171},
    {4.874,-.979,-3.331,0.},{5.004,-.579,-3.272,0.},{5.211,-.71,-2.76,.873},
    {5.463,-.46,-2.432,1.271},{6.012,-.53,-2.36,1.23},
    {6.455,-2.26,-5.58,.748},{6.708,-2.4,-5.8,0.}
};
inline double Curve(double a,double b,double v){
    const double k=FMath::Clamp((v-a)/(b-a),0.,1.);
    return k*k*(3.-2.*k);
}
inline FVector PagePoint(double age){
    constexpr int32 last=UE_ARRAY_COUNT(Trail)-1;
    const double t=FMath::Fmod(age,Trail[last].Time);
    int32 i=1;
    while(i<last&&Trail[i].Time<t)++i;
    const auto& a=Trail[i-1];
    const auto& b=Trail[i];
    const double k=Curve(a.Time,b.Time,t);
    const double u=FMath::Lerp(a.U,b.U,k);
    const double v=FMath::Lerp(a.V,b.V,k);
    const double up=FMath::Lerp(a.Lift,b.Lift,k);
    // Reproduce the local page curl. The graphite tip rides the top stroke
    // even if the skiver, packet and waves move together in world space.
    const double st=.5+u/19.4;
    const double row=.5+v/25.8;
    const double relief=.038*FMath::Cos(3.77*row)*FMath::Sin(5.43*st)+
        .013*FMath::Sin(12.*st+6.*row)+.13*FMath::Pow(1.-st,26.)+
        .264*FMath::Pow(st,14.)*FMath::Pow(row,8.)+
        .1747*FMath::Pow(st,13.)*FMath::Pow(1.-row,11.);
    const double c=FMath::Cos(.067),s=FMath::Sin(.067);
    // Foot mark (-427,74,0). Book centre (-416.9,139.1,80.06).
    return FVector(10.1-c*u-s*v,65.1-s*u+c*v,80.0799+relief+up);
}
inline FQuat Axis(const FVector& axis,double degrees){
    return FQuat(axis,FMath::DegreesToRadians(degrees));
}
inline FQuat Turn(double angle){return Axis(FVector::UpVector,angle);}
inline FQuat Lean(double angle){return Axis(FVector::ForwardVector,angle);}
inline FQuat Cant(double angle){return Axis(FVector::RightVector,angle);}

inline void Reach(const FVector& shoulder,const FVector& aim,const FVector& cuffPoint,
                  double upperLength,const FVector& pole,double twist,double sleeveBias,
                  double upperRoll,FQuat& upper,FQuat& fore){
    const FVector path=aim-shoulder;
    const double range=FMath::Max(path.Size(),.001);
    const FVector normal=path/range;
    const FVector support=(pole-normal*FVector::DotProduct(normal,pole)).GetSafeNormal();
    const double lowerLength=cuffPoint.Size();
    const double along=FMath::Clamp((upperLength*upperLength-lowerLength*lowerLength+range*range)/(2.*range),
                                   -upperLength,upperLength);
    const FVector first=normal*along+support*FMath::Sqrt(FMath::Max(0.,upperLength*upperLength-along*along));
    const FVector axis=(path-first).GetSafeNormal();
    const FVector down(0.,0.,-1.);
    fore=(Axis(axis,twist)*FQuat::FindBetweenNormals(cuffPoint.GetSafeNormal(),axis)).GetNormalized();
    const FVector main=first.GetSafeNormal();
    const FQuat hanging=FQuat::FindBetweenNormals(down,main)*Turn(upperRoll);
    const FQuat turned=FQuat::FindBetweenNormals(fore.RotateVector(down),main)*fore;
    upper=FQuat::Slerp(hanging,turned,sleeveBias).GetNormalized();
}
}

void ARainWitness::Sketch(float dt,const FVector& Feet,const FVector& Eye,bool bDialogue,
                          FRainArticulation Mouth,float Clock,int32 Line,float LineTime,bool Opening,float UntilQuestion){
    using namespace PassengerArt;
    if(!Ready()||Reference.Num()!=Body->BoneSpaceTransforms.Num()||Joint.Num()!=15)return;
    if(!DrawingPencil){
        auto* prop=NewObject<UStaticMeshComponent>(this);
        prop->SetupAttachment(Body);
        prop->SetAbsolute(true,true,true);prop->SetMobility(EComponentMobility::Movable);
        prop->SetCollisionEnabled(ECollisionEnabled::NoCollision);prop->SetGenerateOverlapEvents(false);
        prop->SetCanEverAffectNavigation(false);
        prop->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Archive/Meshes/SM_BlueStub.SM_BlueStub")));
        prop->SetWorldScale3D(FVector(1.11,.755,.755));
        prop->RegisterComponent();DrawingPencil=prop;
    }
    if(FVector::Dist2D(Feet,Eye)<375.f||Opening||bDialogue)KeepCostumeSharp();
    LastStep=-1;
    const float step=FMath::Clamp(dt,0.f,.12f);
    const bool reset=SketchClock<0.f||Clock<SketchClock-.042f;
    SketchClock=Clock;
    const bool lineDrawing=Line==16||Line==17;
    auto peak=[&](float c,float w){return Guest::pulse(LineTime,c,w);};
    // She looks at the bent line as she blames the wave, then glances at the bookmark
    // on "ruler". A short eye movement, not a replay of her first turn.
    const float glanceAtPage=Line==16?.88f*peak(1.345f,.51f):
        Line==17?.66f*peak(.81f,.426f):Line==20?.52f*peak(2.61f,.571f):0.f;
    const double distance=FVector::Dist2D(Feet,Eye);
    const double nearby=Curve(152.,93.,distance);
    if(Opening){
        // Start during "Tower?". The tip leaves the surface before the turn.
        SketchTime=FMath::Min(.641f,LineTime);
        SketchLook=float(Curve(.388,1.371,LineTime));
        SketchTurn=float(Curve(.571,1.789,LineTime));
    }else{
        if(reset){SketchLook=0;SketchTurn=0;SketchTime=0;}
        const float attend=bDialogue?1.f:0.f;
        SketchLook=FMath::FInterpConstantTo(SketchLook,attend,step,bDialogue?1.36f:1.09f);
        SketchTurn=FMath::FInterpConstantTo(SketchTurn,attend,step,bDialogue?1.06f:.906f);
        if(UntilQuestion>=0.f){
            // End on the same physical pencil contact at both focal lengths.
            // Accumulating dt here would depend on how long she was culled
            // while the exterior was on screen, and jump on the close shot.
            constexpr double cycle=Trail[UE_ARRAY_COUNT(Trail)-1].Time;
            SketchTime=float(FMath::Fmod(cycle*4.-UntilQuestion,cycle));
        }else if(SketchTurn<.025f&&!bDialogue)SketchTime+=step*(1.f+.064f*FMath::Sin(1.317f*Clock));
    }
    const double listen=Opening?double(SketchLook):Curve(.0,1.,SketchLook);
    const double turn=Opening?double(SketchTurn):Curve(.0,1.,SketchTurn);
    const double breath=.823*FMath::Sin(1.614*Clock)+.177*FMath::Sin(2.881*Clock);
    const double sway=FMath::Sin(1.061*Clock+.47);
    const double board=1.-turn;
    const double leaf=glanceAtPage*turn;
    const double answer=Line==16?peak(.65f,.392f):Line==17?peak(1.82f,.434f):0.;
    // Keep both soles on their marks. The waist absorbs the first part of
    // the turn, then the shoulders lift and open towards the listener.
    const FVector floorLift(0.,0.,.81);
    const double chestYaw=-16.9-54.1*turn+.64*breath+2.0*leaf;
    const double chestPitch=-34.8+29.1*turn-.488*breath-1.92*leaf;
    FQuat pose[15];
    for(auto& jointPose:pose)jointPose=FQuat::Identity;
    pose[0]=Turn(-22.-16.3*turn)*Lean(-12.2+7.7*turn);
    pose[1]=Turn(chestYaw)*Cant(-1.46+.88*turn+.149*breath)*Lean(chestPitch);
    for(int32 k:{4,5,7,10,11,13})pose[k]=Turn(-22.);
    pose[6]=Turn(-28.);
    pose[12]=Turn(-15.);
    // The graphite travels in an arc before the wrist returns to her side.
    const double release=Curve(.0,.12,FMath::Max(listen,turn));
    const FVector nib=FMath::Lerp(PagePoint(SketchTime),
        FVector(40.9+.61*sway-3.9*leaf,-3.75-.61*breath+4.13*leaf,99.4+.52*breath+2.32*answer),turn)
        -floorLift+FVector(1.82*FMath::Sin(UE_DOUBLE_PI*turn),.0,3.7*release*board);
    auto ref=[&](int32 i){return Reference[Joint[i]].GetLocation();};
    const FVector belt=ref(0);
    const FVector torso=belt+pose[0].RotateVector(ref(1)-belt);
    auto shoulder=[&](int32 i){return torso+pose[1].RotateVector(ref(i)-ref(1));};
    // The Smart Mesh bind has the writing glove on the +X sleeve and no
    // separate wrist bone. Calibrating in elbow space keeps tip and fingers
    // on the same rigid grip through the complete stroke and lift.
    const FVector tipBind(18.3171,-2.1543,67.032);
    const FVector axisBind=FVector(.3991,.5499,.7337).GetSafeNormal();
    Reach(shoulder(2),nib,tipBind-ref(3),(ref(2)-ref(3)).Size(),
          FVector(.81-1.36*turn,-.43+.106*turn,-1.),-54.55+42.1*turn-.33*breath,
          .354,-27.-34.*turn,pose[2],pose[3]);
    // Unload the support hand and clear the edge of the table. Never pull a
    // planted wrist behind the rotating shoulder or through the invitation.
    const double withdraw=Curve(.016,.97,turn);
    const FVector brace=FMath::Lerp(FVector(-36.,41.46,78.946),
        FVector(15.8+.3*breath,35.6+.34*sway,81.7+.33*breath),withdraw)-
        floorLift+FVector(0.,-3.64*FMath::Sin(UE_DOUBLE_PI*withdraw),7.63*release*(1.-withdraw));
    Reach(shoulder(8),brace,FVector(-21.3,.40,65.30)-ref(9),(ref(8)-ref(9)).Size(),
          FVector(-.387-.24*turn,-.868+1.276*turn,-.47-.553*turn),68.-45.*turn,.473,-4.1-61.*turn,pose[8],pose[9]);

    const bool voicing=Opening||Line==16||Line==17||Line==19||Line==20||Line==22||Line==23;
    const double nod=voicing?1.61*peak(.48f,.199f)-1.03*peak(1.56f,.257f)+.29*sway:0.;
    const double glance=(1.-listen)*(.66*(nib.X-11.9)+1.06*sway);
    // Bound the *relative* angles throughout the movement. In particular the
    // face cannot turn all the way back while her lapels still face the desk.
    const double lead=FMath::Clamp(listen-turn,-.26,.26);
    // The imported head points roughly along +Y. The geometric centres of
    // the two pupils are (-1.147,13.305,161.85) and (5.05,12.941,161.75) cm.
    // The actual optical axis is 3.36 degrees off the nominal rest direction.
    // Solve from the eye line, not the origin between her boots.
    const FVector orbit(1.952,13.123,161.80);
    const FVector neck=Feet+floorLift+torso+pose[1].RotateVector(ref(14)-ref(1));
    const double roll=-2.+1.57*listen-2.3*answer+.761*breath;
    const double face=Curve(.035,.994,listen);
    double angle=chestYaw+10.9-36.*listen, pitch=chestPitch-14.+18.6*listen;
    for(int j=0;j<2;++j){
        const FQuat q=Turn(angle)*Cant(roll)*Lean(pitch);
        const FRotator ray=(Eye-neck-q.RotateVector(orbit-ref(14))).Rotation();
        const double toward=FMath::UnwindDegrees(ray.Yaw-86.64-chestYaw);
        const double faceDelta=FMath::Clamp(toward+1.23-.45*breath,-32.,32.);
        const double headUp=FMath::Clamp(ray.Pitch+1.45-chestPitch,-12.,12.5);
        angle=chestYaw+FMath::Clamp(FMath::Lerp(10.9+glance,faceDelta,face)-19.*lead+12.4*leaf,-33.,32.);
        pitch=chestPitch+FMath::Clamp(FMath::Lerp(-14.,headUp,face)+10.4*lead+.441*breath-nod
                                -17.*leaf+.443*board*(nib.Y-61.7),-18.,13.);
    }
    pose[14]=Turn(angle)*Cant(roll)*Lean(pitch);
    SetActorLocationAndRotation(Feet+floorLift,FRotator::ZeroRotator);
    const auto& sk=Body->GetSkinnedAsset()->GetRefSkeleton();
    TArray<FTransform,TInlineAllocator<20>> current;
    TArray<FQuat,TInlineAllocator<20>> axes;
    for(int32 j=0;j<Reference.Num();++j){
        const int32 id=Joint.IndexOfByKey(j);
        const int32 parent=sk.GetParentIndex(j);
        const FQuat adj=id<0?FQuat::Identity:pose[id].GetNormalized();
        FTransform dst=Reference[j];
        if(parent>=0){
            const FVector rel=dst.GetLocation()-Reference[parent].GetLocation();
            dst.SetLocation(current[parent].GetLocation()+axes[parent].RotateVector(rel));
        }
        dst.SetRotation((adj*dst.GetRotation()).GetNormalized());
        axes.Add(adj);current.Add(dst);
        Body->BoneSpaceTransforms[j]=parent<0?dst:dst.GetRelativeTransform(current[parent]);
        Body->BoneSpaceTransforms[j].NormalizeRotation();
    }
    const FVector barrel=pose[3].RotateVector(axisBind);
    const FVector point=current[Joint[3]].GetLocation()+pose[3].RotateVector(tipBind-ref(3));
    DrawingPencil->SetWorldLocationAndRotation(Feet+floorLift+point+barrel*(6.4*1.11),(-barrel).Rotation());
    if(!DrawingPencil->IsVisible())DrawingPencil->SetVisibility(true);

    // Keep the existing Tripo expression library and measured dialogue keys.
    const float attention=float(listen);
    const float down=1.f-attention;
    const float focusLead=FMath::Clamp((SketchLook-SketchTurn)*4.f,-1.f,1.f);
    const FVector eyeMid=neck+pose[14].RotateVector(orbit-ref(14));
    const FVector localAim=pose[14].UnrotateVector(Eye-eyeMid).GetSafeNormal();
    // The small residual is carried by the pupils. They arrive slightly
    // ahead of the shoulders and counter-rotate as her head settles.
    const double yawMiss=FMath::RadiansToDegrees(FMath::Atan2(localAim.X,localAim.Y))-3.36;
    const float iris=float(Curve(.37,.94,listen));
    const float side=FMath::Lerp(float(glance)*.34f+focusLead*2.62f,
                    FMath::Clamp(float(.52*yawMiss),-4.27f,4.27f),iris)
                    +.153f*FMath::Sin(4.61f*Clock)-glanceAtPage*1.76f;
    const float dip=FMath::Lerp(2.682f,FMath::Clamp(-.528f*float(localAim.Rotation().Pitch+1.89),-2.1f,2.52f),iris)
                   +2.12f*glanceAtPage+float(nearby)*.095f;
    FocusX=FMath::FInterpTo(FocusX,side,step,19.f);
    FocusY=FMath::FInterpTo(FocusY,dip,step,18.f);
    if(Eyes)Eyes->SetVectorParameterValue(TEXT("Follow"),FLinearColor(FocusX,FocusY,.192f+.42f*down));
    auto blink=[](float v,float c){
        return float(Curve(c-.081,c-.018,v)*Curve(c+.119,c+.012,v));
    };
    float lids=FMath::Max(blink(FMath::Fmod(Clock,4.16f),1.792f),blink(FMath::Fmod(Clock,6.34f),4.473f));
    if(Opening)lids=FMath::Max(lids,blink(LineTime,.839f));
    if(bDialogue&&lineDrawing)lids=FMath::Max(lids,blink(LineTime,Line==16?1.61f:1.603f));
    Feeling.step(Opening?23:lineDrawing?56:voicing?54:-3,LineTime,Clock,step,voicing||bDialogue,.27f*down,attention);
    VoiceLevel=Mouth.Jaw;
    Overlap=FMath::FInterpTo(Overlap,.034f*FMath::Sin(Clock*2.86f)+focusLead*.141f,step,6.f);
    const bool authored=WritingGrip!=INDEX_NONE;
    Express(Mouth,lids,.143f+.134f*down,.113f+.239f*attention+.133f*float(answer),authored?0.f:.5374f,.21f,0,0.f,0.f);
    if(authored){
        const auto& shapes=CastChecked<USkeletalMesh>(Body->GetSkinnedAsset())->GetMorphTargets();
        Body->MorphTargetWeights[WritingGrip]=1.f;
        Body->ActiveMorphTargets.Add(shapes[WritingGrip],WritingGrip);
    }
    Body->MarkRefreshTransformDirty();
}
