#include "GCivilStrategy.h"
#include "GCivilDiplomacy.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCivilStrategyTest, "GlobalCommand.CivilStrategy.Campaign", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FGCivilStrategyTest::RunTest(const FString& Parameters)
{
    auto States = FGCivilStrategy::CreateCampaign();
    TestEqual(TEXT("Atlas country count"), FGCivilStrategy::Countries().Num(), 195);
    TestEqual(TEXT("Playable entity count"), States.Num(), 176);
    TestEqual(TEXT("Entity directory count"), FGCivilStrategy::PlayableEntities().Num(), 176);
    TestEqual(TEXT("European coalition mapping"), FGCivilStrategy::ResolveEntity(TEXT("AD")), FString(TEXT("EMU")));
    TestEqual(TEXT("Pacific membership"), FGCivilStrategy::CoalitionMembers(TEXT("PIC")).Num(), 8);
    TestTrue(TEXT("Independent Singapore"), States.Contains(TEXT("SG")));
    TestFalse(TEXT("No duplicate member budget"), States.Contains(TEXT("AD")));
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
    FGCivilState Buyer, Seller;
    Buyer.Treasury=10000;
    Seller.Treasury=5000;
    Seller.Food=200;
    TestEqual(TEXT("Normal price"),FGCivilStrategy::Quote(Seller,EGCivilResource::Food),30);
    const int64 TotalMoney=Buyer.Treasury+Seller.Treasury;
    const int64 TotalFood=Buyer.Food+Seller.Food;
    TestTrue(TEXT("Trade accepted"),FGCivilStrategy::Trade(Buyer,Seller,EGCivilResource::Food,10));
    TestEqual(TEXT("Money conserved"),Buyer.Treasury+Seller.Treasury,TotalMoney);
    TestEqual(TEXT("Food conserved"),Buyer.Food+Seller.Food,TotalFood);
    TestEqual(TEXT("Buyer cost"),Buyer.Treasury,int64(9700));
    TestFalse(TEXT("Reject excessive quantity"),FGCivilStrategy::Trade(Buyer,Seller,EGCivilResource::Food,1000));
    TestFalse(TEXT("Reject self trade"),FGCivilStrategy::Trade(Buyer,Buyer,EGCivilResource::Food,1));
    Seller.Food=400;
    TestEqual(TEXT("Surplus price"),FGCivilStrategy::Quote(Seller,EGCivilResource::Food),15);
    Seller.Food=0;
    TestEqual(TEXT("Scarcity price"),FGCivilStrategy::Quote(Seller,EGCivilResource::Food),45);
    TestFalse(TEXT("Empty stock"),FGCivilStrategy::CanTrade(Buyer,Seller,EGCivilResource::Food,1));
    FGCivilState Construction;
    Construction.Treasury=100000;
    TestTrue(TEXT("Queue farm"),FGCivilStrategy::Build(Construction,true));
    TestTrue(TEXT("Queue workshop"),FGCivilStrategy::Build(Construction,false));
    TestEqual(TEXT("Reserved credits"),Construction.Treasury,int64(60000));
    TestEqual(TEXT("Reserved materials"),Construction.Materials,int64(100));
    TestEqual(TEXT("No instant facility"),Construction.Farms,1);
    TestTrue(TEXT("First construction day"),FGCivilStrategy::Advance(Construction));
    TestEqual(TEXT("Remaining days"),Construction.BuildQueue[0].DaysLeft,2);
    TestEqual(TEXT("Waiting job does not progress"),Construction.BuildQueue[1].DaysLeft,5);
    const int64 RefundStart=Construction.Treasury;
    TestTrue(TEXT("Cancel waiting job"),FGCivilStrategy::CancelBuild(Construction,1));
    TestEqual(TEXT("Full refund"),Construction.Treasury,RefundStart+20000);
    TestTrue(TEXT("Second construction day"),FGCivilStrategy::Advance(Construction));
    TestTrue(TEXT("Third construction day"),FGCivilStrategy::Advance(Construction));
    TestEqual(TEXT("Completed farm"),Construction.Farms,2);
    TestEqual(TEXT("Queue empty"),Construction.BuildQueue.Num(),0);
    FGCivilDiplomacy Diplomacy;
    TestFalse(TEXT("Neutral agreement rejected"),Diplomacy.SetAgreement(States,TEXT("TR"),TEXT("US"),true));
    TestTrue(TEXT("Improve relationship"),Diplomacy.Improve(States,TEXT("TR"),TEXT("US")));
    TestTrue(TEXT("Improve relationship again"),Diplomacy.Improve(States,TEXT("TR"),TEXT("US")));
    TestEqual(TEXT("Symmetric trust"),Diplomacy.Get(TEXT("US"),TEXT("TR")).Trust,70);
    TestTrue(TEXT("Agreement accepted"),Diplomacy.SetAgreement(States,TEXT("TR"),TEXT("US"),true));
    TestTrue(TEXT("Symmetric agreement"),Diplomacy.Get(TEXT("US"),TEXT("TR")).bTradeAgreement);
    Seller.Food=200;
    TestEqual(TEXT("Agreement discount"),FGCivilStrategy::Quote(Seller,EGCivilResource::Food,true),27);
    return true;
}
#endif
