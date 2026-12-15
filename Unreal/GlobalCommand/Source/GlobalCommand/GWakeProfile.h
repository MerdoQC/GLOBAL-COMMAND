#pragma once

struct FGWakeProfile
{
    static constexpr float Lifetime=3.6f;
    float Spread,Width,Opacity;

    static FGWakeProfile Sample(float Age,float Force)
    {
        const float T=Age<0.f?0.f:(Age>Lifetime?1.f:Age/Lifetime);
        return {65.f+Force*120.f+T*(55.f+120.f*Force),Force*(2.f+36.f*T)*(1.f-T),Force*(1.f-T)*(1.f-T)};
    }
};
