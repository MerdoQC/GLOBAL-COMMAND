#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GCivilStrategy.h"
#include "GCivilDiplomacy.h"
#include "GSandbox.h"
#include "GMatchManager.h"
#include "GScenarioParticipation.h"
#include "TimerManager.h"
#include "Input/Reply.h"
#include "Styling/SlateBrush.h"
#include "GCommandController.generated.h"

class SWidget;
class AGDisplayHangar;
class AGArcadeFlight;
class AGArcadeSea;
class AGArcadeGround;
class AActor;
class SVerticalBox;
class SEditableTextBox;
UCLASS()
class GLOBALCOMMAND_API AGCommandController : public APlayerController
{
    GENERATED_BODY()
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
private:
    TMap<FString, FGCivilState> Campaign;
    FGSandbox Sandbox;
    FGMatchManager ArenaMatch;
    FGScenarioParticipation ScenarioPlayer;
    TSharedPtr<SWidget> ReentryHUD;
    void ShowReentry();
    void ShowCampaignFront();
    FString JoinedRival;
    void ResolveCampaignFront(const FString& OwnerCode,const FGCampaignFront& Front);
    void AdvanceCampaignFronts(bool bDay);
    FReply JoinScenario(EGMatchMode Mode,const FString& Rival);
    bool bArenaView=false;
    bool bManagedArena=false;
    int32 ArenaLastActivityScore=0;
    int32 ArenaPlayerPoints=0;
    UPROPERTY() TArray<TObjectPtr<AActor>> ArenaBots;
    TArray<float> ArenaBotDistance;
    TArray<FVector> ArenaBotLastPosition;
    FTimerHandle ArenaClock;
    UPROPERTY() TObjectPtr<class ULevelStreamingDynamic> CoastStream;
    bool PrepareCoast(FVector& Origin);
    void ReleaseCoast();
    FString ActiveSite;
    TSharedPtr<SWidget> ArenaScoreHUD;
    void ShowArenaMenu();
    bool bArenaVehicleSelection=false;
    EGMatchMode PendingArenaMode=EGMatchMode::Air;
    int32 PendingArenaVehicle=INDEX_NONE;
    TArray<int32> AvailableModels;
    bool PrepareModels(EGMatchMode Mode);
    FReply OpenArenaVehicleSelection(EGMatchMode Mode);
    void ShowArenaVehicleSelection();
    FReply LaunchArena(EGMatchMode Mode);
    void TickArenaClock();
    void CloseArenaSession();
    bool bSandboxView=false;
    void ShowSandbox();
    TSharedPtr<SEditableTextBox> SandboxConsole;
    TSharedPtr<class IInputProcessor> SandboxInput;
    bool OpenSandboxConsole();
    TArray<TSharedPtr<FString>> RegionOptions;
    bool bCountryPanelOpen=false;
    FString RegionFilter;
    FString CountryQuery;
    TSharedPtr<SVerticalBox> CountryList;
    void RefreshCountryList();
    FString SelectedCode;
    FString PendingCountry;
    void PickCountry(const FString& Code);
    TArray<FString> EventLog;
    void RecordEvent(const FString& Message,const FString& A=FString(),const FString& B=FString(),const FString& C=FString());
    TMap<FString,TArray<FString>> CountryNews;
    void ShowCountryNews();
    bool bNewsView=false;
    void ShowNews();
    void ShowCountryProfile();
    void ShowCountryTransactions();
    void ShowDebtLedger(const FString& Country);
    void ExecuteFinance(int32 Action);
    void AdvanceFinance();
    int32 CountryTransactionTab=0;
    int32 FinanceAmount=10000;
    TMap<FString,int32> LastFinanceDay;
    void AdvanceAidRequests();
    void ResolveAid(const FString& Requester,int32 Choice);
    TMap<FString,int32> AidRequests;
    TMap<FString,int32> LastAidDay;
    TMap<FString,int32> LastTradeTrustDay;
    void ApplyDiplomaticDecision(int32 Decision);
    FString CountryLabel(const FString& Code) const;
    FString Notice;
    TSharedPtr<SWidget> CommandWidget;
    TSharedPtr<SVerticalBox> Details;
    UPROPERTY() TObjectPtr<AGDisplayHangar> Hangar;
    FSlateBrush HangarBrush;
    bool bHangarView=false;
    void ShowHangar();
    UPROPERTY() TObjectPtr<AGArcadeFlight> Flight;
    UPROPERTY() TArray<TObjectPtr<AActor>> FlightArena;
    TSharedPtr<SWidget> FlightHUD;
    FReply StartFlight();
    FReply StopFlight();
    UPROPERTY() TObjectPtr<AGArcadeSea> Sea;
    UPROPERTY() TArray<TObjectPtr<AActor>> SeaArena;
    TSharedPtr<SWidget> SeaHUD;
    FReply StartSea();
    FReply StopSea();
    UPROPERTY() TObjectPtr<AGArcadeGround> Ground;
    UPROPERTY() TArray<TObjectPtr<AActor>> GroundArena;
    TSharedPtr<SWidget> GroundHUD;
    FReply StartGround();
    FReply StopGround();
    bool bWorldView = false;
    bool bEconomyView = false;
    bool bTradeView = false;
    bool bDiplomacyView = false;
    FGCivilDiplomacy Diplomacy;
    void ShowDiplomacy();
    TArray<TSharedPtr<FString>> TradePartners;
    TArray<TSharedPtr<FString>> TradeProducts;
    FString PartnerCode = TEXT("DE");
    EGCivilResource TradeResource = EGCivilResource::Food;
    int32 TradeQuantity = 10;
    bool bSell = false;
    void ShowTrade();
    FReply ExecuteTrade();
    FReply BuildFacility(bool bFarm);
    FReply CancelFacility(int32 Index);
    TSharedPtr<SWidget> WorldGlobe;
    void Refresh();
    FReply Invest(EGCivilInvestment Field);
    FReply AdvanceDay();
    FReply SaveCampaign();
    FReply LoadCampaign();
};
