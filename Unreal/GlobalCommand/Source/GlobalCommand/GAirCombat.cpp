#include "GAirCombat.h"
#include "GDisplayHangar.h"
#include "GReadyScene.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/Level.h"
#include "EngineUtils.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "Engine/UserInterfaceSettings.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "InputCoreTypes.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

namespace
{
    constexpr int32 PlayerModel=6;         // F-16
    constexpr float JetHalf=800.f;         // model half length (cm)
    constexpr float BulletSpeed=95000.f;
    float Wrap(float A){ return FMath::UnwindDegrees(A); }

    float SegDist(const FVector& P,const FVector& A,const FVector& B)
    {
        const FVector AB=B-A; const double L2=AB.SizeSquared();
        const double T=L2>0.0?FMath::Clamp(FVector::DotProduct(P-A,AB)/L2,0.0,1.0):0.0;
        return float(FVector::Distance(P,A+AB*T));
    }
    // Rotates unit vector Dir toward Want by at most MaxDeg (plain right-handed Rodrigues, independent of UE's handedness).
    FVector TurnToward(const FVector& Dir,const FVector& Want,float MaxDeg)
    {
        const float D=FMath::Clamp(float(FVector::DotProduct(Dir,Want)),-1.f,1.f);
        const float Ang=FMath::RadiansToDegrees(FMath::Acos(D));
        if(Ang<0.01f)return Dir;
        FVector Axis=FVector::CrossProduct(Dir,Want);
        if(Axis.SizeSquared()<1e-8f)Axis=FVector::UpVector; else Axis.Normalize();
        const float T=FMath::DegreesToRadians(FMath::Min(Ang,MaxDeg));
        return (Dir*FMath::Cos(T)+FVector::CrossProduct(Axis,Dir)*FMath::Sin(T)+Axis*FVector::DotProduct(Axis,Dir)*(1.f-FMath::Cos(T))).GetSafeNormal();
    }
}

AGAirCombat::AGAirCombat()
{
    PrimaryActorTick.bCanEverTick=true;
    USceneComponent* Root=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("AirCamera"));
    Camera->SetupAttachment(Root);
    Camera->FieldOfView=85.f;
    for(int I=0;I<MaxMarkers;++I)MarkColor[I]=FLinearColor::White;
}

UStaticMeshComponent* AGAirCombat::AddMesh(const TCHAR* EnginePath,USceneComponent* Parent,const FVector& Loc,const FVector& Scale,const FLinearColor& Color,bool bFire,float Intensity,UMaterialInstanceDynamic** OutMat)
{
    auto* C=NewObject<UStaticMeshComponent>(this);
    C->SetMobility(EComponentMobility::Movable);
    C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,EnginePath));
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetCastShadow(false);
    C->SetupAttachment(Parent?Parent:GetRootComponent());
    C->RegisterComponent();
    C->SetRelativeLocation(Loc);
    C->SetRelativeScale3D(Scale);
    UMaterialInstanceDynamic* MID=nullptr;
    if(bFire&&FireMat)
    {
        MID=UMaterialInstanceDynamic::Create(FireMat,C);
        if(MID){MID->SetVectorParameterValue(TEXT("Color"),Color);MID->SetScalarParameterValue(TEXT("Intensity"),Intensity);MID->SetScalarParameterValue(TEXT("Opacity"),1.f);}
    }
    else if(auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
    {
        MID=UMaterialInstanceDynamic::Create(Base,C);
        if(MID)MID->SetVectorParameterValue(TEXT("Color"),Color*(bFire?Intensity*0.15f:1.f));
    }
    if(MID)C->SetMaterial(0,MID);
    if(OutMat)*OutMat=MID;
    Owned.Add(C);
    return C;
}

void AGAirCombat::SpawnFx(const TCHAR* Mesh,const FVector& P,const FLinearColor& Col,float S0,float S1,float Life,float Rise,float Intensity,FVector Vel,bool bGravity,bool bForce)
{
    if(Fx.Num()>(bForce?520:380))return;
    UMaterialInstanceDynamic* M=nullptr;
    auto* C=AddMesh(Mesh,nullptr,P,FVector(S0),Col,true,Intensity,&M);
    Fx.Add({C,M,P,0.f,Life,S0,S1,Rise,Vel,bGravity});
}

void AGAirCombat::Smoke(const FVector& P,float Size)
{
    SpawnFx(TEXT("/Engine/BasicShapes/Sphere.Sphere"),P+FVector(Rng.FRandRange(-80,80),Rng.FRandRange(-80,80),0),FLinearColor(0.12f,0.11f,0.10f),Size*0.5f,Size*2.2f,2.2f,600.f,0.4f);
}

void AGAirCombat::Boom(const FVector& P,bool bBig)
{
    const TCHAR* Sphere=TEXT("/Engine/BasicShapes/Sphere.Sphere");
    if(bBig)
    {
        SpawnFx(Sphere,P,FLinearColor(1.f,0.9f,0.4f),3.f,16.f,0.55f,0.f,40.f,FVector::ZeroVector,false,true);
        SpawnFx(Sphere,P+FVector(0,0,150),FLinearColor(1.f,0.45f,0.05f),4.f,24.f,0.9f,400.f,22.f,FVector::ZeroVector,false,true);
        SpawnFx(Sphere,P+FVector(0,0,300),FLinearColor(0.9f,0.15f,0.02f),5.f,30.f,1.2f,700.f,10.f,FVector::ZeroVector,false,true);
        for(int I=0;I<5;++I)SpawnFx(Sphere,P+FVector(0,0,400+I*250),FLinearColor(0.1f,0.09f,0.08f),8.f+I*2.f,26.f+I*3.f,3.2f,1500.f,0.4f,FVector::ZeroVector,false,true);
        for(int I=0;I<12;++I)
        {
            const float A=Rng.FRandRange(0.f,6.28f),V=Rng.FRandRange(2500.f,7000.f);
            SpawnFx(TEXT("/Engine/BasicShapes/Cube.Cube"),P,FLinearColor(0.06f,0.05f,0.04f),1.2f,0.8f,2.0f,0.f,0.2f,FVector(FMath::Cos(A)*V,FMath::Sin(A)*V,Rng.FRandRange(-1500.f,5000.f)),true,true);
        }
    }
    else
    {
        SpawnFx(Sphere,P,FLinearColor(1.f,0.8f,0.3f),1.5f,6.f,0.25f,0.f,30.f,FVector::ZeroVector,false,true);
        SpawnFx(Sphere,P,FLinearColor(1.f,0.4f,0.05f),2.f,9.f,0.45f,100.f,14.f,FVector::ZeroVector,false,true);
        SpawnFx(Sphere,P,FLinearColor(0.2f,0.18f,0.15f),2.f,8.f,1.0f,300.f,0.4f,FVector::ZeroVector,false,true);
    }
}

