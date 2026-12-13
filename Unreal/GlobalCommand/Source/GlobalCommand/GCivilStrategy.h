#pragma once
#include "CoreMinimal.h"

// Civilian scenario only. Scores and credits are fictional game values.
struct FGCivilCountry
{
    FString Code, Name, Capital, Region;
};
enum class EGCivilInvestment : uint8 { Education, Infrastructure, Development };
struct FGCivilState
{
    int64 Treasury = 0;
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
};
