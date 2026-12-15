#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GArcadeSea.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UCameraComponent;
class UAudioComponent;

// Fictional civilian boat handling for an abstract game arena.
UCLASS()
class GLOBALCOMMAND_API AGArcadeSea : public APawn
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<class UGNativeDrive> NativeDrive;
public:
    AGArcadeSea();
    virtual void Tick(float DeltaSeconds) override;
    void ResetBoat();
    float HullCondition() const { return Integrity; }
    int32 ImpactCount() const { return Impacts; }
    int32 BestCourseScore() const { return CourseRecord; }
    int32 BestDockScore() const { return DockRecord; }
    void StartCourse();
    void StartFleetContest();
    void FleetChoice(int32 Choice);
    int32 FleetTokens() const { return Tokens; }
    int32 FleetReserve() const { return Reserve; }
    int32 FleetOpponentPoints() const { return OpponentPoints; }
    int32 FleetPoints() const { return ContestPoints; }
    const FString& FleetNotice() const { return ContestNotice; }
    void StartRegatta(int32 Difficulty);
    void StartRegattaRival(int32 Difficulty);
    void StopRegattaRival();
    bool IsRegatta() const { return bRegatta; }
    int32 RegattaDifficulty() const { return RaceDifficulty; }
    int32 RivalPoints() const { return RivalNext; }
    float RivalTime() const { return RivalFinish; }
    const TCHAR* RivalStatus() const;
    float PlayerFinishTime() const { return bWon?100.f-Remaining:0.f; }
    void StartDocking();
    void FreeSailing();
    static const TArray<FVector>& CoursePoints();
    static FVector DockPoint();
    int32 MissionMode() const { return Mode; }
    int32 PointsPassed() const { return Passed; }
    int32 Score() const { return Mode==3?ContestPoints:Passed*100; }
    float TimeRemaining() const { return Remaining; }
    bool MissionActive() const { return bActive; }
    bool MissionWon() const { return bWon; }
    float DockProgress() const { return HoldTime/3.f; }
    FSimpleDelegate OnMissionChanged;
    void CycleCamera();
    void SelectModel(int32 Model);
    int32 CurrentModel() const { return ModelIndex; }
    const TCHAR* ModelName() const;
    void SetDemoRoute(float Phase,float Radius);
    float SpeedLimit() const { return ModelIndex==0?650.f:480.f; }
    float SpeedPercent() const { return FMath::Clamp(FMath::Abs(Speed)/SpeedLimit(),0.f,1.f); }
    float HeadingDegrees() const { return FMath::Fmod(Heading+360.f,360.f); }
    const TCHAR* CameraName() const;
protected:
    virtual void BeginPlay() override;
public:
    void StartVariableChallenge(int32 Seed);
    const FString& ScenarioName() const { return ScenarioLabel; }
    void SetArenaModel(int32 CatalogId);
    int32 ArenaModelId() const {return DisplayId;}
    bool HasImportedVisual() const { return bImportedVisual; }
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ImportedVisual;
    int32 DisplayId=INDEX_NONE;
    bool bImportedVisual=false;
    FString ScenarioLabel;
    UPROPERTY() TObjectPtr<UAudioComponent> EngineLoop;
    bool bEngineLoopAvailable=false;
    float WeatherClock=0.f;

    void RefreshVehicleVisual();
    UPROPERTY() TObjectPtr<USceneComponent> BoatRoot;
    UPROPERTY() TObjectPtr<USceneComponent> VisualRoot;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Hull;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Deck;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cabin;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    FVector Center=FVector::ZeroVector;
    float YawRate=0.f;
    float Throttle=0.f, Speed=0.f, Heading=0.f;
    float Integrity=1.f, ImpactCooldown=0.f;
    int32 Impacts=0, CourseRecord=0, DockRecord=0;
    int32 ModelIndex=0;
    int32 Mode=0, Passed=0;
    int32 Tokens=4, Reserve=0, OpponentPoints=0, ContestPoints=0, ContestRound=0;
    float ContestCooldown=0.f;
    FString ContestNotice;
    void TickFleetContest(float DeltaSeconds);
    float Remaining=0.f, HoldTime=0.f;
    bool bActive=false, bWon=false;
    void UpdateMission(float DeltaSeconds,const FVector& Old,const FVector& New);
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Foam;
    struct FWakePoint
    {
        FVector Position, Side;
        float Time, Force;
    };
    TArray<FWakePoint> Trail;
    bool bWakeReverse=false;
    bool bWakeReady=false;
    double SurfaceOffset(const FVector& P) const;
    void UpdateWake();
    bool bRegatta=false,bRaceRival=false;
    int32 RaceDifficulty=1,RivalNext=0;
    float RivalElapsed=0.f,RivalFinish=0.f;
    void TickRegattaRival(float Dt);
    bool bDemo=false;
    float DemoPhase=0.f, DemoRadius=2000.f;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cargo;
    void AnimateHull(float Dt,float Turn);
    int32 CameraIndex=0;
    void UpdateCamera();
};
