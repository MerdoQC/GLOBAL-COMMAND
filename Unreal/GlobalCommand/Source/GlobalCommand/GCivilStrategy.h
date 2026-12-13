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
struct FGCivilState
{
    int64 Treasury = 0;
    int64 Food = 200, Materials = 200, ConsumerGoods = 100;
    int32 Farms = 1, Workshops = 1;
    int32 IncomeBonus=0, FoodBonus=0, MaterialsBonus=0, GoodsBonus=0;
    TArray<FGCivilBuildJob> BuildQueue;
    int32 Day = 1, Education = 0, Infrastructure = 0, Development = 0;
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
