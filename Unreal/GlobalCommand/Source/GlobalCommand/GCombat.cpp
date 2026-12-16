#include "GCombat.h"
#include "GDisplayHangar.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "StaticMeshResources.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/Level.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "DrawDebugHelpers.h"
#include "InputCoreTypes.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

namespace
{
    constexpr float Half=19000.f;          // arena half-size (cm)
    constexpr float TankRadius=450.f;
    constexpr float ShellSpeed=11000.f;
    const FLinearColor Blue(0.1f,0.4f,1.f), Red(1.f,0.15f,0.1f);
    constexpr int32 PlayerModel=12;        // Leopard 2A6
    constexpr int32 EnemyModel=14;         // T-72
    float Wrap(float A){ return FMath::UnwindDegrees(A); }
    float SegDist2D(const FVector2D& P,const FVector2D& A,const FVector2D& B)
    {
        const FVector2D AB=B-A; const double L2=AB.SizeSquared();
        const double T=L2>0.0?FMath::Clamp(FVector2D::DotProduct(P-A,AB)/L2,0.0,1.0):0.0;
        return float(FVector2D::Distance(P,A+AB*T));
    }
}

AGCombatArena::AGCombatArena()
{
    PrimaryActorTick.bCanEverTick=true;
    USceneComponent* Root=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("CombatCamera"));
    Camera->SetupAttachment(Root);
    Camera->FieldOfView=80.f;
}

UStaticMeshComponent* AGCombatArena::AddMesh(const TCHAR* EnginePath,USceneComponent* Parent,const FVector& Loc,const FVector& Scale,const FLinearColor& Color,bool bFire,float Intensity,UMaterialInstanceDynamic** OutMat)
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

bool AGCombatArena::ApplyTankVisual(UStaticMeshComponent* Comp,int32 Index,double HalfSize)
{
    UStaticMesh* Mesh=AGDisplayHangar::ResolveMesh(Index);
    if(!Mesh||!Comp)return false;
    const FBoxSphereBounds B=Mesh->GetBounds();
    const bool AlongY=B.BoxExtent.Y>B.BoxExtent.X;
    // The gun barrel sticks out of the front: the bounding-box centre then lies nearer the barrel than the vertex centroid does.
    double Sign=1.0;
    if(const auto* Data=Mesh->GetRenderData())
        if(Data->LODResources.Num())
        {
            const auto& Buf=Data->LODResources[0].VertexBuffers.PositionVertexBuffer;
            const uint32 N=Buf.GetNumVertices();
            if(N>0&&Buf.GetVertexData())
            {
                double Sum=0;
                for(uint32 I=0;I<N;++I){const FVector P=FVector(Buf.VertexPosition(I));Sum+=AlongY?P.Y:P.X;}
                const double Centroid=Sum/N;
                const double BoxCentre=AlongY?B.Origin.Y:B.Origin.X;
                Sign=(BoxCentre-Centroid)>=0.0?1.0:-1.0;
            }
        }
    float Yaw=AlongY?(Sign>0?-90.f:90.f):(Sign>0?0.f:180.f);
    const double Scale=HalfSize/B.BoxExtent.GetMax();
    const FRotator Rot(0,Yaw,0);
    Comp->SetStaticMesh(Mesh);
    Comp->SetRelativeScale3D(FVector(Scale));
    Comp->SetRelativeRotation(Rot);
    Comp->SetRelativeLocation(Rot.RotateVector(-B.Origin*Scale)+FVector(0,0,B.BoxExtent.Z*Scale));
    Comp->SetVisibility(true);
    UE_LOG(LogTemp,Display,TEXT("GC: tank visual %s axis=%s nose=%s yaw=%.0f"),*Mesh->GetName(),AlongY?TEXT("Y"):TEXT("X"),Sign>0?TEXT("+"):TEXT("-"),Yaw);
    return true;
}

