#include "GVisualMotion.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGVisualMotionTest,"GlobalCommand.Arena.VisualMotion",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FGVisualMotionTest::RunTest(const FString&)
{
    using namespace GCVisualMotion;
    for(bool AlongY:{false,true})for(bool Reversed:{false,true})
    {
        FProfile Profile;
        for(double Side:{-1.,1.})
        {
            Profile.Add(Reversed?-.9:.9,Side,0.);
            Profile.Add(Reversed?.9:-.9,Side*4.,0.);
        }
        float Yaw=0.f;
        TestTrue(TEXT("Unequal ends resolve"),Profile.Resolve(AlongY,true,Yaw));
        const double Corrected=(AlongY?90.:0.)+(Reversed?180.:0.)+Yaw;
        TestTrue(TEXT("Nose points forward"),std::abs(std::remainder(Corrected,360.))<.001);
    }
    FProfile Box;
    Box.Add(-1.,1.,0.);Box.Add(1.,1.,0.);
    float Result=0.f;
    TestFalse(TEXT("Symmetry is ambiguous"),Box.Resolve(false,false,Result));
    TestEqual(TEXT("Diagonal boundary"),Travel(9.,0.,2.,3.,10.),.5);
    TestEqual(TEXT("Move back from edge"),Travel(10.,0.,-2.,0.,10.),1.);
    TestEqual(TEXT("No sideways slide"),Travel(-10.,0.,-1.,3.,10.),0.);
    for(int FPS:{20,30,60,120})
    {
        float Rate=0.f,Angle=0.f;
        for(int I=0;I<FPS;++I)Angle+=TurnStep(Rate,48.f,1.f/FPS);
        TestTrue(TEXT("Same integrated turn"),std::abs(Angle-(48.-16.*(1.-std::exp(-3.))))<.001);
        const float Before=Rate;
        TurnStep(Rate,0.f,.1f);
        TestTrue(TEXT("Smooth release"),Rate>0.f && Rate<Before);
    }
    return true;
}
#endif
