#include "GArcadeGround.h"
#include "GArenaAlignment.h"
#include "GNativeDrive.h"
#include "GVisualMotion.h"
#include "GVehicleVisual.h"
#include "KismetProceduralMeshLibrary.h"
#include "ProceduralMeshComponent.h"
#include "GDisplayHangar.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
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

AGArcadeGround::AGArcadeGround()
{
    PrimaryActorTick.bCanEverTick=true;
    NativeDrive=CreateDefaultSubobject<UGNativeDrive>(TEXT("NativeDrive"));
    Root=CreateDefaultSubobject<USceneComponent>(TEXT("VehicleRoot"));
    SetRootComponent(Root);
    CosmeticPulse=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CosmeticPulse"));
    CosmeticPulse->SetupAttachment(Root);
    CosmeticPulse->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CosmeticPulse->SetVisibility(false);
    EngineLoop=CreateDefaultSubobject<UAudioComponent>(TEXT("EngineLoop"));
    EngineLoop->SetupAttachment(Root);
    EngineLoop->bAutoActivate=false;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(Root);
    Body->SetStaticMesh(Cube.Object);
    Body->SetRelativeScale3D(FVector(3.2,1.7,0.85));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Cabin=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cabin"));
    Cargo=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cargo"));
    for(auto* C:{Cabin.Get(),Cargo.Get()})
    {
        C->SetupAttachment(Root);C->SetStaticMesh(Cube.Object);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    Cabin->SetRelativeLocation(FVector(100,0,65));
    Cabin->SetRelativeScale3D(FVector(1.05,1.55,0.65));
    Cargo->SetRelativeLocation(FVector(-60,0,52));
    Cargo->SetRelativeScale3D(FVector(1.8,1.5,0.35));
    for(int32 I=0;I<4;++I)
    {
        auto* W=CreateDefaultSubobject<UStaticMeshComponent>(FName(*FString::Printf(TEXT("Wheel%d"),I)));
        W->SetupAttachment(Root);
        W->SetStaticMesh(Cylinder.Object);
        W->SetRelativeLocation(FVector(I<2?-105:105,I%2?-85:85,-30));
        W->SetRelativeScale3D(FVector(0.7,0.7,0.35));
        W->SetRelativeRotation(FRotator(0,0,90));
        W->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Wheels.Add(W);
    }
    ImportedVisual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ImportedVisual"));
    FrameRoot=CreateDefaultSubobject<USceneComponent>(TEXT("FrameRoot"));
    FrameRoot->SetupAttachment(Root);
    Pivot=CreateDefaultSubobject<USceneComponent>(TEXT("UpperPivot"));
    Pivot->SetupAttachment(FrameRoot);
    ImportedVisual->SetupAttachment(FrameRoot);
    ImportedVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ImportedVisual->SetVisibility(false);
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Root);
    Camera->SetRelativeLocation(FVector(-750,0,300));
    Camera->SetRelativeRotation(FRotator(-18,0,0));
}
void AGArcadeGround::BeginPlay(){Super::BeginPlay();Center=GetActorLocation();ResetVehicle();RefreshVehicleVisual();bEngineLoopAvailable=GCArenaAudio::InitLoop(EngineLoop,TEXT("GroundLoop"));}
void AGArcadeGround::ResetVehicle(){NativeDrive->ResetDrive();UpperYaw=0;Pivot->SetRelativeRotation(FRotator::ZeroRotator);Speed=0;Heading=0;WheelSpin=0.f;Integrity=1.f;Impacts=0;ImpactCooldown=0.f;SetActorLocation(Center);SetActorRotation(FRotator::ZeroRotator);for(auto& W:Wheels)if(W)W->SetRelativeRotation(FRotator(0,0,90));if(CosmeticPulse)CosmeticPulse->SetVisibility(false);}
void AGArcadeGround::CycleCamera()
{
    CameraIndex=(CameraIndex+1)%3;
}
void AGArcadeGround::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(bRallyRival){TickRallyRival(FMath::Clamp(DeltaSeconds,0.f,0.05f));return;}
    if(bDemoRoute)
    {
        const float Dt=FMath::Clamp(DeltaSeconds,0.f,0.05f);
        DemoPhase=FMath::Fmod(DemoPhase+Dt*.09f,2.f*PI);
        FVector Pos=Center+FVector(FMath::Cos(DemoPhase)*DemoRadius,FMath::Sin(DemoPhase)*DemoRadius,0);
        const FVector Tangent(-FMath::Sin(DemoPhase),FMath::Cos(DemoPhase),0);
        FRotator Pose=Tangent.Rotation();
        if(ActorHasTag(TEXT("GC.ReadyScene")))
        {
            FHitResult Hit;
            const FCollisionQueryParams Query(SCENE_QUERY_STAT(GCDemoFloor),false,this);
            if(!GetWorld()->LineTraceSingleByChannel(Hit,Pos+FVector(0,0,10000),Pos-FVector(0,0,10000),ECC_Visibility,Query))return;
            Pos.Z=Hit.ImpactPoint.Z+65.;
            Pose=FRotationMatrix::MakeFromZX(Hit.ImpactNormal,Tangent).Rotator();
        }
        SetActorLocationAndRotation(Pos,Pose);
        return;
    }
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC){NativeDrive->ResetDrive();GCArenaAudio::UpdateLoop(EngineLoop,0.f,false);return;}
    const float Dt=FMath::Clamp(DeltaSeconds,0.f,0.05f);
    const FVector CameraTarget=CameraIndex==0?FVector(-750,0,300):CameraIndex==1?FVector(180,0,80):FVector(-100,0,1300);
    NativeDrive->SetView(Camera,CameraTarget,CameraIndex==1?FRotator::ZeroRotator:(-CameraTarget).Rotation(),CameraIndex==1);
    const float Drive=NativeDrive->Axis(PC,EKeys::W,EKeys::S);
    const float Turn=FMath::Clamp(NativeDrive->Axis(PC,EKeys::D,EKeys::A)
        +float(PC->IsInputKeyDown(EKeys::Right))-float(PC->IsInputKeyDown(EKeys::Left)),-1.f,1.f);
    if(DisplayId!=INDEX_NONE)
    {
        if(bImportedVisual && PC->WasInputKeyJustPressed(EKeys::V))
        {
            GCArenaAlignment::Rotate(DisplayId);
            FrameRoot->AddLocalRotation(FRotator(0,90,0));
        }
        const int32 Adjust=int32(PC->WasInputKeyJustPressed(EKeys::X))-int32(PC->WasInputKeyJustPressed(EKeys::Z));
        if(Adjust){Seam=FMath::Clamp(Seam+Adjust*.025f,.2f,.85f);SplitVisual();}
        if(Upper)
        {
            const float RotationInput=float(PC->IsInputKeyDown(EKeys::E))-float(PC->IsInputKeyDown(EKeys::Q));
            UpperYaw=FMath::UnwindDegrees(UpperYaw+RotationInput*Dt*90.f);
            Pivot->SetRelativeRotation(FRotator(0,UpperYaw,0));
        }
    }
    const bool bAuthored=ActorHasTag(TEXT("GC.ReadyScene"));
    const float Surface=(bAuthored||OnRoad())?1.f:0.65f;
    const float Target=Integrity<=0.f||PC->IsInputKeyDown(EKeys::SpaceBar)?0.f:Drive*SpeedLimit()*(Drive<0?0.4f:1.f)*Surface;
    const bool bBraking=PC->IsInputKeyDown(EKeys::SpaceBar)||Drive*Speed<0.f;
    Speed=FMath::FInterpConstantTo(Speed,Target,Dt,SpeedLimit()*(bBraking?2.4f:Drive==0.f?.45f:.85f));
    ImpactCooldown=FMath::Max(0.f,ImpactCooldown-Dt);
    if(Integrity>0.f)Heading=FMath::UnwindDegrees(Heading+Turn*Dt*FMath::Lerp(82.f,46.f,SpeedPercent()));
    const FRotator Facing(0,Heading,0);
    const FVector StartOffset=GetActorLocation()-Center;
    const FVector StepDelta=Facing.Vector()*Speed*Dt;
    const double Fraction=bAuthored?1.:GCVisualMotion::Travel(StartOffset.X,StartOffset.Y,StepDelta.X,StepDelta.Y,4500.);
    FVector P=StartOffset+StepDelta*Fraction;
    if(Fraction<1.)Speed=0.f;
    P.Z=0;
    const FVector Old=GetActorLocation()-Center;
    FRotator BodyRotation=Facing;
    if(bAuthored)
    {
        FCollisionQueryParams Query(SCENE_QUERY_STAT(GCGroundSurface),false,this);
        const FVector Probe(Center.X+P.X,Center.Y+P.Y,GetActorLocation().Z);
        FHitResult FloorHit;
        const bool bFloor=GetWorld()->LineTraceSingleByChannel(FloorHit,Probe+FVector(0,0,35),
            Probe-FVector(0,0,200),ECC_Visibility,Query);
        if(bFloor && FloorHit.ImpactNormal.Z>.78 && FMath::Abs(FloorHit.ImpactPoint.Z+65.-Probe.Z)<50.)
        {
            P.Z=FloorHit.ImpactPoint.Z+65.-Center.Z;
            const FVector N=FloorHit.ImpactNormal;
            const FVector Forward=Facing.Vector();
            const FVector AlongSlope(Forward.X,Forward.Y,-FVector::DotProduct(N,Forward)/N.Z);
            BodyRotation=FRotationMatrix::MakeFromZX(N,AlongSlope).Rotator();
        }
        else {P=Old;Speed=0.f;}
    }
    else for(const FVector& O:Obstacles())
    {
        if(FVector::DistSquared2D(P,O)<FMath::Square(270.0))
        {
            if(ImpactCooldown<=0.f&&FMath::Abs(Speed)>20.f)
            {
                const float Loss=0.05f+SpeedPercent()*0.15f;
                Integrity=FMath::Max(0.f,Integrity-Loss);
                if(bCargo)Condition=FMath::Max(0.f,Condition-Loss);
                ++Impacts;ImpactCooldown=0.8f;GCArenaAudio::Cue(this,TEXT("Impact"));
            }
            P=Old;Speed=0.f;break;
        }
    }
    FVector BodyPosition=Center+P;
    if(bAuthored && NativeDrive->Step(EGDriveKind::Ground,Dt,Center,Facing,Speed,SpeedPercent(),BodyPosition,BodyRotation))
        P=BodyPosition-Center;
    SetActorLocation(BodyPosition);SetActorRotation(BodyRotation);
    Cargo->SetVisibility(!bImportedVisual&&(Model==1||bCargo));
    const bool WasActive=bActive;
    UpdateGroundMission(Dt,P);
    if(WasActive&&!bActive)GCArenaAudio::Cue(this,bWon?TEXT("Success"):TEXT("Failure"));
    GCArenaAudio::UpdateLoop(EngineLoop,SpeedPercent(),bEngineLoopAvailable);
    WeatherClock=FMath::Fmod(WeatherClock+Dt,3600.f);
    if(!ActorHasTag(TEXT("GC.ReadyScene")))GCWeather::Update(Camera,WeatherClock,2);
    // Keep the wheel spin on its local axle and apply steering only to front wheels.
    WheelSpin=FMath::UnwindDegrees(WheelSpin+FMath::RadiansToDegrees(Speed*Dt/35.f));
    if(!bImportedVisual)
    {
        for(int32 I=0;I<Wheels.Num();++I)
        {
            auto* W=Wheels[I].Get();
            if(!W)continue;
            const float Spin=WheelSpin;
            const float Steer=I>=2?Turn*24.f:0.f;
            W->SetRelativeRotation(FRotator(0,Steer,0).Quaternion()*FRotator(0,0,90).Quaternion()*FQuat(FVector::UpVector,FMath::DegreesToRadians(Spin)));
        }
    }
    if(PC->WasInputKeyJustPressed(EKeys::C)) CycleCamera();
    if(PC->WasInputKeyJustPressed(EKeys::R)){if(bRally)StartRally(DifficultyIndex);else if(Mission==1)StartDelivery();else if(Mission==2)StartTrial();else if(Mission==3)StartZoneContest();else FreeDrive();}
}

