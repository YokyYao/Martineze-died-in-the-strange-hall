#pragma once
#include "CoreMinimal.h"
#include "Observations.h"
#include "TraceScene.h"

// Transient film, UI and save state for one chapter. No menu ever creates a
// second world or reloads the map. The original free camera remains available.
struct FEastChapter {
    enum EMode { World,Title,Pause,Opening,Closing,Credits };
    enum EConfirm { None,Replace,Quit,Transfer };
    EMode Mode=World;
    EConfirm Confirm=None;
    RainWalk::Observations Look;
    bool bVoyageTest=false,Chapters=false,HasPassage=false;
    int Chosen=-1;
    bool Enabled=false,HasSave=false,Completed=false,PrologueSeen=false;
    bool HasEntered=false,Jump=false,FilmPaused=false;
    bool bRun=false,Adjusted=false;
    int32 Selection=0,Warning=0,Shot=-1,Cue=-1;
    int32 Visits=0,Tests=0;
    float Clock=0,Guard=0,Black=0,Badge=0,Reveal=0,Prompt=0;
    float SinceWrite=0,Autosaved=0,AtRest=0,Advice=0;
    uint32 LastHash=0;
    uint64 LastFeatures=0;
    int LastAnswer=0,NextLeaf=-1;
    FString Status;
    TArray<uint8> Lips[3];
    bool film()const{return Mode==Opening||Mode==Closing;}
    bool menu()const{return Mode==Title||Mode==Pause||Mode==Credits;}
    bool active()const{return Mode==World&&Enabled;}
    int options()const{
        if(Confirm!=None)return Confirm==Transfer?3:2;
        if(Chapters)return HasSave?7:6;
        return Mode==Title&&!(HasSave||HasPassage)?4:5;
    }
    int filmIndex()const{return Mode==Opening?35:Mode==Closing?36:-1;}
    void go(EMode Next){
        Mode=Next;Guard=.157f;Selection=0;Confirm=None;Chapters=false;Clock=0;Shot=-1;
        FilmPaused=false;Black=film()?.83f:0.f;
    }
};
