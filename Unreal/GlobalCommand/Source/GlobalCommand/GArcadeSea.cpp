#include "GArcadeSea.h"
#include "GArenaAlignment.h"
#include "GNativeDrive.h"
#include "GVisualMotion.h"
#include "GWakeProfile.h"
#include "GVehicleVisual.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "GDisplayHangar.h"
#include "EngineUtils.h"
#include "GArenaAudio.h"
#include "GArenaCamera.h"
#include "GArenaWeather.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "UObject/ConstructorHelpers.h"

AGArcadeSea::AGArcadeSea()
{
    PrimaryActorTick.bCanEverTick=true;
    NativeDrive=CreateDefaultSubobject<UGNativeDrive>(TEXT("NativeDrive"));
    BoatRoot=CreateDefaultSubobject<USceneComponent>(TEXT("BoatRoot"));
    SetRootComponent(BoatRoot);
    EngineLoop=CreateDefaultSubobject<UAudioComponent>(TEXT("EngineLoop"));
    EngineLoop->SetupAttachment(BoatRoot);
    EngineLoop->bAutoActivate=false;
    VisualRoot=CreateDefaultSubobject<USceneComponent>(TEXT("VisualRoot"));
    VisualRoot->SetupAttachment(BoatRoot);
    Hull=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Hull"));
    Deck=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Deck"));
    Cabin=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cabin"));
    Cargo=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cargo"));
    Foam=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("SurfaceFoam"));
    Foam->SetupAttachment(BoatRoot);
    Foam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Foam->SetCastShadow(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Hull->SetStaticMesh(Sphere.Object);
    Deck->SetStaticMesh(Cube.Object);
    Cabin->SetStaticMesh(Cube.Object);
    Cargo->SetStaticMesh(Cube.Object);
    for(auto* C:{Hull.Get(),Deck.Get(),Cabin.Get(),Cargo.Get()})
    {
        C->SetupAttachment(VisualRoot);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    Hull->SetRelativeScale3D(FVector(5.2,1.65,0.65));
    Deck->SetRelativeLocation(FVector(0,0,36));
    Deck->SetRelativeScale3D(FVector(4.2,1.35,0.20));
    Cabin->SetRelativeLocation(FVector(-125,0,80));
    Cabin->SetRelativeScale3D(FVector(1.0,1.15,0.65));
    ImportedVisual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ImportedVisual"));
    ImportedVisual->SetupAttachment(VisualRoot);
    ImportedVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ImportedVisual->SetVisibility(false);
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("SeaCamera"));
    Camera->SetupAttachment(BoatRoot);
    Camera->FieldOfView=75.f;
    SelectModel(0);
    UpdateCamera();
}
void AGArcadeSea::BeginPlay()
{
    Super::BeginPlay();
    Center=GetActorLocation();
    // No opaque proxy geometry when the local WaterPlane assets are absent.
    if(auto* Mat=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/GlobalCommand/Water/M_GC_Wake.M_GC_Wake"),nullptr,LOAD_NoWarn|LOAD_Quiet))
    {
        Foam->SetMaterial(0,Mat);
        Foam->SetTranslucentSortPriority(1);
        bWakeReady=true;
    }
    else UE_LOG(LogTemp,Warning,TEXT("GC wake unavailable. Run BuildWake.py in the Unreal editor."));
    ResetBoat();
    RefreshVehicleVisual();
    bEngineLoopAvailable=GCArenaAudio::InitLoop(EngineLoop,TEXT("SeaLoop"));
}
void AGArcadeSea::ResetBoat()
{
    NativeDrive->ResetDrive();
    Trail.Reset();Foam->ClearAllMeshSections();
    Throttle=0.f; Speed=0.f; Heading=0.f; YawRate=0.f; Integrity=1.f; ImpactCooldown=0.f; Impacts=0;
    SetActorLocation(Center);
    SetActorRotation(FRotator::ZeroRotator);
    VisualRoot->SetRelativeLocation(FVector::ZeroVector);
    VisualRoot->SetRelativeRotation(FRotator::ZeroRotator);
    UpdateWake();
}
void AGArcadeSea::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC=Cast<APlayerController>(GetController());
    const float Dt=FMath::Clamp(DeltaSeconds,0.f,0.05f);
    WeatherClock=FMath::Fmod(WeatherClock+Dt,3600.f);
    if(bRaceRival){TickRegattaRival(Dt);return;}
    if(bDemo)
    {
        DemoPhase=FMath::Fmod(DemoPhase+Dt*0.09f,2.f*PI);
        const FVector Direction(-FMath::Sin(DemoPhase),FMath::Cos(DemoPhase),0);
        SetActorLocation(Center+FVector(FMath::Cos(DemoPhase)*DemoRadius,FMath::Sin(DemoPhase)*DemoRadius,0));
        SetActorRotation(Direction.Rotation());
        Speed=DemoRadius*0.09f;
        AnimateHull(Dt,0.f);
        UpdateWake();
        return;
    }
    if(PC&&DisplayId!=INDEX_NONE&&PC->WasInputKeyJustPressed(EKeys::V))
    {
        GCArenaAlignment::Rotate(DisplayId);
        RefreshVehicleVisual();
    }
    if(!PC){NativeDrive->ResetDrive();GCArenaAudio::UpdateLoop(EngineLoop,0.f,false);return;}
    const FVector CameraTarget=CameraIndex==0?FVector(-850,0,320):CameraIndex==1?FVector(-60,0,130):FVector(-200,0,1500);
    NativeDrive->SetView(Camera,CameraTarget,CameraIndex==1?FRotator::ZeroRotator:(FVector(0,0,40)-CameraTarget).Rotation(),CameraIndex==1);
    const bool WasActive=bActive;
    if(Mode==3)TickFleetContest(Dt);
    const auto Axis=[this,PC](FKey P,FKey N){return NativeDrive->Axis(PC,P,N);};
    Throttle=FMath::Clamp(Throttle+Axis(EKeys::W,EKeys::S)*Dt*0.65f,-0.35f,1.f);
    if(PC->IsInputKeyDown(EKeys::SpaceBar)) Throttle=0.f;
    ImpactCooldown=FMath::Max(0.f,ImpactCooldown-Dt);
    const float DesiredSpeed=Integrity>0.f?Throttle*SpeedLimit():0.f;
    const float Response=PC->IsInputKeyDown(EKeys::SpaceBar)?1.6f:(DesiredSpeed*Speed<0.f?.85f:.48f);
    Speed=FMath::FInterpTo(Speed,DesiredSpeed,Dt,Response);
    const float Turn=Axis(EKeys::D,EKeys::A);
    const float DesiredYawRate=Turn*48.f*FMath::Clamp(Speed/200.f,-1.f,1.f);
    Heading=FMath::UnwindDegrees(Heading+GCVisualMotion::TurnStep(YawRate,DesiredYawRate,Dt));
    const FRotator Facing(0,Heading,0);
    const FVector StartOffset=GetActorLocation()-Center;
    const FVector StepDelta=Facing.Vector()*Speed*Dt;
    const double Fraction=GCVisualMotion::Travel(StartOffset.X,StartOffset.Y,StepDelta.X,StepDelta.Y,4800.);
    FVector Offset=StartOffset+StepDelta*Fraction;
    if(Fraction<1.)Speed=0.f;
    Offset.Z=0;
    const FVector Old=GetActorLocation();
    // Abstract harbor props: simple game-space overlap, not hydrodynamics.
    const double Margin=ModelIndex==0?260.0:325.0;
    const bool Island=FMath::Abs(Offset.X+3600)<600+Margin&&FMath::Abs(Offset.Y+3600)<500+Margin;
    const bool Quay=(FMath::Abs(Offset.X)<1700+Margin&&Offset.Y>4050-Margin)
        ||(FMath::Abs(Offset.X)<1100+Margin&&Offset.Y>3600-Margin);
    bool bTrafficOverlap=false;
    for(TActorIterator<AGArcadeSea> It(GetWorld());It;++It)
    {
        const AGArcadeSea* Other=*It;
        if(Other==this||Other->IsHidden())continue;
        const double Separation=Margin+(Other->ModelIndex==0?260.0:325.0);
        const FVector OtherPos=Other->GetActorLocation();
        if(FVector::DistSquared2D(Center+Offset,OtherPos)<FMath::Square(Separation)
            &&FVector::DistSquared2D(Center+Offset,OtherPos)<FVector::DistSquared2D(Old,OtherPos))
        {bTrafficOverlap=true;break;}
    }
    if((!ActorHasTag(TEXT("GC.ReadyScene"))&&(Island||Quay))||bTrafficOverlap)
    {
        if(ImpactCooldown<=0.f&&FMath::Abs(Speed)>20.f)
        {
            Integrity=FMath::Max(0.f,Integrity-0.05f-SpeedPercent()*0.15f);
            ++Impacts;ImpactCooldown=0.8f;GCArenaAudio::Cue(this,TEXT("Impact"));
        }
        Offset=Old-Center;Speed=0.f;Throttle=0.f;
    }
    if(Integrity<=0.f&&bActive){bActive=false;if(Mode==3)ContestNotice=TEXT("Gemi devre dışı");OnMissionChanged.ExecuteIfBound();}
    FVector BodyPosition=Center+Offset;
    FRotator BodyRotation=Facing;
    const bool bFloating=NativeDrive->Step(EGDriveKind::Sea,Dt,Center,Facing,Speed,SpeedPercent(),BodyPosition,BodyRotation);
    SetActorLocationAndRotation(BodyPosition,BodyRotation);
    UpdateMission(Dt,Old,GetActorLocation());
    if(WasActive&&!bActive&&Mode!=3){int32& Record=Mode==1?CourseRecord:DockRecord;Record=FMath::Max(Record,Score());}
    UpdateWake();
    if(bFloating)VisualRoot->SetRelativeLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
    else AnimateHull(Dt,YawRate/48.f);
    GCArenaAudio::UpdateLoop(EngineLoop,SpeedPercent(),bEngineLoopAvailable);
    if(!ActorHasTag(TEXT("GC.ReadyScene")))GCWeather::Update(Camera,WeatherClock,1);
    if(WasActive&&!bActive)GCArenaAudio::Cue(this,bWon?TEXT("Success"):TEXT("Failure"));
    if(PC->WasInputKeyJustPressed(EKeys::R)) { if(bRegatta) StartRegatta(RaceDifficulty); else if(Mode==1) StartCourse(); else if(Mode==2) StartDocking(); else if(Mode==3) StartFleetContest(); else FreeSailing(); }
    if(PC->WasInputKeyJustPressed(EKeys::C)) CycleCamera();
}
void AGArcadeSea::CycleCamera()
{
    CameraIndex=(CameraIndex+1)%3;
}
const TCHAR* AGArcadeSea::CameraName() const
{
    return CameraIndex==0?TEXT("Takip"):CameraIndex==1?TEXT("Güverte"):TEXT("Üst görünüm");
}
void AGArcadeSea::UpdateCamera()
{
    const FVector Position=CameraIndex==0?FVector(-850,0,320):CameraIndex==1?FVector(-60,0,130):FVector(-200,0,1500);
    Camera->SetRelativeLocation(Position);
    Camera->SetRelativeRotation(CameraIndex==1?FRotator::ZeroRotator:(FVector(0,0,40)-Position).Rotation());
}