void AGCombatArena::SpawnFx(const TCHAR* Mesh,const FVector& P,const FLinearColor& Col,float S0,float S1,float Life,float Rise,float Intensity,FVector Vel,bool bGravity)
{
    if(Fx.Num()>160)return;
    UMaterialInstanceDynamic* M=nullptr;
    auto* C=AddMesh(Mesh,nullptr,P,FVector(S0),Col,true,Intensity,&M);
    Fx.Add({C,M,P,0.f,Life,S0,S1,Rise,Vel,bGravity});
}

void AGCombatArena::Smoke(const FVector& P,float Size)
{
    SpawnFx(TEXT("/Engine/BasicShapes/Sphere.Sphere"),P+FVector(Rng.FRandRange(-60,60),Rng.FRandRange(-60,60),0),FLinearColor(0.10f,0.09f,0.08f),Size*0.5f,Size*2.2f,2.4f,1300.f,0.4f);
}

void AGCombatArena::Boom(const FVector& P,bool bBig)
{
    const TCHAR* Sphere=TEXT("/Engine/BasicShapes/Sphere.Sphere");
    if(bBig)
    {
        SpawnFx(Sphere,P+FVector(0,0,200),FLinearColor(1.f,0.9f,0.4f),2.f,11.f,0.5f,300.f,40.f);       // white-yellow core
        SpawnFx(Sphere,P+FVector(0,0,250),FLinearColor(1.f,0.45f,0.05f),3.f,16.f,0.8f,500.f,22.f);     // orange fireball
        SpawnFx(Sphere,P+FVector(0,0,300),FLinearColor(0.9f,0.15f,0.02f),4.f,20.f,1.1f,800.f,10.f);    // red outer glow
        SpawnFx(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),P+FVector(0,0,30),FLinearColor(1.f,0.7f,0.3f),2.f,30.f,0.45f,0.f,8.f); // shock ring (flat)
        for(int I=0;I<4;++I)Smoke(P+FVector(0,0,300+I*150),6.f+I*2.f);
        for(int I=0;I<9;++I) // flying debris
        {
            const float A=Rng.FRandRange(0.f,6.28f),V=Rng.FRandRange(1500.f,3800.f);
            SpawnFx(TEXT("/Engine/BasicShapes/Cube.Cube"),P+FVector(0,0,250),FLinearColor(0.05f,0.05f,0.04f),0.6f,0.4f,1.6f,0.f,0.2f,FVector(FMath::Cos(A)*V,FMath::Sin(A)*V,Rng.FRandRange(2500.f,5500.f)),true);
        }
    }
    else
    {
        SpawnFx(Sphere,P,FLinearColor(1.f,0.8f,0.3f),0.8f,4.f,0.25f,0.f,30.f);
        SpawnFx(Sphere,P,FLinearColor(1.f,0.4f,0.05f),1.2f,6.f,0.4f,100.f,14.f);
        SpawnFx(Sphere,P,FLinearColor(0.45f,0.36f,0.25f),1.5f,6.f,1.0f,400.f,0.5f);                   // dust
    }
}

void AGCombatArena::MakeWreck(FUnit& U)
{
    // the tank stays: charred, slightly tilted, smoking
    if(U.Pivot.IsValid())U.Pivot->SetRelativeRotation(FRotator(FMath::FRandRange(-5.f,5.f),U.Heading,FMath::FRandRange(-9.f,9.f)));
    if(U.Body.IsValid()&&FireMat)
    {
        if(auto* Char=UMaterialInstanceDynamic::Create(FireMat,this))
        {
            Char->SetVectorParameterValue(TEXT("Color"),FLinearColor(0.02f,0.018f,0.015f));
            Char->SetScalarParameterValue(TEXT("Intensity"),0.f);
            Char->SetScalarParameterValue(TEXT("Opacity"),0.82f);
            U.Body->SetOverlayMaterial(Char);
        }
    }
    U.Speed=0.f;
}

float AGCombatArena::GroundZ(float X,float Y) const
{
    if(!bDesert||!GetWorld())return 0.f;
    const FVector O=GetActorLocation();
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(GCCombatGround),false);
    if(GetWorld()->LineTraceSingleByChannel(Hit,O+FVector(X,Y,30000),O+FVector(X,Y,-30000),ECC_Visibility,Q))return float(Hit.ImpactPoint.Z-O.Z);
    return 0.f;
}