const TArray<FVector>& AGArcadeGround::Stops()
{
    static const TArray<FVector> Points={FVector(1200,0,0),FVector(2000,1700,0),FVector(-1000,2400,0),FVector(-2700,0,0)};
    return Points;
}
FVector AGArcadeGround::Garage(){return FVector(-2300,-2200,0);}
void AGArcadeGround::StartDelivery()
{
    ScenarioLabel.Reset();
    bRally=false;
    ResetVehicle();Mission=1;Visited=0;Remaining=120.f;Condition=1.f;StopTime=0.f;bCargo=true;bActive=true;bWon=false;
    OnRallyChanged.ExecuteIfBound();
}
void AGArcadeGround::StartTrial()
{
    ScenarioLabel.Reset();
    bRally=false;
    ResetVehicle();Mission=2;Visited=0;Remaining=80.f;Condition=1.f;StopTime=0.f;bCargo=false;bActive=true;bWon=false;
    OnRallyChanged.ExecuteIfBound();
}
void AGArcadeGround::FreeDrive()
{
    ScenarioLabel.Reset();
    bRally=false;
    ResetVehicle();Mission=0;Visited=0;Remaining=0.f;Condition=1.f;StopTime=0.f;bCargo=false;bActive=false;bWon=false;
    OnRallyChanged.ExecuteIfBound();
}
void AGArcadeGround::UpdateGroundMission(float Dt,const FVector& Offset)
{
    if(!bActive)return;
    if(Mission==3){UpdateZoneContest(Dt,Offset);return;}
    if(Integrity<=0.f){bActive=false;return;}
    Remaining=FMath::Max(0.f,Remaining-FMath::Max(0.f,Dt));
    if(Remaining<=0.f){bActive=false;return;}
    if(Mission==1)
    {
        // Abstract cargo condition penalty for leaving the marked play area.
        if(FMath::Abs(Offset.X)>4100||FMath::Abs(Offset.Y)>4100)
            Condition=FMath::Max(0.f,Condition-FMath::Clamp(Dt,0.f,0.1f)*0.15f);
        if(Condition<=0.f){bActive=false;return;}
        const bool Stopped=FVector::DistSquared(Offset,Garage())<FMath::Square(350.0)&&FMath::Abs(Speed)<40.f;
        StopTime=Stopped?StopTime+FMath::Clamp(Dt,0.f,0.1f):0.f;
        if(StopTime>=2.f){bCargo=false;Visited=1;bWon=true;bActive=false;}
    }
    else if(Mission==2&&Stops().IsValidIndex(Visited))
    {
        if(FVector::DistSquared(Offset,Stops()[Visited])<FMath::Square(300.0))
        {
            ++Visited;GCArenaAudio::Cue(this,TEXT("Checkpoint"));
            if(Visited==Stops().Num()){bWon=true;bActive=false;}
        }
    }
}

