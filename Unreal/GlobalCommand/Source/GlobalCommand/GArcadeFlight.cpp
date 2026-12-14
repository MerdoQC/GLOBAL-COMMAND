#include "GArcadeFlight.h"
#include "GVehicleVisual.h"
#include "GDisplayHangar.h"
#include "GArenaAudio.h"
#include "GArenaCamera.h"
#include "GArenaFX.h"
#include "GArenaWeather.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AGArcadeFlight::AGArcadeFlight()
{
    PrimaryActorTick.bCanEverTick=true;
    FlightRoot=CreateDefaultSubobject<USceneComponent>(TEXT("FlightRoot"));
    SetRootComponent(FlightRoot);
    CosmeticPulse=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CosmeticPulse"));
    CosmeticPulse->SetupAttachment(FlightRoot);
    CosmeticPulse->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CosmeticPulse->SetVisibility(false);
    EngineLoop=CreateDefaultSubobject<UAudioComponent>(TEXT("EngineLoop"));
    EngineLoop->SetupAttachment(FlightRoot);
    EngineLoop->bAutoActivate=false;
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(FlightRoot);
    Body->SetRelativeScale3D(FVector(2.8,0.55,0.55));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Wings=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Wings"));
    Wings->SetupAttachment(FlightRoot);
    Wings->SetRelativeScale3D(FVector(0.75,3.2,0.08));
    Wings->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ImportedVisual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ImportedVisual"));
    ImportedVisual->SetupAttachment(FlightRoot);
    ImportedVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ImportedVisual->SetVisibility(false);
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    Camera->SetupAttachment(FlightRoot);
    Camera->SetRelativeLocation(FVector(-650,0,190));
    Camera->SetRelativeRotation(FRotator(-10,0,0));
    Camera->FieldOfView=75;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Body->SetStaticMesh(Sphere.Object);
    Wings->SetStaticMesh(Cube.Object);
}
void AGArcadeFlight::BeginPlay()
{
    Super::BeginPlay();
    ArenaCenter=GetActorLocation();
    ResetFlight();
    RefreshVehicleVisual();
    bEngineLoopAvailable=GCArenaAudio::InitLoop(EngineLoop,TEXT("FlightLoop"));GCArenaFX::Init(CosmeticPulse,FLinearColor(.55f,.72f,.85f));
}
void AGArcadeFlight::ResetFlight()
{
    Throttle=0.5f; Heading=0; Pitch=0; Bank=0; Energy=1.f;
    SetActorLocation(ArenaCenter);
    SetActorRotation(FRotator::ZeroRotator);
}
float AGArcadeFlight::HeightPercent() const
{
    return FMath::Clamp(float((GetActorLocation().Z-ArenaCenter.Z+1200.0)/3000.0),0.f,1.f);
}
void AGArcadeFlight::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(bRival){TickRival(FMath::Clamp(DeltaSeconds,0.f,0.05f));return;}
    if(bDemoRoute)
    {
        DemoPhase=FMath::Fmod(DemoPhase+FMath::Clamp(DeltaSeconds,0.f,0.05f)*0.22f,2.f*PI);
        const float Radius=bFormation?2200.f:DemoRadius;
        const FVector Offset(FMath::Cos(DemoPhase)*Radius,FMath::Sin(DemoPhase)*Radius,350.f);
        SetActorLocation(ArenaCenter+Offset);
        SetActorRotation(FVector(-FMath::Sin(DemoPhase),FMath::Cos(DemoPhase),0).Rotation());
        return;
    }
    const auto* PC=Cast<APlayerController>(GetController());
    if(!PC){GCArenaAudio::UpdateLoop(EngineLoop,0.f,false);return;}
    const float Dt=FMath::Clamp(DeltaSeconds,0.f,0.05f);
    const FVector CameraTarget=CameraIndex==0?FVector(-650,0,190):CameraIndex==1?FVector(160,0,35):FVector(-1100,650,450);
    GCArenaCamera::Update(Camera,CameraTarget,CameraIndex==0?FRotator(-10,0,0):CameraIndex==1?FRotator::ZeroRotator:(-CameraTarget).Rotation(),Dt);
    TickDuel(Dt);
    auto Axis=[PC](FKey Positive,FKey Negative){return float(PC->IsInputKeyDown(Positive))-float(PC->IsInputKeyDown(Negative));};
    Throttle=FMath::Clamp(Throttle+Axis(EKeys::W,EKeys::S)*Dt*0.35f,0.f,1.f);
    // Abstract arcade energy, independent of real aircraft systems.
    Energy=FMath::Clamp(Energy+Dt*(Throttle>0.75f?-0.12f:0.08f),0.f,1.f);
    if(Energy<=0.01f) Throttle=FMath::Min(Throttle,0.75f);
    const float Turn=Axis(EKeys::D,EKeys::A);
    Bank=FMath::FInterpTo(Bank,Turn*30.f,Dt,5.f);
    Heading=FMath::UnwindDegrees(Heading+(Bank/30.f)*Dt*65.f);
    Pitch=FMath::Clamp(Pitch+Axis(EKeys::Up,EKeys::Down)*Dt*50.f,-35.f,35.f);
    const FRotator Rotation(Pitch,Heading,Bank);
    FVector Next=GetActorLocation()+Rotation.Vector()*FMath::Lerp(250.f,950.f,Throttle)*Dt;
    // Wrap the small abstract play field and constrain height.
    FVector Offset=Next-ArenaCenter;
    if(Offset.X>4500) Offset.X=-4500;
    if(Offset.X<-4500) Offset.X=4500;
    if(Offset.Y>4500) Offset.Y=-4500;
    if(Offset.Y<-4500) Offset.Y=4500;
    Offset.Z=FMath::Clamp(Offset.Z,-1200.0,1800.0);
    const FVector Old=GetActorLocation(), New=ArenaCenter+Offset;
    const bool WasActive=bChallenge;
    if(bChallenge)
    {
        Remaining=FMath::Max(0.f,Remaining-Dt);
        if(Remaining<=0.f) bChallenge=false;
        else if(FVector::DistSquared(Old,New)<1000000.0)
        {
            if(bOrbs)
            {
                for(int32 I=0;I<OrbOffsets().Num();++I)
                    if(!Collected.Contains(I)&&FVector::DistSquared(FMath::ClosestPointOnSegment(ArenaCenter+OrbOffsets()[I],Old,New),ArenaCenter+OrbOffsets()[I])<FMath::Square(300.0))
                    { Collected.Add(I); GCArenaAudio::Cue(this,TEXT("Checkpoint")); OnChallengeUpdated.ExecuteIfBound(); }
                if(Collected.Num()==OrbOffsets().Num()){bChallenge=false;bWon=true;}
            }
            else if(GateOffsets().IsValidIndex(NextGate))
            {
                const FVector Gate=ArenaCenter+GateOffsets()[NextGate];
                if(FVector::DistSquared(FMath::ClosestPointOnSegment(Gate,Old,New),Gate)<FMath::Square(350.0))
                {
                    ++NextGate;GCArenaAudio::Cue(this,TEXT("Checkpoint"));
                    if(NextGate==GateOffsets().Num()){bChallenge=false;bWon=true;}
                }
            }
        }
    }
    if(WasActive&&!bChallenge){UpdateRecords();GCArenaAudio::Cue(this,bWon?TEXT("Success"):TEXT("Failure"));OnChallengeUpdated.ExecuteIfBound();}
    GCArenaAudio::UpdateLoop(EngineLoop,Throttle,bEngineLoopAvailable);
    WeatherClock=FMath::Fmod(WeatherClock+Dt,3600.f);
    if(!ActorHasTag(TEXT("GC.ReadyScene")))GCWeather::Update(Camera,WeatherClock,0);
    EffectPhase=FMath::Fmod(EffectPhase+Dt*2.f,1.f);
    GCArenaFX::Pulse(CosmeticPulse,EffectPhase,Throttle,FVector(-230,0,0));
    SetActorLocation(New);
    SetActorRotation(Rotation);
    if(!bImportedVisual)Wings->SetRelativeRotation(FRotator(0,0,Turn*3.f));
    if(PC->WasInputKeyJustPressed(EKeys::R)){if(bDuel)StartDuel();else if(bOrbs)StartOrbChallenge();else StartChallenge();}
    if(PC->WasInputKeyJustPressed(EKeys::C)) CycleCamera();
}