bool AGCombatArena::LoadDesert()
{
    const FString Path=TEXT("/Game/RealisticDesertPack/Maps/Desert_C");
    if(!GetWorld()||!FPackageName::DoesPackageExist(Path)){UE_LOG(LogTemp,Warning,TEXT("GC: desert map package not found"));return false;}
    bool bLoaded=false;
    ULevelStreamingDynamic* Stream=ULevelStreamingDynamic::LoadLevelInstance(GetWorld(),Path,FVector(0,0,400000),FRotator::ZeroRotator,bLoaded);
    if(!bLoaded||!Stream){UE_LOG(LogTemp,Warning,TEXT("GC: desert map could not be streamed in"));return false;}
    GetWorld()->FlushLevelStreaming(EFlushLevelStreamingType::Full);
    ULevel* Level=Stream->GetLoadedLevel();
    if(!Level){UE_LOG(LogTemp,Warning,TEXT("GC: desert level not loaded after flush"));return false;}
    // the biggest actor in that level is the landscape: stand in the middle of it
    FBox Best(ForceInit); double BestArea=0.0;
    for(AActor* A:Level->Actors)
    {
        if(!A)continue;
        const FBox B=A->GetComponentsBoundingBox();
        if(!B.IsValid)continue;
        const FVector S=B.GetSize();
        if(S.X*S.Y>BestArea&&S.Z<S.X*0.2){BestArea=S.X*S.Y;Best=B;}
    }
    if(BestArea<=0.0){UE_LOG(LogTemp,Warning,TEXT("GC: no landscape found in desert level"));return false;}
    FVector C=Best.GetCenter();
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(GCCombatSpawn),false);
    if(GetWorld()->LineTraceSingleByChannel(Hit,FVector(C.X,C.Y,Best.Max.Z+20000),FVector(C.X,C.Y,Best.Min.Z-20000),ECC_Visibility,Q))C.Z=Hit.ImpactPoint.Z;
    else C.Z=Best.Min.Z;
    SetActorLocation(C);
    bDesert=true;
    UE_LOG(LogTemp,Display,TEXT("GC: desert map loaded, arena at %s (landscape area %.0f)"),*C.ToString(),BestArea);
    return true;
}

void AGCombatArena::BeginPlay()
{
    Super::BeginPlay();
    FireMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/GlobalCommand/Materials/M_GCFire.M_GCFire"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    SandMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/GlobalCommand/Materials/M_GCSand.M_GCSand"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    UE_LOG(LogTemp,Display,TEXT("GC: fire material %s, sand material %s"),FireMat?TEXT("ok"):TEXT("MISSING"),SandMat?TEXT("ok"):TEXT("MISSING"));
    if(!FParse::Param(FCommandLine::Get(),TEXT("GCFlat")))LoadDesert();
    BuildField();
    CreateHud();
    StartRun();
}

void AGCombatArena::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Hud.IsValid()&&GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(Hud.ToSharedRef());
    Hud.Reset();
    Super::EndPlay(Reason);
}

