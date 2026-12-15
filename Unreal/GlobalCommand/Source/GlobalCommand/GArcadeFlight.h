#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GFlightMotion.h"
#include "GArcadeFlight.generated.h"

class UStaticMeshComponent;
class USceneComponent;
class UCameraComponent;
class UAudioComponent;

// Abstract arcade flight in a fictional training arena; no real flight performance.
UCLASS()
class GLOBALCOMMAND_API AGArcadeFlight : public APawn
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<class UGNativeDrive> NativeDrive;
public:
    AGArcadeFlight();
    virtual void Tick(float DeltaSeconds) override;
    float SpeedPercent() const {return Motion.Speed;}
    float PowerPercent() const {return Throttle;}
    int32 FlightHeading() const {return (FMath::RoundToInt(Motion.Heading)+360)%360;}
    float RelativeAltitude() const {return float(GetActorLocation().Z-ArenaCenter.Z)*.01f;}
    float HeightPercent() const;
    void ResetFlight();
    void StartChallenge();
    void StartDuel();
    void DuelChoice(int32 Choice);
    bool IsDuel() const { return bDuel; }
    bool DuelActive() const { return bDuelActive; }
    int32 PlayerShield() const { return Shield; }
    int32 OpponentShield() const { return RivalShield; }
    int32 DuelCharge() const { return Charge; }
    float DuelTime() const { return DuelRemaining; }
    const FString& DuelMessage() const { return DuelNotice; }
    void FreeFlight();
    float EnergyPercent() const { return Energy; }
    int32 BestScore(bool Orbs) const { return Orbs?BestOrbScore:BestGateScore; }
    float BestTime(bool Orbs) const { return Orbs?BestOrbTime:BestGateTime; }
    int32 CompletedRuns() const { return Wins; }
    static const TArray<FVector>& GateOffsets();
    int32 GatesPassed() const { return NextGate; }
    int32 Score() const { return (bOrbs?Collected.Num():NextGate)*100; }
    float TimeRemaining() const { return Remaining; }
    bool ChallengeActive() const { return bChallenge; }
    bool ChallengeWon() const { return bWon; }
    void CycleCamera();
    const TCHAR* CameraName() const;
    void SetDemoRoute(float Phase, float Radius);
    void StartRaceRival(int32 Difficulty);
    void StopRaceRival();
    bool IsRaceRival() const { return bRival; }
    int32 RivalScore() const { return RivalGate*100; }
    float RivalFinishTime() const { return RivalFinishedAt; }
    const TCHAR* RivalStatus() const;
    void SetShowFormation(bool Enabled) { bFormation=Enabled; }
    FSimpleDelegate OnChallengeUpdated;
    void StartOrbChallenge();
    bool IsOrbChallenge() const { return bOrbs; }
    int32 OrbCount() const { return Collected.Num(); }
    bool OrbCollected(int32 Index) const { return Collected.Contains(Index); }
    static const TArray<FVector>& OrbOffsets();
public:
    void StartVariableChallenge(int32 Seed);
    const FString& ScenarioName() const { return ScenarioLabel; }
    void SetArenaModel(int32 CatalogId);
    int32 ArenaModelId() const {return DisplayId;}
    bool HasImportedVisual() const { return bImportedVisual; }
    void SelectAircraft(int32 Index);
    int32 AircraftModel() const { return VisualModel; }
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ImportedVisual;
    int32 DisplayId=INDEX_NONE;
    bool bImportedVisual=false;
    FString ScenarioLabel;
    UPROPERTY() TObjectPtr<UAudioComponent> EngineLoop;
    bool bEngineLoopAvailable=false;
    float WeatherClock=0.f;
    int32 VisualModel=0;
    void RefreshVehicleVisual();
    bool bDuel=false,bDuelActive=false;
    int32 Shield=100,RivalShield=100,Charge=3,Round=0;
    float DuelRemaining=60.f,DuelCooldown=0.f;
    FString DuelNotice;
    void TickDuel(float DeltaSeconds);
    float Energy=1.f;
    int32 BestOrbScore=0, BestGateScore=0, Wins=0;
    float BestOrbTime=0.f, BestGateTime=0.f;
    void UpdateRecords();
    bool bRival=false;
    int32 RivalGate=0, RivalDifficulty=1;
    float RivalElapsed=0.f, RivalFinishedAt=0.f, RivalEnergy=1.f;
    bool bRecovering=false;
    void TickRival(float Dt);
    bool bFormation=false;
    bool bOrbs=false;
    TSet<int32> Collected;
    int32 NextGate=0;
    float Remaining=90.f;
    bool bChallenge=false;
    bool bWon=false;
    int32 CameraIndex=0;
    bool bDemoRoute=false;
    float DemoPhase=0.f;
    struct FVisualSample { FVector Point,Side,Forward; double Time; };
    TArray<FVisualSample> History;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Vapour;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Glow;
    bool bHasVapour=false;
    void UpdateVapour(float Power);
    float DemoRadius=1800.f;
    void UpdateCamera();
    UPROPERTY() TObjectPtr<USceneComponent> FlightRoot;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Wings;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    float Throttle=0.5f;
    FGFlightMotion Motion;
    float LookYaw=0.f,LookPitch=0.f;
    FVector ArenaCenter;
protected:
    virtual void BeginPlay() override;
};