void AGAirCombat::MakeWreck(FJet& J)
{
    if(J.Pivot.IsValid())J.Pivot->SetRelativeRotation(FRotator(-8.f,J.Yaw,18.f));
    if(J.Flame.IsValid())J.Flame->SetVisibility(false);
    if(J.Body.IsValid()&&FireMat)
        if(auto* Char=UMaterialInstanceDynamic::Create(FireMat,this))
        {
            Char->SetVectorParameterValue(TEXT("Color"),FLinearColor(0.02f,0.018f,0.015f));
            Char->SetScalarParameterValue(TEXT("Intensity"),0.f);
            Char->SetScalarParameterValue(TEXT("Opacity"),0.82f);
            J.Body->SetOverlayMaterial(Char);
        }
    J.Speed=0.f;
}

void AGAirCombat::Crash(FJet& J)
{
    if(J.bWreck)return;
    J.bAlive=false; J.bDying=false; J.bWreck=true;
    J.Pos.Z=GroundZ(J.Pos.X,J.Pos.Y)+60.f; J.Pitch=0.f;
    Boom(J.Pos,true);
    MakeWreck(J);
    if(J.bPlayer)bGameOver=true;
}

void AGAirCombat::Damage(FJet& J,float Amount)
{
    if(!J.bAlive||J.bDying)return;
    J.Hp-=Amount;
    if(J.bPlayer)HitFlash=0.4f;
    if(J.Hp<=0.f)
    {
        J.Hp=0.f; J.bDying=true; J.DeathT=0.f;
        Boom(J.Pos,false);
        if(J.bPlayer)bGameOver=true; else Score+=100;
    }
}

int32 AGAirCombat::SpawnJet(bool bPlayer,int32 Model,const FVector& Pos,float Yaw)
{
    FJet J; J.bPlayer=bPlayer; J.Pos=Pos; J.Yaw=Yaw; J.Model=Model; J.Hp=100.f; J.Speed=bPlayer?21000.f:18000.f;
    auto* Pivot=NewObject<USceneComponent>(this);
    Pivot->SetMobility(EComponentMobility::Movable);
    Pivot->SetupAttachment(GetRootComponent());
    Pivot->RegisterComponent();
    Pivot->SetRelativeLocation(Pos);
    Owned.Add(Pivot);
    auto* Body=AddMesh(TEXT("/Engine/BasicShapes/Cube.Cube"),Pivot,FVector::ZeroVector,FVector(1),bPlayer?FLinearColor(0.1f,0.3f,0.9f):FLinearColor(0.8f,0.15f,0.1f));
    Body->EmptyOverrideMaterials();   // keep the model's own materials
    if(AGDisplayHangar::ApplyVisual(Body,Model,JetHalf,0.0))
    {
        if(UStaticMesh* M=Body->GetStaticMesh())
            Body->AddRelativeLocation(FVector(0,0,-M->GetBounds().BoxExtent.Z*Body->GetRelativeScale3D().Z)); // centre the model on the pivot
        UE_LOG(LogTemp,Display,TEXT("GC: air jet model %d ok"),Model);
    }
    else
    {
        UE_LOG(LogTemp,Warning,TEXT("GC: air jet model %d missing, using placeholder"),Model);
        const FLinearColor Mat=bPlayer?FLinearColor(0.1f,0.3f,0.9f):FLinearColor(0.8f,0.15f,0.1f);
        Body->SetRelativeScale3D(FVector(15,2.2f,1.8f));
        Body->SetRelativeLocation(FVector::ZeroVector);
        if(auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
            if(auto* MID=UMaterialInstanceDynamic::Create(Base,Body)){MID->SetVectorParameterValue(TEXT("Color"),Mat);Body->SetMaterial(0,MID);}
        AddMesh(TEXT("/Engine/BasicShapes/Cube.Cube"),Pivot,FVector(-150,0,0),FVector(6,17,0.25f),Mat);
    }
    J.Flame=AddMesh(TEXT("/Engine/BasicShapes/Cone.Cone"),Pivot,FVector(-1350,0,0),FVector(2.6f,2.6f,12.f),FLinearColor(1.f,0.5f,0.1f),true,14.f);
    if(J.Flame.IsValid())J.Flame->SetRelativeRotation(FRotator(90.f,0.f,0.f));
    J.Pivot=Pivot; J.Body=Body;
    Jets.Add(J);
    return Jets.Num()-1;
}

void AGAirCombat::UpdateJetVisual(FJet& J)
{
    if(!J.Pivot.IsValid())return;
    J.Pivot->SetRelativeLocation(J.Pos);
    if(!J.bWreck)J.Pivot->SetRelativeRotation(FRotator(J.Pitch,J.Yaw,J.Bank));
    if(J.Flame.IsValid()&&!J.bWreck)
    {
        const float Thr=J.bPlayer?Throttle:0.8f;
        const float L=(4.f+Thr*10.f)*(0.85f+0.3f*Rng.FRand());
        J.Flame->SetRelativeScale3D(FVector(2.4f,2.4f,L));
        J.Flame->SetRelativeLocation(FVector(-JetHalf*0.9f-L*50.f,0,0));
    }
}

float AGAirCombat::GroundZ(float X,float Y) const
{
    if(!bMap||!GetWorld())return 0.f;
    const FVector O=GetActorLocation();
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(GCAirGround),false);
    if(GetWorld()->LineTraceSingleByChannel(Hit,O+FVector(X,Y,400000),O+FVector(X,Y,-400000),ECC_Visibility,Q))return float(Hit.ImpactPoint.Z-O.Z);
    return -100000.f;
}

