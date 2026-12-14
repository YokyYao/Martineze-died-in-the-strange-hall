// Standalone capture rig for the release edit. Coordinates and frame counts are in master time.
// Use the same walk collisions, object pick-up and door code as the player; only the travelling
// shot through the corridor rides a rail. This file isn't in shipping builds.
namespace Archive {
    constexpr int32 Cuts[]={765,1012,1095,1155,1220};
    constexpr int Warm=66;
    void PrepareTake(FRainRuntime& R){
        auto& S=R.Room; S=RainWalk::Walk();
        R.bAerial=false;R.bClean=true;R.Clock=17.f+R.Shot*4.15f;
        S.pitch=.054f;
        if(R.Shot>0){
            S.door[0].t=1;S.door[0].opening=true;
            S.door[2].t=1;S.door[2].opening=true;
            S.seen=3;
        }
        switch(R.Shot){
        case 1:
            S.x=10.925f;S.yaw=-1.54;S.z=-5.19f;S.pitch=-.123f;
            break;
        case 2:
            S.x=-4.752;S.z=-3.19;S.yaw=3.19f;S.pitch=-.37f;
            break;
        case 3:
            S.x=-4.907f;S.z=-4.605f;S.yaw=.243f;S.pitch=-.211f;S.seen=7;
            break;
        }
    }
    void Operate(FRainRuntime& R){
        if(R.Frames==-Warm)PrepareTake(R);
        auto& S=R.Room;
        int n=R.Frames;
        float t=FMath::Max(n,0)/30.f;
        auto f=[&](float a,float b){return RainWalk::fade((t-a)/(b-a));};
        if(n<0)return;
        switch(R.Shot){
        case 0:
            S.w=(n<37||n>=62);
            S.pitch=.054f+.086f*f(-.27f,1.43f)-.151f*f(1.36f,3.667f)+.076f*f(3.65f,5.12f)-.132f*f(5.34f,7.14f);
            S.yaw=-.104f*f(-.1f,1.44f)+.153f*f(1.7f,3.1f)+.145f*f(3.4f,4.58f)-.229f*f(4.64f,5.93f)-1.537f*f(6.19f,7.47f);
            if(n>=28&&n<94){
                // Follow the weight of the door, then rejoin the travelling shot.
                S.pitch=.061f+(S.pitch-.061f)*f(2.16f,3.12f);
                S.yaw*=f(2.16f,3.12f);
            }
            if(n==27)S.action();
            break;
        case 2:
            S.pitch=-.37f-.209f*f(0,.48f);
            if(n==9)S.action();
            break;
        case 3:
            S.w=n<11;
            S.yaw=.343f-.191f*f(-.07f,.469f);
            S.pitch=.015f-.136f*f(0,.477f);
            if(n==11)S.action();
            break;
        }
    }
    void Travel(FRainRuntime& R,FVector& Location,FRotator& Axis,float& Fov){
        if(R.Shot!=1)return;
        // Travel the length of the rear corridor, bank into the open doorway.
        // Each key is a physical camera mark. Cubic interpolation retains speed on both axes.
        auto rail=[](double u){
            const FVector Points[]={
                Site(14.37,1.04,-5.19),Site(11.1,1.28,-5.24), Site(7.75,1.57,-5.33), Site(4.5,1.79,-5.24),
                Site(1.17,1.94,-5.12),Site(-1.86,1.7,-5.21),Site(-4.37,1.42,-5.19),Site(-4.963,1.25,-3.995),
                Site(-5.029,1.56,-1.604),Site(-5.028,2.07,.522),Site(-5.1,2.39,2.65)
            };
            double c=FMath::Clamp(u,0.,7.9998);
            int i=(int)c+1;double v=c+1-i;
            return FMath::CubicInterp(Points[i],(Points[i+1]-Points[i-1])*.5,Points[i+1],(Points[i+2]-Points[i])*.5,v);
        };
        double u=FMath::Max(R.Frames,0)/82.*7.537;
        Location=rail(u);
        Axis=(rail(u+.44)-Location).Rotation();
        Axis.Pitch-=2.33;
        Axis.Roll=-3.85*FMath::Cos(u*.811)+11.18*FMath::Exp(-FMath::Square((u-5.16)*1.508));
        Fov=88.3-6.42*FMath::Sin(.811*u);
    }
    void Capture(FRainRuntime& R){
        if(R.Shot>=4)return;
        int fr=Cuts[R.Shot]+R.Frames;
        const auto& S=R.Room;
        if(R.Frames>=0&&(R.Frames%R.Stride==0||fr==Cuts[R.Shot+1]-1)){
            if(R.ShotDir.IsEmpty())R.ShotDir=FPaths::ProjectSavedDir()/TEXT("Screenshots");
            FString Path=R.ShotDir/FString::Printf(TEXT("%04d.png"),fr);
            FScreenshotRequest::RequestScreenshot(Path,false,false,false);
            if(R.Frames%10==0||fr==Cuts[R.Shot+1]-1)UE_LOG(LogTemp,Display,TEXT("RAIN_RECORD %d xyz %.3f %.3f yaw %.3f action %d reach %.3f"),fr,S.x,S.z,S.yaw,S.target,S.approach);
        }
        if(++R.Frames>=Cuts[R.Shot+1]-Cuts[R.Shot]){
            ++R.Shot;R.Frames=-Warm;
        }
    }
}
