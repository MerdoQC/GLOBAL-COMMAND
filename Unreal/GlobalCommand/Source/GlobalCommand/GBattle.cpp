#include "GBattle.h"
#include "GVehicleVisual.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "DrawDebugHelpers.h"
#include "InputCoreTypes.h"

namespace
{
    constexpr double CM=100.0; // sim metres -> centimetres
    const FLinearColor BlueColor(0.1f,0.35f,0.95f), RedColor(0.95f,0.15f,0.1f);
    const TCHAR* MeshName(GBattle::EKind K){ return K==GBattle::EKind::Tank?TEXT("Terra_T60"):(K==GBattle::EKind::Heli?TEXT("Aero_A100"):TEXT("Maris_M40")); }
    FVector ToWorld(float X,float Y,float Z=0.f){ return FVector(Y*CM,X*CM,Z); } // sim x -> world Y so the shoreline runs top-to-bottom on screen
}

AGBattle::AGBattle()
{
    PrimaryActorTick.bCanEverTick=true;
    USceneComponent* Root=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("BattleCamera"));
    Camera->SetupAttachment(Root);
    Camera->SetRelativeLocation(FVector(0,0,52000));
    Camera->SetRelativeRotation(FRotator(-90,0,0));
    Camera->FieldOfView=70.f;
    auto* Sun=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("BattleSun"));
    Sun->SetupAttachment(Root);
    Sun->SetRelativeRotation(FRotator(-55,25,0));
    Sun->SetIntensity(5.f);
    Sun->SetCastShadows(false);
}

void AGBattle::Configure(int32 InBudget,int32 BluePct[3],int32 RedPct[3])
{
    Budget=InBudget;
    for(int I=0;I<3;++I){BlueShare[I]=BluePct[I];RedShare[I]=RedPct[I];}
}

UStaticMeshComponent* AGBattle::AddMesh(const TCHAR* EnginePath,const FVector& Loc,const FVector& Scale,const FLinearColor& Color,USceneComponent* Parent)
{
    auto* C=NewObject<UStaticMeshComponent>(this);
    C->SetMobility(EComponentMobility::Movable);
    C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,EnginePath));
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetCastShadow(false);
    C->SetupAttachment(Parent?Parent:GetRootComponent());
    C->RegisterComponent();
    if(Parent){C->SetRelativeLocation(FVector::ZeroVector);C->SetRelativeScale3D(Scale);}
    else{C->SetWorldLocation(Loc);C->SetWorldScale3D(Scale);}
    if(auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
        if(auto* MID=UMaterialInstanceDynamic::Create(Base,C)){MID->SetVectorParameterValue(TEXT("Color"),Color);C->SetMaterial(0,MID);}
    return C;
}

void AGBattle::BeginPlay()
{
    Super::BeginPlay();
    // field: land (x<0) and water (x>=0) in sim space
    Terrain.Add(AddMesh(TEXT("/Engine/BasicShapes/Cube.Cube"),ToWorld(-150,0,-60),FVector(300,300,1),FLinearColor(0.22f,0.30f,0.14f)));
    Terrain.Add(AddMesh(TEXT("/Engine/BasicShapes/Cube.Cube"),ToWorld(150,0,-70),FVector(300,300,1),FLinearColor(0.03f,0.16f,0.30f)));
    Terrain.Add(AddMesh(TEXT("/Engine/BasicShapes/Cube.Cube"),ToWorld(0,0,-65),FVector(300,5,1.05f),FLinearColor(0.60f,0.52f,0.32f)));
    // two light bars so Blue (south) and Red (north) deployment zones read at a glance
    Terrain.Add(AddMesh(TEXT("/Engine/BasicShapes/Cube.Cube"),ToWorld(0,-146,-50),FVector(2,600,.5f),BlueColor*0.5f));
    Terrain.Add(AddMesh(TEXT("/Engine/BasicShapes/Cube.Cube"),ToWorld(0, 146,-50),FVector(2,600,.5f),RedColor*0.5f));
    bBuilt=true;
    StartBattle();
}

void AGBattle::EndPlay(const EEndPlayReason::Type Reason)
{
    ClearUnits();
    Super::EndPlay(Reason);
}

void AGBattle::ClearUnits()
{
    for(auto& C:Bodies)if(C)C->DestroyComponent();
    for(auto& C:Pivots)if(C)C->DestroyComponent();
    for(auto& C:Rings)if(C)C->DestroyComponent();
    Bodies.Reset();Rings.Reset();Pivots.Reset();
}

