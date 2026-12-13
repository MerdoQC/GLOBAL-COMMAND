#pragma once
#include "CoreMinimal.h"
#include "Camera/CameraComponent.h"

// Cosmetic weather cycle for fictional arenas; no handling changes.
namespace GCWeather
{
    inline void Update(UCameraComponent* Camera,float Time,int32 Arena)
    {
        if(!Camera)return;
        const float Cloud=0.5f+0.5f*FMath::Sin(Time*0.035f+Arena*1.7f);
        auto& P=Camera->PostProcessSettings;
        P.bOverride_ColorSaturation=true;
        P.bOverride_ColorGain=true;
        P.ColorSaturation=FVector4(1.f-Cloud*.22f,1.f-Cloud*.16f,1.f-Cloud*.10f,1.f);
        const float Light=1.f-Cloud*.17f;
        P.ColorGain=FVector4(Light,Light,Light+Cloud*.04f,1.f);
        Camera->PostProcessBlendWeight=1.f;
    }
}
