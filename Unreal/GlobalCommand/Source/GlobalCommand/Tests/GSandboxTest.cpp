#include "Misc/AutomationTest.h"
#include "GSandbox.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGSandboxTest,"GlobalCommand.Sandbox.Commands",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FGSandboxTest::RunTest(const FString& Parameters)
{
    FGSandbox S;
    auto Campaign=FGCivilStrategy::CreateCampaign();
    const auto Before=Campaign.FindChecked(TEXT("TR"));
    TestTrue(TEXT("Default god mode"),S.bGod);
    S.Execute(TEXT("MONEY 1000"));
    TestEqual(TEXT("Money added"),S.Money,int64(1001000));
    S.Execute(TEXT("MONEY -1"));
    TestEqual(TEXT("Negative rejected"),S.Money,int64(1001000));
    S.Execute(TEXT("GODMODE"));
    TestFalse(TEXT("God mode disabled"),S.bGod);
    TestTrue(TEXT("Queued build"),S.Build());
    TestEqual(TEXT("Pending"),S.Pending,1);
    S.Advance();
    TestEqual(TEXT("Finished facility"),S.Facilities,2);
    TestEqual(TEXT("Empty queue"),S.Pending,0);
    S.Execute(TEXT("MAXDIPLOMACY"));
    TestEqual(TEXT("Fictional diplomacy score"),S.Diplomacy,100);
    S.Execute(TEXT("NOCOOLDOWN"));
    TestTrue(TEXT("Immediate build"),S.Build());
    TestEqual(TEXT("Immediate facility"),S.Facilities,3);
    S.Facilities=99;S.Pending=1;
    TestFalse(TEXT("Capacity includes queue"),S.Build());
    S.Execute(TEXT("RESET"));
    TestEqual(TEXT("Reset facilities"),S.Facilities,1);
    TestEqual(TEXT("Normal treasury untouched"),Campaign.FindChecked(TEXT("TR")).Treasury,Before.Treasury);
    return true;
}
#endif