void AGArcadeSea::AnimateHull(float Dt,float Turn)
{
    const FVector P=GetActorLocation();
    const FVector Along=GetActorForwardVector()*150.;
    const FVector Across=GetActorRightVector()*50.;
    const double Pitch=FMath::RadiansToDegrees(FMath::Atan2(SurfaceOffset(P+Along)-SurfaceOffset(P-Along),300.));
    const double Roll=FMath::RadiansToDegrees(FMath::Atan2(SurfaceOffset(P-Across)-SurfaceOffset(P+Across),100.));
    VisualRoot->SetRelativeLocation(FVector(0,0,FMath::FInterpTo(
        VisualRoot->GetRelativeLocation().Z,SurfaceOffset(P),double(Dt),6.0)));
    const FRotator Target(Pitch,0,Roll-Turn*SpeedPercent()*5.);
    VisualRoot->SetRelativeRotation(FMath::RInterpTo(VisualRoot->GetRelativeRotation(),Target,Dt,6.f));
}

double AGArcadeSea::SurfaceOffset(const FVector& P) const
{
    // Shared world-space approximation. The authored ocean has its own GPU displacement.
    const auto Sky=FGArenaClimate::Sample(ActorHasTag(TEXT("GC.ReadyScene"))?0.f:WeatherClock,1);
    return Sky.Swell(WeatherClock,float(P.X),float(P.Y));
}
void AGArcadeSea::SelectModel(int32 Model)
{
    if(Model<0||Model>1||bActive) return;
    ModelIndex=Model;
    const bool Large=ModelIndex==1;
    Hull->SetRelativeScale3D(Large?FVector(6.5,2.1,0.8):FVector(5.2,1.65,0.65));
    Deck->SetRelativeScale3D(Large?FVector(5.4,1.8,0.24):FVector(4.2,1.35,0.20));
    Cabin->SetRelativeLocation(FVector(Large?-175:-125,0,80));
    Cargo->SetRelativeLocation(FVector(65,0,Large?85:64));
    Cargo->SetRelativeScale3D(Large?FVector(2.8,1.6,0.8):FVector(1.9,1.1,0.4));
    Speed=FMath::Clamp(Speed,-SpeedLimit()*0.35f,SpeedLimit());
    if(HasActorBegunPlay())RefreshVehicleVisual();
}
const TCHAR* AGArcadeSea::ModelName() const
{
    if(DisplayId!=INDEX_NONE)return AGDisplayHangar::ModelName(DisplayId);
    return ModelIndex==0?TEXT("Maris M-40"):TEXT("Maris M-70");
}
void AGArcadeSea::SetDemoRoute(float Phase,float Radius)
{
    bDemo=true;
    DemoPhase=Phase;
    DemoRadius=FMath::Clamp(Radius,1200.f,3200.f);
}