void AGBattle::StartBattle()
{
    ClearUnits();
    Sim=GBattle::FSim();
    LastWinner=-1;
    const auto Blue=GBattle::Compose(Budget,BlueShare[0],BlueShare[1],BlueShare[2]);
    const auto Red =GBattle::Compose(Budget,RedShare[0],RedShare[1],RedShare[2]);
    Sim.Deploy(0,Blue);
    Sim.Deploy(1,Red);
    UE_LOG(LogTemp,Display,TEXT("GC: battle start budget=%d blue(T%d H%d S%d) red(T%d H%d S%d)"),Budget,Blue.Tanks,Blue.Helis,Blue.Ships,Red.Tanks,Red.Helis,Red.Ships);
    for(const auto& U:Sim.Units)
    {
        const FLinearColor Col=U.Team==0?BlueColor:RedColor;
        auto* Ring=AddMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),ToWorld(U.X,U.Y,-30),FVector(30,30,0.1f),Col,nullptr);
        auto* Pivot=NewObject<USceneComponent>(this);
        Pivot->SetMobility(EComponentMobility::Movable);
        Pivot->SetupAttachment(GetRootComponent());
        Pivot->RegisterComponent();
        Pivot->SetWorldLocation(ToWorld(U.X,U.Y,0));
        auto* Body=AddMesh(TEXT("/Engine/BasicShapes/Cube.Cube"),FVector::ZeroVector,FVector(1),Col,Pivot);
        // use the real vehicle model when it exists; otherwise a tinted cube stands in
        if(!GCVisual::Load(Body,MeshName(U.Kind),U.Kind==GBattle::EKind::Ship?2600.0:1500.0,0.0))
        {
            Body->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
            Body->SetVisibility(true);
            Body->SetRelativeScale3D(U.Kind==GBattle::EKind::Ship?FVector(30,9,4):FVector(14,8,3));
            Body->SetRelativeLocation(FVector(0,0,150));
        }
        Pivots.Add(Pivot);Bodies.Add(Body);Rings.Add(Ring);
    }
}

void AGBattle::ShowStatus()
{
    if(!GEngine)return;
    const int A=Sim.Alive(0),B=Sim.Alive(1);
    GEngine->AddOnScreenDebugMessage(101,0.f,FColor::Cyan,FString::Printf(TEXT("MAVI: %d birim, %.0f can     KIRMIZI: %d birim, %.0f can     Sure: %.0f sn"),A,Sim.TotalHp(0),B,Sim.TotalHp(1),Sim.Time),false,FVector2D(1.6,1.6));
    GEngine->AddOnScreenDebugMessage(102,0.f,FColor::White,TEXT("1 Karisik   2 Helikopter   3 Tank   4 Gemi  (Mavi ordu)    R: yeniden    Bosluk: hizli"),false,FVector2D(1.2,1.2));
    if(LastWinner>=0)
    {
        const TCHAR* Text=LastWinner==0?TEXT("MAVI KAZANDI"):(LastWinner==1?TEXT("KIRMIZI KAZANDI"):TEXT("BERABERE"));
        GEngine->AddOnScreenDebugMessage(103,0.f,LastWinner==0?FColor::Blue:(LastWinner==1?FColor::Red:FColor::Yellow),Text,false,FVector2D(3.0,3.0));
    }
}

void AGBattle::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!bBuilt)return;
    APlayerController* PC=GetWorld()?GetWorld()->GetFirstPlayerController():nullptr;
    if(PC)
    {
        auto Pick=[this](int T,int H,int S){BlueShare[0]=T;BlueShare[1]=H;BlueShare[2]=S;StartBattle();};
        if(PC->WasInputKeyJustPressed(EKeys::One))Pick(50,25,25);
        else if(PC->WasInputKeyJustPressed(EKeys::Two))Pick(0,100,0);
        else if(PC->WasInputKeyJustPressed(EKeys::Three))Pick(100,0,0);
        else if(PC->WasInputKeyJustPressed(EKeys::Four))Pick(0,0,100);
        else if(PC->WasInputKeyJustPressed(EKeys::R))StartBattle();
    }
    const bool bFast=PC&&PC->IsInputKeyDown(EKeys::SpaceBar);
    if(LastWinner<0)
    {
        const float Dt=FMath::Min(DeltaSeconds,0.1f)*(bFast?4.f:1.f);
        float Left=Dt;
        while(Left>0.f&&LastWinner<0)
        {
            const float S=FMath::Min(Left,0.05f);
            Sim.Step(S);Left-=S;
            for(const auto& U:Sim.Units)
                if(U.Firing)DrawDebugLine(GetWorld(),ToWorld(U.X,U.Y,500),ToWorld(U.AimX,U.AimY,300),U.Team==0?FColor(120,200,255):FColor(255,170,90),false,0.15f,0,45.f);
            LastWinner=Sim.Winner();
        }
        if(LastWinner>=0)UE_LOG(LogTemp,Display,TEXT("GC: battle result=%d time=%.0f alive blue=%d red=%d"),LastWinner,Sim.Time,Sim.Alive(0),Sim.Alive(1));
    }
    for(size_t I=0;I<Sim.Units.size()&&int32(I)<Pivots.Num();++I)
    {
        const auto& U=Sim.Units[I];
        const bool bAlive=U.Alive();
        Pivots[I]->SetVisibility(bAlive,true);
        Rings[I]->SetVisibility(bAlive);
        if(!bAlive)continue;
        const float Z=U.Kind==GBattle::EKind::Heli?2500.f:0.f;
        Pivots[I]->SetWorldLocation(ToWorld(U.X,U.Y,Z));
        Rings[I]->SetWorldLocation(ToWorld(U.X,U.Y,-30));
        if(U.Target>=0&&U.Target<int(Sim.Units.size()))
        {
            const auto& T=Sim.Units[U.Target];
            const FVector Dir=ToWorld(T.X-U.X,T.Y-U.Y);
            if(!Dir.IsNearlyZero())Pivots[I]->SetWorldRotation(FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(Dir.Y,Dir.X)),0));
        }
    }
    ShowStatus();
}
