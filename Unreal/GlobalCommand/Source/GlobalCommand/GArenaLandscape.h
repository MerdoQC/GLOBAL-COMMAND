#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GArenaLandscape.generated.h"

class UInstancedStaticMeshComponent;
class UDirectionalLightComponent;

UCLASS()
class GLOBALCOMMAND_API AGArenaLandscape : public AActor
{
    GENERATED_BODY()
public:
    AGArenaLandscape();
    void Build(int32 ArenaIndex);
    virtual void Tick(float DeltaSeconds) override;
private:
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Rain;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Foam;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Clouds;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    int32 Arena=0;
    float Clock=0;
};
