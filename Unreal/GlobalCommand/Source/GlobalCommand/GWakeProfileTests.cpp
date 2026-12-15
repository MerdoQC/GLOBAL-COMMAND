#include "GWakeProfile.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCWakeFadeTest, "GlobalCommand.Graphics.WakeFade",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGCWakeFadeTest::RunTest(const FString&)
{
    for(const float SpeedRatio : {0.f, .2f, .6f, 1.f})
    {
        float Previous=SpeedRatio;
        for(int32 Frame=0;Frame<=240;++Frame)
        {
            const auto Sample=FGWakeProfile::Sample(Frame/60.f,SpeedRatio);
            TestTrue(TEXT("Opacity decreases and remains valid"),Sample.Opacity>=0.f && Sample.Opacity<=Previous);
            TestTrue(TEXT("Nonnegative width"),Sample.Width>=0.f);
            Previous=Sample.Opacity;
        }
        TestEqual(TEXT("Expired wake is transparent"),Previous,0.f);
    }
    return true;
}
#endif
