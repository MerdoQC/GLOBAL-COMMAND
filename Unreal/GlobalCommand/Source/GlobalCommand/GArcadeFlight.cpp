#include "GArcadeFlight.h"
#include "GArenaAlignment.h"
#include "GNativeDrive.h"
#include "GAirLook.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "GVehicleVisual.h"
#include "GDisplayHangar.h"
#include "GArenaAudio.h"
#include "GArenaCamera.h"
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
    NativeDrive=CreateDefaultSubobject<UGNativeDrive>(TEXT("NativeDrive"));
    FlightRoot=CreateDefaultSubobject<USceneComponent>(TEXT("FlightRoot"));
    SetRootComponent(FlightRoot);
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
    Vapour=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("WingMist"));
    Vapour->SetupAttachment(FlightRoot);
    Vapour->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Vapour->SetCastShadow(false);
    Glow=CreateDefaultSubobject<UPointLightComponent>(TEXT("WarmExhaust"));
    Glow->SetupAttachment(FlightRoot);
    Glow->SetRelativeLocation(FVector(-223,0,0));
    Glow->SetCastShadows(false);
    Glow->SetLightColor(FLinearColor(1,.32f,.07f));
    Glow->SetAttenuationRadius(135.f);
    Glow->SetIntensity(0.f);
    Body->SetStaticMesh(Sphere.Object);
    Wings->SetStaticMesh(Cube.Object);
}
void AGArcadeFlight::BeginPlay()
{
    Super::BeginPlay();
    if(auto* Mist=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/GCFlight/M_WingMist.M_WingMist"),nullptr,LOAD_NoWarn|LOAD_Quiet))
    {
        Vapour->SetMaterial(0,Mist);
        bHasVapour=true;
    }
    ArenaCenter=GetActorLocation();
    ResetFlight();
    RefreshVehicleVisual();
    bEngineLoopAvailable=GCArenaAudio::InitLoop(EngineLoop,TEXT("FlightLoop"));
}
void AGArcadeFlight::ResetFlight()
{
    History.Reset();Vapour->ClearAllMeshSections();
    NativeDrive->ResetDrive();
    Throttle=0.5f; Motion=FGFlightMotion{}; LookYaw=LookPitch=0.f; Energy=1.f;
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
        const float Lane=bFormation?1.f:(DemoRadius-1800.f)/450.f;
        const FVector Offset(FMath::Cos(DemoPhase)*Radius,FMath::Sin(DemoPhase)*Radius,GCAirLook::Altitude(DemoPhase,Lane));
        const FVector Previous=GetActorLocation();
        SetActorLocation(ArenaCenter+Offset);
        if(!Previous.Equals(GetActorLocation(),.01))
        {
            FRotator Pose=(GetActorLocation()-Previous).Rotation();
            Pose.Roll=18.f;
            SetActorRotation(Pose);
        }
        UpdateVapour(.73f);
        return;
    }
    auto* PC=Cast<APlayerController>(GetController());
    if(PC&&DisplayId!=INDEX_NONE&&PC->WasInputKeyJustPressed(EKeys::V))
    {
        GCArenaAlignment::Rotate(DisplayId);
        RefreshVehicleVisual();
    }
    if(!PC){NativeDrive->ResetDrive();GCArenaAudio::UpdateLoop(EngineLoop,0.f,false);return;}
    const float Dt=FMath::Clamp(DeltaSeconds,0.f,0.05f);
    float DX=0.f,DY=0.f;
    PC->GetInputMouseDelta(DX,DY);
    if(PC->IsInputKeyDown(EKeys::RightMouseButton))
    {
        LookYaw=FMath::Clamp(LookYaw+DX*.32f,-155.f,155.f);
        LookPitch=FMath::Clamp(LookPitch+DY*.28f,-45.f,55.f);
    }
    else
    {
        LookYaw=FGFlightMotion::Ease(LookYaw,0.f,6.f,Dt);
        LookPitch=FGFlightMotion::Ease(LookPitch,0.f,6.f,Dt);
    }
    const bool bInside=CameraIndex==1;
    const float Radius=(CameraIndex==0?570.f:1180.f)+Motion.Speed*135.f;
    const FRotator View(bInside?LookPitch:FMath::Clamp(LookPitch-9.f,-68.f,45.f),
        LookYaw+(CameraIndex==2?-30.f:0.f),bInside?0.f:-Motion.Bank*.6f);
    const FVector Eye=bInside?FVector(140,0,46):FVector(0,0,45)-View.Vector()*Radius;
    NativeDrive->SetView(Camera,Eye,View,bInside);
    Camera->SetFieldOfView(FGFlightMotion::Ease(Camera->FieldOfView,bInside?82.f:63.f+Motion.Speed*16.f,4.f,Dt));
    TickDuel(Dt);
    auto Axis=[this,PC](FKey Positive,FKey Negative){return NativeDrive->Axis(PC,Positive,Negative);};
    Throttle=FMath::Clamp(Throttle+Axis(EKeys::W,EKeys::S)*Dt*0.35f,0.f,1.f);
    // Abstract arcade energy, independent of real aircraft systems.
    Energy=FMath::Clamp(Energy+Dt*(Throttle>0.75f?-0.12f:0.08f),0.f,1.f);
    if(Energy<=0.01f) Throttle=FMath::Min(Throttle,0.75f);
    const float Turn=Axis(EKeys::D,EKeys::A);
    Motion.Advance(Dt,Throttle,Turn,Axis(EKeys::Up,EKeys::Down));
    // Constrain the displacement first. Render the attitude of that same step,
    // never a vector across a wrap seam or a climb beyond the height limit.
    const FVector Old=GetActorLocation();
    const FVector Local=Old-ArenaCenter;
    const FRotator Requested(Motion.Pitch,Motion.Heading,Motion.Bank);
    FVector FlightStep=Requested.Vector()*FMath::Lerp(250.f,950.f,Motion.Speed)*Dt;
    const double LimitedZ=FMath::Clamp(Local.Z+FlightStep.Z,-1200.,1800.)-Local.Z;
    if(FMath::Abs(LimitedZ-FlightStep.Z)>1.e-6)
    {
        Motion.PitchRate=0.f;
        Motion.Pitch=0.f;
    }
    FlightStep.Z=LimitedZ;
    FRotator Rotation(FlightStep.IsNearlyZero()?Motion.Pitch:FlightStep.Rotation().Pitch,Motion.Heading,Motion.Bank);
    FVector Next=Old+FlightStep;
    // Wrap the small abstract play field and constrain height.
    FVector Offset=Next-ArenaCenter;
    if(Offset.X>4500) Offset.X-=9000.;
    if(Offset.X<-4500) Offset.X+=9000.;
    if(Offset.Y>4500) Offset.Y-=9000.;
    if(Offset.Y<-4500) Offset.Y+=9000.;
    Offset.Z=FMath::Clamp(Offset.Z,-1200.0,1800.0);
    FVector New=ArenaCenter+Offset;
    const FRotator RequestedPose=Rotation;
    if(NativeDrive->Step(EGDriveKind::Flight,Dt,ArenaCenter,RequestedPose,
        FMath::Lerp(250.f,950.f,Motion.Speed),Motion.Speed,New,Rotation))
        Next=New;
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
                    if(!Collected.Contains(I)&&FVector::DistSquared(FMath::ClosestPointOnSegment(ArenaCenter+OrbOffsets()[I],Old,Next),ArenaCenter+OrbOffsets()[I])<FMath::Square(300.0))
                    { Collected.Add(I); GCArenaAudio::Cue(this,TEXT("Checkpoint")); OnChallengeUpdated.ExecuteIfBound(); }
                if(Collected.Num()==OrbOffsets().Num()){bChallenge=false;bWon=true;}
            }
            else if(GateOffsets().IsValidIndex(NextGate))
            {
                const FVector Gate=ArenaCenter+GateOffsets()[NextGate];
                if(FVector::DistSquared(FMath::ClosestPointOnSegment(Gate,Old,Next),Gate)<FMath::Square(350.0))
                {
                    ++NextGate;GCArenaAudio::Cue(this,TEXT("Checkpoint"));
                    if(NextGate==GateOffsets().Num()){bChallenge=false;bWon=true;}
                }
            }
        }
    }
    if(WasActive&&!bChallenge){UpdateRecords();GCArenaAudio::Cue(this,bWon?TEXT("Success"):TEXT("Failure"));OnChallengeUpdated.ExecuteIfBound();}
    GCArenaAudio::UpdateLoop(EngineLoop,Motion.Speed,bEngineLoopAvailable);
    WeatherClock=FMath::Fmod(WeatherClock+Dt,3600.f);
    if(!ActorHasTag(TEXT("GC.ReadyScene")))GCWeather::Update(Camera,WeatherClock,0);
    SetActorLocation(New);
    SetActorRotation(Rotation);
    Glow->SetIntensity(bInside?0.f:250.f+Throttle*1400.f);
    Vapour->SetVisibility(!bInside);
    UpdateVapour(Motion.Speed);
    auto& Grade=Camera->PostProcessSettings;
    Grade.bOverride_ColorSaturation=true;
    Grade.ColorSaturation=FVector4(1,1,1,.81);
    Grade.bOverride_BloomIntensity=true;
    Grade.BloomIntensity=.42f;
    Grade.bOverride_VignetteIntensity=true;
    Grade.VignetteIntensity=.23f;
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
    LookYaw=LookPitch=0.f;
    ImportedVisual->SetOwnerNoSee(CameraIndex==1);
    Body->SetOwnerNoSee(CameraIndex==1);
    Wings->SetOwnerNoSee(CameraIndex==1);
    UpdateCamera();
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
    const FVector RivalDelta=New-Old;
    if(!RivalDelta.IsNearlyZero())SetActorRotation(RivalDelta.Rotation());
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

