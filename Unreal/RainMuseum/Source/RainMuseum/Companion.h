#pragma once
#include "CoreMinimal.h"

class ARainWitness;
struct FRainArticulation;
namespace Voyage {
struct FCompanion {
    FVector Feet=FVector::ZeroVector;
    float Heading=0,Distance=0,Speed=0,Weight=0;
    bool Placed=false,Outer=false;
    void Tick(ARainWitness* Guest,float Delta,float East,float South,int Exam,bool IsMorning,
              float Clock,bool Speaking,const FRainArticulation& Mouth);
};
}