const TArray<FVector>& AGArcadeSea::CoursePoints()
{
    static const TArray<FVector> Points={FVector(1100,0,0),FVector(2400,1000,0),FVector(1800,2600,0),FVector(-500,2700,0),FVector(-2200,900,0)};
    return Points;
}
FVector AGArcadeSea::DockPoint(){return FVector(400,3450,0);}
void AGArcadeSea::StartCourse()
{
    ScenarioLabel.Reset();
    bRegatta=false;
    ResetBoat(); Mode=1; Passed=0; Remaining=100.f; HoldTime=0.f; bActive=true; bWon=false;
    OnMissionChanged.ExecuteIfBound();
}
void AGArcadeSea::StartDocking()
{
    ScenarioLabel.Reset();
    bRegatta=false;
    ResetBoat(); Mode=2; Passed=0; Remaining=90.f; HoldTime=0.f; bActive=true; bWon=false;
    OnMissionChanged.ExecuteIfBound();
}
void AGArcadeSea::FreeSailing()
{
    ScenarioLabel.Reset();
    bRegatta=false;
    ResetBoat(); Mode=0; Passed=0; Remaining=0.f; HoldTime=0.f; bActive=false; bWon=false;
    OnMissionChanged.ExecuteIfBound();
}
void AGArcadeSea::UpdateMission(float DeltaSeconds,const FVector& Old,const FVector& New)
{
    if(!bActive||Mode==3) return;
    Remaining=FMath::Max(0.f,Remaining-FMath::Max(0.f,DeltaSeconds));
    if(Remaining<=0.f){bActive=false;OnMissionChanged.ExecuteIfBound();return;}
    if(Mode==1&&CoursePoints().IsValidIndex(Passed))
    {
        const FVector Point=Center+CoursePoints()[Passed];
        if(FVector::DistSquared(FMath::ClosestPointOnSegment(Point,Old,New),Point)<=FMath::Square(350.0))
        {
            ++Passed;GCArenaAudio::Cue(this,TEXT("Checkpoint"));
            if(Passed==CoursePoints().Num()){bWon=true;bActive=false;}
            OnMissionChanged.ExecuteIfBound();
        }
    }
    else if(Mode==2)
    {
        const bool InZone=FVector::DistSquared(New,Center+DockPoint())<=FMath::Square(300.0);
        HoldTime=InZone&&SpeedPercent()<0.08f?FMath::Min(3.f,HoldTime+FMath::Clamp(DeltaSeconds,0.f,0.1f)):0.f;
        if(HoldTime>=3.f){Passed=5;bWon=true;bActive=false;OnMissionChanged.ExecuteIfBound();}
    }
}
void AGArcadeSea::UpdateWake()
{
    if(!bWakeReady)return;
    const float Now=GetWorld()->GetTimeSeconds();
    const float Force=SpeedPercent();
    const FVector Dir=GetActorForwardVector()*(Speed<0.f?-1.:1.);
    const FVector Side=GetActorRightVector();
    const float Length=DisplayId!=INDEX_NONE?320.f:(ModelIndex==0?260.f:325.f);
    const FVector Stern=GetActorLocation()-Dir*Length;
    while(Trail.Num() && Now-Trail[0].Time>FGWakeProfile::Lifetime)Trail.RemoveAt(0);
    if(Force>.04f)
    {
        // Do not draw a line across the deck when changing direction or respawning.
        if(Trail.Num() && (bWakeReverse!=(Speed<0.f) || Now-Trail.Last().Time>.25f ||
            FVector::DistSquared2D(Trail.Last().Position,Stern)>1000000.))Trail.Reset();
        bWakeReverse=Speed<0.f;
        if(Trail.IsEmpty() || Now-Trail.Last().Time>=.065f)
            Trail.Add(FWakePoint{Stern,Side,Now,Force});
    }
    if(Trail.IsEmpty() && Force<=.04f)
    {
        if(Foam->GetNumSections())Foam->ClearAllMeshSections();
        return;
    }
    TArray<FVector> V;
    TArray<int32> Faces;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    const auto Inverse=GetActorTransform().Inverse();
    auto Row=[&](FVector P,FVector Axis,double Width,float Alpha)
    {
        for(int32 I=-1;I<=1;++I)
        {
            FVector Q=P+Axis*(Width*I);
            Q.Z=Center.Z-26.+SurfaceOffset(Q);
            V.Add(Inverse.TransformPosition(Q));
            UV.Add(FVector2D(Q.X/160.,Q.Y/160.));
            const uint8 Opacity=I==0?uint8(255.f*FMath::Clamp(Alpha,0.f,1.f)):0;
            Colors.Add(FColor(255,255,255,Opacity));
        }
    };
    auto Strip=[&](FVector A,FVector B,FVector AxisA,FVector AxisB,double W0,double W1,float AlphaA,float AlphaB)
    {
        const int32 K=V.Num();
        Row(A,AxisA,W0,AlphaA);
        Row(B,AxisB,W1,AlphaB);
        Faces.Append({K,K+1,K+3,K+3,K+1,K+4,K+1,K+2,K+4,K+4,K+2,K+5});
    };
    for(double Sign:{-1.,1.})
    {
        if(Force>.04f)
        {
            const FVector Bow=GetActorLocation()+Dir*(Length*.91);
            const FVector Arc=Bow-Dir*110.+Side*(Sign*60.);
            Strip(Bow,Arc,Side,Side,1.,Force*14.,0.f,Force);
            Strip(Arc,Stern+Side*(Sign*(65.+Force*120.)),Side,Side,Force*14.,Force*2.,Force,Force);
        }
        // Adjacent segments share endpoints even on a curved route.
        for(int32 I=0;I<Trail.Num();++I)
        {
            const FWakePoint& A=Trail[I];
            const bool bTip=I+1==Trail.Num();
            if(bTip && (Force<=.04f || Now<=A.Time))break;
            const FWakePoint B=bTip?FWakePoint{Stern,Side,Now,Force}:Trail[I+1];
            const auto Left=FGWakeProfile::Sample(Now-A.Time,A.Force);
            const auto Right=FGWakeProfile::Sample(Now-B.Time,B.Force);
            for(double Band:{1.,.28})
            {
                const FVector Start=A.Position+A.Side*(Sign*Band*Left.Spread);
                const FVector End=B.Position+B.Side*(Sign*Band*Right.Spread);
                const float Strength=Band<1.? .5f:1.f;
                Strip(Start,End,A.Side,B.Side,Left.Width,Right.Width,
                    Strength*Left.Opacity,Strength*Right.Opacity);
            }
        }
    }
    if(V.IsEmpty()){if(Foam->GetNumSections())Foam->ClearAllMeshSections();return;}
    Foam->CreateMeshSection(0,V,Faces,TArray<FVector>(),UV,Colors,TArray<FProcMeshTangent>(),false);
}