const TArray<FVector>& AGArcadeGround::Obstacles()
{
    static const TArray<FVector> Values={FVector(1300,900,0),FVector(-1300,1100,0),FVector(2800,-1600,0),FVector(-700,-2600,0)};
    return Values;
}
bool AGArcadeGround::OnRoad() const
{
    const FVector P=GetActorLocation()-Center;
    return FMath::Abs(P.X)<=450.0||FMath::Abs(P.Y)<=450.0;
}
int32 AGArcadeGround::Score() const
{
    if(Mission==3)return ZonePoints;
    if(Mission==1)return bWon?FMath::RoundToInt(Condition*500.f):0;
    return Mission==2?FMath::Max(0,Visited*125-Impacts*15):0;
}
const TCHAR* AGArcadeGround::FailureReason() const
{
    if(Integrity<=0.f)return TEXT("Araç devre dışı");
    if(Condition<=0.f)return TEXT("Yük hasarlı");
    if(Remaining<=0.f)return TEXT("Süre doldu");
    return TEXT("Görev tamamlanmadı");
}
void AGArcadeGround::SelectVehicle(int32 Index)
{
    if(Index<0||Index>1||bActive)return;
    Model=Index;
    Body->SetRelativeScale3D(Model==0?FVector(3.2,1.7,0.85):FVector(3.5,1.8,0.85));
    Cargo->SetRelativeScale3D(Model==0?FVector(1.8,1.5,0.35):FVector(2.0,1.6,1.2));
    Cargo->SetRelativeLocation(FVector(-60,0,Model==0?52:96));
    FreeDrive();
    RefreshVehicleVisual();
}

