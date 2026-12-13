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
private:
    UPROPERTY() TObjectPtr<USceneComponent> BoatRoot;
    UPROPERTY() TObjectPtr<USceneComponent> VisualRoot;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Hull;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Deck;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cabin;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    FVector Center=FVector::ZeroVector;
    float Throttle=0.f, Speed=0.f, Heading=0.f, WaveTime=0.f;
    int32 ModelIndex=0;
    bool bDemo=false;
    float DemoPhase=0.f, DemoRadius=2000.f;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cargo;
    void AnimateHull(float Dt,float Turn);
    int32 CameraIndex=0;
    void UpdateCamera();
};
