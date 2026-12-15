#include "GFlightMotion.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGFlightMotionTest,"GlobalCommand.Arena.FlightMotion",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FGFlightMotionTest::RunTest(const FString& Parameters)
{
    for(int32 FPS:{30,60,120})
    {
        FGFlightMotion M;
        for(int32 I=0;I<FPS;++I)M.Advance(1.f/FPS,1,1,1);
        TestTrue(TEXT("Smooth acceleration"),M.Speed>.89f&&M.Speed<.9f);
        TestTrue(TEXT("Banked turn"),M.Bank>36&&M.Heading>48&&M.Heading<50);
        TestEqual(TEXT("Pitch cap"),M.Pitch,35.f);
        for(int32 I=0;I<2*FPS;++I)M.Advance(1.f/FPS,0,0,-1);
        TestTrue(TEXT("Recover roll and slow down"),M.Bank<.01f&&M.Speed<.12f);
    }
    return true;
}
#endif