void AGArcadeFlight::SetDemoRoute(float Phase,float Radius)
{
    bDemoRoute=true;
    DemoPhase=Phase;
    DemoRadius=FMath::Clamp(Radius,1000.f,3200.f);
}
void AGArcadeFlight::CycleCamera()
{
    CameraIndex=(CameraIndex+1)%3;
}
const TCHAR* AGArcadeFlight::CameraName() const
{
    return CameraIndex==0?TEXT("Takip"):CameraIndex==1?TEXT("Ön görüş"):TEXT("Geniş açı");
}
void AGArcadeFlight::UpdateCamera()
{
    if(CameraIndex==1)
    {
        Camera->SetRelativeLocation(FVector(160,0,35));
        Camera->SetRelativeRotation(FRotator::ZeroRotator);
    }
    else if(CameraIndex==2)
    {
        Camera->SetRelativeLocation(FVector(-1100,650,450));
        Camera->SetRelativeRotation((FVector::ZeroVector-Camera->GetRelativeLocation()).Rotation());
    }
    else
    {
        Camera->SetRelativeLocation(FVector(-650,0,190));
        Camera->SetRelativeRotation(FRotator(-10,0,0));
    }
}

const TArray<FVector>& AGArcadeFlight::GateOffsets()
{
    static const TArray<FVector> Gates={FVector(1400,0,0),FVector(2800,800,200),FVector(2400,2600,400),FVector(0,3000,300),FVector(-2200,1000,0)};
    return Gates;
}
void AGArcadeFlight::StartChallenge()
{
    ScenarioLabel.Reset();
    bDuel=false;bDuelActive=false;
    ResetFlight();
    bOrbs=false;
    Collected.Reset();
    NextGate=0;
    Remaining=90.f;
    bWon=false;
    bChallenge=true;
    OnChallengeUpdated.ExecuteIfBound();
}

