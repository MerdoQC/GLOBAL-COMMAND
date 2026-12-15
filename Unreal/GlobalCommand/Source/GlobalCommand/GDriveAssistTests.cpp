#include "GDriveAssist.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCDriveAssistTest,"GlobalCommand.Arena.DriveAssist",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FGCDriveAssistTest::RunTest(const FString&)
{
    using namespace GCDriveAssist;
    TestEqual(TEXT("Wrap positive"),Wrap(4520.),-4480.);
    TestEqual(TEXT("Wrap negative"),Wrap(-4510.),4490.);
    TestTrue(TEXT("No Water Body"),RecoverSea(false,0.));
    TestTrue(TEXT("Lost surface"),RecoverSea(true,-95.));
    TestFalse(TEXT("Near water"),RecoverSea(true,10.));
    for(int FPS:{20,30,60,120})
    {
        double Speed=600.;
        for(int Frame=0;Frame<FPS*3;++Frame)
            Speed+=ForwardAcceleration(950.,Speed)/FPS;
        TestTrue(TEXT("Stable throttle"),Speed>949. && Speed<=950.);
        for(int Frame=0;Frame<FPS*3;++Frame)
            Speed+=ForwardAcceleration(250.,Speed)/FPS;
        TestTrue(TEXT("Stable slowdown"),Speed>=250. && Speed<251.);
    }
    return true;
}
#endif
