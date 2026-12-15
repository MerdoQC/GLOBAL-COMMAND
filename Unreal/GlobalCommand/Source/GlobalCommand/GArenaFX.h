#pragma once
#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

// Lightweight cosmetic particles, deliberately independent of physics and missions.
namespace GCArenaFX
{
    inline void Init(UStaticMeshComponent* C,const FLinearColor& Color)
    {
        if(!C)return;
        C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(false);
        if(auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
            if(auto* M=UMaterialInstanceDynamic::Create(Base,C)){M->SetVectorParameterValue(TEXT("Color"),Color);C->SetMaterial(0,M);}
        C->SetVisibility(false);
    }
    inline void Pulse(UStaticMeshComponent* C,float Phase,float Intensity,const FVector& Origin)
    {
        if(!C)return;
        C->SetVisibility(Intensity>.15f);
        const float T=FMath::Frac(Phase);
        C->SetRelativeLocation(Origin+FVector(-100.f*T,0,15.f*T));
        C->SetRelativeScale3D(FVector(.12f+.4f*T,.12f+.25f*T,.07f+.16f*T)*Intensity);
    }
}