void AGArcadeSea::StartRegatta(int32 Difficulty)
{
    StartCourse();
    bRegatta=true;
    RaceDifficulty=FMath::Clamp(Difficulty,0,2);
    OnMissionChanged.ExecuteIfBound();
}
void AGArcadeSea::StartRegattaRival(int32 Difficulty)
{
    if(GetController())return;
    ResetBoat();
    bRaceRival=true;
    RaceDifficulty=FMath::Clamp(Difficulty,0,2);
    RivalNext=0;RivalElapsed=0.f;RivalFinish=0.f;
    SetActorLocation(Center+FVector(0,-350,0));
}
void AGArcadeSea::StopRegattaRival()
{
    bRaceRival=false;Speed=0.f;UpdateWake();
}
const TCHAR* AGArcadeSea::RivalStatus() const
{
    if(!bRaceRival)return TEXT("Bekliyor");
    if(RivalFinish>0.f)return TEXT("Bitirdi");
    return TEXT("Yarışta");
}
void AGArcadeSea::TickRegattaRival(float Dt)
{
    if(RivalFinish>0.f||!CoursePoints().IsValidIndex(RivalNext))return;
    RivalElapsed+=Dt;
    const FVector Goal=Center+CoursePoints()[RivalNext];
    const FVector Old=GetActorLocation();
    const FVector Direction=(Goal-Old).GetSafeNormal();
    const float Rate=RaceDifficulty==0?200.f:RaceDifficulty==1?290.f:380.f;
    // Fictional civilian race token follows the buoy course.
    Speed=FMath::FInterpTo(Speed,Rate,Dt,1.5f);
    const FVector New=FMath::VInterpConstantTo(Old,Goal,Dt,Speed);
    if(!Direction.IsNearlyZero())SetActorRotation(Direction.Rotation());
    SetActorLocation(New);
    AnimateHull(Dt,0.f);UpdateWake();
    if(FVector::DistSquared(New,Goal)<FMath::Square(180.0))
    {
        ++RivalNext;
        if(RivalNext==CoursePoints().Num()){RivalFinish=RivalElapsed;Speed=0.f;UpdateWake();}
    }
}

