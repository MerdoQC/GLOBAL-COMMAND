#pragma once
#include "CoreMinimal.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

// Authored anchors take precedence over the Desert_H automatic placement.
namespace GCReadyScene
{
    inline bool DesertOrigin(UWorld* World,int32 Mode,FVector& Center)
    {
        if(Mode!=0 && Mode!=2)return false;
        FString Map=World->GetMapName();
        Map.RemoveFromStart(World->StreamingLevelsPrefix);
        if(Map!=TEXT("Desert_H"))return false;
        FVector Mid=FVector::ZeroVector;
        double Largest=0;
        for(TActorIterator<AActor> It(World);It;++It)
        {
            if(!It->GetClass()->GetName().StartsWith(TEXT("Landscape")))continue;
            FVector Origin,Extent;
            It->GetActorBounds(false,Origin,Extent);
            const double Area=Extent.X*Extent.Y;
            if(Area>Largest){Mid=Origin;Largest=Area;}
        }
        double Best=-1;
        FVector Chosen=FVector::ZeroVector;
        for(int32 X=-2;X<=2;++X)for(int32 Y=-2;Y<=2;++Y)
        {
            const FVector P=Mid+FVector(X*5200,Y*5200,0);
            double Highest=-1.e12;
            FVector Floor=FVector::ZeroVector;
            double Grade=1.;
            for(int32 I=0;I<9;++I)
            {
                const FVector Q=P+FVector((I%3-1)*4500,(I/3-1)*4500,0);
                FHitResult Hit;
                if(!World->LineTraceSingleByChannel(Hit,Q+FVector(0,0,200000),Q-FVector(0,0,200000),ECC_Visibility))
                {Grade=-2.;break;}
                Highest=FMath::Max(Highest,double(Hit.ImpactPoint.Z));
                Grade=FMath::Min(Grade,double(Hit.ImpactNormal.Z));
                if(I==4)Floor=Hit.ImpactPoint;
            }
            if(Grade<.78||Grade<=Best)continue;
            Best=Grade;
            Chosen=Floor;
            Chosen.Z=Mode==0?Highest+3500.:Floor.Z+65.;
        }
        if(Best<0)return false;
        Center=Chosen;
        return true;
    }
    inline FString Find(UWorld* World,int32 Mode,FVector& Center)
    {
        if(!World)return FString();
        const TCHAR* Modes[]={TEXT("Air"),TEXT("Sea"),TEXT("Ground")};
        if(Mode<0||Mode>=3)return FString();
        const TCHAR* Sites[]={TEXT("Desert_H"),TEXT("CitySample"),TEXT("ElectricDreams"),TEXT("Valley"),TEXT("Coastal")};
        for(TActorIterator<ATargetPoint> It(World);It;++It)
        {
            for(const auto* Site:Sites)
            {
                const FString Tag=FString::Printf(TEXT("GC.%s.%s"),Site,Modes[Mode]);
                if(!It->ActorHasTag(FName(*Tag)))continue;
                Center=It->GetActorLocation();
                return Site;
            }
        }
        // A single authored sea-level marker also serves as the coastal flight origin.
        // An explicitly placed Air marker always wins in the loop above.
        if(Mode==0)
        {
            for(TActorIterator<ATargetPoint> It(World);It;++It)
            {
                if(!It->ActorHasTag(TEXT("GC.Coastal.Sea")))continue;
                const FVector Water=It->GetActorLocation();
                double Top=Water.Z;
                for(int32 X=-2;X<=2;++X)for(int32 Y=-2;Y<=2;++Y)
                {
                    const FVector P=Water+FVector(X*2250,Y*2250,0);
                    FHitResult Hit;
                    if(World->LineTraceSingleByChannel(Hit,P+FVector(0,0,200000),P,ECC_Visibility))
                        Top=FMath::Max(Top,double(Hit.ImpactPoint.Z));
                }
                Center=FVector(Water.X,Water.Y,Top+6000.);
                return TEXT("Coastal");
            }
        }
        if(DesertOrigin(World,Mode,Center))return TEXT("Desert_H");
        return FString();
    }
}
