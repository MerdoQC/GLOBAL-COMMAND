#pragma once
#include "CoreMinimal.h"

// Shared visual timeline. One full day per 180 seconds.
struct FGArenaClimate
{
    float Daylight, Sunset, Cloud, Rain;
    static FGArenaClimate Sample(float Seconds,int32 Arena)
    {
        const float Sun=FMath::Sin(Seconds*(2.f*PI/180.f)+.65f);
        const float Cloud=.5f+.5f*FMath::Sin(Seconds*(2.f*PI/90.f)+Arena*1.7f);
        return {FMath::Clamp(.5f+.75f*Sun,0.f,1.f),
            FMath::Clamp(1.f-3.f*FMath::Abs(Sun),0.f,1.f),
            Cloud,FMath::Clamp((Cloud-.72f)/.28f,0.f,1.f)};
    }
    float Swell(float Seconds,float X,float Y) const
    {
        return (5.f+5.f*Rain)*FMath::Sin(Seconds*1.7f+X*.004f+Y*.001f)
            +2.f*FMath::Sin(Seconds*2.3f-Y*.009f);
    }
};
