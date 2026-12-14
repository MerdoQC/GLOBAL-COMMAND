#include "GArenaClimate.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGClimateTest,"GlobalCommand.Arena.Climate",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FGClimateTest::RunTest(const FString& Parameters)
{
    for(int32 Arena=0;Arena<3;++Arena)
    {
        bool bWet=false,bDry=false,bNight=false,bDay=false;
        for(int32 T=0;T<180;++T)
        {
            const auto Sky=FGArenaClimate::Sample(T,Arena);
            bWet|=Sky.Rain>.9f;
            bDry|=Sky.Rain==0.f;
            bNight|=Sky.Daylight==0.f;
            bDay|=Sky.Daylight==1.f;
            TestTrue(TEXT("Swell stays bounded"),FMath::Abs(Sky.Swell(T,4300,-3900))<=12.001f);
            TestTrue(TEXT("Weather repeats"),FMath::Abs(Sky.Rain-FGArenaClimate::Sample(T+180,Arena).Rain)<.001f);
        }
        TestTrue(TEXT("Full cycle"),bWet&&bDry&&bNight&&bDay);
    }
    return true;
}
#endif
