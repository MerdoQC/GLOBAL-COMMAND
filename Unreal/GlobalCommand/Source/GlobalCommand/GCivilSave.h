#pragma once
#include "CoreMinimal.h"
#include "GCivilStrategy.h"
#include "GCivilDiplomacy.h"

class FGCivilSave
{
public:
    // Explicit paths allow isolated automation tests without touching player saves.
    static bool SaveTo(const FString& Path,const TMap<FString,FGCivilState>& States,const FGCivilDiplomacy& Diplomacy,const FString& Selected);
    static bool LoadFrom(const FString& Path,TMap<FString,FGCivilState>& States,FGCivilDiplomacy& Diplomacy,FString& Selected);
    static bool Save(const TMap<FString,FGCivilState>& States,const FGCivilDiplomacy& Diplomacy,const FString& Selected);
    static bool Load(TMap<FString,FGCivilState>& States,FGCivilDiplomacy& Diplomacy,FString& Selected);
};