void AGCombatArena::BuildField()
{
    if(!bDesert)
    {
        auto* Floor=AddMesh(TEXT("/Engine/BasicShapes/Cube.Cube"),nullptr,FVector(0,0,-55),FVector(400,400,1),FLinearColor(0.30f,0.22f,0.12f));
        if(SandMat)Floor->SetMaterial(0,SandMat);
    }
    // low border walls
    for(int S=0;S<(bDesert?0:4);++S)
    {
        const bool bX=S<2; const float Sign=(S%2)?1.f:-1.f;
        AddMesh(TEXT("/Engine/BasicShapes/Cube.Cube"),nullptr,bX?FVector(Sign*(Half+300),0,200):FVector(0,Sign*(Half+300),200),bX?FVector(6,400,5):FVector(400,6,5),FLinearColor(0.33f,0.29f,0.22f));
    }
    // rocks double as cover: they block movement and shells
    Rocks.Reset();
    FRandomStream R(77);
    for(int I=0;I<34;++I)
    {
        FVector2D C(R.FRandRange(-Half+1500,Half-1500),R.FRandRange(-Half+1500,Half-1500));
        if(C.Size()<3500.f){--I;continue;}
        const float Rad=R.FRandRange(400.f,1100.f);
        Rocks.Add({C,Rad});
        const float Tone=R.FRandRange(0.28f,0.42f);
        auto* RockComp=AddMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),nullptr,FVector(C.X,C.Y,GroundZ(C.X,C.Y)+Rad*0.5f-40),FVector(Rad*2/100.f,Rad*2/100.f,Rad/100.f),FLinearColor(Tone,Tone*0.9f,Tone*0.75f));
        // real rock model from the desert pack when it is installed
        const int32 Pick=1+R.RandRange(0,5);
        const FString RockPath=FString::Printf(TEXT("/Game/RealisticDesertPack/Meshes/Rocks/SM_Rock_%d.SM_Rock_%d"),Pick,Pick);
        if(UStaticMesh* RM=LoadObject<UStaticMesh>(nullptr,*RockPath,nullptr,LOAD_NoWarn|LOAD_Quiet))
        {
            const FBoxSphereBounds RB=RM->GetBounds();
            const double Sc=Rad/FMath::Max(RB.BoxExtent.X,RB.BoxExtent.Y);
            RockComp->SetStaticMesh(RM);
            RockComp->EmptyOverrideMaterials();
            RockComp->SetRelativeScale3D(FVector(Sc));
            RockComp->SetRelativeLocation(FVector(C.X-RB.Origin.X*Sc,C.Y-RB.Origin.Y*Sc,GroundZ(C.X,C.Y)-40-(RB.Origin.Z-RB.BoxExtent.Z)*Sc));
        }
    }
    // desert bushes: purely decorative, fill the empty sand
    for(int I=0;I<90;++I)
    {
        const FVector2D P(R.FRandRange(-Half+600,Half-600),R.FRandRange(-Half+600,Half-600));
        const int32 Pick=1+R.RandRange(0,3);
        const FString BushPath=FString::Printf(TEXT("/Game/RealisticDesertPack/Meshes/Plants/Bushes/Creosote/SM_Creosote_Bush_%d.SM_Creosote_Bush_%d"),Pick,Pick);
        UStaticMesh* BM=LoadObject<UStaticMesh>(nullptr,*BushPath,nullptr,LOAD_NoWarn|LOAD_Quiet);
        if(!BM)break;
        const FBoxSphereBounds BB=BM->GetBounds();
        const double Sc=R.FRandRange(160.f,340.f)/FMath::Max(BB.BoxExtent.Z*2.0,1.0);
        auto* BC=NewObject<UStaticMeshComponent>(this);
        BC->SetMobility(EComponentMobility::Movable);
        BC->SetStaticMesh(BM);
        BC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        BC->SetCastShadow(false);
        BC->SetupAttachment(GetRootComponent());
        BC->RegisterComponent();
        BC->SetRelativeScale3D(FVector(Sc));
        BC->SetRelativeRotation(FRotator(0,R.FRandRange(0.f,360.f),0));
        BC->SetRelativeLocation(FVector(P.X-BB.Origin.X*Sc,P.Y-BB.Origin.Y*Sc,GroundZ(P.X,P.Y)-40-(BB.Origin.Z-BB.BoxExtent.Z)*Sc));
        Owned.Add(BC);
    }
}

