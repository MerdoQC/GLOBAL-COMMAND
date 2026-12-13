#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GArcadeFlight.generated.h"

class UStaticMeshComponent;
class USceneComponent;
class UCameraComponent;

// Abstract arcade flight in a fictional training arena; no real flight performance.
UCLASS()
class GLOBALCOMMAND_API AGArcadeFlight : public APawn
{
    GENERATED_BODY()
public:
    AGArcadeFlight();
    virtual void Tick(float DeltaSeconds) override;
    float SpeedPercent() const { return Throttle; }
    float HeightPercent() const;
    void ResetFlight();
    void CycleCamera();
    const TCHAR* CameraName() const;
    void SetDemoRoute(float Phase, float Radius);
private:
    int32 CameraIndex=0;
    bool bDemoRoute=false;
    float DemoPhase=0.f;
    float DemoRadius=1800.f;
    void UpdateCamera();
    UPROPERTY() TObjectPtr<USceneComponent> FlightRoot;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Wings;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    float Throttle=0.5f;
    float Heading=0;
    float Pitch=0;
    float Bank=0;
    FVector ArenaCenter;
protected:
    virtual void BeginPlay() override;
};
