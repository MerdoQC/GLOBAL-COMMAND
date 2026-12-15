#pragma once
#include <cmath>

// One heading for movement and camera. Local asset orientation is a separate transform.
namespace GCVisualMotion
{
    struct FEnd
    {
        double Low=1.e30,High=-1.e30,Bottom=1.e30,Top=-1.e30;
        void Add(double Across,double Height)
        {
            Low=std::fmin(Low,Across);
            High=std::fmax(High,Across);
            Bottom=std::fmin(Bottom,Height);
            Top=std::fmax(Top,Height);
        }
        double Span(bool Air) const {return High-Low+(Air?Top-Bottom:0.);}
    };

    // Silhouette is only a fallback when the artist did not supply a GC_Nose socket.
    struct FProfile
    {
        FEnd Minus,Plus;
        void Add(double AlongNormalized,double Across,double Height)
        {
            if(AlongNormalized<-.65)Minus.Add(Across,Height);
            if(AlongNormalized> .65)Plus.Add(Across,Height);
        }
        bool Resolve(bool AlongY,bool Air,float& Yaw) const
        {
            const double A=Minus.Span(Air),B=Plus.Span(Air);
            if(A<0 || B<0 || std::abs(A-B)<=.20*std::fmax(A,B))return false;
            Yaw=(AlongY?-90.f:0.f)+(A<B?180.f:0.f);
            return true;
        }
    };

    // Integrate the damped yaw rate over a frame, retaining the game's turn limit.
    inline float TurnStep(float& Rate,float Target,float Dt)
    {
        constexpr float Response=3.f;
        const float Weight=-std::expm1(-Response*Dt);
        const float Delta=Target-Rate;
        Rate+=Delta*Weight;
        return Target*Dt-Delta*Weight/Response;
    }

    // Preserve direction when reaching a boundary. Independent X/Y clamping caused sliding.
    inline double Travel(double X,double Y,double DX,double DY,double Limit)
    {
        auto Fraction=[Limit](double P,double D){
            return D>0.?(Limit-P)/D:D<0.?(-Limit-P)/D:1.;
        };
        return std::fmax(0.,std::fmin(1.,std::fmin(Fraction(X,DX),Fraction(Y,DY))));
    }
}