int32 AGCombatArena::SpawnUnit(bool bPlayer,FVector Pos,float Heading)
{
    FUnit U; U.bPlayer=bPlayer; U.Pos=Pos; U.Heading=Heading; U.AimYaw=Heading; U.Hp=100.f;
    auto* Pivot=NewObject<USceneComponent>(this);
    Pivot->SetMobility(EComponentMobility::Movable);
    Pivot->SetupAttachment(GetRootComponent());
    Pivot->RegisterComponent();
    Pivot->SetRelativeLocation(Pos);
    Pivot->SetRelativeRotation(FRotator(0,Heading,0));
    Owned.Add(Pivot);
    auto* Body=AddMesh(TEXT("/Engine/BasicShapes/Cube.Cube"),Pivot,FVector::ZeroVector,FVector(1),bPlayer?Blue:Red);
    if(!ApplyTankVisual(Body,bPlayer?PlayerModel:EnemyModel,520.0))
    {
        Body->SetRelativeScale3D(FVector(9,5,2.5f));
        Body->SetRelativeLocation(FVector(0,0,125));
    }
    auto* AimPivot=NewObject<USceneComponent>(this);
    AimPivot->SetMobility(EComponentMobility::Movable);
    AimPivot->SetupAttachment(GetRootComponent());
    AimPivot->RegisterComponent();
    AimPivot->SetRelativeLocation(Pos+FVector(0,0,300));
    Owned.Add(AimPivot);
    AddMesh(TEXT("/Engine/BasicShapes/Cube.Cube"),AimPivot,FVector(380,0,0),FVector(7.5f,.25f,.25f),bPlayer?FLinearColor(0.1f,0.2f,0.6f):FLinearColor(0.5f,0.1f,0.08f)); // gun barrel
    U.Pivot=Pivot; U.AimPivot=AimPivot; U.Body=Body;
    U.Ring=AddMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),nullptr,FVector(Pos.X,Pos.Y,-30),FVector(11,11,.1f),bPlayer?Blue:Red);
    Units.Add(U);
    return Units.Num()-1;
}

void AGCombatArena::ClearRun()
{
    for(auto& U:Units)
    {
        if(U.Pivot.IsValid()){TArray<USceneComponent*> Kids;U.Pivot->GetChildrenComponents(true,Kids);for(auto* K:Kids)K->DestroyComponent();U.Pivot->DestroyComponent();}
        if(U.AimPivot.IsValid()){TArray<USceneComponent*> Kids;U.AimPivot->GetChildrenComponents(true,Kids);for(auto* K:Kids)K->DestroyComponent();U.AimPivot->DestroyComponent();}
        if(U.Ring.IsValid())U.Ring->DestroyComponent();
    }
    for(auto& S:Shells)if(S.Vis.IsValid())S.Vis->DestroyComponent();
    for(auto& F:Fx)if(F.C.IsValid())F.C->DestroyComponent();
    Units.Reset();Shells.Reset();Fx.Reset();
}

void AGCombatArena::StartRun()
{
    ClearRun();
    Wave=0;Score=0;bGameOver=false;bVictory=false;WaveDelay=0.f;
    SpawnUnit(true,FVector(0,-Half+3500,0),90.f);
    CamYaw=90.f;CamPitch=-12.f;
    SpawnWave();
}

void AGCombatArena::SpawnWave()
{
    ++Wave;
    const int32 N=2+Wave;
    for(int32 I=0;I<N;++I)
    {
        const float A=Rng.FRandRange(-60.f,60.f);
        const FVector P(FMath::Sin(FMath::DegreesToRadians(A))*14000.f,Half-2500.f-Rng.FRandRange(0.f,4000.f),0);
        SpawnUnit(false,P,-90.f);
    }
    if(!Units.IsEmpty()&&Units[0].bPlayer)Units[0].Hp=FMath::Min(100.f,Units[0].Hp+30.f);
}

bool AGCombatArena::Blocked(const FVector2D& A,const FVector2D& B) const
{
    for(const auto& R:Rocks)if(SegDist2D(R.C,A,B)<R.R)return true;
    return false;
}

void AGCombatArena::Collide(FUnit& U)
{
    for(const auto& R:Rocks)
    {
        FVector2D D(U.Pos.X-R.C.X,U.Pos.Y-R.C.Y); const float L=D.Size(); const float Min=R.R+TankRadius;
        if(L<Min&&L>1.f){D/=L;U.Pos.X=R.C.X+D.X*Min;U.Pos.Y=R.C.Y+D.Y*Min;U.Speed*=0.5f;}
    }
    for(auto& O:Units)
    {
        if(&O==&U)continue;
        FVector2D D(U.Pos.X-O.Pos.X,U.Pos.Y-O.Pos.Y); const float L=D.Size();
        if(L<TankRadius*2&&L>1.f){D/=L;U.Pos.X+=D.X*(TankRadius*2-L)*0.5f;U.Pos.Y+=D.Y*(TankRadius*2-L)*0.5f;}
    }
    U.Pos.X=FMath::Clamp(U.Pos.X,-Half,Half);U.Pos.Y=FMath::Clamp(U.Pos.Y,-Half,Half);
}

