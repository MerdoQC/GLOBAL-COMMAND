#pragma once
#include "CoreMinimal.h"
#include "GCivilStrategy.h"
#include "GCivilDiplomacy.h"

class FGCivilSave
{
public:
    static bool Save(const TMap<FString,FGCivilState>& States,const FGCivilDiplomacy& Diplomacy,const FString& Selected);
    static bool Load(TMap<FString,FGCivilState>& States,FGCivilDiplomacy& Diplomacy,FString& Selected);
};
