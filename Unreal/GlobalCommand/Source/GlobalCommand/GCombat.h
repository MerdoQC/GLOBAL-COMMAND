#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GCombat.generated.h"

class UStaticMeshComponent;
class USceneComponent;
class UCameraComponent;
class SWidget;
class UMaterialInstanceDynamic;
class UMaterialInterface;

// Tank arena: you drive a tank in first or third person and fight waves of enemy tanks.
// W/S drive, A/D turn, mouse aims, left click fires, V switches camera, R restarts.
UCLASS()
class GLOBALCOMMAND_API AGCombatArena : public AActor
{
    GENERATED_BODY()
public:
    AGCombatArena();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    struct FUnit
    {
        bool bPlayer=false, bAlive=true;
        FVector Pos=FVector::ZeroVector;
        float Heading=0.f, AimYaw=0.f, Speed=0.f, Hp=100.f, Cool=0.f;
        TWeakObjectPtr<USceneComponent> Pivot;      // moves + turns with the hull
        TWeakObjectPtr<USceneComponent> AimPivot;   // gun, turns with the aim
        TWeakObjectPtr<UStaticMeshComponent> Ring;
        TWeakObjectPtr<UStaticMeshComponent> Body;
        float SmokeT=0.f;
    };
    struct FShell { FVector Pos,Vel; bool bPlayer; float Life; TWeakObjectPtr<UStaticMeshComponent> Vis; };
    struct FFx { TWeakObjectPtr<UStaticMeshComponent> C; TWeakObjectPtr<UMaterialInstanceDynamic> M; FVector P; float Age,Life,S0,S1,Rise; FVector Vel; bool bGravity; };
    struct FRock { FVector2D C; float R; };

    void BuildField();
    void StartRun();
    void ClearRun();
    void SpawnWave();
    int32 SpawnUnit(bool bPlayer,FVector Pos,float Heading);
    UStaticMeshComponent* AddMesh(const TCHAR* EnginePath,USceneComponent* Parent,const FVector& Loc,const FVector& Scale,const FLinearColor& Color,bool bFire=false,float Intensity=10.f,UMaterialInstanceDynamic** OutMat=nullptr);
    void Smoke(const FVector& P,float Size);
    void MakeWreck(FUnit& U);
    void Fire(FUnit& U,float SpreadDeg);
    void SpawnFx(const TCHAR* Mesh,const FVector& P,const FLinearColor& Col,float S0,float S1,float Life,float Rise,float Intensity=10.f,FVector Vel=FVector::ZeroVector,bool bGravity=false);
    void Boom(const FVector& P,bool bBig);
    bool ApplyTankVisual(UStaticMeshComponent* Comp,int32 Index,double HalfSize);
    void StepPlayer(float Dt);
    void StepEnemy(FUnit& U,float Dt);
    void StepShells(float Dt);
    void Collide(FUnit& U);
    bool Blocked(const FVector2D& A,const FVector2D& B) const;
    void UpdateCamera();
    float GroundZ(float X,float Y) const;
    bool LoadDesert();
    FString StatusLine() const;
    void CreateHud();

    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TArray<TObjectPtr<UActorComponent>> Owned;
    TArray<FUnit> Units;
    TArray<FShell> Shells;
    TArray<FFx> Fx;
    TArray<FRock> Rocks;
    UPROPERTY() TObjectPtr<UMaterialInterface> FireMat;
    UPROPERTY() TObjectPtr<UMaterialInterface> SandMat;
    TSharedPtr<SWidget> Hud;
    float CamYaw=0.f, CamPitch=-12.f;
    bool bDesert=false;
    bool bFirstPerson=false, bGameOver=false, bVictory=false;
    int32 Wave=0, Score=0;
    float WaveDelay=0.f;
    FRandomStream Rng{4242};
};
