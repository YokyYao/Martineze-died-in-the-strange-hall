// The caddy is part of SM_Caretaker. Its loose contents and the player's
// fingertips use the same hinge-space coordinates as the modelled box.
void ARainPlayer::SearchCase(FVector& Eye,FRotator& Look,float& Field){
    const auto& D=*Play;const auto& S=D.Room;
    const bool scene=!S.survey&&!S.notes&&!D.bAerial;
    const bool live=S.target==RainWalk::Walk::Caddy&&scene;
    const bool prior=live?S.searchAgain:S.collectedLetter;
    const float t=live?S.approach:0.f;
    const float retreat=live&&S.withdrawing?RainWalk::fade(S.back):0.f;
    const float reach=live?1.f-retreat:0.f;
    const FQuat base(FVector::UpVector,-.26);
    const FVector origin(222.4,-337.2,5.1);
    auto at=[&](FVector local){return origin+base.RotateVector(local);};
    auto f=[t](float a,float b){return RainWalk::fade((t-a)/(b-a));};
    float move=prior?1.f-.156f*f(.379,.57)*reach:f(.401,.659);
    if(prior)move+=.156f*f(.609,.815)*reach;
    const float arc=FMath::Sin(PI*move);
    FVector letter(-12.36,-4.42,25.06);
    const FVector bundle(-12.1-5.4*move,-4.5+18.16*move,26.83+6.96*arc-1.58*move);
    FQuat tied=base*FRotator(-1.8f+4.08f*arc,3.7f+2.82f*move,-1.7f-40.6f*move).Quaternion();
    bool found=live&&!prior;
    float slide=found?f(.826f,.991f):0.f;
    if(found)letter+=FVector(-.92,-5.47,1.74)*slide+FVector(-2.,-9.,4.)*retreat;
    Post->SetVisibility(scene);
    Pencil->SetVisibility(scene);
    Letter->SetVisibility(scene&&!prior);
    if(!scene)return;
    Post->SetWorldLocationAndRotation(at(bundle),tied);
    const float roll=prior?1.f:f(.619f,.796f),drop=prior?1.f:f(.783f,.905f);
    float settle=prior?0.f:.66f*FMath::Sin(PI*f(.905f,.953f));
    Pencil->SetWorldLocationAndRotation(at(FVector(-10.2-.82*roll,-1.96+5.66*roll,
        26.23+.43*FMath::Sin(PI*roll)-7.94*drop+settle)),base*FRotator(.23,-17.51f+19.4f*roll,577.f*roll).Quaternion());
    Letter->SetWorldLocationAndRotation(at(letter),base*FRotator(-.4+slide*1.1,-3.-slide*5.,slide*7.4).Quaternion());
    if(!live)return;
    const float lower=f(0,.304f)*reach;
    float closer=f(.49f,.86f);
    const FVector eyeLocal(-2.3-6.86*closer,-54.2+11.4*closer,78.6-11.2*closer);
    const FVector focus(-2.38-9.14*closer,-1.25-.68*closer,22.14+3.09*closer);
    const FVector goal=at(eyeLocal);
    FRotator aim=(at(focus)-goal).Rotation();
    aim.Roll=-1.1f+2.51f*closer+.276f*FMath::Sin(t*11.3f);
    Look=FQuat::Slerp(Look.Quaternion(),aim.Quaternion(),lower).Rotator();
    Eye=FMath::Lerp(Eye,goal,lower)+base.RotateVector(FVector(0,-6.1,6.2))*FMath::Sin(PI*lower);
    Field=FMath::Lerp(Field,63.6f-8.1f*closer,lower);
    // Reach, move the tied packet away, release and draw the leaf closer.
    const float touch=f(.229,.402)*(1.f-f(.641,.749));
    const float pull=!prior?f(.736,.852):0.f;
    const float active=FMath::Clamp((touch+pull)*reach,0.f,1.f);
    bool visible=active>.002f;
    RightGlove->SetVisibility(visible);RightSleeve->SetVisibility(visible);
    if(!visible)return;
    auto* skin=Cast<USkeletalMesh>(RightGlove->GetSkinnedAsset());
    if(!skin)return;
    float open=.77f+active*.176f+.048f*FMath::Sin(t*18.92f);
    auto& targets=skin->GetMorphTargets();
    RightGlove->ActiveMorphTargets.Reset();
    for(int i=0;i<targets.Num();i++){
        float value=targets[i]->GetName().EndsWith(TEXT("Uncurl"))?2.f-2.f*open:2.f*open-1.f;
        RightGlove->MorphTargetWeights[i]=value;
        RightGlove->ActiveMorphTargets.Add(targets[i],i);
    }
    const float scale=.887f;
    const FVector start=at(FVector(-28.8,-32.1,21.3));
    FQuat carry=base*FRotator(-21.7,51.6,21.2).Quaternion();
    FQuat grip=base*FRotator(-20.0,73.,6.).Quaternion();
    FQuat hand=FQuat::Slerp(carry,grip,active).GetNormalized();
    const FVector tip(8.16,-.82,-2.2);
    FVector contact=pull>touch?at(letter+FVector(-6.12,-3.48,.725)):
        at(bundle)+tied.RotateVector(FVector(-4.3,.17,2.048));
    FVector target=contact-grip.RotateVector(tip*scale);
    FVector palm=FMath::Lerp(start,target,active)+base.RotateVector(FVector(-2.41,0,11.71))*FMath::Sin(active*PI);
    RightGlove->SetWorldTransform(FTransform(hand,palm,FVector(scale)));
    RightGlove->MarkRefreshTransformDirty();
    FVector wrist=palm+hand.RotateVector(FVector(-9.83,1.14,1.22)*scale);
    FVector elbow=at(FVector(-35.7,-57.8,26.4));
    auto sleeve=FRotationMatrix::MakeFromYZ((elbow-wrist).GetSafeNormal(),hand.GetUpVector()).ToQuat();
    RightSleeve->SetWorldTransform(FTransform(sleeve,wrist,FVector(scale,1.11,scale)));
}
