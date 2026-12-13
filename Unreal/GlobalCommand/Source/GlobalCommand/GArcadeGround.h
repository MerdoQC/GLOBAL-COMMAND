#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GArcadeGround.generated.h"
class USceneComponent;
class UStaticMeshComponent;
class UCameraComponent;

UCLASS()
class GLOBALCOMMAND_API AGArcadeGround : public APawn
{
    GENERATED_BODY()
public:
    AGArcadeGround();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    void ResetVehicle();
    void CycleCamera();
    void StartDelivery();
    void StartTrial();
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
    float SpeedPercent() const { return FMath::Abs(Speed)/600.f; }
private:
    UPROPERTY() TObjectPtr<USceneComponent> Root;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
    FVector Center=FVector::ZeroVector;
    float Speed=0, Heading=0;
    int32 CameraIndex=0;
    int32 Mission=0, Visited=0;
    float Remaining=0.f, Condition=1.f, StopTime=0.f;
    bool bActive=false,bWon=false,bCargo=false;
    void UpdateGroundMission(float Dt,const FVector& Offset);
};