void AGArcadeFlight::UpdateVapour(float Power)
{
    if(!bHasVapour)return;
    const double Now=GetWorld()->GetTimeSeconds();
    const FVector Origin=GetActorLocation();
    if(History.Num() && (FVector::DistSquared(History.Last().Point,Origin)>250000. || Now-History.Last().Time>.3))
        History.Reset();
    while(History.Num() && Now-History[0].Time>1.8)History.RemoveAt(0);
    if(History.Num() && Now-History.Last().Time<.05)return;
    History.Add(FVisualSample{Origin,GetActorRightVector(),GetActorForwardVector(),Now});
    if(History.Num()<2){Vapour->ClearAllMeshSections();return;}
    TArray<FVector> V;
    TArray<int32> Tri;
    TArray<FColor> Colors;
    const auto Local=GetActorTransform().Inverse();
    for(double Sign:{-1.,1.})
    {
        for(int32 I=0;I<History.Num();++I)
        {
            const auto& Sample=History[I];
            const float Age=float(Now-Sample.Time);
            const FVector Centre=Sample.Point-Sample.Forward*95.+Sample.Side*(Sign*105.);
            const int32 K=V.Num();
            for(int32 J=-1;J<=1;++J)
            {
                V.Add(Local.TransformPosition(Centre+Sample.Side*(J*(2.+Age*10.))));
                const uint8 Alpha=J==0?uint8(95.f*Power*GCAirLook::Fade(Age,1.8f)):0;
                Colors.Add(FColor(231,239,255,Alpha));
            }
            if(I)Tri.Append({K-3,K-2,K,K,K-2,K+1,K-2,K-1,K+1,K+1,K-1,K+2});
        }
    }
    Vapour->CreateMeshSection(0,V,Tri,TArray<FVector>(),TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>(),false);
}
