#pragma once
#include "CoreMinimal.h"

struct FEastReply {
    TArray<uint8> Bytes;
    FString Text()const;
    bool OK()const{return !Bytes.IsEmpty();}
};

// The actor is a child of this play session. Parent and child communicate
// only through inherited descriptors, with no loopback server or network port.
struct FEastActor {
    using Done=TFunction<void(const FEastReply&)>;
    enum class State:uint8 { Off, Loading, Ready, Missing, Failed };
    ~FEastActor();
    void Enable(bool On);
    void Tick();
    bool Enabled()const{return Status==State::Ready||Status==State::Loading;}
    bool Online()const{return Status==State::Ready;}
    FString Label()const;
    bool Request(const TCHAR* Route,TSharedRef<class FJsonObject> Data,float Timeout,Done Callback=nullptr);
    State Status=State::Off;
    int32 Replies=0;
    bool CPU=false;
private:
    struct FJob {double Expires;Done Callback;};
    TMap<int32,FJob> Waiting;
    TArray<uint8> Send,Receive;
    int32 Serial=0,Scan=0,Sent=0;
    int Input=-1,Output=-1,Child=-1;
    double Started=0;
    bool Launch();
    void Stop(State Next);
    void Complete(int32 Key,const FEastReply& Answer);
    bool Line(int32 Size);
};
