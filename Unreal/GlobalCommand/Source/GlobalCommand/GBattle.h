#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GBattleSim.h"
#include "GBattle.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UCameraComponent;
class UMaterialInstanceDynamic;

// Tactical battle: both sides spend a budget on tanks, helicopters and ships, then the fight plays out.
// Spectator camera from above. Keys: 1-4 pick Blue's army (mixed/helis/tanks/ships) and restart, R restart, Space = fast forward.
UCLASS()
class GLOBALCOMMAND_API AGBattle : public AActor
{
    GENERATED_BODY()
public:
    AGBattle();
    void Configure(int32 InBudget,int32 BluePct[3],int32 RedPct[3]);
    virtual void Tick(float DeltaSeconds) override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    int32 Result() const { return LastWinner; }
private:
    void StartBattle();
    void ClearUnits();
    UStaticMeshComponent* AddMesh(const TCHAR* Engine,const FVector& Loc,const FVector& Scale,const FLinearColor& Color,USceneComponent* Parent=nullptr);
    void ShowStatus();

    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Pivots;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Bodies;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Rings;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Terrain;
    GBattle::FSim Sim;
    int32 Budget=3000;
    int32 BlueShare[3]={50,25,25};
    int32 RedShare[3]={50,25,25};
    int32 LastWinner=-1;
    bool bBuilt=false;
    float ResultShownAt=0.f;
};