void AGArcadeGround::StartRally(int32 Difficulty)
{
    StartTrial();
    bRally=true;DifficultyIndex=FMath::Clamp(Difficulty,0,2);
    OnRallyChanged.ExecuteIfBound();
}
void AGArcadeGround::StartRallyRival(int32 Difficulty)
{
    if(GetController())return;
    ResetVehicle();
    bRallyRival=true;DifficultyIndex=FMath::Clamp(Difficulty,0,2);
    RivalStop=0;RivalElapsed=0.f;RivalFinish=0.f;bRivalDetour=false;
    SetActorLocation(Center+FVector(0,-320,0));
}
void AGArcadeGround::StopRallyRival()
{
    bRallyRival=false;Speed=0.f;bRivalDetour=false;
}
void AGArcadeGround::TickRallyRival(float Dt)
{
    if(RivalFinish>0.f||!Stops().IsValidIndex(RivalStop))return;
    RivalElapsed+=Dt;
    const FVector Old=GetActorLocation();
    const FVector Goal=Center+Stops()[RivalStop];
    if(bRivalDetour&&FVector::DistSquared2D(Old,RivalDetour)<FMath::Square(80.0))bRivalDetour=false;
    if(!bRivalDetour)
    {
        if(!ActorHasTag(TEXT("GC.ReadyScene")))for(const FVector& O:Obstacles())
        {
            const FVector Prop=Center+O;
            const FVector Segment=FMath::ClosestPointOnSegment(Prop,Old,Goal);
            if(FVector::DistSquared2D(Segment,Prop)<FMath::Square(410.0))
            {
                const FVector Forward=(Goal-Old).GetSafeNormal2D();
                const FVector Side(-Forward.Y,Forward.X,0);
                RivalDetour=Prop+Side*650.0+Forward*450.0;
                bRivalDetour=true;
                break;
            }
        }
    }
    const FVector Waypoint=bRivalDetour?RivalDetour:Goal;
    const float Rate=(DifficultyIndex==0?170.f:DifficultyIndex==1?250.f:340.f)*(OnRoad()?1.f:0.65f);
    Speed=FMath::FInterpTo(Speed,Rate,Dt,2.f);
    const FVector New=FMath::VInterpConstantTo(Old,Waypoint,Dt,Speed);
    const FVector Motion=New-Old;
    if(!Motion.IsNearlyZero())SetActorRotation(Motion.Rotation());
    SetActorLocation(New);
    for(auto& W:Wheels)W->AddLocalRotation(FQuat(FVector::UpVector,Speed*Dt/35.f));
    if(FVector::DistSquared(New,Goal)<FMath::Square(250.0))
    {
        ++RivalStop;bRivalDetour=false;
        if(RivalStop==Stops().Num()){RivalFinish=RivalElapsed;Speed=0.f;}
    }
}

