#include "GArcadeGround.h"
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
    Root=CreateDefaultSubobject<USceneComponent>(TEXT("VehicleRoot"));
    SetRootComponent(Root);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(Root);
    Body->SetStaticMesh(Cube.Object);
    Body->SetRelativeScale3D(FVector(3.2,1.7,0.85));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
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
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Root);
    Camera->SetRelativeLocation(FVector(-750,0,300));
    Camera->SetRelativeRotation(FRotator(-18,0,0));
}
void AGArcadeGround::BeginPlay(){Super::BeginPlay();Center=GetActorLocation();ResetVehicle();}
void AGArcadeGround::ResetVehicle(){Speed=0;Heading=0;SetActorLocation(Center);SetActorRotation(FRotator::ZeroRotator);}
void AGArcadeGround::CycleCamera()
{
    CameraIndex=(CameraIndex+1)%3;
    const FVector P=CameraIndex==0?FVector(-750,0,300):CameraIndex==1?FVector(180,0,80):FVector(-100,0,1300);
    Camera->SetRelativeLocation(P);
    Camera->SetRelativeRotation(CameraIndex==1?FRotator::ZeroRotator:(-P).Rotation());
}
void AGArcadeGround::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC)return;
    const float Dt=FMath::Clamp(DeltaSeconds,0.f,0.05f);
    const float Drive=float(PC->IsInputKeyDown(EKeys::W))-float(PC->IsInputKeyDown(EKeys::S));
    const float Turn=float(PC->IsInputKeyDown(EKeys::D))-float(PC->IsInputKeyDown(EKeys::A));
    Speed=FMath::FInterpTo(Speed,PC->IsInputKeyDown(EKeys::SpaceBar)?0.f:Drive*(Drive<0?240.f:600.f),Dt,2.f);
    Heading=FMath::UnwindDegrees(Heading+Turn*Dt*85.f*FMath::Clamp(FMath::Abs(Speed)/100.f,0.f,1.f));
    const FRotator Facing(0,Heading,0);
    FVector P=GetActorLocation()-Center+Facing.Vector()*Speed*Dt;
    P.X=FMath::Clamp(P.X,-4500.0,4500.0); P.Y=FMath::Clamp(P.Y,-4500.0,4500.0); P.Z=0;
    SetActorLocation(Center+P);SetActorRotation(Facing);
    for(auto& W:Wheels) W->AddLocalRotation(FRotator(0,0,Speed*Dt*1.5f));
    if(PC->WasInputKeyJustPressed(EKeys::C)) CycleCamera();
}
