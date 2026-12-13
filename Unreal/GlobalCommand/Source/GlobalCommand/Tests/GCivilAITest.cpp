#include "Misc/AutomationTest.h"
#include "GCivilAI.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCivilAITest,"GlobalCommand.Civil.AI",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FGCivilAITest::RunTest(const FString& Parameters)
{
    auto A=FGCivilStrategy::CreateCampaign(),B=A;
    FGCivilDiplomacy DA,DB;
    const FString Player=TEXT("TR");
    if(!A.Contains(Player)){AddError(TEXT("Player missing"));return false;}
    const auto Before=A.FindChecked(Player);
    int32 Decisions=0;
    for(int32 Day=0;Day<30;++Day)
    {
        const int64 PlayerTreasury=A.FindChecked(Player).Treasury;
        auto RA=FGCivilAI::Advance(A,DA,Player),RB=FGCivilAI::Advance(B,DB,Player);
        Decisions+=RA.Investments+RA.Builds+RA.Trades+RA.Relations+RA.Agreements;
        TestEqual(TEXT("Deterministic investment count"),RA.Investments,RB.Investments);
        TestEqual(TEXT("Deterministic trade count"),RA.Trades,RB.Trades);
        for(auto& Pair:A)
        {
            const auto& Other=B.FindChecked(Pair.Key);
            TestEqual(TEXT("Deterministic treasury"),Pair.Value.Treasury,Other.Treasury);
            TestTrue(TEXT("Nonnegative treasury"),Pair.Value.Treasury>=0);
        }
        TestEqual(TEXT("Player treasury unchanged by AI"),A.FindChecked(Player).Treasury,PlayerTreasury);
        for(auto& Pair:A)if(!FGCivilStrategy::Advance(Pair.Value)){AddError(TEXT("Calendar failed A"));return false;}
        for(auto& Pair:B)if(!FGCivilStrategy::Advance(Pair.Value)){AddError(TEXT("Calendar failed B"));return false;}
    }
    TestTrue(TEXT("AI performs decisions"),Decisions>0);
    TestEqual(TEXT("Player education unchanged"),A.FindChecked(Player).Education,Before.Education);
    return true;
}
#endif
