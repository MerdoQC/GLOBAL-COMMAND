#include "GMatchManager.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCMatchLifecycleTest,"GlobalCommand.Arena.MatchLifecycle",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FGCMatchLifecycleTest::RunTest(const FString& Parameters)
{
    FGMatchManager M;
    TestTrue(TEXT("Start"),M.StartArena(EGMatchMode::Air));
    TestEqual(TEXT("Eight slots"),M.Get().Slots.Num(),8);
    TestEqual(TEXT("Initial score"),M.Get().Blue,0);
    TestFalse(TEXT("No restart during match"),M.StartArena(EGMatchMode::Sea));
    TestTrue(TEXT("Award point"),M.AddPoint(0));
    TestFalse(TEXT("Invalid slot"),M.AddPoint(8));
    M.Advance(120);
    TestEqual(TEXT("Remaining"),M.Get().Remaining,180);
    FGMatchSnapshot S=M.Get();
    FGMatchManager J;
    TestTrue(TEXT("Join existing"),J.Join(S,2));
    TestEqual(TEXT("Retained score"),J.Get().Blue,1);
    TestEqual(TEXT("Retained time"),J.Get().Remaining,180);
    TestTrue(TEXT("Player takes existing slot"),J.Get().Slots[2].bPlayer);
    TestFalse(TEXT("Old player removed"),J.Get().Slots[0].bPlayer);
    J.Advance(200);
    TestTrue(TEXT("Finished"),J.GetStatus()==EGMatchStatus::Finished);
    TestEqual(TEXT("Winner"),J.Winner(),0);
    TestFalse(TEXT("No scoring after finish"),J.AddPoint(2));
    TestTrue(TEXT("Cancel original"),M.Cancel());
    TestFalse(TEXT("No scoring after cancel"),M.AddPoint(0));
    S.Slots[0].Team=5;
    TestFalse(TEXT("Reject invalid snapshot"),J.Join(S,2));
    return true;
}
#endif