const TArray<FVector>& AGArcadeGround::ContestZones()
{
    static const TArray<FVector> Zones={FVector(1000,-1500,0),FVector(2700,700,0),FVector(-2100,2400,0)};
    return Zones;
}
void AGArcadeGround::StartZoneContest()
{
    FreeDrive();Mission=3;Remaining=90.f;bActive=true;
    ZonePoints=0;RivalPoints=0;RivalClock=0.f;StopTime=0.f;
    ContestResult=TEXT("Renkli oyun alanlarında durarak puan kazan.");
}
void AGArcadeGround::UpdateZoneContest(float Dt,const FVector& Offset)
{
    // Fictional sport scoring zones, not a tactical or weapon simulation.
    if(Integrity<=0.f){bActive=false;bWon=false;ContestResult=TEXT("Araç devre dışı");return;}
    const float Elapsed=FMath::Min(Remaining,FMath::Max(0.f,Dt));
    Remaining=FMath::Max(0.f,Remaining-Elapsed);
    RivalClock+=Elapsed;
    while(RivalClock>=12.f){RivalClock-=12.f;RivalPoints+=35;}
    if(Remaining>0.f&&ContestZones().IsValidIndex(Visited))
    {
        const bool Inside=FVector::DistSquared2D(Offset,ContestZones()[Visited])<=FMath::Square(350.0);
        StopTime=Inside&&FMath::Abs(Speed)<45.f?FMath::Min(3.f,StopTime+FMath::Min(Elapsed,0.1f)):0.f;
        if(StopTime>=3.f){ZonePoints+=100;++Visited;StopTime=0.f;GCArenaAudio::Cue(this,TEXT("Checkpoint"));}
    }
    if(Remaining<=0.f||Visited==ContestZones().Num())
    {
        bActive=false;bWon=ZonePoints>RivalPoints;
        ContestResult=bWon?TEXT("Kazandın"):ZonePoints==RivalPoints?TEXT("Berabere"):TEXT("Rakip kazandı");
    }
}

void AGArcadeGround::RefreshVehicleVisual()
{
    FrameRoot->SetRelativeRotation(FRotator::ZeroRotator);
    bImportedVisual=DisplayId!=INDEX_NONE?
        AGDisplayHangar::ApplyVisual(ImportedVisual,DisplayId,210.0,-65.0):GCVisual::Load(ImportedVisual,Model==0?TEXT("Terra_T60"):TEXT("Terra_T80"),Model==0?195.0:215.0,-65.0);
    Body->SetVisibility(!bImportedVisual);Cabin->SetVisibility(!bImportedVisual);
    Cargo->SetVisibility(!bImportedVisual&&(Model==1||bCargo));
    for(auto& W:Wheels)W->SetVisibility(!bImportedVisual);
}

