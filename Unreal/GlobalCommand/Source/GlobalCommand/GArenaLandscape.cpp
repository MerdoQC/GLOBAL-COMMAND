#include "GArenaLandscape.h"
#include "GArenaClimate.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"

AGArenaLandscape::AGArenaLandscape()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("LandscapeOrigin")));
    Sun=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("ArenaSun"));
    Sun->SetupAttachment(GetRootComponent());
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetCastShadows(false);
    Sun->SetIntensity(0.f);
}

void AGArenaLandscape::Build(int32 ArenaIndex)
{
    Arena=ArenaIndex;
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Cone=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
    auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(!Cube||!Base)return;
    auto Group=[&](UStaticMesh* Shape,FLinearColor Color){
        auto* C=NewObject<UInstancedStaticMeshComponent>(this);
        C->SetMobility(EComponentMobility::Movable);
        C->SetupAttachment(GetRootComponent());
        C->SetStaticMesh(Shape?Shape:Cube);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        C->SetCastShadow(false);
        if(auto* M=UMaterialInstanceDynamic::Create(Base,C))
        {
            M->SetVectorParameterValue(TEXT("Color"),Color);
            C->SetMaterial(0,M);
        }
        C->RegisterComponent();
        return C;
    };
    auto Place=[](UInstancedStaticMeshComponent* C,FVector P,FVector Size,float Yaw=0.f){
        C->AddInstance(FTransform(FRotator(0,Yaw,0),P,Size/100.0));
    };
    FRandomStream R(8137+Arena);
    const float Floor=Arena==0?-1450.f:Arena==1?-30.f:-70.f;
    auto* Bed=Group(Cube,Arena==1?FLinearColor(.03f,.13f,.22f):FLinearColor(.14f,.23f,.13f));
    Place(Bed,FVector(0,0,Floor-62),FVector(44000,44000,100));
    auto* Ridge=Group(Cone,FLinearColor(.19f,.26f,.29f));
    auto* Summit=Group(Cone,FLinearColor(.68f,.75f,.8f));
    auto* Pine=Group(Cone,FLinearColor(.035f,.17f,.095f));
    auto* Trunk=Group(Cube,FLinearColor(.18f,.10f,.06f));
    auto* Tower=Group(Cube,FLinearColor(.27f,.32f,.39f));
    auto* Glass=Group(Cube,FLinearColor(.48f,.68f,.76f));
    for(int32 I=0;I<32;++I)
    {
        const float A=I*PI/16.f;
        if(Arena==1&&FMath::Sin(A)<-.12f)continue;
        const FVector P=FVector(FMath::Cos(A),FMath::Sin(A),0)*R.FRandRange(14400,16600)+FVector(0,0,Floor);
        const float H=R.FRandRange(2400,6600);
        Place(Ridge,P+FVector(0,0,H*.5f),FVector(7800,7400,H),I*11.f);
        if(H>4600)Place(Summit,P+FVector(0,0,H*.89f),FVector(1800,1710,H*.23f),I*11.f);
    }
    for(int32 I=0;I<160;++I)
    {
        const float X=R.FRandRange(-8500,8500);
        const float Y=R.FRandRange(7700,10200);
        const FVector P=Arena==1?FVector(X,Y,Floor):FVector(I%2?Y:-Y,X,Floor);
        const float H=R.FRandRange(250,640);
        Place(Trunk,P+FVector(0,0,H*.18),FVector(35,35,H*.4));
        Place(Pine,P+FVector(0,0,H*.6),FVector(H*.47,H*.47,H*.84));
    }
    if(Arena==1)Place(Bed,FVector(0,9400,Floor-30),FVector(19400,4900,100));
    for(int32 I=-10;I<=10;++I)
    {
        const float H=R.FRandRange(540,2200);
        const FVector P(I*690,R.FRandRange(8100,10100),Floor);
        Place(Tower,P+FVector(0,0,H*.5),FVector(510,530,H));
        for(int32 J=160;J<H-50;J+=185)
            Place(Glass,P+FVector(0,-268,J),FVector(420,9,62));
    }
    Clouds=Group(Sphere,FLinearColor(.63f,.69f,.76f));
    for(int32 I=0;I<28;++I)
        Place(Clouds,FVector(R.FRandRange(-14500,14500),R.FRandRange(-14000,14000),R.FRandRange(5100,7200)),FVector(4300,2100,640));
    Rain=Group(Cube,FLinearColor(.56f,.71f,.85f));
    Rain->SetVisibility(false);
    for(int32 I=0;I<128;++I)Place(Rain,FVector::ZeroVector,FVector(1,1,32));
    if(Arena==1)
    {
        Foam=Group(Sphere,FLinearColor(.18f,.51f,.62f));
        for(int32 I=0;I<120;++I)
            Place(Foam,FVector(R.FRandRange(-4900,4900),R.FRandRange(-4700,3700),-30),FVector(30,R.FRandRange(95,330),9),-13);
    }
}

void AGArenaLandscape::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Clock=FMath::Fmod(Clock+FMath::Clamp(DeltaSeconds,0.f,.05f),3600.f);
    const auto Sky=FGArenaClimate::Sample(Clock,Arena);
    Sun->SetRelativeRotation(FRotator(-6.f-62.f*Sky.Daylight,Clock*2.f,0.f));
    Sun->SetIntensity(.25f+Sky.Daylight*(3.8f-2.4f*Sky.Cloud));
    Sun->SetLightColor(FLinearColor(1.f,1.f-.28f*Sky.Sunset,1.f-.48f*Sky.Sunset));
    if(Clouds)Clouds->SetRelativeLocation(FVector(2600*FMath::Sin(Clock*.033f),0,600-1400*Sky.Cloud));
    if(Foam)
    {
        const int32 N=Foam->GetInstanceCount();
        for(int32 I=0;I<N;++I)
        {
            FTransform T;
            if(!Foam->GetInstanceTransform(I,T,false))continue;
            FVector P=T.GetTranslation();
            const float Wave=Sky.Swell(Clock,P.X,P.Y);
            P.Z=-30.f+Wave;
            T.SetTranslation(P);
            Foam->UpdateInstanceTransform(I,T,false,I==N-1,true);
        }
    }
    if(!Rain)return;
    auto* PC=GetWorld()->GetFirstPlayerController();
    const int32 Count=FMath::RoundToInt(Sky.Rain*128.f);
    const bool bWet=Count>0&&PC&&PC->PlayerCameraManager;
    Rain->SetVisibility(bWet);
    if(!bWet)return;
    Rain->SetWorldLocation(PC->PlayerCameraManager->GetCameraLocation());
    for(int32 I=0;I<128;++I)
    {
        const float Drop=FMath::Fmod(I*127.f+Clock*1450.f,1350.f);
        const FVector P((I*373)%1800-900+Drop*.12f,(I*577)%1800-900,675.f-Drop);
        const FVector Scale=I<Count?FVector(.012,.012,.43):FVector::ZeroVector;
        Rain->UpdateInstanceTransform(I,FTransform(FRotator(-7,0,0),P,Scale),false,I==127,true);
    }
}
