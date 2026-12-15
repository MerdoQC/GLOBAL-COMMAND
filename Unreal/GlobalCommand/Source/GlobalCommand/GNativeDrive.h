#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InputCoreTypes.h"
#include "Components/ActorComponent.h"
#include "GNativeDrive.generated.h"

enum class EGDriveKind : uint8 { Flight, Ground, Sea };

// A separate body keeps hangar mesh transforms, procedural parts and UI independent of physics.
UCLASS()
class AGDriveBody : public AActor
{
    GENERATED_BODY()
public:
    AGDriveBody();
    UPROPERTY() TObjectPtr<class UBoxComponent> Box;
    UPROPERTY() TObjectPtr<class UPhysicsThrusterComponent> Engine;
    UPROPERTY() TObjectPtr<class UBuoyancyComponent> Floatation;
};

UCLASS()
class UGNativeDrive : public UActorComponent
{
    GENERATED_BODY()
public:
    void ResetDrive();
    void SetView(class UCameraComponent* Camera,FVector Eye,FRotator View,bool Inside);
    float Axis(class APlayerController* PC,FKey Positive,FKey Negative);
    bool Step(EGDriveKind Kind,float Dt,const FVector& Center,const FRotator& Facing,
              float TargetSpeed,float Power,FVector& Position,FRotator& Rotation);
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY() TObjectPtr<AGDriveBody> Rig;
    UPROPERTY() TObjectPtr<class USpringArmComponent> Boom;
    TWeakObjectPtr<class UEnhancedInputComponent> BoundInput;
    UPROPERTY() TObjectPtr<class UInputMappingContext> Context;
    UPROPERTY() TObjectPtr<class UEnhancedInputLocalPlayerSubsystem> Inputs;
    UPROPERTY() TMap<FKey,TObjectPtr<class UInputAction>> Actions;
    UPROPERTY() TObjectPtr<class UNiagaraComponent> Trail;
    TSharedPtr<struct FGDriveSprings> Springs;
    bool bFallback=false;
    bool Start(EGDriveKind Kind);
    void Suspend(float Dt);
};
