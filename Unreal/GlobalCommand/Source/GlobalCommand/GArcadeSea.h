#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GArcadeSea.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UCameraComponent;

// Fictional civilian boat handling for an abstract game arena.
UCLASS()
class GLOBALCOMMAND_API AGArcadeSea : public APawn
{
    GENERATED_BODY()
public:
    AGArcadeSea();
    virtual void Tick(float DeltaSeconds) override;
    void ResetBoat();
    void CycleCamera();
    float SpeedPercent() const { return FMath::Abs(Speed)/MaxSpeed; }
    float HeadingDegrees() const { return FMath::Fmod(Heading+360.f,360.f); }
    const TCHAR* CameraName() const;
protected:
    virtual void BeginPlay() override;
private:
    UPROPERTY() TObjectPtr<USceneComponent> BoatRoot;
    UPROPERTY() TObjectPtr<USceneComponent> VisualRoot;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Hull;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Deck;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cabin;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    FVector Center=FVector::ZeroVector;
    float Throttle=0.f, Speed=0.f, Heading=0.f, WaveTime=0.f;
    static constexpr float MaxSpeed=650.f;
    int32 CameraIndex=0;
    void UpdateCamera();
};