bool AGAirCombat::LoadCoast()
{
    const FString Path=TEXT("/Game/FC_Coastal_Landscape/Maps/Map_CoastalLandscape");
    UWorld* World=GetWorld();
    if(!World||!FPackageName::DoesPackageExist(Path)){UE_LOG(LogTemp,Warning,TEXT("GC: air coast map package not found"));return false;}
    bool bLoaded=false;
    ULevelStreamingDynamic* Stream=ULevelStreamingDynamic::LoadLevelInstance(World,Path,FVector(0,0,300000),FRotator::ZeroRotator,bLoaded);
    if(!bLoaded||!Stream){UE_LOG(LogTemp,Warning,TEXT("GC: air coast map could not be streamed in"));return false;}
    World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
    ULevel* Level=Stream->GetLoadedLevel();
    if(!Level||!Stream->IsLevelVisible()){UE_LOG(LogTemp,Warning,TEXT("GC: air coast level not visible after flush"));return false;}
    FVector Center=FVector::ZeroVector;
    if(!GCReadyScene::Find(World,0,Center).IsEmpty())
    {
        UE_LOG(LogTemp,Display,TEXT("GC: air coast: authored marker at %s"),*Center.ToString());
    }
    else
    {
        // no marker: centre on the biggest flat mesh (the sea surface) of the streamed level
        double Best=0.0; FVector Mid=FVector::ZeroVector;
        for(AActor* A:Level->Actors)
        {
            if(!A)continue;
            TInlineComponentArray<UStaticMeshComponent*> Meshes; A->GetComponents(Meshes);
            for(auto* C:Meshes)
            {
                if(!C||!C->GetStaticMesh())continue;
                const FVector E=C->Bounds.BoxExtent;
                if(E.Z>FMath::Min(E.X,E.Y)*0.05)continue;
                if(E.X*E.Y>Best){Best=E.X*E.Y;Mid=C->Bounds.Origin;}
            }
        }
        if(Best<=0.0){UE_LOG(LogTemp,Warning,TEXT("GC: air coast: no surface found"));return false;}
        Center=Mid+FVector(0,0,6000);
        UE_LOG(LogTemp,Display,TEXT("GC: air coast: centred on surface at %s"),*Center.ToString());
    }
    SetActorLocation(Center);
    ArenaR=170000.f;
    UE_LOG(LogTemp,Display,TEXT("GC: air coast map loaded, arena at %s"),*Center.ToString());
    return true;
}

