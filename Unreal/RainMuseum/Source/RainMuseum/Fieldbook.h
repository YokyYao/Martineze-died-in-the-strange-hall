#pragma once
#include "CoreMinimal.h"

namespace Journal {
struct FReadingPart {float Start,End;const TCHAR* Text;const TCHAR* English;};
struct FReadingPage {int Offset,Count;float Duration;};
#include "DiaryText.inl"
static_assert(UE_ARRAY_COUNT(Pages)==39);

// Indices are sorted once on load. Each pen movement uploads only the pixels
// inside the new brush rectangle, never a whole texture every tick.
struct FInkLayer {
    struct FMark {int32 At;FColor Color;};
    TArray<FMark> Marks[256];
    int Stage=255;
    void Load(int Page,TArray<FColor>& Pixels);
    void Paint(int Target,TArray<FColor>& Surface,const TArray<FColor>& Stock,UTexture2D* Texture);
};
struct FReader {
    int Current=-1,VisiblePage=-1;
    float Time=0,Delay=0,Still=0;
    bool Paused=false,Playing=false,Again=false,HasAudio=false;
    TArray<FColor> Stock,Surface;
    FInkLayer Layers[4];
    // The first ten existing pages keep their IDs. 10..13 are the physical
    // sheets and box. The new spreads start at 14.
    static int LeafVoice(int page){return page<10?page:page+4;}
    int Segment()const{
        if(Current<0||Current>=int(UE_ARRAY_COUNT(Pages)))return 0;
        const auto& Page=Pages[Current];int i=Line();
        return i<0?Page.Count-1:i-Page.Offset;
    }
    int Line()const{
        if(Current<0||Current>=int(UE_ARRAY_COUNT(Pages)))return -1;
        const auto& Page=Pages[Current];
        for(int n=0;n<Page.Count;n++)if(Time<VoiceLines[Page.Offset+n].End)return Page.Offset+n;
        return -1;
    }
    int Stroke()const{
        int Part=Line();
        if(Part<0)return 255;
        const auto& Words=VoiceLines[Part];
        const float Fraction=FMath::Clamp((Time-Words.Start)/FMath::Max(.1f,Words.End-Words.Start-.33f),0.f,1.f);
        return 1+FMath::FloorToInt(63.f*(Part-Pages[Current].Offset+Fraction));
    }
};
}
