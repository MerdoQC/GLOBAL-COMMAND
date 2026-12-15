#pragma once
#include <algorithm>
#include <cmath>
namespace GCAirLook
{
    inline float Fade(float Age,float Life)
    {
        const float T=std::clamp(Age/Life,0.f,1.f);
        return (1.f-T)*(1.f-T);
    }
    inline float Altitude(float Phase,float Lane)
    {
        return 45.f+Lane*280.f+105.f*std::sin(2.f*Phase+Lane);
    }
}
