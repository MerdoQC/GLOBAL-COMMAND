#include "GArcadeSea.h"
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
    BoatRoot=CreateDefaultSubobject<USceneComponent>(TEXT("BoatRoot"));
    SetRootComponent(BoatRoot);
    VisualRoot=CreateDefaultSubobject<USceneComponent>(TEXT("VisualRoot"));
    VisualRoot->SetupAttachment(BoatRoot);
    Hull=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Hull"));
    Deck=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Deck"));
    Cabin=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cabin"));
    Cargo=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cargo"));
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
    ResetBoat();
}
void AGArcadeSea::ResetBoat()
{
    Throttle=0.f; Speed=0.f; Heading=0.f; WaveTime=0.f;
    SetActorLocation(Center);
    SetActorRotation(FRotator::ZeroRotator);
    VisualRoot->SetRelativeLocation(FVector::ZeroVector);
    VisualRoot->SetRelativeRotation(FRotator::ZeroRotator);
}
void AGArcadeSea::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC=Cast<APlayerController>(GetController());
    const float Dt=FMath::Clamp(DeltaSeconds,0.f,0.05f);
    if(bDemo)
    {
        DemoPhase=FMath::Fmod(DemoPhase+Dt*0.09f,2.f*PI);
        const FVector Direction(-FMath::Sin(DemoPhase),FMath::Cos(DemoPhase),0);
        SetActorLocation(Center+FVector(FMath::Cos(DemoPhase)*DemoRadius,FMath::Sin(DemoPhase)*DemoRadius,0));
        SetActorRotation(Direction.Rotation());
        AnimateHull(Dt,0.f);
        return;
    }
    if(!PC) return;
    const auto Axis=[PC](FKey P,FKey N){return float(PC->IsInputKeyDown(P))-float(PC->IsInputKeyDown(N));};
    Throttle=FMath::Clamp(Throttle+Axis(EKeys::W,EKeys::S)*Dt*0.65f,-0.35f,1.f);
    if(PC->IsInputKeyDown(EKeys::SpaceBar)) Throttle=0.f;
    Speed=FMath::FInterpTo(Speed,Throttle*SpeedLimit(),Dt,1.5f);
    const float Turn=Axis(EKeys::D,EKeys::A);
    Heading=FMath::UnwindDegrees(Heading+Turn*Dt*48.f*FMath::Clamp(FMath::Abs(Speed)/200.f,0.f,1.f));
    const FRotator Facing(0,Heading,0);
    FVector Offset=GetActorLocation()-Center+Facing.Vector()*Speed*Dt;
    Offset.X=FMath::Clamp(Offset.X,-4800.0,4800.0);
    Offset.Y=FMath::Clamp(Offset.Y,-4800.0,4800.0);
    Offset.Z=0;
    SetActorLocation(Center+Offset);
    SetActorRotation(Facing);
    AnimateHull(Dt,Turn);
    if(PC->WasInputKeyJustPressed(EKeys::R)) ResetBoat();
    if(PC->WasInputKeyJustPressed(EKeys::C)) CycleCamera();
}
void AGArcadeSea::CycleCamera()
{
    CameraIndex=(CameraIndex+1)%3;
    UpdateCamera();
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
    WaveTime=FMath::Fmod(WaveTime+Dt,1000.f);
    VisualRoot->SetRelativeLocation(FVector(0,0,FMath::Sin(WaveTime*1.7f)*7.f));
    VisualRoot->SetRelativeRotation(FRotator(FMath::Sin(WaveTime*1.1f)*2.f,0,FMath::Cos(WaveTime*1.3f)*2.f-Turn*SpeedPercent()*5.f));
}
void AGArcadeSea::SelectModel(int32 Model)
{
    if(Model<0||Model>1) return;
    ModelIndex=Model;
    const bool Large=ModelIndex==1;
    Hull->SetRelativeScale3D(Large?FVector(6.5,2.1,0.8):FVector(5.2,1.65,0.65));
    Deck->SetRelativeScale3D(Large?FVector(5.4,1.8,0.24):FVector(4.2,1.35,0.20));
    Cabin->SetRelativeLocation(FVector(Large?-175:-125,0,80));
    Cargo->SetRelativeLocation(FVector(65,0,Large?85:64));
    Cargo->SetRelativeScale3D(Large?FVector(2.8,1.6,0.8):FVector(1.9,1.1,0.4));
    Speed=FMath::Clamp(Speed,-SpeedLimit()*0.35f,SpeedLimit());
}
const TCHAR* AGArcadeSea::ModelName() const
{
    return ModelIndex==0?TEXT("Maris M-40"):TEXT("Maris M-70");
}
void AGArcadeSea::SetDemoRoute(float Phase,float Radius)
{
    bDemo=true;
    DemoPhase=Phase;
    DemoRadius=FMath::Clamp(Radius,1200.f,3200.f);
}
