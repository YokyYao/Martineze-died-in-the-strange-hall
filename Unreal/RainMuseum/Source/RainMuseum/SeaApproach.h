#pragma once
#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"

namespace Voyage {
// The ship is in a translating coordinate frame 1250m from the inquiry.
// Carry the real coast meshes into that frame, at their authored scale.
// One position drives the visible shoreline and the optical axis of the glass.
struct FSeaApproach {
    enum { Bluff, Hall, Cases, Pane, Pier, Carriage, Parts };
    // Sea level on the packet lies 60 m below the landing. EastCrag shares
    // the oblique, measured strata coordinates used on the outer islands.
    static FVector CragBase(){return FVector(127.,0.,-5836.);}
    UStaticMeshComponent* Mesh[Parts]={};
    UPointLightComponent* Lights[4]={};
    bool Active=false,Ready=false;
    FVector Origin=FVector::ZeroVector;
    float Distance=0.f;
    void Load(AActor* Owner){
        constexpr const TCHAR* Names[]={TEXT("EastCrag"),TEXT("GiantCoast"),TEXT("GiantRecess"),
                                     TEXT("GiantPane"),TEXT("RideBerth"),TEXT("Cabin")};
        Ready=true;
        for(int i=0;i<Parts;++i){
            const FString id=FString::Printf(TEXT("/Game/Archive/Meshes/SM_%s.SM_%s"),Names[i],Names[i]);
            auto* source=LoadObject<UStaticMesh>(nullptr,*id);
            if(!source){Ready=false;UE_LOG(LogTemp,Error,TEXT("COAST missing %s"),*id);continue;}
            auto* body=NewObject<UStaticMeshComponent>(Owner);
            body->SetStaticMesh(source);body->SetupAttachment(Owner->GetRootComponent());
            body->SetMobility(EComponentMobility::Movable);body->SetAbsolute(true,true,true);
            body->SetCanEverAffectNavigation(false);body->SetGenerateOverlapEvents(false);
            body->SetCollisionEnabled(ECollisionEnabled::NoCollision);body->SetVisibility(false);
            body->SetCastShadow(i==Hall||i==Pier||i==Bluff);
            if(i==Bluff)body->SetWorldScale3D(FVector(1.22,1.22,.862));
            body->RegisterComponent();Mesh[i]=body;
        }
        for(int i=0;i<4;i++){
            auto* lamp=NewObject<UPointLightComponent>(Owner);
            lamp->SetMobility(EComponentMobility::Movable);lamp->SetAbsolute(true,true,true);
            lamp->SetVisibility(false);lamp->SetIntensityUnits(ELightUnits::Lumens);
            lamp->SetLightColor(FLinearColor(1.f,.573f,.236f));
            lamp->SetIntensity(156.f);lamp->SetAttenuationRadius(195.f);lamp->SetSourceRadius(28.f);
            lamp->SetCastShadows(false);lamp->RegisterComponent();Lights[i]=lamp;
        }
    }
    FVector Bear()const{return Origin+FVector(-421.,0.,182.);}
    void Frame(bool show,const FVector& waterline,float time,float age){
        if(Active!=show){
            Active=show;
            for(auto* body:Mesh)if(IsValid(body)){
                body->SetVisibility(show);
                if(show)body->PrestreamTextures(42.f,false);
            }
            for(auto* light:Lights)if(light)light->SetVisibility(show);
        }
        if(!show||!Ready)return;
        // A receding rate of approach as the packet slows for the landing.
        // Anchored off the cliff once the player lingers on the deck.
        Distance=20130.f+19270.f*FMath::Exp(-age/95.f);
        Origin=waterline+FVector(Distance,1150.+462.*FMath::Exp(-age/74.f),6000.);
        const float phase=.5f+.499f*FMath::Cos(.132f*time+.63f);
        const float east=phase*41.f;
        const FVector cab(-746.,east*100.,200.-242.*FMath::Sin(PI*east/88.));
        for(int i=0;i<Parts;++i){
            const FVector delta=i==Bluff?CragBase():i==Carriage?cab:FVector::ZeroVector;
            Mesh[i]->SetWorldLocationAndRotation(Origin+delta,FRotator(i==Carriage?.677*FMath::Sin(time*1.13):0.,0.,0.));
        }
        for(int i=0;i<4;i++)Lights[i]->SetWorldLocation(Origin+FVector(-397.,(i-1.5)*5.e2+(i<2?-250.:250.),221.));
    }
};
}
