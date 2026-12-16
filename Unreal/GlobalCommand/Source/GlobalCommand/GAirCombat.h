#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GAirCombat.generated.h"

class UStaticMeshComponent;
class USceneComponent;
class UCameraComponent;
class SWidget;
class UMaterialInstanceDynamic;
class UMaterialInterface;

// Air combat arena: fly a fighter (cockpit or chase camera) against waves of enemy fighters.
// W/S throttle, mouse = stick (up/down pitch, left/right bank), A/D rudder, left click cannon,
// right click or Space missile, V camera, R restart.
UCLASS()
class GLOBALCOMMAND_API AGAirCombat : public AActor
{
    GENERATED_BODY()
public:
    AGAirCombat();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    struct FJet
    {
        bool bPlayer=false, bAlive=true, bDying=false, bWreck=false;
        FVector Pos=FVector::ZeroVector;
        float Yaw=0.f, Pitch=0.f, Bank=0.f, Speed=20000.f, Hp=100.f, GunCool=0.f, BurstT=0.f, DeathT=0.f, SmokeT=0.f, Spin=0.f, TurnRate=55.f;
        int32 Model=10;
        TWeakObjectPtr<USceneComponent> Pivot;
        TWeakObjectPtr<UStaticMeshComponent> Body;
        TWeakObjectPtr<UStaticMeshComponent> Flame;
        FVector Forward() const { return FRotator(Pitch,Yaw,0).Vector(); }
    };
    struct FBullet { FVector Pos,Vel; bool bPlayer; float Life; TWeakObjectPtr<UStaticMeshComponent> Vis; bool bActive; };
    struct FMissile { FVector Pos,Dir; float Speed,Life,TrailT; int32 Target; TWeakObjectPtr<UStaticMeshComponent> Vis; };
    struct FFx { TWeakObjectPtr<UStaticMeshComponent> C; TWeakObjectPtr<UMaterialInstanceDynamic> M; FVector P; float Age,Life,S0,S1,Rise; FVector Vel; bool bGravity; };

    void BuildWorld();
    bool LoadCoast();
    float GroundZ(float X,float Y) const;
    void StartRun();
    void ClearRun();
    void SpawnWave();
    int32 SpawnJet(bool bPlayer,int32 Model,const FVector& Pos,float Yaw);
    UStaticMeshComponent* AddMesh(const TCHAR* EnginePath,USceneComponent* Parent,const FVector& Loc,const FVector& Scale,const FLinearColor& Color,bool bFire=false,float Intensity=10.f,UMaterialInstanceDynamic** OutMat=nullptr);
    void SpawnFx(const TCHAR* Mesh,const FVector& P,const FLinearColor& Col,float S0,float S1,float Life,float Rise,float Intensity=10.f,FVector Vel=FVector::ZeroVector,bool bGravity=false,bool bForce=false);
    void Smoke(const FVector& P,float Size);
    void Boom(const FVector& P,bool bBig);
    void MakeWreck(FJet& J);
    void StepPlayer(float Dt);
    void StepEnemy(FJet& J,float Dt);
    void StepDying(FJet& J,float Dt);
    void Damage(FJet& J,float Amount);
    void Crash(FJet& J);
    void FireGun(FJet& J,float SpreadDeg,bool bPlayerShot);
    void FireMissile();
    void StepBullets(float Dt);
    void StepMissiles(float Dt);
    int32 FindLock() const;
    void UpdateJetVisual(FJet& J);
    void UpdateCamera(float Dt);
    void UpdateMarkers();
    FString StatusLine() const;
    void CreateHud();

    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TArray<TObjectPtr<UActorComponent>> Owned;
    UPROPERTY() TObjectPtr<UMaterialInterface> FireMat;
    UPROPERTY() TObjectPtr<UMaterialInterface> SandMat;
    TArray<FJet> Jets;
    TArray<FBullet> Bullets;
    TArray<FMissile> Missiles;
    TArray<FFx> Fx;
    TSharedPtr<SWidget> Hud;

    static constexpr int32 MaxMarkers=7;   // 0 = gun aim point, 1.. = enemies
    float MarkX[MaxMarkers]={}, MarkY[MaxMarkers]={};
    bool MarkOn[MaxMarkers]={};
    FString MarkText[MaxMarkers];
    FLinearColor MarkColor[MaxMarkers];
    FString SpeedText, AltText, WarnText;

    FRotator CamRot=FRotator::ZeroRotator;
    float HitFlash=0.f;
    float ArenaR=550000.f;
    bool bMap=false;
    float StickX=0.f, StickY=0.f, Throttle=0.5f, MissileCool=0.f, SwitchCool=0.f;
    int32 MissilesLeft=8, Lock=-1, Wave=0, Score=0;
    float WaveDelay=0.f;
    bool bFirstPerson=false, bGameOver=false, bVictory=false, bOutside=false;
    FRandomStream Rng{9191};
};
