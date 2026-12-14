#include "GScenarioParticipation.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "GCivilStrategy.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCScenarioParticipationTest,"GlobalCommand.Arena.ScenarioParticipation",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FGCScenarioParticipationTest::RunTest(const FString& Parameters)
{
    FGScenarioRules Rules;
    Rules.Equipment.Add({EGMatchMode::Ground,TEXT("Terra")});
    Rules.Equipment.Add({EGMatchMode::Sea,TEXT("Wave")});
    Rules.Equipment.Add({EGMatchMode::Infantry,TEXT("Scout")});
    TestEqual(TEXT("Land map excludes sea; no aircraft defined"),Rules.Available().Num(),2);
    FGScenarioParticipation P;
    const FGuid Id=FGuid::NewGuid();
    TestTrue(TEXT("Automatic assignment"),P.Begin(Id,Rules,42));
    TestTrue(TEXT("Initial eligible vehicle"),P.GetAssignedId()==TEXT("Terra")||P.GetAssignedId()==TEXT("Scout"));
    for(int32 I=0;I<100;++I)
    {
        if(!P.VehicleLost()||P.Rejoin(TEXT("Wave"))||!P.Rejoin(TEXT("Terra")))
        {AddError(TEXT("Reentry or eligibility failed"));return false;}
    }
    TestEqual(TEXT("Retries not depleted"),P.GetReentries(),int64(100));
    TestTrue(TEXT("Loss before end"),P.VehicleLost());
    P.End(Id);
    TestFalse(TEXT("No rejoin after end"),P.Rejoin(TEXT("Scout")));
    TestEqual(TEXT("No choices after end"),P.Choices().Num(),0);
    FGScenarioRules Empty;
    TestFalse(TEXT("No eligible equipment"),P.Begin(FGuid::NewGuid(),Empty,1));
    FGCampaignFront Front;
    Front.Open(TEXT("CF"),1);
    TestFalse(TEXT("Inland pair"),Front.SeaOpen(TEXT("TD")));
    TestFalse(TEXT("Restricted air profile"),Front.AirOpen(TEXT("TD")));
    Front.Open(TEXT("GR"),2);
    TestTrue(TEXT("Coastal pair"),Front.SeaOpen(TEXT("TR")));
    TestFalse(TEXT("Inland player"),Front.SeaOpen(TEXT("AT")));
    TestTrue(TEXT("Air enabled"),Front.AirOpen(TEXT("TR")));
    Front.SimulateDay(3);
    TestEqual(TEXT("Day clock"),Front.Seconds,120);
    Front.Seconds=17;
    Front.SimulateDay(4);
    TestFalse(TEXT("Partial day completes"),Front.Active());
    const int32 FinalScore=Front.Blue;
    Front.SimulateDay(5);
    TestEqual(TEXT("Final score frozen"),Front.Blue,FinalScore);
    Front.Seconds=301;
    TestFalse(TEXT("Corrupt clock"),Front.Valid());
    return true;
}
#endif
