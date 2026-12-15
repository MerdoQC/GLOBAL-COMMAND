#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GArcadeGround.generated.h"
class USceneComponent;
class UStaticMeshComponent;
class UCameraComponent;
class UAudioComponent;
class UProceduralMeshComponent;

UCLASS()
class GLOBALCOMMAND_API AGArcadeGround : public APawn
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<class UGNativeDrive> NativeDrive;
public:
    AGArcadeGround();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    void ResetVehicle();
    void SetDemoRoute(float Phase,float Radius);
    void CycleCamera();
    static const TArray<FVector>& Obstacles();
    bool OnRoad() const;
    float VehicleCondition() const { return Integrity; }
    int32 CollisionCount() const { return Impacts; }
    int32 Score() const;
    const TCHAR* FailureReason() const;
    void SelectVehicle(int32 Index);
    const TCHAR* VehicleName() const;
    void StartDelivery();
    void StartZoneContest();
    static const TArray<FVector>& ContestZones();
    int32 ZoneIndex() const { return Visited; }
    float ZoneHold() const { return StopTime/3.f; }
    int32 RivalZoneScore() const { return RivalPoints; }
    const FString& ZoneResult() const { return ContestResult; }
    void StartTrial();
    void StartRally(int32 Difficulty);
    void StartRallyRival(int32 Difficulty);
    void StopRallyRival();
    bool IsRally() const { return bRally; }
    int32 RallyDifficulty() const { return DifficultyIndex; }
    int32 RivalProgress() const { return RivalStop; }
    float RivalFinishTime() const { return RivalFinish; }
    float PlayerFinishTime() const { return bRally&&bWon?80.f-Remaining:0.f; }
    FSimpleDelegate OnRallyChanged;
    void FreeDrive();
    static const TArray<FVector>& Stops();
    static FVector Garage();
    int32 Mode() const { return Mission; }
    int32 Progress() const { return Visited; }
    float TimeLeft() const { return Remaining; }
    float CargoCondition() const { return Condition; }
    bool Won() const { return bWon; }
    bool Active() const { return bActive; }
    bool HasCargo() const { return bCargo; }
    float SpeedPercent() const { return FMath::Clamp(FMath::Abs(Speed)/SpeedLimit(),0.f,1.f); }
public:
    void StartVariableChallenge(int32 Seed);
    const FString& ScenarioName() const { return ScenarioLabel; }
    void SetArenaModel(int32 CatalogId);
    bool HasUpperPart() const {return Upper!=nullptr;}
    int32 ArenaModelId() const {return DisplayId;}
    bool HasImportedVisual() const { return bImportedVisual; }
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ImportedVisual;
    UPROPERTY() TObjectPtr<USceneComponent> FrameRoot;
    UPROPERTY() TObjectPtr<USceneComponent> Pivot;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Lower;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Upper;
    float UpperYaw=0.f,Seam=.47f;
    void SplitVisual();
    int32 DisplayId=INDEX_NONE;
    bool bImportedVisual=false;
    FString ScenarioLabel;
    UPROPERTY() TObjectPtr<UAudioComponent> EngineLoop;
    bool bEngineLoopAvailable=false;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> CosmeticPulse;
    float EffectPhase=0.f;
    float WeatherClock=0.f;

    void RefreshVehicleVisual();
    UPROPERTY() TObjectPtr<USceneComponent> Root;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
    FVector Center=FVector::ZeroVector;
    float Speed=0, Heading=0;
    bool bDemoRoute=false;
    float DemoPhase=0.f,DemoRadius=3400.f;
    float WheelSpin=0.f;
    float Integrity=1.f, ImpactCooldown=0.f;
    int32 Impacts=0, Model=0;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cabin;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cargo;
    float SpeedLimit() const {return Model==0?600.f:460.f;}
    int32 CameraIndex=0;
    bool bRally=false,bRallyRival=false;
    int32 DifficultyIndex=1,RivalStop=0;
    float RivalElapsed=0.f,RivalFinish=0.f;
    FVector RivalDetour=FVector::ZeroVector;
    bool bRivalDetour=false;
    void TickRallyRival(float Dt);
    int32 Mission=0, Visited=0;
    int32 ZonePoints=0,RivalPoints=0;
    float RivalClock=0.f;
    FString ContestResult;
    void UpdateZoneContest(float Dt,const FVector& Offset);
    float Remaining=0.f, Condition=1.f, StopTime=0.f;
    bool bActive=false,bWon=false,bCargo=false;
    void UpdateGroundMission(float Dt,const FVector& Offset);
};
