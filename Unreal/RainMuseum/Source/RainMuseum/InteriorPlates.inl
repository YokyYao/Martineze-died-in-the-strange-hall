// Matched before/after views. Use the gameplay lens, lighting and projection, including the HUD.
// Deliberately off by default. Ran inside the isolated validation passage only.
if(FParse::Param(FCommandLine::Get(),TEXT("RainInteriors"))){
    if(n<13)return;
    struct Angle{const TCHAR* Name;int Stage;float X,Y,Aim,Pitch;int Visit=-1;};
    constexpr Angle frames[]={
        {TEXT("salon"),1,-315,-2,154,-4},
        {TEXT("ask"),1,-315,-2,154,-4,0},
        {TEXT("table"),1,-359,19,126,-27},
        {TEXT("paper"),1,-250,-15,-73,-33},
        {TEXT("leave"),1,-495,-52,10,-8},
        {TEXT("hatch"),1,-480,7,-177,-14},
        {TEXT("cases"),1,-798,-8,131,-21},
        {TEXT("bridge"),1,675,5,-9,-10},
        {TEXT("chart"),1,779,43,43,-28},
        {TEXT("helm"),1,729,-17,4,-14},
        {TEXT("main"),3,0,6.15,0,.096},
        {TEXT("lobby"),3,0,3.024,-.09,-.055},
        {TEXT("towards"),3,0,-2.735,2.84,.032},
        {TEXT("passage"),3,1.56,-5.02,-1.49,-.025},
        {TEXT("right"),3,-3.414,-4.87,1.662,-.073},
        {TEXT("leaf"),3,-4.988,-5.48,3.1416,-.181,13},
        {TEXT("wall"),3,-4.98,-5.27,-.12,-.18},
        {TEXT("visitor"),3,-5.11,-.184,3.,-.045},
        {TEXT("survey"),3,-10.28,-2.74,3.067,-.127},
        {TEXT("letters"),3,-4.721,-2.75,3.042,-.127},
        {TEXT("meridian"),3,4.695,-2.74,3.222,-.127},
        {TEXT("lamp"),3,10.36,-2.74,3.104,-.127},
        {TEXT("maps"),3,-9.486,1.214,-2.25,-.367},
        {TEXT("chaise"),3,9.31,1.04,2.573,-.32},
        {TEXT("written"),3,-4.93,1.332,2.52,-.351},
        {TEXT("nautical"),3,5.125,1.37,2.437,-.292},
        {TEXT("guard"),3,-.726,.274,-2.54,.064},
        {TEXT("nightfall"),5,-3.36,5.32,-1.43,-.052},
        {TEXT("casement"),5,-5,5.425,0,.032,14},
        {TEXT("dawn"),7,-5,5.425,0,.032,14},
    };
    const int group=(n-13)/18,step=(n-13)%18;
    if(group>=int(UE_ARRAY_COUNT(frames))){
        if(!FScreenshotRequest::IsScreenshotRequested())FPlatformMisc::RequestExit(false);
        return;
    }
    auto& a=frames[group];
    if(step==0){
        if(int(V.State)!=a.Stage)ChangePassage(a.Stage);
        C.Black=0;
        if(a.Stage==1){
            travel(a.X,a.Y,a.Aim,a.Pitch);
            if(a.Visit==0) {PatrolAction(Voyage::Woman);V.Fade=.94f;}
            if(a.X< -655){V.Door=1;V.Items|=1<<Voyage::Hatch;}
        }else{
            foot(a.X,a.Y,a.Aim,a.Pitch);
            if(a.Stage==3){
                bool hall=group>10;
                for(int d=0;d<5;d++){
                    bool open=hall&&(d==0||(group>=17&&group<26));
                    S.door[d].t=open?1:0;S.door[d].opening=open;
                }
            }else{
                V.Windows=16;
                if(a.Visit==14){PatrolAction(1);V.Fade=.96f;}
            }
        }
    }
    if(step==17)pic(a.Name);
    return;
}