// Fictional fleet board-game contest, independent of real naval systems.
void AGArcadeSea::StartFleetContest()
{
    FreeSailing();Mode=3;bActive=true;bWon=false;Remaining=75.f;
    Tokens=4;Reserve=0;OpponentPoints=0;ContestPoints=0;ContestRound=0;ContestCooldown=0.f;
    ContestNotice=TEXT("Enerji jetonlarını yönet ve beş turda puan topla.");
    OnMissionChanged.ExecuteIfBound();
}
void AGArcadeSea::TickFleetContest(float Dt)
{
    if(!bActive)return;
    Remaining=FMath::Max(0.f,Remaining-FMath::Max(0.f,Dt));
    ContestCooldown=FMath::Max(0.f,ContestCooldown-FMath::Max(0.f,Dt));
    if(Remaining<=0.f)
    {
        bActive=false;bWon=false;ContestNotice=TEXT("Süre doldu.");OnMissionChanged.ExecuteIfBound();
    }
}
void AGArcadeSea::FleetChoice(int32 Choice)
{
    if(Mode!=3||!bActive||ContestCooldown>0.f||Choice<0||Choice>2)return;
    if(Choice==0&&Tokens==0){ContestNotice=TEXT("Jeton kalmadı. Yenileme seç.");return;}
    ++ContestRound;Passed=ContestRound;ContestCooldown=1.f;
    const int32 RivalCard=ContestRound%3;
    if(Choice==0){--Tokens;ContestPoints+=60+Reserve*20;Reserve=0;}
    else if(Choice==1){Reserve=FMath::Min(2,Reserve+1);ContestPoints+=25;}
    else Tokens=FMath::Min(4,Tokens+2);
    OpponentPoints+=RivalCard==0?55:RivalCard==1?35:45;
    ContestNotice=FString::Printf(TEXT("Tur %d/5 tamamlandı."),ContestRound);
    if(ContestRound>=5)
    {
        bActive=false;bWon=ContestPoints>OpponentPoints;
        ContestNotice=bWon?TEXT("Kazandın"):ContestPoints==OpponentPoints?TEXT("Berabere"):TEXT("Rakip kazandı");
        GCArenaAudio::Cue(this,bWon?TEXT("Success"):TEXT("Failure"));
        OnMissionChanged.ExecuteIfBound();
    }
}

