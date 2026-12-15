#pragma once
#include "CoreMinimal.h"

// Civilian scenario only. Scores and credits are fictional game values.
struct FGCivilCountry
{
    FString Code, Name, Capital, Region;
};
enum class EGCivilInvestment : uint8 { Education, Infrastructure, Development };
enum class EGCivilResource : uint8 { Food, Materials, ConsumerGoods };
struct FGCivilBuildJob
{
    bool bFarm = true;
    int32 DaysLeft = 1;
};
// One fictional contest per player. Remaining time is shared by day simulation and play.
struct FGCampaignFront
{
    FString Rival;
    int32 Seconds=0, Blue=0, Red=0;
    bool Active() const { return Seconds>0; }
    bool Valid() const
    {
        return Seconds>=0 && Seconds<=300 && Blue>=0 && Blue<=100000 && Red>=0 && Red<=100000 &&
            (!Rival.IsEmpty() || (Seconds==0 && Blue==0 && Red==0));
    }
    void Open(const FString& Code,int32 Day)
    {
        Rival=Code;
        Seconds=180;
        Blue=12+Day%7;
        Red=12+(Day%7+3)%7;
    }
    void SimulateSeconds(int32 Day,int32 Elapsed)
    {
        const int32 Duration=FMath::Min(Seconds,Elapsed);
        for(int32 I=0;I<Duration;++I)
        {
            const int32 Tick=Seconds%60;
            if(Tick*(6+Day%5)/60!=(Tick+1)*(6+Day%5)/60)Blue=FMath::Min(100000,Blue+1);
            if(Tick*(6+(Day%5+2)%5)/60!=(Tick+1)*(6+(Day%5+2)%5)/60)Red=FMath::Min(100000,Red+1);
            --Seconds;
        }
    }
    void SimulateDay(int32 Day){SimulateSeconds(Day,60);}
    // Authored game presets, independent of real inventories.
    static bool Coastal(const FString& Code)
    {
        static const TSet<FString> Inland={
            TEXT("BW"),TEXT("BF"),TEXT("BI"),TEXT("CF"),TEXT("TD"),TEXT("SZ"),TEXT("ET"),TEXT("LS"),
            TEXT("MW"),TEXT("ML"),TEXT("NE"),TEXT("RW"),TEXT("SS"),TEXT("UG"),TEXT("ZM"),TEXT("ZW"),
            TEXT("AF"),TEXT("AM"),TEXT("AZ"),TEXT("BT"),TEXT("KZ"),TEXT("KG"),TEXT("LA"),TEXT("MN"),
            TEXT("NP"),TEXT("TJ"),TEXT("TM"),TEXT("UZ"),TEXT("AT"),TEXT("BY"),TEXT("CZ"),TEXT("HU"),
            TEXT("MD"),TEXT("MK"),TEXT("RS"),TEXT("SK"),TEXT("CH"),TEXT("EMU"),TEXT("BO"),TEXT("PY")};
        return !Code.IsEmpty()&&!Inland.Contains(Code);
    }
    static bool HasAir(const FString& Code)
    {
        return !Code.IsEmpty()&&Code!=TEXT("TD")&&Code!=TEXT("CF")&&Code!=TEXT("EMU")&&Code!=TEXT("PIC");
    }
    bool SeaOpen(const FString& Code) const {return Coastal(Code)&&Coastal(Rival);}
    bool AirOpen(const FString& Code) const {return HasAir(Code)&&HasAir(Rival);}
};
struct FGCivilState
{
    int64 Treasury = 0;
    int64 Food = 200, Materials = 200, ConsumerGoods = 100;
    int32 Farms = 1, Workshops = 1;
    int32 IncomeBonus=0, FoodBonus=0, MaterialsBonus=0, GoodsBonus=0;
    TArray<FGCivilBuildJob> BuildQueue;
    int32 Day = 1, Education = 0, Infrastructure = 0, Development = 0;
    TArray<FGCampaignFront> Fronts;
    static constexpr int32 MaxFronts=8;
    bool HasFront(const FString& Rival) const
    {
        for(const auto& F:Fronts)if(F.Active()&&F.Rival==Rival)return true;
        return false;
    }
    bool OpenFront(const FString& Rival)
    {
        if(Rival.IsEmpty()||HasFront(Rival))return false;
        Fronts.RemoveAll([](const FGCampaignFront& F){return !F.Active();});
        if(Fronts.Num()>=MaxFronts)return false;
        Fronts.AddDefaulted_GetRef().Open(Rival,Day);
        return true;
    }
};
class GLOBALCOMMAND_API FGCivilStrategy
{
public:
    static const TArray<FGCivilCountry>& Countries();
    static const TArray<FGCivilCountry>& PlayableEntities();
    static FString ResolveEntity(const FString& CountryCode);
    static TArray<FString> CoalitionMembers(const FString& EntityCode);
    static TMap<FString, FGCivilState> CreateCampaign();
    static bool Invest(FGCivilState& State, EGCivilInvestment Field);
    static bool Advance(FGCivilState& State);
    static int64 DailyIncome(const FGCivilState& State);
    static int32 DailyFood(const FGCivilState& State);
    static int32 DailyMaterials(const FGCivilState& State);
    static int32 DailyGoodsCapacity(const FGCivilState& State);
    static bool Build(FGCivilState& State, bool bFarm);
    static bool CanBuild(const FGCivilState& State, bool bFarm);
    static bool CancelBuild(FGCivilState& State, int32 Index);
    static bool Trade(FGCivilState& Buyer, FGCivilState& Seller, EGCivilResource Resource, int32 Quantity, bool bAgreement=false);
    static int32 ResourcePrice(EGCivilResource Resource);
    static int64 Stock(const FGCivilState& State, EGCivilResource Resource);
    static int32 Quote(const FGCivilState& Seller, EGCivilResource Resource, bool bAgreement=false);
    static bool CanTrade(const FGCivilState& Buyer, const FGCivilState& Seller, EGCivilResource Resource, int32 Quantity, bool bAgreement=false);
};
