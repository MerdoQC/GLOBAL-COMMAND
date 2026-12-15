#pragma once
#include "GMatchManager.h"

// Authored fictional game inventories and fictional map capabilities only.
// No real country inventory, military intelligence, or operational data.
struct FGScenarioEquipment
{
    EGMatchMode Mode=EGMatchMode::Infantry;
    FString VehicleId;
};
struct FGScenarioRules
{
    bool bLand=true;
    bool bWater=false;
    bool bAir=true;
    TArray<FGScenarioEquipment> Equipment;
    bool Allows(EGMatchMode Mode) const
    {
        switch(Mode)
        {
            case EGMatchMode::Air:return bAir;
            case EGMatchMode::Sea:return bWater;
            case EGMatchMode::Ground:
            case EGMatchMode::Infantry:return bLand;
            default:return false;
        }
    }
    TArray<FGScenarioEquipment> Available() const
    {
        TArray<FGScenarioEquipment> Result;
        TSet<FString> Seen;
        for(const auto& Item:Equipment)
        {
            if(!Allows(Item.Mode)||Item.VehicleId.IsEmpty()||Seen.Contains(Item.VehicleId))continue;
            Seen.Add(Item.VehicleId);Result.Add(Item);
        }
        return Result;
    }
};
enum class EGScenarioPlayerState : uint8 { Waiting, Assigned, Selecting, Ended };
class FGScenarioParticipation
{
    FGScenarioRules Rules;
    EGScenarioPlayerState State=EGScenarioPlayerState::Waiting;
    FGuid ScenarioId;
    FString AssignedId;
    int64 Reentries=0;
public:
    EGScenarioPlayerState GetState() const{return State;}
    const FString& GetAssignedId() const{return AssignedId;}
    int64 GetReentries() const{return Reentries;}
    TArray<FGScenarioEquipment> Choices() const
    {
        return State==EGScenarioPlayerState::Selecting?Rules.Available():TArray<FGScenarioEquipment>{};
    }
    bool Begin(const FGuid& Id,const FGScenarioRules& InRules,int32 Seed)
    {
        if(State==EGScenarioPlayerState::Assigned||State==EGScenarioPlayerState::Selecting||!Id.IsValid())return false;
        const auto Options=InRules.Available();
        if(Options.IsEmpty())return false;
        Rules=InRules;ScenarioId=Id;Reentries=0;
        FRandomStream Random(Seed);
        AssignedId=Options[Random.RandRange(0,Options.Num()-1)].VehicleId;
        State=EGScenarioPlayerState::Assigned;return true;
    }
    bool VehicleLost()
    {
        if(State!=EGScenarioPlayerState::Assigned)return false;
        AssignedId.Reset();State=EGScenarioPlayerState::Selecting;return true;
    }
    bool Rejoin(const FString& VehicleId)
    {
        if(State!=EGScenarioPlayerState::Selecting)return false;
        for(const auto& Item:Rules.Available())
        {
            if(Item.VehicleId!=VehicleId)continue;
            AssignedId=VehicleId;
            // Unlimited retries; equipment definitions are not depleted.
            if(Reentries<MAX_int64)++Reentries;
            State=EGScenarioPlayerState::Assigned;return true;
        }
        return false;
    }
    void End(const FGuid& Id)
    {
        if(Id!=ScenarioId||!Id.IsValid())return;
        AssignedId.Reset();State=EGScenarioPlayerState::Ended;
    }
};
