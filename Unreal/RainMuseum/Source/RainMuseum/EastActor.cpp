#include "EastActor.h"
#include "Misc/Paths.h"
#include "Misc/Base64.h"
#include "HAL/PlatformTime.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonWriter.h"
#include "Async/Async.h"
#if PLATFORM_MAC
#include <unistd.h>
#include <fcntl.h>
#include <spawn.h>
#include <signal.h>
#include <sys/wait.h>
#include <mach-o/dyld.h>
#endif

FString FEastReply::Text()const{
    if(Bytes.IsEmpty())return {};
    FUTF8ToTCHAR Converted((const ANSICHAR*)Bytes.GetData(),Bytes.Num());
    return FString(Converted.Length(),Converted.Get());
}
FString FEastActor::Label()const{
    switch(Status){
        case State::Ready:return CPU?TEXT("CPU 模式"):TEXT("已开启");
        case State::Loading:return TEXT("加载中");
        case State::Missing:return TEXT("模型缺失");
        case State::Failed:return TEXT("启动失败");
        default:return TEXT("已关闭");
    }
}
FEastActor::~FEastActor(){Waiting.Reset();Stop(State::Off);}
void FEastActor::Enable(bool On){
    if(On==Enabled()&&(On||Status==State::Off))return;
    Stop(State::Off);
    if(!On)return;
    Status=State::Loading;Started=FPlatformTime::Seconds();
    if(!Launch()){Stop(Status==State::Missing?Status:State::Failed);return;}
    UE_LOG(LogTemp,Display,TEXT("RAIN_ACTOR starting local worker"));
}
void FEastActor::Stop(State Next){
    const bool WasLive=Child>0;
    Status=Next;
#if PLATFORM_MAC
    if(Input>=0)close(Input);
    if(Output>=0)close(Output);
    Input=Output=-1;
    if(Child>0){
        int Pid=Child;Child=-1;
        if(kill(Pid,SIGTERM)==0){
            // Reap outside the render thread, including when a user turns off
            // AI in the middle of a long generation.
            Async(EAsyncExecution::Thread,[Pid]{
                int StatusCode=0;
                for(int i=0;i<80;i++){
                    const pid_t StatePid=waitpid(Pid,&StatusCode,WNOHANG);
                    if(StatePid==Pid||(StatePid==-1&&errno==ECHILD))return;
                    usleep(20000);
                }
                kill(Pid,SIGKILL);
                while(waitpid(Pid,&StatusCode,0)<0&&errno==EINTR){}
            });
        }else waitpid(Pid,nullptr,WNOHANG);
    }
#endif
    Send.Reset();Receive.Reset();Scan=Sent=0;
    auto Old=MoveTemp(Waiting);
    Waiting.Reset();
    if(WasLive||Next!=State::Off)UE_LOG(LogTemp,Display,TEXT("RAIN_ACTOR stopped state %d"),int(Next));
    for(auto& Entry:Old)if(Entry.Value.Callback)Entry.Value.Callback({});
}
bool FEastActor::Launch(){
#if PLATFORM_MAC
    FString Python,Script;
#if WITH_EDITOR
    FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("../../agent"));
    Python=Root/TEXT(".venv/bin/python");Script=Root/TEXT("actor_worker.py");
#else
    char File[4096];uint32 Len=sizeof(File);
    if(_NSGetExecutablePath(File,&Len)!=0)return false;
    FString Root=FPaths::GetPath(FPaths::GetPath(UTF8_TO_TCHAR(File)))/TEXT("Resources/EastActor");
    Python=Root/TEXT("bin/python3.11");Script=Root/TEXT("agent/actor_worker.py");
#endif
    FTCHARToUTF8 P(*Python),S(*Script);
    if(access(P.Get(),X_OK)||access(S.Get(),R_OK)){Status=State::Missing;return false;}
    const FString Data=FPaths::GetPath(Script);
    for(const TCHAR* Resource:{TEXT("weights/model.safetensors"),TEXT("voices/kokoro-v1.0.onnx"),
                            TEXT("voices/voices-v1.0.bin"),TEXT("voices/Qwen3-TTS-12Hz-1.7B-CustomVoice-8bit/model.safetensors")}){
        const FString Full=Data/Resource;
        if(access(TCHAR_TO_UTF8(*Full),R_OK)){Status=State::Missing;return false;}
    }
    int In[2],Out[2];
    if(pipe(In)!=0)return false;
    if(pipe(Out)!=0){close(In[0]);close(In[1]);return false;}
    fcntl(In[1],F_SETNOSIGPIPE,1);
    fcntl(In[1],F_SETFL,O_NONBLOCK);
    fcntl(Out[0],F_SETFL,O_NONBLOCK);
    posix_spawn_file_actions_t Actions;
    posix_spawn_file_actions_init(&Actions);
    posix_spawn_file_actions_adddup2(&Actions,In[0],STDIN_FILENO);
    posix_spawn_file_actions_adddup2(&Actions,Out[1],STDOUT_FILENO);
    posix_spawn_file_actions_addinherit_np(&Actions,STDERR_FILENO);
    posix_spawnattr_t Attr;
    posix_spawnattr_init(&Attr);
    posix_spawnattr_setflags(&Attr,POSIX_SPAWN_CLOEXEC_DEFAULT);
    const char* Args[]={P.Get(),"-I","-S","-B","-u",S.Get(),nullptr};
    // Only the location of the app container is required. Do not pass shell
    // configuration or arbitrary parent credentials to the actor.
    auto Variable=[](const char* Name){
        const char* Value=getenv(Name);
        return FString(UTF8_TO_TCHAR(Name))+TEXT("=")+(Value?UTF8_TO_TCHAR(Value):TEXT(""));
    };
    FTCHARToUTF8 Home(*Variable("HOME")),Tmp(*Variable("TMPDIR")),User(*Variable("USER"));
    const char* Env[]={Home.Get(),Tmp.Get(),User.Get(),"PATH=/usr/bin:/bin","LANG=en_US.UTF-8",nullptr};
    pid_t Pid=-1;
    const int Result=posix_spawn(&Pid,P.Get(),&Actions,&Attr,(char* const*)Args,(char* const*)Env);
    posix_spawn_file_actions_destroy(&Actions);posix_spawnattr_destroy(&Attr);
    close(In[0]);close(Out[1]);
    if(Result){close(In[1]);close(Out[0]);UE_LOG(LogTemp,Warning,TEXT("RAIN_ACTOR spawn %d"),Result);return false;}
    Child=Pid;Input=In[1];Output=Out[0];return true;
