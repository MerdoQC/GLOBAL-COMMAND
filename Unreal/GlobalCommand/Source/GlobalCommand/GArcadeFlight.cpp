#include "GArcadeFlight.h"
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
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(FlightRoot);
    Body->SetRelativeScale3D(FVector(2.8,0.55,0.55));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Wings=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Wings"));
    Wings->SetupAttachment(FlightRoot);
    Wings->SetRelativeScale3D(FVector(0.75,3.2,0.08));
    Wings->SetCollisionEnabled(ECollisionEnabled::NoCollision);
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
}
void AGArcadeFlight::ResetFlight()
{
    Throttle=0.5f; Heading=0; Pitch=0; Bank=0;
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
    if(bDemoRoute)
    {
        DemoPhase=FMath::Fmod(DemoPhase+FMath::Clamp(DeltaSeconds,0.f,0.05f)*0.22f,2.f*PI);
        const FVector Offset(FMath::Cos(DemoPhase)*DemoRadius,FMath::Sin(DemoPhase)*DemoRadius,350.f);
        SetActorLocation(ArenaCenter+Offset);
        SetActorRotation(FVector(-FMath::Sin(DemoPhase),FMath::Cos(DemoPhase),0).Rotation());
        return;
    }
    const auto* PC=Cast<APlayerController>(GetController());
    if(!PC) return;
    const float Dt=FMath::Clamp(DeltaSeconds,0.f,0.05f);
    auto Axis=[PC](FKey Positive,FKey Negative){return float(PC->IsInputKeyDown(Positive))-float(PC->IsInputKeyDown(Negative));};
    Throttle=FMath::Clamp(Throttle+Axis(EKeys::W,EKeys::S)*Dt*0.35f,0.f,1.f);
    const float Turn=Axis(EKeys::D,EKeys::A);
    Heading=FMath::UnwindDegrees(Heading+Turn*Dt*65.f);
    Pitch=FMath::Clamp(Pitch+Axis(EKeys::Up,EKeys::Down)*Dt*50.f,-35.f,35.f);
    Bank=FMath::FInterpTo(Bank,Turn*30.f,Dt,5.f);
    const FRotator Rotation(Pitch,Heading,Bank);
    FVector Next=GetActorLocation()+Rotation.Vector()*FMath::Lerp(250.f,950.f,Throttle)*Dt;
    // Wrap the small abstract play field and constrain height.
    FVector Offset=Next-ArenaCenter;
    if(Offset.X>4500) Offset.X=-4500;
    if(Offset.X<-4500) Offset.X=4500;
    if(Offset.Y>4500) Offset.Y=-4500;
    if(Offset.Y<-4500) Offset.Y=4500;
    Offset.Z=FMath::Clamp(Offset.Z,-1200.0,1800.0);
    SetActorLocation(ArenaCenter+Offset);
    SetActorRotation(Rotation);
    if(PC->WasInputKeyJustPressed(EKeys::R)) ResetFlight();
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
