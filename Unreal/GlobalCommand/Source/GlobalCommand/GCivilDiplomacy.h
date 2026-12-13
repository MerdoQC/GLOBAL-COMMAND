#pragma once
#include "CoreMinimal.h"
#include "GCivilStrategy.h"

struct FGCivilRelation
{
    int32 Trust=50;
    bool bTradeAgreement=false;
};
class FGCivilDiplomacy
{
    TMap<FString,FGCivilRelation> Relations;
    static FString Key(const FString& A,const FString& B)
    { return A<B ? A+TEXT("|")+B : B+TEXT("|")+A; }
public:
    FGCivilRelation Get(const FString& A,const FString& B) const
    {
        const auto* Value=Relations.Find(Key(A,B));
        return Value?*Value:FGCivilRelation{};
    }
    bool Improve(TMap<FString,FGCivilState>& Campaign,const FString& A,const FString& B)
    {
        auto* State=Campaign.Find(A);
        if(A==B || !State || !Campaign.Contains(B) || State->Treasury<5000 || Get(A,B).Trust>=100) return false;
        auto& R=Relations.FindOrAdd(Key(A,B));
        State->Treasury-=5000;
        R.Trust=FMath::Min(100,R.Trust+10);
        return true;
    }
    bool SetAgreement(const TMap<FString,FGCivilState>& Campaign,const FString& A,const FString& B,bool bEnable)
    {
        if(A==B || !Campaign.Contains(A) || !Campaign.Contains(B)) return false;
        const auto R=Get(A,B);
        if(R.bTradeAgreement==bEnable || (bEnable && R.Trust<70)) return false;
        Relations.FindOrAdd(Key(A,B)).bTradeAgreement=bEnable;
        return true;
    }
};
