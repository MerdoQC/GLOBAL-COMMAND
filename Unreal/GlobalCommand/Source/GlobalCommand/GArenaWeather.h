#pragma once
#include "CoreMinimal.h"
#include "Camera/CameraComponent.h"
#include "GArenaClimate.h"

namespace GCWeather
{
    inline void Update(UCameraComponent* Camera,float Time,int32 Arena)
    {
        if(!Camera)return;
        const auto Sky=FGArenaClimate::Sample(Time,Arena);
        auto& P=Camera->PostProcessSettings;
        P.bOverride_ColorSaturation=true;
        P.bOverride_ColorGain=true;
        const float C=Sky.Cloud;
        P.ColorSaturation=FVector4(1.f-C*.22f,1.f-C*.16f,1.f-C*.10f,1.f);
        const float Light=(.46f+.54f*Sky.Daylight)*(1.f-.17f*C);
        P.ColorGain=FVector4(Light+.17f*Sky.Sunset,Light,Light+.15f*(1.f-Sky.Daylight)-.09f*Sky.Sunset,1.f);
        Camera->PostProcessBlendWeight=1.f;
    }
}