const TArray<FVector>& AGArcadeFlight::OrbOffsets()
{
    static const TArray<FVector> Orbs={FVector(1200,-1000,200),FVector(-1300,-1800,450),FVector(-2800,400,0),FVector(1600,2300,500),FVector(3200,-1200,-200)};
    return Orbs;
}
void AGArcadeFlight::StartOrbChallenge()
{
    StartChallenge();
    bOrbs=true;
    Remaining=75.f;
    OnChallengeUpdated.ExecuteIfBound();
}

void AGArcadeFlight::UpdateRecords()
{
    int32& Best=bOrbs?BestOrbScore:BestGateScore;
    Best=FMath::Max(Best,Score());
    if(bWon)
    {
        ++Wins;
        float& Time=bOrbs?BestOrbTime:BestGateTime;
        const float Elapsed=(bOrbs?75.f:90.f)-Remaining;
        if(Time<=0.f||Elapsed<Time) Time=Elapsed;
    }
}
void AGArcadeFlight::FreeFlight()
{
    ScenarioLabel.Reset();
    bDuel=false;bDuelActive=false;
    bChallenge=false;
    bWon=false;
    bOrbs=false;
    NextGate=0;
    Collected.Reset();
    Remaining=90.f;
    ResetFlight();
    OnChallengeUpdated.ExecuteIfBound();
}

void AGArcadeFlight::StartRaceRival(int32 Difficulty)
{
    if(GetController())return;
    bRival=true; RivalDifficulty=FMath::Clamp(Difficulty,0,2);
    RivalGate=0; RivalElapsed=0.f; RivalFinishedAt=0.f; RivalEnergy=1.f; bRecovering=false;
    SetActorLocation(ArenaCenter+FVector(0,220,0));
    SetActorRotation(FRotator::ZeroRotator);
}
void AGArcadeFlight::StopRaceRival()
{
    bRival=false;
}
const TCHAR* AGArcadeFlight::RivalStatus() const
{
    if(!bRival)return TEXT("Bekliyor");
    if(RivalFinishedAt>0.f)return TEXT("Bitirdi");
    return bRecovering?TEXT("Enerji topluyor"):TEXT("Parkurda");
}
void AGArcadeFlight::TickRival(float Dt)
{
    if(RivalFinishedAt>0.f||Dt<=0.f)return;
    RivalElapsed+=Dt;
    if(RivalEnergy<=0.2f)bRecovering=true;
    if(RivalEnergy>=0.85f)bRecovering=false;
    RivalEnergy=FMath::Clamp(RivalEnergy+Dt*(bRecovering?0.24f:-0.075f),0.f,1.f);
    if(!GateOffsets().IsValidIndex(RivalGate))return;
    // Arcade race only: move a display token toward the next fictional checkpoint.
    const FVector Goal=ArenaCenter+GateOffsets()[RivalGate];
    const FVector Old=GetActorLocation();
    const float Rate=(RivalDifficulty==0?320.f:RivalDifficulty==1?450.f:600.f)*(bRecovering?0.55f:1.f);
    const FVector New=FMath::VInterpConstantTo(Old,Goal,Dt,Rate);
    const FVector Motion=New-Old;
    if(!Motion.IsNearlyZero())SetActorRotation(Motion.Rotation());
    SetActorLocation(New);
    if(FVector::DistSquared(New,Goal)<FMath::Square(100.0))
    {
        ++RivalGate;
        if(RivalGate>=GateOffsets().Num())RivalFinishedAt=RivalElapsed;
    }
}

