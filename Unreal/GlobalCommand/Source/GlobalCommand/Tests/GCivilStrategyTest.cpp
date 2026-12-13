#include "GCivilStrategy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCivilStrategyTest, "GlobalCommand.CivilStrategy.Campaign", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FGCivilStrategyTest::RunTest(const FString& Parameters)
{
    auto States = FGCivilStrategy::CreateCampaign();
    TestEqual(TEXT("Country count"), States.Num(), 195);
    auto* Turkey = States.Find(TEXT("TR"));
    auto* USA = States.Find(TEXT("US"));
    if (!Turkey || !USA) { AddError(TEXT("Missing countries")); return false; }
    const FGCivilState Other = *USA;
    const int64 Before = Turkey->Treasury;
    const int32 Education = Turkey->Education;
    TestTrue(TEXT("Investment"), FGCivilStrategy::Invest(*Turkey, EGCivilInvestment::Education));
    TestEqual(TEXT("Investment cost"), Turkey->Treasury, Before - 10000);
    TestEqual(TEXT("Education improvement"), Turkey->Education, FMath::Min(100, Education + 5));
    TestEqual(TEXT("Independent budgets"), USA->Treasury, Other.Treasury);
    TestEqual(TEXT("Independent education"), USA->Education, Other.Education);
    const int64 Income = 1000 + Turkey->Development * 50;
    const int64 Start = Turkey->Treasury;
    TestTrue(TEXT("Advance day"), FGCivilStrategy::Advance(*Turkey));
    TestEqual(TEXT("Calendar"), Turkey->Day, 2);
    TestEqual(TEXT("Income"), Turkey->Treasury, Start + Income);
    Turkey->Treasury = 0;
    TestFalse(TEXT("Insufficient budget"), FGCivilStrategy::Invest(*Turkey, EGCivilInvestment::Education));
    Turkey->Treasury = 50000;
    Turkey->Education = 100;
    TestFalse(TEXT("Maximum score"), FGCivilStrategy::Invest(*Turkey, EGCivilInvestment::Education));
    TestEqual(TEXT("Rejected investment cost"), Turkey->Treasury, int64(50000));
    return true;
}
#endif