void AGCombatArena::Fire(FUnit& U,float SpreadDeg)
{
    const float Yaw=U.AimYaw+Rng.FRandRange(-SpreadDeg,SpreadDeg);
    const FVector Dir=FRotator(0,Yaw,0).Vector();
    auto* Vis=AddMesh(TEXT("/Engine/BasicShapes/Cube.Cube"),nullptr,U.Pos,FVector(3.5f,.28f,.28f),U.bPlayer?FLinearColor(0.6f,0.9f,1.f):FLinearColor(1.f,0.8f,0.2f),true,25.f);
    Shells.Add({U.Pos+FVector(0,0,250)+Dir*700.f,Dir*ShellSpeed,U.bPlayer,2.4f,Vis});
    SpawnFx(TEXT("/Engine/BasicShapes/Sphere.Sphere"),U.Pos+FVector(0,0,260)+Dir*950.f,FLinearColor(1.f,0.8f,0.3f),0.8f,2.0f,0.14f,0.f);
}

void AGCombatArena::StepPlayer(float Dt)
{
    FUnit& P=Units[0];
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    if(!PC)return;
    float DX=0,DY=0;PC->GetInputMouseDelta(DX,DY);
    CamYaw+=DX*0.16f; CamPitch=FMath::Clamp(CamPitch+DY*0.12f,-35.f,10.f);
    P.AimYaw=CamYaw;
    const float Throttle=(PC->IsInputKeyDown(EKeys::W)?1.f:0.f)-(PC->IsInputKeyDown(EKeys::S)?1.f:0.f);
    const float Turn=(PC->IsInputKeyDown(EKeys::D)?1.f:0.f)-(PC->IsInputKeyDown(EKeys::A)?1.f:0.f);
    P.Speed=FMath::FInterpTo(P.Speed,Throttle*(Throttle>0?950.f:400.f),Dt,1.6f);
    P.Heading+=Turn*65.f*FMath::Clamp(FMath::Abs(P.Speed)/250.f,0.45f,1.f)*Dt*(P.Speed<-10?-1.f:1.f);
    P.Pos+=FRotator(0,P.Heading,0).Vector()*P.Speed*Dt;
    Collide(P);
    P.Cool=FMath::Max(0.f,P.Cool-Dt);
    if(PC->IsInputKeyDown(EKeys::LeftMouseButton)&&P.Cool<=0.f){Fire(P,0.2f);P.Cool=1.3f;}
}

void AGCombatArena::StepEnemy(FUnit& U,float Dt)
{
    const FUnit& P=Units[0];
    const FVector2D To(P.Pos.X-U.Pos.X,P.Pos.Y-U.Pos.Y);
    const float Dist=To.Size();
    const float WantYaw=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X));
    // turn hull + gun towards the player
    const float HullDiff=Wrap(WantYaw-U.Heading);
    U.Heading+=FMath::Clamp(HullDiff,-55.f*Dt,55.f*Dt);
    const float AimDiff=Wrap(WantYaw-U.AimYaw);
    U.AimYaw+=FMath::Clamp(AimDiff,-70.f*Dt,70.f*Dt);
    float Target=0.f;
    if(Dist>6500.f&&FMath::Abs(HullDiff)<50.f)Target=650.f; else if(Dist<3200.f)Target=-300.f;
    U.Speed=FMath::FInterpTo(U.Speed,Target,Dt,1.2f);
    U.Pos+=FRotator(0,U.Heading,0).Vector()*U.Speed*Dt;
    Collide(U);
    U.Cool=FMath::Max(0.f,U.Cool-Dt);
    if(P.bAlive&&Dist<13000.f&&FMath::Abs(Wrap(WantYaw-U.AimYaw))<5.f&&U.Cool<=0.f
       &&!Blocked(FVector2D(U.Pos.X,U.Pos.Y),FVector2D(P.Pos.X,P.Pos.Y)))
    {
        Fire(U,2.2f+Dist/6000.f);
        U.Cool=2.8f+Rng.FRandRange(0.f,1.2f);
    }
}

