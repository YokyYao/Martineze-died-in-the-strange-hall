#pragma once
#include "PacketLayout.h"
#include "WatchMovement.h"
#include "Companion.h"
#include "PacketLines.inl"
#include "PacketBeats.inl"
#include "Offer.h"
#include "CrossingRide.h"
#include "FirstVisit.h"
#include "SeaApproach.h"
#include "Swell.h"
#include "RailGuest.h"
#include "HelmHand.h"

namespace Voyage {
inline float RunTo(int last){
    float t=0.f;
    for(int i=0;i<last;i++)t+=Lines[i].Duration+.31f;
    return t;
}
inline float RailCut(){return Beats::Camera[0]*Lines[6].Duration;}
inline float LoungeCut(){return Beats::Camera[1]*Lines[6].Duration;}
enum class Stage:uint8 { Inlet, Sail, Land, Tour, Storm, Patrol, Light, Find, Inquiry };
enum Bookmark:int32 { AtSea=1,OnIsland=2,AtDawn=3 };
enum Target:int { Woman,Man,Helm,Invitation,Gazette,Hatch,Case,Map,Spyglass,Wheel,Leave };
enum Part:int { Hull,Cabin,Rails,Glass,Port,Door,Steer,ScopeMesh,Trunk,News,LetterMesh,Plot,Sea,Sky,Stacks,
                 Temperance,Skipper,Cap,Host,Hat,Walkway,Pass,Tower,Chest,Silk,Rim,PacketExterior,Octagon,Joinery,Burgee,Soot,Breakers,Drops,PorchDoors,SeaRocks,ReadingRoom,Cupola,DeskThings,LegacyBook,Roster,PriorCabin,PriorLens,PriorLid,EmptyLectern,OuterLeaf,InnerLeaf,Ocular,Count };
inline FVector P(PacketHull::Point p){return FVector(p.x,p.y,p.z);}
struct Record {
    bool Saved=false;
    uint8 Beat=0;
    int32 Items=0,Spoken=0,Doors=0,Windows=0;
    float X=0,Y=0,Yaw=0,Pitch=0,Time=0;
    void data(FArchive& A){
        A<<Saved<<Beat<<Items<<Spoken<<Doors<<Windows<<X<<Y<<Yaw<<Pitch<<Time;
    }
    bool safe()const{
        return Beat<=8&&FMath::IsFinite(X)&&FMath::IsFinite(Y)&&FMath::IsFinite(Yaw)&&FMath::IsFinite(Pitch)&&
             FMath::Abs(X)<=1700&&FMath::Abs(Y)<=500&&FMath::Abs(Pitch)<91&&FMath::Abs(Yaw)<1000000&&
             Time>=0&&Time<1.e7f&&Items>=0&&Items<65536&&Spoken>=0&&Spoken<512&&Doors>=0&&Doors<32&&Windows>=0&&Windows<128;
    }
};
struct Passage {
    Stage State=Stage::Inquiry;
    UStaticMeshComponent* Mesh[Count]={};
    TArray<UPointLightComponent*> Bulbs;
    TMap<UStaticMeshComponent*,FTransform> Inverted;
    TArray<TWeakObjectPtr<class UExponentialHeightFogComponent>> Haze;
    TWeakObjectPtr<UExponentialHeightFogComponent> SeaAir;
    bool Comparison=false,Sun=false,OnGlass=false,Forced=false;
    FLinearColor OldMoon;
    FRotator MoonAngle;
    float SkyPower=.45f;
    TWeakObjectPtr<USkyLightComponent> Fill;
    USceneCaptureComponent2D* WaterMirror=nullptr;
    USceneCaptureComponent2D* GlassCapture=nullptr;
    UMaterialInstanceDynamic* EyeGlass=nullptr;
    bool InLens=false;
    USceneCaptureComponent2D* InsertView=nullptr;
    int PortraitPrep=0,PaperPrep=0;
    bool WardrobeReady=false;
    bool AheadOfCabin=false,AtOcular=false;
    UMaterialInstanceDynamic* Stream[4]={};
    TArray<UMaterialInstanceDynamic*> FresnelLenses;
    bool ShoreView=false;
    int CloseFrame=0;
    Record Deck,East;
    FCompanion Companion;
    Archive::FOffer Offer;
    Archive::FFirstVisit FirstVisit;
    FCrossingRide Crossing;
    FSeaApproach Coastline;
    int Serial=0;
    float Departure=-1.f,FerryExit=-1.f;
    bool LandingStarted=false,DaySea=false;
    float scopeZoom=0;
    bool islandRide()const{return State==Stage::Land||State==Stage::Storm;}
    bool bright()const{return State==Stage::Land||(State==Stage::Tour&&Departure<.91f);}
    bool alighted()const{return islandRide()&&T>=FCrossingRide::Duration(State==Stage::Storm);}
    bool leaving()const{return State==Stage::Tour&&Departure>=0;}
    bool emerging()const{return State==Stage::Sail&&FerryExit>=0;}
    FRailGuest RailGuest;
    FHelmHand Helmsman,Caller;
    int32 MostRecent=0;
    float InquiryTime=0;
    float X=-315,Y=-2,Yaw=154,Pitch=-4,Step=0,Roll=0,Focus=0;
    int Items=0,Spoken=0,Windows=0;
    int TargetId=-1,Exam=-1,Doing=-1,LineId=-1,Until=0,Start=-1,Selection=0,Panel=-1;
    WatchMovement Movement;
    double Time=0.;
    float T=0,World=0,Read=0,Fade=0,Door=0,Lid=0,WheelAngle=0,Idle=0,Walk=0,Guide=0,Grip=-1,LookX=0,LookZ=0;
    float Track=0,Angle[2]={0,0};
    float FirstAnswer=0.f;
    bool LeftDesk=false;
    void atSketch(){
        X=PacketHull::PassengerStart.position.x;Y=PacketHull::PassengerStart.position.y;
        Yaw=PacketHull::PassengerStart.yaw;Pitch=PacketHull::FirstPitch;
        FirstAnswer=1.f;LeftDesk=false;
    }
    int LastShot=-1,LastScene=-1;
    bool Dropping=false,Holding=false,Closing=false,Log=false;
    TArray<uint8> Keys;
    bool active()const{return State!=Stage::Inquiry;}
    bool film()const{return leaving()||emerging()||State==Stage::Inlet||State==Stage::Land||State==Stage::Storm||State==Stage::Light;}
    bool ship()const{return State<=Stage::Sail;}
    bool patrol()const{return State==Stage::Patrol||State==Stage::Find;}
    bool inverted()const{return State==Stage::Patrol||State==Stage::Storm;}
    bool speaking()const{return LineId>=0;}
    bool actressSpeaking()const{return speaking()&&FCString::Strcmp(Lines[LineId].Name,TEXT("恋人"))==0;}
    // Synchronized to the spoken beats. The shot of the approach and
    // both sides of the handover share the keeper's local coordinate frame.
    // The first cue ends on the newspaper. A spoken cue can carry a
    // silent tail for physical business and a traversal of the gallery.
    static constexpr float HeadlineAt=5.138f;
    static constexpr float ColumnAt=.89f;
    static constexpr float LetterAt=5.329f;
    static constexpr float WalkGallery=3.34f;
    static constexpr float FacesAt=8.846f;
    static constexpr float Footfall=3.47f;
    bool inGallery()const{return State==Stage::Inlet&&LineId==5&&Read>=WalkGallery;}
    bool onPrint()const{return State==Stage::Inlet&&
        ((LineId==0&&Read>=HeadlineAt)||(LineId==1&&Read<ColumnAt));}
    bool onLetter()const{return State==Stage::Inlet&&LineId==1&&Read>=LetterAt;}
    bool betweenLines()const{
        if(State!=Stage::Inlet||LineId<0)return false;
        for(const auto& cue:Beats::Lines)if(cue.Id==LineId&&Read>=cue.From-.235f&&Read<=cue.Until+.065f)return false;
        return true;
    }
    static float PorticoAt(){return FMath::Max(0.f,Lines[3].Duration+.31f-Footfall);}
    float stepIn()const{return (Read-PorticoAt())/FMath::Min(Footfall,Lines[3].Duration+.31f);}
    float greeting()const{
        if(State!=Stage::Inlet||LineId<4)return 0;
        if(LineId>5)return 1;
        const float part=LineId==4?Read:Read+Lines[4].Duration+.31f;
        return FMath::Clamp(part/(Lines[4].Duration+2.781f+.62f),0.f,1.f);
    }
    bool visited(int i)const{return (Items&(1<<i))!=0;}
    bool enough()const{return visited(Woman)&&visited(Man)&&visited(Invitation)&&visited(Spyglass);}
    bool started()const{return Deck.Saved||East.Saved;}
    void next(Stage s){
        FirstAnswer=0.f;LeftDesk=false;
        ++Serial;Movement={};WardrobeReady=false;PortraitPrep=PaperPrep=0;Crossing.Reset();Departure=FerryExit=-1;LandingStarted=false;scopeZoom=0;
        Companion={};State=s;TargetId=Exam=Doing=LineId=Start=LastShot=LastScene=Panel=-1;
        X=-315;Y=-2;Yaw=154;Pitch=-4;Idle=Step=Focus=Fade=T=Guide=Door=Lid=Read=Walk=Track=LookX=LookZ=0;
        Grip=-1;Dropping=Holding=Closing=Log=false;Angle[0]=Angle[1]=0;
        if(film()||s==Stage::Inquiry)Time=0;
    }
    int day()const{return State<=Stage::Tour?1:State<=Stage::Patrol?2:3;}
    int startTime()const{
        return State==Stage::Inlet?12*3600:State==Stage::Sail?13*3600+12*60:State<=Stage::Tour?15*3600+8*60:
                 State==Stage::Storm?23*3600+19*60:State==Stage::Patrol?23*3600+20*60:6*3600+20*60;
    }
    double localTime()const{return startTime()+double(Time);}
    int storyDay()const{return day()+int(localTime()/86400.);}
    FString clock()const{
        int now=int(localTime());
        return FString::Printf(TEXT("%02d:%02d:%02d"),(now/3600)%24,(now/60)%60,now%60);
    }
};
inline constexpr Group Talks[3][3]={{LoverOne,LoverTwo,LoverThree},{TempOne,TempTwo,TempThree},{CaptainOne,CaptainTwo,CaptainThree}};
inline constexpr Group Check[4]={PaneOne,PaneTwo,PaneThree,PaneFour};
inline const TCHAR* const Topics[][3]={
    {TEXT("我还以为是条船。"),TEXT("怎么想起画它了？"),TEXT("咱俩见过吗？")},
    {TEXT("在找巨人馆？"),TEXT("书要是归你呢？"),TEXT("晕船了？")},
    {TEXT("抵达时间"),TEXT("绝壁上的馆"),TEXT("窗外的铁廊")}};
inline const TCHAR* const Stations[]={TEXT("恋人"),TEXT("节制"),TEXT("船长"),TEXT("查看邀请函"),TEXT("翻阅报纸"),TEXT("推开行李舱门"),TEXT("打开旧皮箱"),TEXT("细看海图"),TEXT("使用望远镜"),TEXT("观察舵轮"),TEXT("前往东岛")};
inline FVector mark(int id){
    using namespace PacketHull;
    switch(id){
    case Woman:return P(Lover.position)+FVector(0,0,149);
    case Man:return P(PacketHull::Temperance.position)+FVector(0,0,147);
    case Helm:return P(Captain.position)+FVector(0,0,151);
    case Invitation:return P(PacketHull::Letter.position);
    case Gazette:return P(PacketHull::News.position);
    case Hatch:return P(PacketHull::Door.position)+FVector(0,0,111);
    case Case:return P(Lid.position)-FVector(0.,40.,0.);
    case Map:return P(PacketHull::Chart.position);
    case Voyage::Wheel:return P(PacketHull::Wheel.position);
    default:return P(PacketHull::Scope.position);}
}
}
