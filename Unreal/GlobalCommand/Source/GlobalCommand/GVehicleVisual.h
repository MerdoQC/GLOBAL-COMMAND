#pragma once
#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

// Shared rendering utility only; arena movement and missions remain independent.
namespace GCVisual
{
    inline bool Load(UStaticMeshComponent* Component,const TCHAR* Name,double HalfLength,double BottomZ)
    {
        if(!Component)return false;
        const FString Path=FString::Printf(TEXT("/Game/Vehicles/%s/SM_%s.SM_%s"),Name,Name,Name);
        UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
        if(!Mesh)
        {
            // Report once per asset: a silent miss leaves the placeholder sphere/cube as the vehicle.
            static TSet<FString> Reported;
            if(!Reported.Contains(Path))
            {
                Reported.Add(Path);
                UE_LOG(LogTemp,Warning,TEXT("GC: vehicle mesh %s not found, using procedural placeholder. Check Content/Vehicles."),*Path);
            }
            Component->SetStaticMesh(nullptr);Component->SetVisibility(false);return false;
        }
        const FBoxSphereBounds B=Mesh->GetBounds();
        const double Extent=B.BoxExtent.GetMax();
        if(!FMath::IsFinite(Extent)||Extent<0.01){Component->SetStaticMesh(nullptr);Component->SetVisibility(false);return false;}
        const double Scale=HalfLength/Extent;
        const FVector O=B.Origin*Scale;
        Component->SetStaticMesh(Mesh);
        Component->SetRelativeScale3D(FVector(Scale));
        Component->SetRelativeLocation(FVector(-O.X,-O.Y,BottomZ-O.Z+B.BoxExtent.Z*Scale));
        Component->SetForcedLodModel(0);
        Component->SetVisibility(true);
        return true;
    }
}
