#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GDisplayHangar.generated.h"

class UStaticMeshComponent;
class USceneComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UStaticMesh;
class UMaterialInterface;

// Standalone showroom for fictional civilian transport prototypes.
UCLASS()
class GLOBALCOMMAND_API AGDisplayHangar : public AActor
{
    GENERATED_BODY()
public:
    AGDisplayHangar();
    static const TArray<int32>& Catalog(int32 Group);
    static UStaticMesh* ResolveMesh(int32 Index);
    static bool ApplyVisual(UStaticMeshComponent* Component,int32 Index,double HalfSize,double BaseZ);
    void SelectModel(int32 Index);
    bool IsImportedModel() const { return bImportedModel; }
    void SetDetailLevel(int32 Level);
    int32 CurrentModel() const { return SelectedModel; }
    static const TCHAR* ModelName(int32 Index);
    static const TCHAR* ModelDescription(int32 Index);
    void RotateModel(float Degrees);
    void Orbit(float YawDelta,float ElevationDelta);
    void ResetCamera();
    void SetAutoRotate(bool Enabled);
    bool IsAutoRotate() const { return bAutoRotate; }
    void SetPreviewVisible(bool Visible);
    float ZoomValue() const { return (1700.f-Distance)/1050.f; }
    void SetElevation(float Value);
    void SetZoom(float Distance);
    UTextureRenderTarget2D* Target() const { return RenderTarget; }
protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
private:
    UPROPERTY() TObjectPtr<USceneComponent> SceneRoot;
    UPROPERTY() TObjectPtr<USceneComponent> ModelRoot;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Capture;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> RenderTarget;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Architecture;
    UPROPERTY() TObjectPtr<UMaterialInterface> BaseMaterial;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Sphere;
    UPROPERTY() TObjectPtr<UStaticMesh> Cylinder;
    void Part(UStaticMesh* Mesh,FVector Location,FVector Scale,FRotator Rotation=FRotator::ZeroRotator);
    void BuildArchitecture();
    void ArchitecturePart(FVector Location,FVector Scale,FLinearColor Color);
    void ApplyColor(UStaticMeshComponent* Component,FLinearColor Color);
    void UpdateCapture();
    bool TryImportedModel(int32 Index);
    bool bImportedModel=false;
    int32 DetailLevel=1;
    int32 SelectedModel=0;
    float Distance=800;
    float ModelYaw=25;
    float Elevation=0.35f;
    bool bAutoRotate=false;
    bool bPreviewVisible=false;
    float CaptureAccumulator=0.f;
};