void AGArcadeSea::RefreshVehicleVisual()
{
    bImportedVisual=DisplayId!=INDEX_NONE?
        AGDisplayHangar::ApplyVisual(ImportedVisual,DisplayId,320.0,-35.0):GCVisual::Load(ImportedVisual,ModelIndex==0?TEXT("Maris_M40"):TEXT("Maris_M70"),ModelIndex==0?260.0:325.0,-35.0);
    for(auto* C:{Hull.Get(),Deck.Get(),Cabin.Get(),Cargo.Get()})C->SetVisibility(!bImportedVisual);
}

void AGArcadeSea::StartVariableChallenge(int32 Seed)
{
    FRandomStream Random(Seed);
    if(Random.RandRange(0,1)==0){StartCourse();Remaining=Random.RandRange(75,115);ScenarioLabel=TEXT("Değişken şamandıra parkuru");}else{StartDocking();Remaining=Random.RandRange(65,100);ScenarioLabel=TEXT("Değişken liman görevi");}
}

void AGArcadeSea::SetArenaModel(int32 CatalogId)
{
    if(!AGDisplayHangar::Catalog(2).Contains(CatalogId)||!AGDisplayHangar::ResolveMesh(CatalogId))return;
    DisplayId=CatalogId;
    RefreshVehicleVisual();
}
