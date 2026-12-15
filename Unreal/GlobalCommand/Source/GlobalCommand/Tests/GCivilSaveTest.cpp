#include "GCivilSave.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCivilSaveTest,"GlobalCommand.CivilStrategy.SaveRoundTrip",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FGCivilSaveTest::RunTest(const FString& Parameters)
{
    const FString Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation"),FGuid::NewGuid().ToString());
    const FString Path=FPaths::Combine(Dir,TEXT("TestCampaign.gcs"));
    auto Original=FGCivilStrategy::CreateCampaign();
    FGCivilDiplomacy Diplomacy;
    if(!Original.Contains(TEXT("TR"))||!Original.Contains(TEXT("US"))) {AddError(TEXT("Missing test entities"));return false;}
    auto& TR=Original.FindChecked(TEXT("TR"));
    TR.Treasury=250000;
    TestTrue(TEXT("Construction queued"),FGCivilStrategy::Build(TR,true));
    TestTrue(TEXT("Restore agreement"),Diplomacy.Restore(Original,TEXT("TR"),TEXT("US"),80,true));
    for(auto& Pair:Original)TestTrue(TEXT("Advance campaign day"),FGCivilStrategy::Advance(Pair.Value));
    const bool Saved=FGCivilSave::SaveTo(Path,Original,Diplomacy,TEXT("TR"));
    TestTrue(TEXT("Save isolated campaign"),Saved);
    auto Loaded=FGCivilStrategy::CreateCampaign();
    FGCivilDiplomacy Restored;
    FString Selection=TEXT("US");
    if(Saved&&TestTrue(TEXT("Load isolated campaign"),FGCivilSave::LoadFrom(Path,Loaded,Restored,Selection)))
    {
        TestEqual(TEXT("Selection"),Selection,FString(TEXT("TR")));
        TestEqual(TEXT("Country count"),Loaded.Num(),Original.Num());
        for(const auto& Pair:Original)
        {
            const auto* S=Loaded.Find(Pair.Key);
            if(!S){AddError(TEXT("Missing loaded entity: ")+Pair.Key);continue;}
            const auto& Expected=Pair.Value;
            TestEqual(TEXT("Day"),S->Day,Expected.Day);
            TestEqual(TEXT("Treasury"),S->Treasury,Expected.Treasury);
            TestEqual(TEXT("Food"),S->Food,Expected.Food);
            TestEqual(TEXT("Materials"),S->Materials,Expected.Materials);
            TestEqual(TEXT("Goods"),S->ConsumerGoods,Expected.ConsumerGoods);
            TestEqual(TEXT("Queue count"),S->BuildQueue.Num(),Expected.BuildQueue.Num());
            for(int32 I=0;I<S->BuildQueue.Num()&&I<Expected.BuildQueue.Num();++I)
            {
                TestEqual(TEXT("Queue days"),S->BuildQueue[I].DaysLeft,Expected.BuildQueue[I].DaysLeft);
                TestEqual(TEXT("Queue kind"),S->BuildQueue[I].bFarm,Expected.BuildQueue[I].bFarm);
            }
        }
        TestEqual(TEXT("Restored trust"),Restored.Get(TEXT("US"),TEXT("TR")).Trust,80);
        TestTrue(TEXT("Restored agreement"),Restored.Get(TEXT("US"),TEXT("TR")).bTradeAgreement);
        const int64 Before=Loaded.FindChecked(TEXT("TR")).Treasury;
        TArray<uint8> Bad;
        Bad.Add(0);
        if(TestTrue(TEXT("Write corrupt test file"),FFileHelper::SaveArrayToFile(Bad,*Path)))
        {
            TestFalse(TEXT("Reject corrupt file"),FGCivilSave::LoadFrom(Path,Loaded,Restored,Selection));
            TestEqual(TEXT("Failed load preserves treasury"),Loaded.FindChecked(TEXT("TR")).Treasury,Before);
            TestEqual(TEXT("Failed load preserves selection"),Selection,FString(TEXT("TR")));
            TestTrue(TEXT("Failed load preserves agreement"),Restored.Get(TEXT("TR"),TEXT("US")).bTradeAgreement);
        }
    }
    Original.FindChecked(TEXT("TR")).Treasury=-1;
    TestFalse(TEXT("Reject negative treasury"),FGCivilSave::SaveTo(Path,Original,Diplomacy,TEXT("TR")));
    IFileManager::Get().DeleteDirectory(*Dir,false,true);
    return true;
}
#endif