void AGAirCombat::BuildWorld()
{
    if(bMap)return;   // the streamed map is the world
    const TCHAR* CubePath=TEXT("/Engine/BasicShapes/Cube.Cube");
    auto MakeIsm=[this](UStaticMesh* Mesh,UMaterialInterface* Mat)->UInstancedStaticMeshComponent*
    {
        if(!Mesh)return nullptr;
        auto* C=NewObject<UInstancedStaticMeshComponent>(this);
        C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Mesh);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(false);
        C->SetupAttachment(GetRootComponent());
        if(Mat)C->SetMaterial(0,Mat);
        C->RegisterComponent();
        Owned.Add(C);
        return C;
    };
    UMaterialInterface* Ground=SandMat;
    if(!Ground)
        if(auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
            if(auto* MID=UMaterialInstanceDynamic::Create(Base,this)){MID->SetVectorParameterValue(TEXT("Color"),FLinearColor(0.42f,0.30f,0.16f));Ground=MID;}
    if(auto* Floor=MakeIsm(LoadObject<UStaticMesh>(nullptr,CubePath),Ground))
        for(int X=0;X<14;++X)for(int Y=0;Y<14;++Y)
            Floor->AddInstance(FTransform(FRotator::ZeroRotator,FVector((X-6.5f)*100000.f,(Y-6.5f)*100000.f,-50.f),FVector(1000.f,1000.f,1.f)));

    // rocks and bushes from the desert pack give the eye something to measure speed against
    FRandomStream R(321);
    auto Scatter=[&](const FString& Path,int32 Count,float MinSize,float MaxSize,UMaterialInterface* Fallback)
    {
        UStaticMesh* M=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
        const bool bReal=M!=nullptr;
        if(!M)M=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
        auto* C=MakeIsm(M,bReal?nullptr:Fallback);
        if(!C)return;
        const FBoxSphereBounds B=M->GetBounds();
        for(int I=0;I<Count;++I)
        {
            const float S=R.FRandRange(MinSize,MaxSize)/FMath::Max(1.f,float(B.BoxExtent.GetMax()*2.0));
            const FVector P(R.FRandRange(-520000.f,520000.f),R.FRandRange(-520000.f,520000.f),(B.BoxExtent.Z-B.Origin.Z)*S-20.f);
            C->AddInstance(FTransform(FRotator(0,R.FRandRange(0.f,360.f),0),P,FVector(S)));
        }
        UE_LOG(LogTemp,Display,TEXT("GC: air scatter %s x%d %s"),*Path,Count,bReal?TEXT("real"):TEXT("fallback"));
    };
    UMaterialInterface* RockFallback=nullptr;
    if(auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
        if(auto* MID=UMaterialInstanceDynamic::Create(Base,this)){MID->SetVectorParameterValue(TEXT("Color"),FLinearColor(0.3f,0.24f,0.17f));RockFallback=MID;}
    for(int K=1;K<=3;++K)Scatter(FString::Printf(TEXT("/Game/RealisticDesertPack/Meshes/Rocks/SM_Rock_%d.SM_Rock_%d"),K,K),260,2500.f,9000.f,RockFallback);
    for(int K=1;K<=2;++K)Scatter(FString::Printf(TEXT("/Game/RealisticDesertPack/Meshes/Plants/Bushes/Creosote/SM_Creosote_Bush_%d.SM_Creosote_Bush_%d"),K,K),500,500.f,1100.f,RockFallback);

    // distant ridge so the horizon is not a flat line
    if(auto* Ridge=MakeIsm(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone")),RockFallback))
        for(int I=0;I<36;++I)
        {
            const float A=I*(6.2831853f/36.f)+R.FRandRange(-0.05f,0.05f),Rad=R.FRandRange(780000.f,900000.f);
            const float W=R.FRandRange(160000.f,320000.f),H=R.FRandRange(60000.f,150000.f);
            Ridge->AddInstance(FTransform(FRotator::ZeroRotator,FVector(FMath::Cos(A)*Rad,FMath::Sin(A)*Rad,H*0.5f-200.f),FVector(W/100.f,W/100.f,H/100.f)));
        }
}

void AGAirCombat::BeginPlay()
{
    Super::BeginPlay();
    FireMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/GlobalCommand/Materials/M_GCFire.M_GCFire"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    SandMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/GlobalCommand/Materials/M_GCSand.M_GCSand"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    UE_LOG(LogTemp,Display,TEXT("GC: air fire material %s, sand material %s"),FireMat?TEXT("ok"):TEXT("MISSING"),SandMat?TEXT("ok"):TEXT("MISSING"));
    if(FParse::Param(FCommandLine::Get(),TEXT("GCCoast")))bMap=LoadCoast();   // heavy Fab map is opt-in; default is the light built-in desert
    BuildWorld();
    CreateHud();
    StartRun();
}

void AGAirCombat::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Hud.IsValid()&&GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(Hud.ToSharedRef());
    Hud.Reset();
    Super::EndPlay(Reason);
}

void AGAirCombat::ClearRun()
{
    for(auto& J:Jets)
        if(J.Pivot.IsValid()){TArray<USceneComponent*> Kids;J.Pivot->GetChildrenComponents(true,Kids);for(auto* K:Kids)K->DestroyComponent();J.Pivot->DestroyComponent();}
    for(auto& B:Bullets)if(B.Vis.IsValid())B.Vis->DestroyComponent();
    for(auto& M:Missiles)if(M.Vis.IsValid())M.Vis->DestroyComponent();
    for(auto& F:Fx)if(F.C.IsValid())F.C->DestroyComponent();
    Jets.Reset();Bullets.Reset();Missiles.Reset();Fx.Reset();
}

void AGAirCombat::StartRun()
{
    ClearRun();
    Wave=0;Score=0;WaveDelay=0.f;bGameOver=false;bVictory=false;bOutside=false;
    StickX=StickY=0.f;Throttle=0.55f;MissilesLeft=8;MissileCool=0.f;Lock=-1;HitFlash=0.f;
    SpawnJet(true,PlayerModel,FVector(0,0,120000),0.f);
    CamRot=FRotator(0,0,0);
    SpawnWave();
}

void AGAirCombat::SpawnWave()
{
    ++Wave;
    if(Jets.IsEmpty())return;
    Jets[0].Hp=FMath::Min(100.f,Jets[0].Hp+25.f);
    const FVector PPos=Jets[0].Pos; const float PYaw=Jets[0].Yaw;   // copied: SpawnJet grows the array
    MissilesLeft=FMath::Min(12,MissilesLeft+4);
    static const int32 Models[]={10,9,8,10,9};
    const int32 Count=1+Wave;
    for(int I=0;I<Count;++I)
    {
        const FVector Fwd=FRotator(0,PYaw,0).Vector(), Right=FRotator(0,PYaw+90.f,0).Vector();
        FVector Pos=PPos+Fwd*Rng.FRandRange(90000.f,150000.f)+Right*Rng.FRandRange(-70000.f,70000.f);
        Pos.Z=FMath::Clamp(PPos.Z+Rng.FRandRange(-20000.f,20000.f),45000.f,400000.f);
        const int32 Id=SpawnJet(false,Models[(I+Wave)%5],Pos,PYaw+180.f+Rng.FRandRange(-40.f,40.f));
        Jets[Id].TurnRate=42.f+Wave*5.f;
        Jets[Id].Speed=16500.f+Wave*900.f+Rng.FRandRange(0.f,1500.f);
    }
}

int32 AGAirCombat::FindLock() const
{
    if(Jets.IsEmpty()||!Jets[0].bAlive||Jets[0].bDying)return -1;
    const FJet& P=Jets[0]; const FVector F=P.Forward();
    int32 Best=-1; float BestDot=FMath::Cos(FMath::DegreesToRadians(20.f));
    for(int32 I=1;I<Jets.Num();++I)
    {
        const FJet& E=Jets[I]; if(!E.bAlive||E.bDying)continue;
        const FVector To=E.Pos-P.Pos; const float D=To.Size(); if(D>300000.f||D<1.f)continue;
        const float Dot=FVector::DotProduct(F,To/D);
        if(Dot>BestDot){BestDot=Dot;Best=I;}
    }
    return Best;
}

void AGAirCombat::FireGun(FJet& J,float SpreadDeg,bool bPlayerShot)
{
    const FRotationMatrix M(FRotator(J.Pitch,J.Yaw,J.Bank));
    const FVector F=M.GetScaledAxis(EAxis::X), R=M.GetScaledAxis(EAxis::Y), U=M.GetScaledAxis(EAxis::Z);
    static int32 Alt=0; Alt^=1;
    const FVector Origin=J.Pos+F*750.f+R*(Alt?110.f:-110.f)-U*40.f;
    const FVector Dir=FMath::VRandCone(F,FMath::DegreesToRadians(SpreadDeg));
    int32 Slot=INDEX_NONE;
    for(int32 I=0;I<Bullets.Num();++I)if(!Bullets[I].bActive&&Bullets[I].bPlayer==bPlayerShot){Slot=I;break;}
    if(Slot==INDEX_NONE)
    {
        if(Bullets.Num()>200)return;
        auto* C=AddMesh(TEXT("/Engine/BasicShapes/Cube.Cube"),nullptr,Origin,FVector(7.f,0.18f,0.18f),bPlayerShot?FLinearColor(1.f,0.9f,0.35f):FLinearColor(1.f,0.2f,0.1f),true,bPlayerShot?30.f:24.f);
        Bullets.Add({FVector::ZeroVector,FVector::ZeroVector,bPlayerShot,0.f,C,false});
        Slot=Bullets.Num()-1;
    }
    FBullet& B=Bullets[Slot];
    B.Pos=Origin;B.Vel=Dir*BulletSpeed+F*J.Speed;B.Life=1.5f;B.bActive=true;
    if(B.Vis.IsValid()){B.Vis->SetVisibility(true);B.Vis->SetRelativeLocation(Origin);B.Vis->SetRelativeRotation(B.Vel.Rotation());}
}

void AGAirCombat::FireMissile()
{
    if(MissilesLeft<=0||MissileCool>0.f||Jets.IsEmpty())return;
    const FJet& P=Jets[0];
    const FRotationMatrix M(FRotator(P.Pitch,P.Yaw,P.Bank));
    --MissilesLeft; MissileCool=0.7f;
    FMissile Ms;
    Ms.Pos=P.Pos+M.GetScaledAxis(EAxis::X)*600.f-M.GetScaledAxis(EAxis::Z)*90.f;
    Ms.Dir=P.Forward(); Ms.Speed=P.Speed+8000.f; Ms.Life=7.f; Ms.TrailT=0.f; Ms.Target=Lock;
    Ms.Vis=AddMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),nullptr,Ms.Pos,FVector(0.3f,0.3f,3.2f),FLinearColor(0.9f,0.9f,0.85f),true,6.f);
    Missiles.Add(Ms);
}

