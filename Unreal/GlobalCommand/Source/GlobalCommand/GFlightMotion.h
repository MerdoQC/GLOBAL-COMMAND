#pragma once
#include <cmath>

// Normalized arcade response; independent of the displayed mesh.
struct FGFlightMotion
{
    float Speed=.5f, Bank=0, Heading=0, Pitch=0, PitchRate=0;
    static float Ease(float Value,float Goal,float Rate,float Dt)
    {
        return Value+(Goal-Value)*(1.f-std::exp(-Rate*Dt));
    }
    void Advance(float Dt,float Power,float Turn,float Vertical)
    {
        Speed=Ease(Speed,Power,Power>Speed?1.55f:1.05f,Dt);
        Bank=Ease(Bank,Turn*38.f,4.6f,Dt);
        Heading=std::remainder(Heading+Bank*(1.95f-.42f*Speed)*Dt,360.f);
        PitchRate=Ease(PitchRate,Vertical*46.f,6.f,Dt);
        Pitch=std::fmax(-35.f,std::fmin(35.f,Pitch+PitchRate*Dt));
        if(std::abs(Pitch)>=35.f&&Pitch*PitchRate>0.f)PitchRate=0;
    }
};
