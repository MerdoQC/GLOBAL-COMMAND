#pragma once
#include <cmath>

namespace GCDriveAssist
{
    inline double ForwardAcceleration(double Desired,double Actual)
    {
        return std::fmax(-800.,std::fmin(800.,4.*(Desired-Actual)));
    }
    inline double Wrap(double Distance)
    {
        if(std::abs(Distance)<=4500.)return Distance;
        return std::remainder(Distance,9000.);
    }
    inline bool RecoverSea(bool Overlap,double Height)
    {
        return !Overlap || !std::isfinite(Height) || std::abs(Height)>90.;
    }
}