void AGAirCombat::StepBullets(float Dt)
{
    for(auto& B:Bullets)
    {
        if(!B.bActive)continue;
        const FVector Prev=B.Pos;
        B.Pos+=B.Vel*Dt; B.Life-=Dt;
        bool bDone=B.Life<=0.f;
        const float BGround=(bMap&&B.Pos.Z>40000.f)?-1e9f:GroundZ(B.Pos.X,B.Pos.Y);
        if(B.Pos.Z<BGround){SpawnFx(TEXT("/Engine/BasicShapes/Sphere.Sphere"),FVector(B.Pos.X,B.Pos.Y,BGround+20),FLinearColor(0.5f,0.4f,0.28f),1.f,4.f,0.6f,200.f,0.5f);bDone=true;}
        if(!bDone)
        {
            if(B.bPlayer)
            {
                for(int32 I=1;I<Jets.Num();++I)
                {
                    FJet& E=Jets[I]; if(!E.bAlive||E.bDying)continue;
                    if(SegDist(E.Pos,Prev,B.Pos)<650.f){Damage(E,8.f);SpawnFx(TEXT("/Engine/BasicShapes/Sphere.Sphere"),B.Pos,FLinearColor(1.f,0.7f,0.2f),0.8f,3.f,0.25f,0.f,30.f);bDone=true;break;}
                }
            }
            else if(!Jets.IsEmpty())
            {
                FJet& P=Jets[0];
                if(P.bAlive&&!P.bDying&&SegDist(P.Pos,Prev,B.Pos)<550.f){Damage(P,5.f);bDone=true;}
            }
        }
        if(bDone){B.bActive=false;if(B.Vis.IsValid())B.Vis->SetVisibility(false);}
        else if(B.Vis.IsValid()){B.Vis->SetRelativeLocation(B.Pos);B.Vis->SetRelativeRotation(B.Vel.Rotation());}
    }
}

void AGAirCombat::StepMissiles(float Dt)
{
    for(int32 I=Missiles.Num()-1;I>=0;--I)
    {
        FMissile& M=Missiles[I];
        const FVector Prev=M.Pos;
        if(Jets.IsValidIndex(M.Target)&&Jets[M.Target].bAlive&&!Jets[M.Target].bDying)
        {
            const FJet& T=Jets[M.Target];
            const float Dist=FVector::Distance(T.Pos,M.Pos);
            const FVector Aim=T.Pos+T.Forward()*T.Speed*(Dist/FMath::Max(M.Speed,1.f))*0.8f;
            M.Dir=TurnToward(M.Dir,(Aim-M.Pos).GetSafeNormal(),150.f*Dt);
        }
        M.Speed=FMath::Min(M.Speed+22000.f*Dt,52000.f);
        M.Pos+=M.Dir*M.Speed*Dt; M.Life-=Dt; M.TrailT-=Dt;
        if(M.TrailT<=0.f)
        {
            M.TrailT=0.04f;
            SpawnFx(TEXT("/Engine/BasicShapes/Sphere.Sphere"),M.Pos-M.Dir*300.f,FLinearColor(0.7f,0.7f,0.68f),0.8f,2.6f,1.5f,60.f,0.5f);
            SpawnFx(TEXT("/Engine/BasicShapes/Sphere.Sphere"),M.Pos-M.Dir*250.f,FLinearColor(1.f,0.6f,0.15f),0.7f,0.2f,0.12f,0.f,25.f);
        }
        bool bHit=false;
        for(int32 K=1;K<Jets.Num()&&!bHit;++K)
        {
            FJet& E=Jets[K]; if(!E.bAlive||E.bDying)continue;
            if(SegDist(E.Pos,Prev,M.Pos)<1000.f){Boom(M.Pos,false);Damage(E,60.f);bHit=true;}
        }
        if(!bHit&&M.Pos.Z<GroundZ(M.Pos.X,M.Pos.Y)){Boom(M.Pos,false);bHit=true;}
        if(!bHit&&M.Life<=0.f){Boom(M.Pos,false);bHit=true;}
        if(bHit){if(M.Vis.IsValid())M.Vis->DestroyComponent();Missiles.RemoveAtSwap(I);}
        else if(M.Vis.IsValid()){M.Vis->SetRelativeLocation(M.Pos);M.Vis->SetRelativeRotation(FRotationMatrix::MakeFromZ(M.Dir).Rotator());}
    }
}

