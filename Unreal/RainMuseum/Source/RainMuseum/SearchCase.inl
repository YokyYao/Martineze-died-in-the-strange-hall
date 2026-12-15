// The caddy is part of SM_Caretaker. Its loose contents and the player's
// fingertips use the same hinge-space coordinates as the modelled box.
void ARainPlayer::SearchCase(FVector& Eye,FRotator& Look,float& Field){
    const auto& D=*Play;const auto& S=D.Room;
    const bool scene=!S.survey&&!S.notes&&!D.bAerial;
    const bool live=S.target==RainWalk::Walk::Caddy&&scene;
    const bool prior=live?S.searchAgain:S.collectedLetter;
    const float t=live?S.approach:0.f;
    const float pocket=S.putAway();
    const float reach=live?1.f-S.standUp():0.f;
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
    // The page and wrist share this path. Clear the wooden lip first,
    // slide into the lap, and keep both below frame during the rise.
    if(found)letter+=FVector(-.92,-5.47,1.74)*slide+FVector(-6.6,-39.4,5.3)*pocket+
        FVector(-1.2,0,4.65)*FMath::Sin(PI*pocket);
    Post->SetVisibility(scene);
    Pencil->SetVisibility(scene);
    Letter->SetVisibility(scene&&!prior&&pocket<1.f);
    if(!scene)return;
    Post->SetWorldLocationAndRotation(at(bundle),tied);
    const float roll=prior?1.f:f(.619f,.796f),drop=prior?1.f:f(.783f,.905f);
    float settle=prior?0.f:.66f*FMath::Sin(PI*f(.905f,.953f));
    Pencil->SetWorldLocationAndRotation(at(FVector(-10.2-.82*roll,-1.96+5.66*roll,
        26.23+.43*FMath::Sin(PI*roll)-7.94*drop+settle)),base*FRotator(.23,-17.51f+19.4f*roll,577.f*roll).Quaternion());
    const FQuat letterTilt=base*FRotator(-.4+slide*1.1+4.1*pocket,-3.-slide*5.,slide*7.4).Quaternion();
    Letter->SetWorldLocationAndRotation(at(letter),letterTilt);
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
    // Keep one uninterrupted wrist trajectory from the knot to the exposed
    // edge. Let the index open while the pencil rolls into the bottom.
    const float begin=f(.202f,.399f);
    const float change=prior?0.f:f(.625f,.835f);
    const float release=prior?f(.632f,.827f):0.f;
    const float charge=begin*(1.f-release);
    if(charge<.001f||pocket>=1.f)return;
    const float open=1.f-f(.338f,.405f)+f(.592f,.703f)-(prior?0.f:f(.766f,.848f));
    const FVector knot=at(bundle)+tied.RotateVector(FVector(-3.50,.07,2.47));
    const FVector tip=at(letter)+letterTilt.RotateVector(FVector(-6.21,-6.51,1.43));
    const FVector CarryPoint=FMath::Lerp(knot,tip,change)+base.RotateVector(FVector(-1.83,0,8.94))*FMath::Sin(change*PI);
    const FQuat item=FQuat::Slerp(tied,letterTilt,change);
    const FVector depth=item.GetRightVector();
    const FVector normal=item.GetUpVector();
    const FVector right=-item.GetForwardVector();
    const FQuat curl=FRotationMatrix::MakeFromXZ(-normal-right*(.184+.085*change),depth).ToQuat();
    const FQuat view=Look.Quaternion();
    const FQuat rest=FRotationMatrix::MakeFromXZ(view.GetForwardVector()-.41*view.GetRightVector(),depth).ToQuat();
    const FQuat facing=FQuat::Slerp(rest,curl,Archive::FHandwork::Ease(charge,0.f,.784f)).GetNormalized();
    const FVector start=Eye+view.GetForwardVector()*12.+view.GetRightVector()*23.1-view.GetUpVector()*21.;
    const FVector via=FMath::Lerp(start,CarryPoint,.56)+base.RotateVector(FVector(-7.4,-2.4,11.2));
    const FVector contact=Archive::FHandwork::Arc(start,via,CarryPoint,charge);
    const FVector elbow=at(FVector(-36.7,-67.8,42.7-9.6*pocket));
    Archive::FHandwork::Pinch(RightGlove.Get(),RightSleeve.Get(),contact,facing,elbow,.058f+.777f*open,.946f);
}
