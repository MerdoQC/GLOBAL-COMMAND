#pragma once
#include "GCivilDiplomacy.h"

// Deterministic civilian economy simulation. All values are fictional game scores.
struct FGCivilAIReport
{
    int32 Investments=0, Builds=0, Trades=0, Relations=0, Agreements=0;
};
class FGCivilAI
{
public:
    static FGCivilAIReport Advance(TMap<FString,FGCivilState>& Campaign,FGCivilDiplomacy& Diplomacy,const FString& Player)
    {
        FGCivilAIReport R;
        TArray<FString> Keys;Campaign.GetKeys(Keys);Keys.Sort();
        for(int32 I=0;I<Keys.Num();++I)
        {
            const FString& Code=Keys[I];
            if(Code==Player)continue;
            auto& S=Campaign.FindChecked(Code);
            if((S.Day+I)%7==0&&S.Treasury>=40000)
            {
                EGCivilInvestment Field=EGCivilInvestment::Education;
                if(S.Infrastructure<S.Education&&S.Infrastructure<=S.Development)Field=EGCivilInvestment::Infrastructure;
                else if(S.Development<S.Education&&S.Development<S.Infrastructure)Field=EGCivilInvestment::Development;
                if(FGCivilStrategy::Invest(S,Field))++R.Investments;
            }
            if((S.Day+I)%11==0&&S.Treasury>=60000&&S.BuildQueue.IsEmpty())
                if(FGCivilStrategy::Build(S,S.Farms<=S.Workshops))++R.Builds;
            if(Keys.Num()<2)continue;
            const FString& Partner=Keys[(I+1+S.Day%(Keys.Num()-1))%Keys.Num()];
            if(Partner==Code||Partner==Player)continue;
            auto& P=Campaign.FindChecked(Partner);
            if((S.Day+I)%13==0&&S.Treasury>=30000)
            {
                const auto Relation=Diplomacy.Get(Code,Partner);
                if(Relation.Trust<70){if(Diplomacy.Improve(Campaign,Code,Partner))++R.Relations;}
                else if(!Relation.bTradeAgreement){if(Diplomacy.SetAgreement(Campaign,Code,Partner,true))++R.Agreements;}
            }
            if((S.Day+I)%5==0&&S.Treasury>=20000)
                for(auto Resource:{EGCivilResource::Food,EGCivilResource::Materials,EGCivilResource::ConsumerGoods})
                    if(FGCivilStrategy::Stock(S,Resource)<150&&FGCivilStrategy::Stock(P,Resource)>300)
                    {
                        if(FGCivilStrategy::Trade(S,P,Resource,25,Diplomacy.Get(Code,Partner).bTradeAgreement))++R.Trades;
                        break;
                    }
        }
        return R;
    }
};