void AGAirCombat::StepPlayer(float Dt)
{
    FJet& J=Jets[0];
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    float Dx=0.f,Dy=0.f;
    if(PC)PC->GetInputMouseDelta(Dx,Dy);
    bool bInput=(FMath::Abs(Dx)+FMath::Abs(Dy))>0.f;
    StickX=FMath::Clamp(StickX+Dx*0.025f,-1.f,1.f);
    StickY=FMath::Clamp(StickY+Dy*0.025f,-1.f,1.f);
    if(PC)
    {
        if(PC->IsInputKeyDown(EKeys::A)||PC->IsInputKeyDown(EKeys::Left)){StickX=FMath::Clamp(StickX-2.2f*Dt,-1.f,1.f);bInput=true;}
        if(PC->IsInputKeyDown(EKeys::D)||PC->IsInputKeyDown(EKeys::Right)){StickX=FMath::Clamp(StickX+2.2f*Dt,-1.f,1.f);bInput=true;}
        if(PC->IsInputKeyDown(EKeys::Up)){StickY=FMath::Clamp(StickY+2.f*Dt,-1.f,1.f);bInput=true;}
        if(PC->IsInputKeyDown(EKeys::Down)){StickY=FMath::Clamp(StickY-2.f*Dt,-1.f,1.f);bInput=true;}
        if(PC->IsInputKeyDown(EKeys::W))Throttle=FMath::Min(1.f,Throttle+0.5f*Dt);
        if(PC->IsInputKeyDown(EKeys::S))Throttle=FMath::Max(0.15f,Throttle-0.5f*Dt);
    }
    if(!bInput){StickX=FMath::FInterpTo(StickX,0.f,Dt,0.7f);StickY=FMath::FInterpTo(StickY,0.f,Dt,1.4f);}
    else StickY=FMath::FInterpTo(StickY,0.f,Dt,0.6f);

    J.Bank=FMath::FInterpConstantTo(J.Bank,StickX*75.f,Dt,160.f);
    J.Yaw=Wrap(J.Yaw+58.f*FMath::Sin(FMath::DegreesToRadians(J.Bank))*Dt);
    J.Pitch=FMath::Clamp(J.Pitch+StickY*62.f*Dt,-70.f,70.f);
    const float TargetSpeed=FMath::Lerp(11000.f,31000.f,Throttle)*(1.f-0.12f*FMath::Sin(FMath::DegreesToRadians(J.Pitch)));
    J.Speed=FMath::FInterpTo(J.Speed,TargetSpeed,Dt,1.2f);

    // leave the area: the autopilot turns the jet back
    const float Dist2D=FVector2D(J.Pos.X,J.Pos.Y).Size();
    bOutside=Dist2D>ArenaR;
    if(bOutside)
    {
        const float Want=FMath::RadiansToDegrees(FMath::Atan2(-J.Pos.Y,-J.Pos.X));
        J.Yaw=Wrap(J.Yaw+FMath::Clamp(FMath::FindDeltaAngleDegrees(J.Yaw,Want),-50.f*Dt,50.f*Dt));
    }
    // ground assist: below 600 m with the nose down the jet is pulled up
    const float AboveGround=J.Pos.Z-GroundZ(J.Pos.X,J.Pos.Y);
    if(AboveGround<60000.f&&J.Pitch<0.f)J.Pitch+=FMath::GetMappedRangeValueClamped(FVector2D(60000.f,8000.f),FVector2D(0.f,90.f),AboveGround)*Dt;
    J.Pos+=J.Forward()*J.Speed*Dt;
    if(J.Pos.Z>500000.f)J.Pos.Z=500000.f;
    if(J.Pos.Z<GroundZ(J.Pos.X,J.Pos.Y)+150.f){Crash(J);return;}

    J.GunCool-=Dt; MissileCool-=Dt;
    Lock=FindLock();
    if(PC)
    {
        if(PC->IsInputKeyDown(EKeys::LeftMouseButton)&&J.GunCool<=0.f){FireGun(J,0.35f,true);J.GunCool=0.065f;}
        if(PC->WasInputKeyJustPressed(EKeys::RightMouseButton)||PC->WasInputKeyJustPressed(EKeys::SpaceBar))FireMissile();
    }
}

void AGAirCombat::StepEnemy(FJet& J,float Dt)
{
    const FJet& P=Jets[0];
    const bool bTarget=P.bAlive&&!P.bDying;
    FVector Aim=bTarget?P.Pos+P.Forward()*P.Speed*0.6f:J.Pos+J.Forward()*50000.f;
    if(FVector2D(J.Pos.X,J.Pos.Y).Size()>ArenaR*1.1f)Aim=FVector(0,0,J.Pos.Z);
    const FVector To=Aim-J.Pos; const float Dist=To.Size();
    FVector D=To/FMath::Max(Dist,1.f);
    const float EnemyAbove=J.Pos.Z-GroundZ(J.Pos.X,J.Pos.Y);
    if(EnemyAbove<30000.f&&D.Z<0.2f)D.Z=0.2f+(30000.f-EnemyAbove)/60000.f;
    if(J.Pos.Z>420000.f&&D.Z>-0.2f)D.Z=-0.2f;
    D=D.GetSafeNormal();
    const float DesYaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
    const float Err=FMath::FindDeltaAngleDegrees(J.Yaw,DesYaw);
    const float YawRate=FMath::Clamp(Err*2.5f,-J.TurnRate,J.TurnRate);
    J.Yaw=Wrap(J.Yaw+YawRate*Dt);
    J.Bank=FMath::FInterpTo(J.Bank,FMath::Clamp(YawRate/J.TurnRate,-1.f,1.f)*65.f,Dt,4.f);
    const float DesPitch=FMath::Clamp(FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(D.Z,-1.f,1.f))),-45.f,50.f);
    J.Pitch+=FMath::Clamp(DesPitch-J.Pitch,-40.f*Dt,40.f*Dt);
    J.Pos+=J.Forward()*J.Speed*Dt;
    if(J.Pos.Z<GroundZ(J.Pos.X,J.Pos.Y)+150.f){Crash(J);return;}

    J.GunCool-=Dt; J.BurstT-=Dt;
    if(J.BurstT<=-1.6f)J.BurstT=0.9f;
    const float Aligned=bTarget?FVector::DotProduct(J.Forward(),(P.Pos-J.Pos).GetSafeNormal()):0.f;
    if(bTarget&&J.BurstT>0.f&&Dist<70000.f&&Aligned>0.992f&&J.GunCool<=0.f){FireGun(J,1.1f,false);J.GunCool=0.12f;}
    if(J.Hp<45.f)
    {
        J.SmokeT-=Dt;
        if(J.SmokeT<=0.f){J.SmokeT=0.1f;Smoke(J.Pos-J.Forward()*700.f,2.2f);}
    }
}

