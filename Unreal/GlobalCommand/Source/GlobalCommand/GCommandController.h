#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GCivilStrategy.h"
#include "Input/Reply.h"
#include "GCommandController.generated.h"

class SWidget;
class SVerticalBox;
UCLASS()
class GLOBALCOMMAND_API AGCommandController : public APlayerController
{
    GENERATED_BODY()
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
private:
    TMap<FString, FGCivilState> Campaign;
    TArray<TSharedPtr<FString>> RegionOptions;
    FString RegionFilter;
    FString CountryQuery;
    TSharedPtr<SVerticalBox> CountryList;
    void RefreshCountryList();
    FString SelectedCode = TEXT("TR");
    FString Notice;
    TSharedPtr<SWidget> CommandWidget;
    TSharedPtr<SVerticalBox> Details;
    bool bWorldView = false;
    bool bEconomyView = false;
    FReply BuildFacility(bool bFarm);
    TSharedPtr<SWidget> WorldGlobe;
    void Refresh();
    FReply Invest(EGCivilInvestment Field);
    FReply AdvanceDay();
};
