#pragma once
#include "CoreMinimal.h"
#include "Camera/CameraComponent.h"

// Cosmetic camera interpolation. Does not change vehicle handling.
namespace GCArenaCamera
{
    inline void Update(UCameraComponent* Camera,const FVector& Position,const FRotator& Rotation,float Dt)
    {
        if(!Camera)return;
        Camera->SetRelativeLocation(FMath::VInterpTo(Camera->GetRelativeLocation(),Position,Dt,6.f));
        Camera->SetRelativeRotation(FMath::RInterpTo(Camera->GetRelativeRotation(),Rotation,Dt,6.f));
    }
}