void AGAirCombat::StepDying(FJet& J,float Dt)
{
    J.DeathT+=Dt;
    J.Pitch=FMath::FInterpConstantTo(J.Pitch,-55.f,Dt,25.f);
    J.Bank+=420.f*Dt*(J.bPlayer?1.f:(J.Model%2?1.f:-1.f));
    J.Speed=FMath::Max(J.Speed,14000.f);
    J.Pos+=J.Forward()*J.Speed*Dt+FVector(0,0,-5000.f*J.DeathT*Dt);
    J.SmokeT-=Dt;
    if(J.SmokeT<=0.f)
    {
        J.SmokeT=0.05f;
        Smoke(J.Pos-J.Forward()*500.f,3.5f);
        SpawnFx(TEXT("/Engine/BasicShapes/Sphere.Sphere"),J.Pos-J.Forward()*300.f,FLinearColor(1.f,0.4f,0.05f),2.f,0.5f,0.3f,0.f,18.f);
    }
    if(J.Pos.Z<GroundZ(J.Pos.X,J.Pos.Y)+150.f)Crash(J);
}

void AGAirCombat::UpdateCamera(float Dt)
{
    if(Jets.IsEmpty())return;
    const FJet& J=Jets[0];
    const bool bCockpit=bFirstPerson&&!J.bWreck&&!J.bDying;
    if(bCockpit)
    {
        const FRotator R(J.Pitch,J.Yaw,J.Bank);
        const FRotationMatrix M(R);
        Camera->SetRelativeLocation(J.Pos+M.GetScaledAxis(EAxis::X)*450.f+M.GetScaledAxis(EAxis::Z)*100.f);
        Camera->SetRelativeRotation(R);
        Camera->FieldOfView=FMath::FInterpTo(Camera->FieldOfView,92.f+Throttle*6.f,Dt,4.f);
    }
    else
    {
        const FRotator Target(J.Pitch*0.85f,J.Yaw,J.Bank*0.3f);
        CamRot=FMath::RInterpTo(CamRot,Target,Dt,7.f);
        const FVector Eye=J.Pos-FRotator(CamRot.Pitch,CamRot.Yaw,0).Vector()*3300.f+FVector(0,0,520.f);
        FRotator Look=(J.Pos+FRotator(CamRot.Pitch,CamRot.Yaw,0).Vector()*2600.f-Eye).Rotation();
        Look.Roll=CamRot.Roll;
        Camera->SetRelativeLocation(Eye);
        Camera->SetRelativeRotation(Look);
        Camera->FieldOfView=FMath::FInterpTo(Camera->FieldOfView,78.f+Throttle*12.f,Dt,4.f);
    }
}

void AGAirCombat::UpdateMarkers()
{
    for(int I=0;I<MaxMarkers;++I)MarkOn[I]=false;
    APlayerController* PC=GetWorld()?GetWorld()->GetFirstPlayerController():nullptr;
    if(!PC||Jets.IsEmpty()||!GEngine||!GEngine->GameViewport||!GEngine->GameViewport->Viewport)return;
    const FIntPoint Size=GEngine->GameViewport->Viewport->GetSizeXY();
    const float Scale=FMath::Max(0.1f,GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(Size));
    const FJet& P=Jets[0];
    auto Put=[&](int Slot,const FVector& World,const FString& Text,const FLinearColor& Col,bool bClamp)
    {
        FVector2D S;
        if(!PC->ProjectWorldLocationToScreen(World,S,false))return;
        if(bClamp){S.X=FMath::Clamp(S.X,60.f,float(Size.X)-120.f);S.Y=FMath::Clamp(S.Y,60.f,float(Size.Y)-80.f);}
        else if(S.X<0||S.Y<0||S.X>Size.X||S.Y>Size.Y)return;
        MarkX[Slot]=S.X/Scale-14.f;MarkY[Slot]=S.Y/Scale-14.f;MarkText[Slot]=Text;MarkColor[Slot]=Col;MarkOn[Slot]=true;
    };
    if(P.bAlive&&!P.bDying)Put(0,P.Pos+P.Forward()*40000.f,TEXT("( + )"),FLinearColor(1.f,0.9f,0.3f),false);
    int Slot=1;
    for(int32 I=1;I<Jets.Num()&&Slot<MaxMarkers;++I)
    {
        const FJet& E=Jets[I]; if(!E.bAlive||E.bDying)continue;
        const float Km=FVector::Distance(E.Pos,P.Pos)/100000.f;
        const bool bLocked=(I==Lock);
        Put(Slot,E.Pos,FString::Printf(bLocked?TEXT("[ KILIT %.1f km ]"):TEXT("[ %.1f km ]"),Km),bLocked?FLinearColor(1.f,0.15f,0.1f):FLinearColor(1.f,0.6f,0.2f),true);
        ++Slot;
    }
}

FString AGAirCombat::StatusLine() const
{
    int32 Enemies=0; for(int32 I=1;I<Jets.Num();++I)if(Jets[I].bAlive)++Enemies;
    const float Hp=Jets.IsEmpty()?0.f:FMath::Max(0.f,Jets[0].Hp);
    FString S=FString::Printf(TEXT("CAN %.0f   FUZE %d   DUSMAN %d   DALGA %d/4   SKOR %d"),Hp,MissilesLeft,Enemies,FMath::Min(Wave,4),Score);
    if(bVictory)S+=TEXT("\nZAFER!   R: yeniden");
    else if(bGameOver)S+=TEXT("\nDUSURULDUN   R: yeniden");
    else S+=TEXT("\nW/S gaz  fare: yon  A/D yatis  sol tik: top  sag tik/bosluk: fuze  V: kokpit  R: yeniden");
    return S;
}