#else
    Status=State::Missing;return false;
#endif
}
bool FEastActor::Request(const TCHAR* Route,TSharedRef<FJsonObject> Data,float Timeout,Done Callback){
    if(!Enabled()||Waiting.Num()>=6||Send.Num()>196608)return false;
    auto Envelope=MakeShared<FJsonObject>();
    int32 Ticket=++Serial;
    Envelope->SetNumberField(TEXT("seq"),Ticket);
    Envelope->SetStringField(TEXT("path"),Route);Envelope->SetObjectField(TEXT("data"),Data);
    FString Body;
    FJsonSerializer::Serialize(Envelope,TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Body));
    FTCHARToUTF8 Encoded(*Body);
    if(Encoded.Length()>65534)return false;
    Send.Append(reinterpret_cast<const uint8*>(Encoded.Get()),Encoded.Length());Send.Add('\n');
    Waiting.Add(Ticket,{FPlatformTime::Seconds()+Timeout,MoveTemp(Callback)});
    return true;
}
void FEastActor::Complete(int32 Ticket,const FEastReply& Answer){
    FJob Job;
    if(Waiting.RemoveAndCopyValue(Ticket,Job)&&Job.Callback)Job.Callback(Answer);
}
bool FEastActor::Line(int32 Size){
    int32 Num=0,ID=0;
    for(;Num<Size&&Receive[Num]!=' ';Num++){
        if(Receive[Num]<'0'||Receive[Num]>'9'||Num>=9)return false;
        ID=ID*10+Receive[Num]-'0';
    }
    if(Num==0||Num>=Size)return false;
    if(ID&&!Waiting.Contains(ID))return true; // cancelled or timed out
    FEastReply Answer;
    if(Size>Num+1){
        FUTF8ToTCHAR B64((const ANSICHAR*)Receive.GetData()+Num+1,Size-Num-1);
        if(!FBase64::Decode(FString(B64.Length(),B64.Get()),Answer.Bytes))return false;
    }
    if(!ID){
        TSharedPtr<FJsonObject> Ready;
        bool OK=false;int32 Version=0;
        if(Status!=State::Loading||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Answer.Text()),Ready)||
           !Ready.IsValid()||!Ready->TryGetBoolField(TEXT("ready"),OK)||!OK||
           !Ready->TryGetNumberField(TEXT("protocol"),Version)||Version!=1)return false;
        CPU=false;Ready->TryGetBoolField(TEXT("cpu"),CPU);Status=State::Ready;
        UE_LOG(LogTemp,Display,TEXT("RAIN_ACTOR ready %.2fs cpu %d"),FPlatformTime::Seconds()-Started,int(CPU));
    }else{
        if(Answer.OK())++Replies;
        Complete(ID,Answer);
    }
    return true;
}
void FEastActor::Tick(){
#if PLATFORM_MAC
    if(!Enabled())return;
    double Now=FPlatformTime::Seconds();
    int Result=0;
    if(waitpid(Child,&Result,WNOHANG)==Child){
        Child=-1;UE_LOG(LogTemp,Warning,TEXT("RAIN_ACTOR exit %d"),Result);Stop(State::Failed);return;
    }
    if(Status==State::Loading&&Now-Started>55){Stop(State::Failed);return;}
    if(Sent<Send.Num()){
        const ssize_t N=write(Input,Send.GetData()+Sent,Send.Num()-Sent);
        if(N>0)Sent+=int32(N);
        else if(N<0&&errno!=EINTR&&errno!=EAGAIN){Stop(State::Failed);return;}
        if(Sent==Send.Num()){Send.Reset();Sent=0;}
    }
    uint8 Chunk[32768];
    for(int Pass=0;Pass<48;Pass++){
        const ssize_t N=read(Output,Chunk,sizeof(Chunk));
        if(N<=0)break;
        Receive.Append(Chunk,int32(N));
        if(Receive.Num()>6500000){Stop(State::Failed);return;}
    }
    while(Scan<Receive.Num()){
        if(Receive[Scan]!='\n'){++Scan;continue;}
        if(!Line(Scan)){Stop(State::Failed);return;}
        Receive.RemoveAt(0,Scan+1,EAllowShrinking::No);Scan=0;
    }
    TArray<int32> Late;
    for(const auto& Job:Waiting)if(Job.Value.Expires<Now)Late.Add(Job.Key);
    for(int32 ID:Late)Complete(ID,{});
#endif
}
