#include "GDisplayHangar.h"
#include "GArenaAlignment.h"
#include "GVisualMotion.h"
#include "Engine/StaticMeshSocket.h"
#include "StaticMeshResources.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/EngineTypes.h"
#include "UObject/ConstructorHelpers.h"

AGDisplayHangar::AGDisplayHangar()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    SceneRoot=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(SceneRoot);
    ModelRoot=CreateDefaultSubobject<USceneComponent>(TEXT("DisplayModel"));
    ModelRoot->SetupAttachment(SceneRoot);
    Capture=CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("ShowroomCamera"));
    Capture->SetupAttachment(SceneRoot);
    Capture->bCaptureEveryFrame=false;
    Capture->bCaptureOnMovement=false;
    Capture->FOVAngle=48;
    Capture->CaptureSource=SCS_FinalColorLDR;
    Capture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    auto* Light=CreateDefaultSubobject<UPointLightComponent>(TEXT("KeyLight"));
    Light->SetupAttachment(SceneRoot);
    Light->SetRelativeLocation(FVector(300,-350,450));
    Light->SetIntensity(28000);
    Light->SetAttenuationRadius(1600);
    auto* Fill=CreateDefaultSubobject<UPointLightComponent>(TEXT("FillLight"));
    Fill->SetupAttachment(SceneRoot);
    Fill->SetRelativeLocation(FVector(-350,300,250));
    Fill->SetIntensity(22000);
    Fill->SetAttenuationRadius(1600);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> C(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> S(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Y(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    Cube=C.Object; Sphere=S.Object; Cylinder=Y.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> M(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    BaseMaterial=M.Object;
}
void AGDisplayHangar::BeginPlay()
{
    Super::BeginPlay();
    RenderTarget=NewObject<UTextureRenderTarget2D>(this);
    RenderTarget->RenderTargetFormat=RTF_RGBA8;
    RenderTarget->ClearColor=FLinearColor(0.045f,0.055f,0.065f,1);
    RenderTarget->InitAutoFormat(1280,720);
    RenderTarget->UpdateResourceImmediate(true);
    Capture->TextureTarget=RenderTarget;
    BuildArchitecture();
    SelectModel(8);
}
void AGDisplayHangar::Part(UStaticMesh* Mesh,FVector Location,FVector Scale,FRotator Rotation)
{
    if(!Mesh) return;
    auto* C=NewObject<UStaticMeshComponent>(this);
    C->SetStaticMesh(Mesh);
    C->SetupAttachment(ModelRoot);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetRelativeLocation(Location);
    C->SetRelativeScale3D(Scale);
    C->SetRelativeRotation(Rotation);
    C->RegisterComponent();
    ApplyColor(C, Mesh==Sphere ? FLinearColor(0.32f,0.44f,0.49f) : FLinearColor(0.23f,0.29f,0.32f));
    Parts.Add(C);
    Capture->ShowOnlyComponent(C);
}
void AGDisplayHangar::SelectModel(int32 Index)
{
    if(Index<0||Index>18) return;
    SelectedModel=Index;
    const int32 Variant=Index;
    Index=Index%3;
    Capture->ClearShowOnlyComponents();
    for(const auto& C:Architecture) if(IsValid(C.Get())) Capture->ShowOnlyComponent(C.Get());
    for(const auto& C:Parts) if(IsValid(C.Get())) C->DestroyComponent();
    Parts.Reset();
    bImportedModel=TryImportedModel(Variant);
    if(bImportedModel)
    {
        ModelRoot->SetRelativeRotation(FRotator(0,ModelYaw,0));
        UpdateCapture();
        return;
    }
    if(Variant>=6){UpdateCapture();return;} // Missing exhibition assets never use substitute geometry.
    // Original fictional civil transport silhouettes; no real performance data.
    if(Index==0)
    {
        Part(Sphere,FVector(0,0,20),FVector(4.8,0.85,0.85));
        Part(Cube,FVector(-15,0,8),FVector(1.3,5.4,0.10));
        Part(Cube,FVector(-175,0,35),FVector(0.75,2,0.10));
        Part(Cube,FVector(-185,0,70),FVector(0.7,0.12,0.9));
        for(float Side:{-1.f,1.f}) Part(Cylinder,FVector(0,Side*110,-12),FVector(0.42,0.42,1.25),FRotator(90,0,0));
    }
    else if(Index==1)
    {
        Part(Cube,FVector(0,0,55),FVector(3.4,1.6,0.75));
        Part(Cube,FVector(115,0,110),FVector(1.0,1.5,0.7));
        for(float X:{-110.f,0.f,110.f}) for(float Y:{-90.f,90.f})
            Part(Cylinder,FVector(X,Y,15),FVector(0.75,0.75,0.36),FRotator(0,0,90));
    }
    else
    {
        Part(Sphere,FVector(0,0,0),FVector(5.2,1.65,0.65));
        Part(Cube,FVector(0,0,38),FVector(4.0,1.35,0.25));
        Part(Cube,FVector(-125,0,75),FVector(1.0,1.15,0.65));
        Part(Cube,FVector(45,0,64),FVector(1.6,1.1,0.45));
    }
    // Additional fictional civilian variants use distinct silhouette details.
    if(Variant==3)
    {
        Part(Sphere,FVector(-35,0,58),FVector(2.1,0.9,0.65));
        Part(Cube,FVector(-100,0,95),FVector(0.8,0.13,1.1));
    }
    else if(Variant==4)
    {
        Part(Cube,FVector(-55,0,118),FVector(2.1,1.48,0.52));
        Part(Cube,FVector(-150,0,84),FVector(0.22,1.48,0.95));
    }
    else if(Variant==5)
    {
        Part(Cube,FVector(35,0,85),FVector(2.3,1.1,0.55));
        Part(Cube,FVector(-130,0,127),FVector(0.7,0.85,0.42));
        Part(Cylinder,FVector(-130,0,166),FVector(0.07,0.07,0.65));
    }
    // Distinct trim, windows and running gear on fictional civilian display models.
    if(Index==0)
    {
        Part(Sphere,FVector(145,0,48),FVector(1.1,0.75,0.35));
        if(!Parts.IsEmpty()) ApplyColor(Parts.Last().Get(),FLinearColor(0.035f,0.10f,0.14f));
        for(float Side:{-1.f,1.f})
        {
            Part(Cube,FVector(0,Side*38,25),FVector(2.9,0.03,0.12));
            if(!Parts.IsEmpty()) ApplyColor(Parts.Last().Get(),FLinearColor(0.7f,0.42f,0.1f));
        }
    }
    else if(Index==1)
    {
        Part(Cube,FVector(145,0,127),FVector(0.14,1.35,0.35));
        if(!Parts.IsEmpty()) ApplyColor(Parts.Last().Get(),FLinearColor(0.035f,0.10f,0.14f));
        for(float Side:{-1.f,1.f})
        {
            Part(Cube,FVector(-35,Side*82,65),FVector(1.8,0.05,0.16));
            if(!Parts.IsEmpty()) ApplyColor(Parts.Last().Get(),FLinearColor(0.7f,0.42f,0.1f));
        }
    }
    else
    {
        Part(Cube,FVector(-75,0,94),FVector(0.12,1.05,0.23));
        if(!Parts.IsEmpty()) ApplyColor(Parts.Last().Get(),FLinearColor(0.035f,0.10f,0.14f));
        for(float X:{0.f,60.f,120.f})
        {
            Part(Cube,FVector(X,0,81),FVector(0.5,0.95,0.25));
            if(!Parts.IsEmpty()) ApplyColor(Parts.Last().Get(),FLinearColor(0.53f,0.33f,0.17f));
        }
    }
    ModelRoot->SetRelativeRotation(FRotator(0,ModelYaw,0));
    UpdateCapture();
}
void AGDisplayHangar::RotateModel(float Degrees)
{
    ModelYaw=FMath::Fmod(ModelYaw+Degrees,360.f);
    ModelRoot->SetRelativeRotation(FRotator(0,ModelYaw,0));
    UpdateCapture();
}
void AGDisplayHangar::Orbit(float YawDelta,float ElevationDelta)
{
    Elevation=FMath::Clamp(Elevation+ElevationDelta,0.08f,0.95f);
    RotateModel(YawDelta);
}
void AGDisplayHangar::SetZoom(float Value)
{
    Distance=FMath::Clamp(Value,650.f,1700.f);
    UpdateCapture();
}
void AGDisplayHangar::UpdateCapture()
{
    if(!RenderTarget) return;
    const FVector Focus(0,0,0), Position(Distance,-Distance*0.32f,Distance*Elevation);
    Capture->SetRelativeLocation(Position);
    Capture->SetRelativeRotation((Focus-Position).Rotation());
    Capture->CaptureScene();
}

void AGDisplayHangar::ApplyColor(UStaticMeshComponent* Component,FLinearColor Color)
{
    if(!Component||!BaseMaterial) return;
    auto* Material=UMaterialInstanceDynamic::Create(BaseMaterial,Component);
    if(!Material) return;
    Material->SetVectorParameterValue(TEXT("Color"),Color);
    Component->SetMaterial(0,Material);
}
void AGDisplayHangar::ArchitecturePart(FVector Location,FVector Scale,FLinearColor Color)
{
    if(!Cube) return;
    auto* C=NewObject<UStaticMeshComponent>(this);
    C->SetStaticMesh(Cube);
    C->SetupAttachment(SceneRoot);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetRelativeLocation(Location);
    C->SetRelativeScale3D(Scale);
    C->RegisterComponent();
    ApplyColor(C,Color);
    Architecture.Add(C);
}
void AGDisplayHangar::BuildArchitecture()
{
    // Neutral studio: remove distracting wall geometry and floor stripes.
    ArchitecturePart(FVector(0,0,-65),FVector(30,30,0.2),FLinearColor(0.065f,0.085f,0.11f));
    ArchitecturePart(FVector(-1400,0,500),FVector(0.3,30,12),FLinearColor(0.045f,0.065f,0.09f));
    ArchitecturePart(FVector(0,1400,500),FVector(30,0.3,12),FLinearColor(0.045f,0.065f,0.09f));

}

const TCHAR* AGDisplayHangar::ModelName(int32 Index)
{
    static const TCHAR* Names[]={TEXT("Aero A-100"),TEXT("Terra T-60"),TEXT("Maris M-40"),TEXT("Aero A-200"),TEXT("Terra T-80"),TEXT("Maris M-70"),TEXT("F-16 Fighting Falcon"),TEXT("F-4 Phantom II"),TEXT("Dassault Rafale"),TEXT("Mirage 2000-5F"),TEXT("Sukhoi Su-27"),TEXT("Leopard 2A4"),TEXT("Leopard 2A6"),TEXT("Challenger II"),TEXT("T-72"),TEXT("BTR-80"),TEXT("Gerald Ford"),TEXT("Type 23"),TEXT("USS Nimitz")};
    return Index>=0&&Index<UE_ARRAY_COUNT(Names)?Names[Index]:TEXT("Bilinmeyen model");
}
const TCHAR* AGDisplayHangar::ModelDescription(int32 Index)
{
    static const TCHAR* Descriptions[]={
        TEXT("Hava | Genel amaçlı sivil nakliye"),
        TEXT("Kara | Altı tekerlekli lojistik aracı"),
        TEXT("Deniz | Kıyı yük taşımacılığı"),
        TEXT("Hava | Genişletilmiş sivil kargo kabini"),
        TEXT("Kara | Kapalı kasalı dağıtım aracı"),
        TEXT("Deniz | Sivil servis ve yolcu taşımacılığı")
    };
    if(Index>=6&&Index<=18)return TEXT("3D sergi modeli | CC BY 4.0");
    return Index>=0&&Index<6?Descriptions[Index]:TEXT("");
}

const TArray<int32>& AGDisplayHangar::Catalog(int32 Group)
{
    static const TArray<int32> Lists[]={{7,8,10},{12,13,14,15},{16,17,18},{0,3,1,4,2,5},{}};
    return Lists[Group>=0&&Group<4?Group:4];
}

UStaticMesh* AGDisplayHangar::ResolveMesh(int32 Index)
{
    static const TCHAR* Names[]={TEXT("Aero_A100"),TEXT("Terra_T60"),TEXT("Maris_M40"),TEXT("Aero_A200"),TEXT("Terra_T80"),TEXT("Maris_M70"),TEXT("F16"),TEXT("F4"),TEXT("Rafale"),TEXT("Mirage2000"),TEXT("Su27"),TEXT("Leopard2A4"),TEXT("Leopard2A6"),TEXT("ChallengerII"),TEXT("T72"),TEXT("BTR80"),TEXT("GeraldFord"),TEXT("Type23"),TEXT("Nimitz")};
    if(Index<0||Index>=UE_ARRAY_COUNT(Names)) return nullptr;
    const FString Path=FString::Printf(TEXT("/Game/%s/%s/SM_%s.SM_%s"),Index<6?TEXT("Vehicles"):TEXT("Exhibition"),Names[Index],Names[Index],Names[Index]);
    UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Mesh)return nullptr;
    const double Extent=Mesh->GetBounds().BoxExtent.GetMax();
    return FMath::IsFinite(Extent)&&Extent>=0.01?Mesh:nullptr;
}

namespace
{
    float ArenaMeshYaw(UStaticMesh* Mesh,int32 Index,bool Air,bool Sea)
    {
        const auto Bounds=Mesh->GetBounds();
        const bool AlongY=Bounds.BoxExtent.Y>Bounds.BoxExtent.X;
        const float Legacy=Air?180.f:(AlongY?-90.f:0.f);
        if(GCArenaAlignment::HasLegacy(Index))return Legacy;

        // Explicit model-space forward marker has priority over inference.
        if(const auto* Nose=Mesh->FindSocket(TEXT("GC_Nose")))
        {
            const FVector ToNose=Nose->RelativeLocation-Bounds.Origin;
            if(!ToNose.GetSafeNormal2D().IsNearlyZero())return -ToNose.Rotation().Yaw;
        }
        const float Axis=(AlongY?-90.f:0.f);
        const float Fallback=Air && !AlongY?Legacy:Axis;
        if(!Air && !Sea)return Axis;
#if !WITH_EDITOR
        if(!Mesh->bAllowCPUAccess)return Fallback;
#endif
        const auto* Data=Mesh->GetRenderData();
        if(!Data || !Data->LODResources.Num())return Fallback;
        const auto& Buffer=Data->LODResources[0].VertexBuffers.PositionVertexBuffer;
        const double Half=AlongY?Bounds.BoxExtent.Y:Bounds.BoxExtent.X;
        if(Half<=0. || !Buffer.GetNumVertices() || !Buffer.GetVertexData())return Fallback;
        GCVisualMotion::FProfile Profile;
        for(uint32 I=0;I<Buffer.GetNumVertices();++I)
        {
            const FVector P=FVector(Buffer.VertexPosition(I))-Bounds.Origin;
            Profile.Add((AlongY?P.Y:P.X)/Half,AlongY?P.X:P.Y,P.Z);
        }
        float Result=Fallback;
        if(!Profile.Resolve(AlongY,Air,Result))
            UE_LOG(LogTemp,Warning,TEXT("GC: ambiguous forward axis for %s, using %.1f degrees"),*Mesh->GetName(),Result);
        return Result;
    }
}

bool AGDisplayHangar::ApplyVisual(UStaticMeshComponent* Component,int32 Index,double HalfSize,double BaseZ)
{
    UStaticMesh* Mesh=ResolveMesh(Index);
    if(!Mesh||!Component)return false;
    const auto B=Mesh->GetBounds();
    const double Scale=HalfSize/B.BoxExtent.GetMax();
    Component->SetStaticMesh(Mesh);
    Component->SetRelativeScale3D(FVector(Scale));
    const float Yaw=ArenaMeshYaw(Mesh,Index,Catalog(0).Contains(Index),Catalog(2).Contains(Index));
    const FRotator Correction(0,Yaw+90.f*GCArenaAlignment::Steps(Index),0);
    Component->SetRelativeRotation(Correction);
    Component->SetRelativeLocation(Correction.RotateVector(-B.Origin*Scale)+FVector(0,0,BaseZ+B.BoxExtent.Z*Scale));
    Component->SetVisibility(true);
    return true;
}

bool AGDisplayHangar::TryImportedModel(int32 Index)
{
    UStaticMesh* Mesh=ResolveMesh(Index);
    if(!Mesh)return false;
    const auto Bounds=Mesh->GetBounds();
    const double Extent=Bounds.BoxExtent.GetMax();
    auto* C=NewObject<UStaticMeshComponent>(this);
    C->SetupAttachment(ModelRoot);
    C->SetStaticMesh(Mesh);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    const double Scale=300.0/Extent;
    const FVector Center=Bounds.Origin*Scale;
    C->SetRelativeScale3D(FVector(Scale));
    C->SetRelativeLocation(FVector(-Center.X,-Center.Y,-55-Center.Z+Bounds.BoxExtent.Z*Scale));
    C->SetForcedLodModel(FMath::Clamp(DetailLevel,0,Mesh->GetNumLODs()));
    C->RegisterComponent();
    Parts.Add(C);
    Capture->ShowOnlyComponent(C);
    return true;
}
void AGDisplayHangar::SetDetailLevel(int32 Level)
{
    DetailLevel=FMath::Clamp(Level,0,3);
    if(bImportedModel)
    {
        for(const auto& C:Parts)
            if(IsValid(C.Get())&&C->GetStaticMesh())
                C->SetForcedLodModel(FMath::Clamp(DetailLevel,0,C->GetStaticMesh()->GetNumLODs()));
    }
    UpdateCapture();
}

void AGDisplayHangar::SetPreviewVisible(bool Visible)
{
    bPreviewVisible=Visible;
    SetActorTickEnabled(bPreviewVisible&&bAutoRotate);
    if(Visible) UpdateCapture();
}
void AGDisplayHangar::SetAutoRotate(bool Enabled)
{
    bAutoRotate=Enabled;
    CaptureAccumulator=0.f;
    SetActorTickEnabled(bPreviewVisible&&bAutoRotate);
}
void AGDisplayHangar::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!bPreviewVisible||!bAutoRotate) return;
    CaptureAccumulator+=DeltaSeconds;
    if(CaptureAccumulator>=1.f/24.f)
    {
        const float Elapsed=CaptureAccumulator;
        CaptureAccumulator=0.f;
        RotateModel(Elapsed*22.f);
    }
}
void AGDisplayHangar::ResetCamera()
{
    SetAutoRotate(false);
    Distance=800.f;
    Elevation=0.35f;
    ModelYaw=25.f;
    ModelRoot->SetRelativeRotation(FRotator(0,ModelYaw,0));
    UpdateCapture();
}
void AGDisplayHangar::SetElevation(float Value)
{
    Elevation=FMath::Clamp(Value,0.08f,0.95f);
    UpdateCapture();
}
