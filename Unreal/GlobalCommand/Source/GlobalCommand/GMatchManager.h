#pragma once
#include "CoreMinimal.h"

// Standalone fictional arcade match state. No country identifiers or military data.
enum class EGMatchMode : uint8 { Air, Ground, Sea, Infantry };
enum class EGMatchEntry : uint8 { Arena, CampaignJoin };
enum class EGMatchStatus : uint8 { Ready, Running, Finished, Cancelled };
struct FGMatchSlot
{
    FString Name;
    int32 Team=0;
    bool bPlayer=false;
    int32 Condition=100;
    int32 Points=0;
};
struct FGMatchSnapshot
{
    FGuid Id;
    EGMatchMode Mode=EGMatchMode::Air;
    int32 Remaining=300;
    int32 Blue=0, Red=0;
    TArray<FGMatchSlot> Slots;
};
class FGMatchManager
{
    FGMatchSnapshot State;
    EGMatchStatus Status=EGMatchStatus::Ready;
    EGMatchEntry Entry=EGMatchEntry::Arena;
public:
    const FGMatchSnapshot& Get() const {return State;}
    EGMatchStatus GetStatus() const {return Status;}
    EGMatchEntry GetEntry() const {return Entry;}
    bool StartArena(EGMatchMode Mode)
    {
        if(Status==EGMatchStatus::Running||uint8(Mode)>uint8(EGMatchMode::Infantry))return false;
        State=FGMatchSnapshot{};State.Id=FGuid::NewGuid();State.Mode=Mode;
        for(int32 I=0;I<8;++I)
        {
            FGMatchSlot S;S.Team=I/4;S.bPlayer=I==0;
            S.Name=I==0?TEXT("Player"):FString::Printf(TEXT("Bot %d"),I);
            State.Slots.Add(S);
        }
        Entry=EGMatchEntry::Arena;Status=EGMatchStatus::Running;return true;
    }
    bool Join(const FGMatchSnapshot& Snapshot,int32 SlotIndex)
    {
        if(Status==EGMatchStatus::Running||!Snapshot.Id.IsValid()||Snapshot.Remaining<=0||Snapshot.Remaining>300||
           Snapshot.Blue<0||Snapshot.Red<0||Snapshot.Blue>100000||Snapshot.Red>100000||
           uint8(Snapshot.Mode)>uint8(EGMatchMode::Infantry)||Snapshot.Slots.Num()!=8||
           !Snapshot.Slots.IsValidIndex(SlotIndex)||Snapshot.Slots[SlotIndex].Condition<=0)return false;
        int32 Teams[2]={0,0};
        for(const auto& S:Snapshot.Slots)
        {
            if(S.Team<0||S.Team>1||S.Condition<0||S.Condition>100||S.Points<0||S.Points>100000)return false;
            ++Teams[S.Team];
        }
        if(Teams[0]!=4||Teams[1]!=4)return false;
        State=Snapshot;
        for(int32 I=0;I<8;++I)State.Slots[I].bPlayer=(I==SlotIndex);
        Entry=EGMatchEntry::CampaignJoin;Status=EGMatchStatus::Running;return true;
    }
    bool AddPoint(int32 SlotIndex)
    {
        if(Status!=EGMatchStatus::Running||!State.Slots.IsValidIndex(SlotIndex))return false;
        auto& S=State.Slots[SlotIndex];
        if(S.Condition<=0||S.Points>=100000)return false;
        int32& Score=S.Team==0?State.Blue:State.Red;
        if(Score>=100000)return false;
        ++S.Points;++Score;return true;
    }
    void Advance(int32 Seconds)
    {
        if(Status!=EGMatchStatus::Running||Seconds<=0)return;
        State.Remaining-=FMath::Min(Seconds,State.Remaining);
        if(State.Remaining==0)Status=EGMatchStatus::Finished;
    }
    bool Cancel()
    {
        if(Status!=EGMatchStatus::Running)return false;
        Status=EGMatchStatus::Cancelled;return true;
    }
    int32 Winner() const {return Status!=EGMatchStatus::Finished||State.Blue==State.Red?-1:(State.Blue>State.Red?0:1);}
};
