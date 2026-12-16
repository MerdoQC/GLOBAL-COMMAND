#pragma once
// Pure battle simulation (no Unreal types) so it can be unit-tested and reused by UI and AI.
// Units: metres, seconds. Field x in [-300,300], y in [-150,150]. Land is x<Shore, water is x>=Shore.
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace GBattle
{
    enum class EKind : uint8_t { Tank, Heli, Ship, Count };

    struct FStats
    {
        int Cost; float Hp, Speed, Range, Damage, Cooldown;
    };

    inline const FStats& Stats(EKind K)
    {
        static const FStats T[3]={
            {100, 300.f, 10.f, 120.f, 20.f, 2.0f},   // Tank
            {150, 180.f, 30.f, 100.f, 12.f, 0.8f},   // Helicopter
            {250, 900.f,  8.f, 250.f, 40.f, 3.0f}};  // Ship
        return T[int(K)];
    }

    // Damage multiplier [attacker][target]
    inline float Multiplier(EKind A,EKind T)
    {
        static const float M[3][3]={
            {1.0f,0.3f,0.6f},
            {1.6f,1.0f,1.0f},
            {1.2f,0.5f,1.0f}};
        return M[int(A)][int(T)];
    }

    struct FComposition { int Tanks=0,Helis=0,Ships=0; int Cost() const {return Tanks*Stats(EKind::Tank).Cost+Helis*Stats(EKind::Heli).Cost+Ships*Stats(EKind::Ship).Cost;} };

    // Spends the budget in the given shares (percent) and returns the army.
    inline FComposition Compose(int Budget,int TankPct,int HeliPct,int ShipPct)
    {
        const int Sum=std::max(1,TankPct+HeliPct+ShipPct);
        FComposition C;
        C.Tanks=Budget*TankPct/Sum/Stats(EKind::Tank).Cost;
        C.Helis=Budget*HeliPct/Sum/Stats(EKind::Heli).Cost;
        C.Ships=Budget*ShipPct/Sum/Stats(EKind::Ship).Cost;
        return C;
    }

    struct FUnit
    {
        int Id=0, Team=0; EKind Kind=EKind::Tank;
        float X=0,Y=0,Hp=0,Cool=0; int Target=-1;
        bool Alive() const {return Hp>0.f;}
        bool Firing=false; float AimX=0,AimY=0; // set for the frame it fires (for tracers)
    };

    class FSim
    {
    public:
        static constexpr float Shore=0.f, HalfW=300.f, HalfH=150.f;
        std::vector<FUnit> Units;
        float Time=0.f;

        static bool CanBeAt(EKind K,float X){ return K==EKind::Heli || (K==EKind::Tank ? X<Shore : X>=Shore); }

        int Add(int Team,EKind K,float X,float Y)
        {
            FUnit U; U.Id=int(Units.size()); U.Team=Team; U.Kind=K; U.Hp=Stats(K).Hp; U.Cool=0.f;
            U.X=std::clamp(X,-HalfW,HalfW); U.Y=std::clamp(Y,-HalfH,HalfH);
            if(!CanBeAt(K,U.X)) U.X = K==EKind::Tank ? Shore-5.f : Shore+5.f;
            Units.push_back(U); return U.Id;
        }

        // Places an army on one side (Team 0 at y<0, Team 1 at y>0): tanks on land, ships on water, helis behind.
        void Deploy(int Team,const FComposition& C)
        {
            const float Side=Team==0?-1.f:1.f;
            auto Row=[&](EKind K,int N,float XMin,float XMax,float Y)
            {
                for(int I=0;I<N;++I)
                {
                    const float A=N>1?float(I)/float(N-1):0.5f;
                    Add(Team,K,XMin+(XMax-XMin)*A,Y);
                }
            };
            Row(EKind::Tank,C.Tanks,-270.f,-30.f,Side*110.f);
            Row(EKind::Ship,C.Ships, 40.f, 270.f,Side*120.f);
            Row(EKind::Heli,C.Helis,-200.f,200.f,Side*145.f);
        }

        int Alive(int Team) const { int N=0; for(auto&U:Units) if(U.Team==Team&&U.Alive())++N; return N; }
        float TotalHp(int Team) const { float H=0; for(auto&U:Units) if(U.Team==Team&&U.Alive())H+=U.Hp; return H; }
        // -1 running, 0/1 winner, 2 draw (time out with equal hp)
        int Winner(float TimeLimit=240.f) const
        {
            const int A=Alive(0),B=Alive(1);
            if(A==0&&B==0)return 2;
            if(B==0)return 0;
            if(A==0)return 1;
            if(Time>=TimeLimit){const float HA=TotalHp(0),HB=TotalHp(1); return HA>HB?0:(HB>HA?1:2);}
            return -1;
        }

        void Step(float Dt)
        {
            Time+=Dt;
            const std::vector<FUnit> Snap=Units;           // everyone acts on the same snapshot: no first-mover advantage
            std::vector<float> Damage(Units.size(),0.f);
            for(auto&U:Units) U.Firing=false;
            for(auto&U:Units)
            {
                if(!U.Alive())continue;
                const FStats& S=Stats(U.Kind);
                U.Cool=std::max(0.f,U.Cool-Dt);
                // pick nearest enemy; units restricted to a domain prefer enemies in their own domain
                int Best=-1; float BestScore=1e9f;
                for(const auto&E:Snap)
                {
                    if(!E.Alive()||E.Team==U.Team)continue;
                    const float D=std::hypot(E.X-U.X,E.Y-U.Y);
                    float Score=D;
                    if(U.Kind!=EKind::Heli&&E.Kind!=EKind::Heli&&U.Kind!=E.Kind)Score+=150.f;
                    if(Score<BestScore){BestScore=Score;Best=E.Id;}
                }
                U.Target=Best;
                if(Best<0)continue;
                const FUnit& T=Snap[Best];
                const float D=std::hypot(T.X-U.X,T.Y-U.Y);
                if(D>S.Range*0.9f)
                {
                    const float Mv=S.Speed*Dt;
                    float NX=U.X+(T.X-U.X)/D*Mv, NY=U.Y+(T.Y-U.Y)/D*Mv;
                    if(!CanBeAt(U.Kind,NX)) NX=U.X;          // blocked by the shoreline: slide along it
                    U.X=std::clamp(NX,-HalfW,HalfW); U.Y=std::clamp(NY,-HalfH,HalfH);
                }
                const float D2=std::hypot(T.X-U.X,T.Y-U.Y);
                if(D2<=S.Range&&U.Cool<=0.f)
                {
                    Damage[Best]+=S.Damage*Multiplier(U.Kind,T.Kind);
                    U.Cool=S.Cooldown; U.Firing=true; U.AimX=T.X; U.AimY=T.Y;
                }
            }
            for(size_t I=0;I<Units.size();++I) Units[I].Hp-=Damage[I];
        }
    };
}