void AGAirCombat::CreateHud()
{
    if(!GEngine||!GEngine->GameViewport)return;
    TWeakObjectPtr<AGAirCombat> Weak(this);
    TSharedRef<SOverlay> O=SNew(SOverlay);
    O->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24)
    [ SNew(STextBlock).Text_Lambda([Weak](){return Weak.IsValid()?FText::FromString(Weak->StatusLine()):FText::GetEmpty();})
        .ColorAndOpacity(FSlateColor(FLinearColor::White)).Font(FCoreStyle::GetDefaultFontStyle("Bold",20)) ];
    O->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(FMargin(90,0,0,0))
    [ SNew(STextBlock).Text_Lambda([Weak](){return Weak.IsValid()?FText::FromString(Weak->SpeedText):FText::GetEmpty();})
        .ColorAndOpacity(FSlateColor(FLinearColor(1.f,0.85f,0.2f))).Font(FCoreStyle::GetDefaultFontStyle("Bold",24)) ];
    O->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(FMargin(0,0,90,0))
    [ SNew(STextBlock).Text_Lambda([Weak](){return Weak.IsValid()?FText::FromString(Weak->AltText):FText::GetEmpty();})
        .ColorAndOpacity(FSlateColor(FLinearColor(1.f,0.85f,0.2f))).Font(FCoreStyle::GetDefaultFontStyle("Bold",24)) ];
    O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(0,0,0,110))
    [ SNew(STextBlock).Text_Lambda([Weak](){return Weak.IsValid()?FText::FromString(Weak->WarnText):FText::GetEmpty();})
        .ColorAndOpacity(FSlateColor(FLinearColor(1.f,0.15f,0.1f))).Font(FCoreStyle::GetDefaultFontStyle("Bold",30)) ];
    for(int I=0;I<MaxMarkers;++I)
    {
        O->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top)
        .Padding(TAttribute<FMargin>::CreateLambda([Weak,I](){return Weak.IsValid()?FMargin(Weak->MarkX[I],Weak->MarkY[I],0,0):FMargin();}))
        [ SNew(STextBlock)
            .Visibility(TAttribute<EVisibility>::CreateLambda([Weak,I](){return (Weak.IsValid()&&Weak->MarkOn[I])?EVisibility::HitTestInvisible:EVisibility::Collapsed;}))
            .Text_Lambda([Weak,I](){return Weak.IsValid()?FText::FromString(Weak->MarkText[I]):FText::GetEmpty();})
            .ColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([Weak,I](){return Weak.IsValid()?FSlateColor(Weak->MarkColor[I]):FSlateColor(FLinearColor::White);}))
            .Font(FCoreStyle::GetDefaultFontStyle("Bold",I==0?26:18)) ];
    }
    Hud=O;
    GEngine->GameViewport->AddViewportWidgetContent(Hud.ToSharedRef(),40);
}

void AGAirCombat::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(Jets.IsEmpty())return;
    const float Dt=FMath::Min(DeltaSeconds,0.05f);
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    if(PC)
    {
        if(PC->WasInputKeyJustPressed(EKeys::R)){StartRun();return;}
        if(PC->WasInputKeyJustPressed(EKeys::V))bFirstPerson=!bFirstPerson;
    }
    HitFlash=FMath::Max(0.f,HitFlash-Dt);
    if(!bVictory)
    {
        for(int32 I=0;I<Jets.Num();++I)
        {
            FJet& J=Jets[I];
            if(J.bWreck)continue;
            if(J.bDying)StepDying(J,Dt);
            else if(J.bAlive){if(I==0)StepPlayer(Dt);else StepEnemy(J,Dt);}
            if(Jets.IsEmpty())return;
        }
        if(!bGameOver)
        {
            int32 Left=0;for(int32 I=1;I<Jets.Num();++I)if(Jets[I].bAlive)++Left;
            if(Left==0)
            {
                WaveDelay+=Dt;
                if(WaveDelay>3.f){WaveDelay=0.f;if(Wave>=4)bVictory=true;else SpawnWave();}
            }
        }
    }
    StepBullets(Dt);
    StepMissiles(Dt);
    for(int32 I=Fx.Num()-1;I>=0;--I)
    {
        auto& F=Fx[I]; F.Age+=Dt;
        if(F.Age>=F.Life||!F.C.IsValid()){if(F.C.IsValid())F.C->DestroyComponent();Fx.RemoveAtSwap(I);continue;}
        const float K=F.Age/F.Life;
        float Size=FMath::Lerp(F.S0,F.S1,1.f-FMath::Square(1.f-K));
        const float Fade=K<0.5f?1.f:1.f-(K-0.5f)/0.5f;
        if(F.M.IsValid())F.M->SetScalarParameterValue(TEXT("Opacity"),Fade);
        else if(K>0.65f)Size*=Fade;
        F.C->SetRelativeScale3D(FVector(FMath::Max(Size,0.01f)));
        if(F.bGravity){F.Vel.Z-=9800.f*Dt;F.P+=F.Vel*Dt;F.C->SetRelativeLocation(F.P);}
        else F.C->SetRelativeLocation(F.P+FVector(0,0,F.Rise*K));
    }
    for(auto& J:Jets)
    {
        if(J.bWreck)
        {
            J.SmokeT-=Dt;
            if(J.SmokeT<=0.f)
            {
                J.SmokeT=0.35f;
                Smoke(J.Pos+FVector(0,0,300),5.f);
                SpawnFx(TEXT("/Engine/BasicShapes/Sphere.Sphere"),J.Pos+FVector(Rng.FRandRange(-200,200),Rng.FRandRange(-200,200),200),FLinearColor(1.f,0.4f,0.05f),1.6f,0.4f,0.4f,350.f,18.f);
            }
        }
        UpdateJetVisual(J);
    }
    if(!Jets.IsEmpty())
    {
        const FJet& P=Jets[0];
        if(P.Pivot.IsValid())P.Pivot->SetVisibility(!(bFirstPerson&&P.bAlive&&!P.bDying),true);
        for(const auto& W:Jets)if(W.bWreck&&W.Flame.IsValid())W.Flame->SetVisibility(false);
        SpeedText=FString::Printf(TEXT("HIZ\n%d km/h"),int32(P.Speed*0.036f));
        AltText=FString::Printf(TEXT("IRTIFA\n%d m"),int32(P.Pos.Z/100.f));
        if(bGameOver||bVictory)WarnText=TEXT("");
        else if(bOutside)WarnText=TEXT("ALANA DON");
        else if(P.Pos.Z-GroundZ(P.Pos.X,P.Pos.Y)<30000.f&&P.Pitch<-5.f)WarnText=TEXT("YUKSEL!");
        else if(HitFlash>0.f)WarnText=TEXT("HASAR!");
        else WarnText=TEXT("");
    }
    UpdateCamera(Dt);
    UpdateMarkers();
}