void AGCombatArena::StepShells(float Dt)
{
    for(int32 I=Shells.Num()-1;I>=0;--I)
    {
        FShell& S=Shells[I];
        const FVector Prev=S.Pos; S.Pos+=S.Vel*Dt; S.Life-=Dt;
        bool bDone=S.Life<=0.f||FMath::Abs(S.Pos.X)>Half+400||FMath::Abs(S.Pos.Y)>Half+400;
        const FVector2D A(Prev.X,Prev.Y),B(S.Pos.X,S.Pos.Y);
        if(!bDone&&Blocked(A,B)){Boom(S.Pos,false);bDone=true;}
        if(!bDone)
        {
            for(auto& U:Units)
            {
                if(!U.bAlive||U.bPlayer==S.bPlayer)continue;
                if(SegDist2D(FVector2D(U.Pos.X,U.Pos.Y),A,B)<TankRadius)
                {
                    U.Hp-=S.bPlayer?42.f:30.f;
                    Boom(S.Pos,false);
                    if(U.Hp<=0.f)
                    {
                        U.bAlive=false;
                        Boom(U.Pos,true);
                        MakeWreck(U);
                        if(!U.bPlayer)Score+=100; else bGameOver=true;
                    }
                    bDone=true;break;
                }
            }
        }
        if(S.Vis.IsValid()){S.Vis->SetRelativeLocation(S.Pos);S.Vis->SetRelativeRotation(S.Vel.Rotation());}
        if(bDone){if(S.Vis.IsValid())S.Vis->DestroyComponent();Shells.RemoveAtSwap(I);}
    }
}

void AGCombatArena::UpdateCamera()
{
    if(Units.IsEmpty())return;
    const FUnit& P=Units[0];
    const FRotator Look(CamPitch,CamYaw,0);
    if(bFirstPerson)
    {
        Camera->SetRelativeLocation(P.Pos+FVector(0,0,330)+FRotator(0,CamYaw,0).Vector()*250.f);
        Camera->SetRelativeRotation(FRotator(CamPitch*0.5f,CamYaw,0));
    }
    else
    {
        const FVector Eye=P.Pos+FVector(0,0,260)-Look.Vector()*1900.f+FVector(0,0,350);
        Camera->SetRelativeLocation(Eye);
        Camera->SetRelativeRotation((P.Pos+FVector(0,0,260)+FRotator(0,CamYaw,0).Vector()*1500.f-Eye).Rotation());
    }
}

FString AGCombatArena::StatusLine() const
{
    int32 Enemies=0; for(const auto& U:Units)if(!U.bPlayer&&U.bAlive)++Enemies;
    const float Hp=Units.IsEmpty()?0.f:FMath::Max(0.f,Units[0].Hp);
    FString S=FString::Printf(TEXT("CAN %.0f   DUSMAN %d   DALGA %d   SKOR %d"),Hp,Enemies,Wave,Score);
    if(bVictory)S+=TEXT("\nZAFER!   R: yeniden");
    else if(bGameOver)S+=TEXT("\nYENILDIN   R: yeniden");
    else S+=TEXT("\nW/S surus  A/D don  fare nisan  sol tik: ates  V: kamera  R: yeniden");
    return S;
}

void AGCombatArena::CreateHud()
{
    if(!GEngine||!GEngine->GameViewport)return;
    TWeakObjectPtr<AGCombatArena> Weak(this);
    Hud=SNew(SOverlay)
        +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
        [ SNew(STextBlock).Text(FText::FromString(TEXT("+"))).ColorAndOpacity(FSlateColor(FLinearColor::White)).Font(FCoreStyle::GetDefaultFontStyle("Bold",34)) ]
        +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24)
        [ SNew(STextBlock).Text_Lambda([Weak](){return Weak.IsValid()?FText::FromString(Weak->StatusLine()):FText::GetEmpty();})
            .ColorAndOpacity(FSlateColor(FLinearColor::White)).Font(FCoreStyle::GetDefaultFontStyle("Bold",20)) ];
    GEngine->GameViewport->AddViewportWidgetContent(Hud.ToSharedRef(),40);
}

