#include "GCivilSave.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/MemoryReader.h"

namespace
{
FString SavePath(){return FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("SaveGames"),TEXT("CivilCampaign.gcs"));}
constexpr int32 Magic=0x47435331, Version=4;
constexpr int64 Limit=1000000000000000LL;
// Check the serialized FString length before allowing allocation.
bool ReadShortString(FMemoryReader& Ar,FString& Out)
{
    const int64 Pos=Ar.Tell();
    if(Ar.TotalSize()-Pos<4)return false;
    int32 Count=0;
    Ar<<Count;
    if(Ar.IsError()||Count < -64||Count > 64)return false;
    const int64 Bytes=Count<0?int64(-Count)*2:int64(Count);
    if(Bytes>Ar.TotalSize()-Ar.Tell())return false;
    Ar.Seek(Pos);
    Ar<<Out;
    return !Ar.IsError();
}
void StateFields(FArchive& Ar,FGCivilState& S)
{
    Ar<<S.Treasury<<S.Food<<S.Materials<<S.ConsumerGoods<<S.Farms<<S.Workshops;
    Ar<<S.Day<<S.Education<<S.Infrastructure<<S.Development;
}
bool Valid(const FGCivilState& S)
{
    if(S.Treasury<0||S.Treasury>Limit||S.Food<0||S.Food>Limit||S.Materials<0||S.Materials>Limit||S.ConsumerGoods<0||S.ConsumerGoods>Limit) return false;
    if(S.Day<1||S.Day>=MAX_int32||S.Education<0||S.Education>100||S.Infrastructure<0||S.Infrastructure>100||S.Development<0||S.Development>100) return false;
    if(S.Farms<1||S.Farms>100||S.Workshops<1||S.Workshops>100||S.BuildQueue.Num()>5) return false;
    int32 Farms=S.Farms, Workshops=S.Workshops;
    for(int32 I=0;I<S.BuildQueue.Num();++I)
    {
        const auto& J=S.BuildQueue[I];
        const int32 Duration=J.bFarm?3:5;
        if(J.DaysLeft<1||J.DaysLeft>Duration||(I>0&&J.DaysLeft!=Duration)) return false;
        if(J.bFarm) ++Farms; else ++Workshops;
    }
    return Farms<=100&&Workshops<=100;
}
}
bool FGCivilSave::Save(const TMap<FString,FGCivilState>& States,const FGCivilDiplomacy& Diplomacy,const FString& Selected)
{
    return SaveTo(SavePath(),States,Diplomacy,Selected);
}
bool FGCivilSave::SaveTo(const FString& Path,const TMap<FString,FGCivilState>& States,const FGCivilDiplomacy& Diplomacy,const FString& Selected)
{
    if(Path.IsEmpty())return false;
    const auto& Entities=FGCivilStrategy::PlayableEntities();
    if(States.Num()!=Entities.Num()||!States.Contains(Selected)) return false;
    TArray<uint8> Bytes;
    FMemoryWriter Ar(Bytes,true);
    int32 M=Magic,V=Version,Count=Entities.Num();
    FString Selection=Selected;
    Ar<<M<<V<<Count<<Selection;
    const int32 Day=States.FindChecked(Selected).Day;
    for(const auto& E:Entities)
    {
        const auto* Original=States.Find(E.Code);
        if(!Original||!Valid(*Original)||Original->Day!=Day) return false;
        auto S=*Original;
        FString Code=E.Code;
        Ar<<Code;
        StateFields(Ar,S);
        int32 FrontCount=S.Fronts.Num();
        if(FrontCount>FGCivilState::MaxFronts)return false;
        Ar<<FrontCount;
        TSet<FString> Opponents;
        for(auto& F:S.Fronts)
        {
            if(!F.Valid()||F.Rival==Code||!States.Contains(F.Rival)||Opponents.Contains(F.Rival))return false;
            Opponents.Add(F.Rival);
            Ar<<F.Rival<<F.Seconds<<F.Blue<<F.Red;
        }
        int32 N=S.BuildQueue.Num(); Ar<<N;
        for(auto& J:S.BuildQueue){uint8 Farm=J.bFarm?1:0;Ar<<Farm<<J.DaysLeft;}
    }
    TArray<FString> RelationKeys;
    Diplomacy.Entries().GetKeys(RelationKeys);
    RelationKeys.Sort();
    int32 N=RelationKeys.Num();Ar<<N;
    FGCivilDiplomacy Validated;
    for(const FString& RelationKey:RelationKeys)
    {
        FString Key=RelationKey,A,B;
        const auto& Relation=Diplomacy.Entries().FindChecked(Key);
        int32 Trust=Relation.Trust;uint8 Agreement=Relation.bTradeAgreement?1:0;
        if(!Key.Split(TEXT("|"),&A,&B)||!Validated.Restore(States,A,B,Trust,Agreement==1))return false;
        Ar<<Key<<Trust<<Agreement;
    }
    TArray<FString> DebtKeys;Diplomacy.DebtEntries().GetKeys(DebtKeys);DebtKeys.Sort();
    int32 DebtCount=DebtKeys.Num();Ar<<DebtCount;
    for(const auto& K:DebtKeys)
    {
        FString Key=K,A,B;int64 Amount=Diplomacy.DebtEntries().FindChecked(K);
        if(!Key.Split(TEXT("|"),&A,&B)||!Validated.RestoreDebt(States,A,B,Amount))return false;
        Ar<<Key<<Amount;
    }
    Ar.Close();
    if(Ar.IsError()||Bytes.Num()>2*1024*1024) return false;
    const FString Temp=Path+TEXT(".tmp");
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
    if(!FFileHelper::SaveArrayToFile(Bytes,*Temp)) return false;
    // Keep the previous valid file if the temporary write fails.
    if(IFileManager::Get().FileExists(*Path) && IFileManager::Get().Copy(*(Path+TEXT(".bak")),*Path,true)!=COPY_OK) return false;
    return IFileManager::Get().Move(*Path,*Temp,true,true,false,true);
}
bool FGCivilSave::Load(TMap<FString,FGCivilState>& States,FGCivilDiplomacy& Diplomacy,FString& Selected)
{
    return LoadFrom(SavePath(),States,Diplomacy,Selected);
}
bool FGCivilSave::LoadFrom(const FString& Path,TMap<FString,FGCivilState>& States,FGCivilDiplomacy& Diplomacy,FString& Selected)
{
    const int64 Size=IFileManager::Get().FileSize(*Path);
    if(Size<=0||Size>2*1024*1024) return false;
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*Path)) return false;
    FMemoryReader Ar(Bytes,true);
    int32 M=0,V=0,Count=0; FString Selection;
    Ar<<M<<V<<Count;
    if(Ar.IsError()||M!=Magic||(V<1||V>Version)) return false;
    auto Next=FGCivilStrategy::CreateCampaign();
    if(Count!=Next.Num()) return false;
    if(!ReadShortString(Ar,Selection)||!Next.Contains(Selection)) return false;
    TSet<FString> Seen;
    int32 Day=0;
    for(int32 I=0;I<Count;++I)
    {
        FString Code; if(!ReadShortString(Ar,Code))return false;
        auto* S=Next.Find(Code);
        if(Ar.IsError()||!S||Seen.Contains(Code)) return false;
        Seen.Add(Code);
        StateFields(Ar,*S);
        int32 FrontCount=V==3?1:0;
        if(V>=4)Ar<<FrontCount;
        if(Ar.IsError()||FrontCount<0||FrontCount>FGCivilState::MaxFronts)return false;
        TSet<FString> Opponents;
        for(int32 J=0;J<FrontCount;++J)
        {
            FGCampaignFront F;
            if(!ReadShortString(Ar,F.Rival))return false;
            Ar<<F.Seconds<<F.Blue<<F.Red;
            if(Ar.IsError()||!F.Valid())return false;
            if(V==3&&F.Rival.IsEmpty())continue;
            if((V==3&&Code!=Selection)||F.Rival==Code||!Next.Contains(F.Rival)||Opponents.Contains(F.Rival))return false;
            Opponents.Add(F.Rival);
            S->Fronts.Add(F);
        }
        int32 N=0;Ar<<N;
        if(Ar.IsError()||N<0||N>5) return false;
        for(int32 J=0;J<N;++J)
        {
            uint8 Farm=0;int32 Remaining=0;Ar<<Farm<<Remaining;
            if(Ar.IsError()||Farm>1) return false;
            S->BuildQueue.Add(FGCivilBuildJob{Farm==1,Remaining});
        }
        if(!Valid(*S)||(Day!=0&&Day!=S->Day)) return false;
        Day=S->Day;
    }
    FGCivilDiplomacy NextDiplomacy;
    int32 N=0;Ar<<N;
    if(Ar.IsError()||N<0||N>Count*(Count-1)/2) return false;
    for(int32 I=0;I<N;++I)
    {
        FString Key,A,B;int32 Trust=0;uint8 Agreement=0;
        if(!ReadShortString(Ar,Key))return false;
        Ar<<Trust<<Agreement;
        if(Ar.IsError()||Agreement>1||!Key.Split(TEXT("|"),&A,&B)||!NextDiplomacy.Restore(Next,A,B,Trust,Agreement==1)) return false;
    }
    if(V>=2)
    {
        int32 DebtCount=0;Ar<<DebtCount;
        if(Ar.IsError()||DebtCount<0||DebtCount>Count*(Count-1))return false;
        for(int32 I=0;I<DebtCount;++I)
        {
            FString K,A,B;int64 Amount=0;
            if(!ReadShortString(Ar,K))return false;
            Ar<<Amount;
            if(Ar.IsError()||!K.Split(TEXT("|"),&A,&B)||!NextDiplomacy.RestoreDebt(Next,A,B,Amount))return false;
        }
    }
    if(Ar.IsError()||Ar.Tell()!=Ar.TotalSize()) return false;
    States=MoveTemp(Next);Diplomacy=MoveTemp(NextDiplomacy);Selected=MoveTemp(Selection);
    return true;
}
