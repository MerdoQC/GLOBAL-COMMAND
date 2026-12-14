#pragma once
#include "CoreMinimal.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "Engine/World.h"

// Only explicitly marked anchors in the loaded level can replace a practice field.
namespace GCReadyScene
{
    inline FString Find(UWorld* World,int32 Mode,FVector& Center)
    {
        if(!World)return FString();
        const TCHAR* Modes[]={TEXT("Air"),TEXT("Sea"),TEXT("Ground")};
        if(Mode<0||Mode>=3)return FString();
        const TCHAR* Sites[]={TEXT("CitySample"),TEXT("ElectricDreams"),TEXT("Valley"),TEXT("Coastal")};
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
        return FString();
    }
}
