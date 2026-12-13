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
    float SpeedPercent() const { return FMath::Abs(Speed)/600.f; }
private:
    UPROPERTY() TObjectPtr<USceneComponent> Root;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
    FVector Center=FVector::ZeroVector;
    float Speed=0, Heading=0;
    int32 CameraIndex=0;
};