// A turn-based fictional shield minigame. No aiming, ballistic or real-world weapon model.
void AGArcadeFlight::StartDuel()
{
    FreeFlight();
    bDuel=true;bDuelActive=true;Shield=100;RivalShield=100;Charge=3;Round=0;
    DuelRemaining=60.f;DuelCooldown=0.f;
    DuelNotice=TEXT("Hamleni seç: enerji, savunma veya şarj.");
}
void AGArcadeFlight::TickDuel(float Dt)
{
    if(!bDuelActive)return;
    DuelCooldown=FMath::Max(0.f,DuelCooldown-FMath::Max(0.f,Dt));
    DuelRemaining=FMath::Max(0.f,DuelRemaining-FMath::Max(0.f,Dt));
    if(DuelRemaining<=0.f)
    {
        bDuelActive=false;
        DuelNotice=Shield>RivalShield?TEXT("Süre doldu: kazandın"):Shield<RivalShield?TEXT("Süre doldu: rakip kazandı"):TEXT("Berabere");
    }
}
void AGArcadeFlight::DuelChoice(int32 Choice)
{
    if(!bDuelActive||DuelCooldown>0.f||Choice<0||Choice>2)return;
    if(Choice==0&&Charge<=0){DuelNotice=TEXT("Enerji yetersiz. Şarj et.");return;}
    ++Round;
    DuelCooldown=1.f;
    // Abstract opponent card chosen from a repeating three-state game rule.
    const int32 Opponent=Round%3;
    if(Choice==0){--Charge;RivalShield=FMath::Max(0,RivalShield-(Opponent==1?8:22));}
    else if(Choice==2)Charge=FMath::Min(3,Charge+1);
    if(Opponent==0)Shield=FMath::Max(0,Shield-(Choice==1?5:18));
    if(Opponent==2)RivalShield=FMath::Min(100,RivalShield+5);
    DuelNotice=FString::Printf(TEXT("Tur %d tamamlandı."),Round);
    if(Shield==0||RivalShield==0)
    {
        bDuelActive=false;
        DuelNotice=Shield==RivalShield?TEXT("Berabere"):RivalShield==0?TEXT("Kazandın"):TEXT("Rakip kazandı");
    }
}

void AGArcadeFlight::SelectAircraft(int32 Index)
{
    if(Index<0||Index>1||bChallenge||bDuelActive)return;
    VisualModel=Index;RefreshVehicleVisual();
}
void AGArcadeFlight::RefreshVehicleVisual()
{
    bImportedVisual=DisplayId!=INDEX_NONE?
        AGDisplayHangar::ApplyVisual(ImportedVisual,DisplayId,210.0,-40.0):GCVisual::Load(ImportedVisual,VisualModel==0?TEXT("Aero_A100"):TEXT("Aero_A200"),VisualModel==0?180.0:220.0,-40.0);
    Body->SetVisibility(!bImportedVisual);Wings->SetVisibility(!bImportedVisual);
    if(!bImportedVisual){Body->SetRelativeScale3D(VisualModel==0?FVector(2.8,.55,.55):FVector(3.6,.65,.65));}
}

void AGArcadeFlight::StartVariableChallenge(int32 Seed)
{
    FRandomStream Random(Seed);
    if(Random.RandRange(0,1)==0){StartChallenge();ScenarioLabel=TEXT("Değişken geçit parkuru");}else{StartOrbChallenge();ScenarioLabel=TEXT("Değişken küre görevi");}
}

void AGArcadeFlight::SetArenaModel(int32 CatalogId)
{
    if(!AGDisplayHangar::Catalog(0).Contains(CatalogId)||!AGDisplayHangar::ResolveMesh(CatalogId))return;
    DisplayId=CatalogId;
    RefreshVehicleVisual();
}