void AGArcadeGround::StartVariableChallenge(int32 Seed)
{
    FRandomStream Random(Seed);
    if(Random.RandRange(0,1)==0){StartTrial();Remaining=Random.RandRange(65,100);ScenarioLabel=TEXT("Değişken sürüş parkuru");}else{StartDelivery();Remaining=Random.RandRange(90,135);ScenarioLabel=TEXT("Değişken teslimat");}
}

void AGArcadeGround::SetDemoRoute(float Phase,float Radius)
{
    bDemoRoute=true;DemoPhase=Phase;DemoRadius=FMath::Clamp(Radius,3400.f,4100.f);
}

void AGArcadeGround::SetArenaModel(int32 CatalogId)
{
    if(!AGDisplayHangar::Catalog(1).Contains(CatalogId)||!AGDisplayHangar::ResolveMesh(CatalogId))return;
    DisplayId=CatalogId;
    Seam=CatalogId==15?.61f:.47f;
    FrameRoot->SetRelativeRotation(FRotator::ZeroRotator);
    RefreshVehicleVisual();
    if(IsPlayerControlled())SplitVisual();
}

const TCHAR* AGArcadeGround::VehicleName() const
{
    return DisplayId!=INDEX_NONE?AGDisplayHangar::ModelName(DisplayId):(Model==0?TEXT("Terra T-60"):TEXT("Terra T-80"));
}

void AGArcadeGround::SplitVisual()
{
    if(Upper){Upper->DestroyComponent();Upper=nullptr;}
    if(Lower){Lower->DestroyComponent();Lower=nullptr;}
    UpperYaw=0.f;
    Pivot->SetRelativeTransform(FTransform::Identity);
    if(!bImportedVisual)return;
    ImportedVisual->SetVisibility(true);
    UStaticMesh* Mesh=ImportedVisual->GetStaticMesh();
    if(!Mesh)return;
#if !WITH_EDITOR
    if(!Mesh->bAllowCPUAccess)return;
#endif
    const FVector Half=Mesh->GetBounds().BoxExtent;
    const double Scale=ImportedVisual->GetRelativeScale3D().X;
    const double CutZ=-65.+2.*Scale*FMath::Min(Half.Z*.92,FMath::Min(Half.X,Half.Y)*Seam);
    auto* BasePart=NewObject<UProceduralMeshComponent>(this);
    BasePart->SetupAttachment(FrameRoot);
    BasePart->SetRelativeTransform(ImportedVisual->GetRelativeTransform());
    BasePart->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BasePart->RegisterComponent();
    UKismetProceduralMeshLibrary::CopyProceduralMeshFromStaticMeshComponent(ImportedVisual.Get(),0,BasePart,false);
    auto HasFaces=[](UProceduralMeshComponent* Part){
        if(!Part)return false;
        for(int32 I=0;I<Part->GetNumSections();++I)
        {
            const auto* Section=Part->GetProcMeshSection(I);
            if(Section&&Section->ProcIndexBuffer.Num()>=3)return true;
        }
        return false;
    };
    if(!HasFaces(BasePart)){BasePart->DestroyComponent();return;}
    UProceduralMeshComponent* TopPart=nullptr;
    const FTransform Frame=FrameRoot->GetComponentTransform();
    UKismetProceduralMeshLibrary::SliceProceduralMesh(BasePart,Frame.TransformPosition(FVector(0,0,CutZ)),
        -FrameRoot->GetUpVector(),true,TopPart,EProcMeshSliceCapOption::NoCap,nullptr);
    if(!HasFaces(BasePart)||!HasFaces(TopPart))
    {
        if(TopPart)TopPart->DestroyComponent();
        BasePart->DestroyComponent();
        return;
    }
    const FVector XY=Frame.InverseTransformPosition(BasePart->Bounds.Origin);
    Pivot->SetRelativeLocation(FVector(XY.X,XY.Y,CutZ));
    TopPart->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TopPart->AttachToComponent(Pivot,FAttachmentTransformRules::KeepWorldTransform);
    Upper=TopPart;
    Lower=BasePart;
    ImportedVisual->SetVisibility(false);
}