void AGCombatArena::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(Units.IsEmpty())return;
    const float Dt=FMath::Min(DeltaSeconds,0.05f);
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    if(PC)
    {
        if(PC->WasInputKeyJustPressed(EKeys::R)){StartRun();return;}
        if(PC->WasInputKeyJustPressed(EKeys::V))bFirstPerson=!bFirstPerson;
    }
    if(!bGameOver&&!bVictory)
    {
        if(Units[0].bAlive)StepPlayer(Dt);
        for(int32 I=1;I<Units.Num();++I)if(Units[I].bAlive)StepEnemy(Units[I],Dt);
        int32 Left=0;for(const auto& U:Units)if(!U.bPlayer&&U.bAlive)++Left;
        if(Left==0&&Units[0].bAlive)
        {
            WaveDelay+=Dt;
            if(WaveDelay>2.5f){WaveDelay=0.f;if(Wave>=5)bVictory=true;else SpawnWave();}
        }
    }
    StepShells(Dt);
    for(int32 I=Fx.Num()-1;I>=0;--I)
    {
        auto& F=Fx[I]; F.Age+=Dt;
        if(F.Age>=F.Life||!F.C.IsValid()){if(F.C.IsValid())F.C->DestroyComponent();Fx.RemoveAtSwap(I);continue;}
        const float K=F.Age/F.Life;
        const float Grow=1.f-FMath::Square(1.f-K);
        float Size=FMath::Lerp(F.S0,F.S1,Grow);
        float Fade=K<0.5f?1.f:1.f-(K-0.5f)/0.5f;
        if(F.M.IsValid())F.M->SetScalarParameterValue(TEXT("Opacity"),Fade);
        else if(K>0.65f)Size*=Fade;
        F.C->SetRelativeScale3D(FVector(FMath::Max(Size,0.01f)));
        if(F.bGravity){F.Vel.Z-=9800.f*Dt;F.P+=F.Vel*Dt;F.C->SetRelativeLocation(F.P);}
        else F.C->SetRelativeLocation(F.P+FVector(0,0,F.Rise*K));
    }
    for(auto& U:Units)
    {
        const bool bBurn=!U.bAlive||U.Hp<45.f;
        if(bBurn)
        {
            U.SmokeT-=Dt;
            if(U.SmokeT<=0.f)
            {
                U.SmokeT=U.bAlive?0.45f:0.3f;
                Smoke(U.Pos+FVector(0,0,350),U.bAlive?3.f:5.f);
                if(!U.bAlive)SpawnFx(TEXT("/Engine/BasicShapes/Sphere.Sphere"),U.Pos+FVector(Rng.FRandRange(-150,150),Rng.FRandRange(-150,150),220),FLinearColor(1.f,0.4f,0.05f),1.4f,0.4f,0.35f,350.f,18.f);
            }
        }
        if(bDesert&&U.bAlive)U.Pos.Z=FMath::FInterpTo(U.Pos.Z,GroundZ(U.Pos.X,U.Pos.Y),Dt,12.f);
        const bool bShow=U.bAlive;
        if(U.Pivot.IsValid()){U.Pivot->SetVisibility(true,true);if(bShow){U.Pivot->SetRelativeLocation(U.Pos);U.Pivot->SetRelativeRotation(FRotator(0,U.Heading,0));}else U.Pivot->SetRelativeLocation(U.Pos);}
        if(U.AimPivot.IsValid()){U.AimPivot->SetVisibility(bShow,true);if(bShow){U.AimPivot->SetRelativeLocation(U.Pos+FVector(0,0,300));U.AimPivot->SetRelativeRotation(FRotator(0,U.AimYaw,0));}}
        if(U.Ring.IsValid()){U.Ring->SetVisibility(bShow);if(bShow)U.Ring->SetRelativeLocation(FVector(U.Pos.X,U.Pos.Y,U.Pos.Z-30));}
    }
    UpdateCamera();
}
