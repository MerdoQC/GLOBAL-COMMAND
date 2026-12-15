#pragma once
#include "CoreMinimal.h"
#include "Misc/ConfigCacheIni.h"

namespace GCArenaAlignment
{
    inline bool HasLegacy(int32 Id)
    {
        int32 Value=0;
        return GConfig && !GGameUserSettingsIni.IsEmpty() &&
            GConfig->GetInt(TEXT("GlobalCommand.Alignment"),*FString::FromInt(Id),Value,GGameUserSettingsIni)
            && Value>=0 && Value<4;
    }

    inline const TCHAR* Section(int32 Id)
    {
        return HasLegacy(Id)?TEXT("GlobalCommand.Alignment"):TEXT("GlobalCommand.AlignmentV2");
    }

    inline int32 Steps(int32 Id)
    {
        int32 Value=0;
        if(GConfig && !GGameUserSettingsIni.IsEmpty())
            GConfig->GetInt(Section(Id),*FString::FromInt(Id),Value,GGameUserSettingsIni);
        return Value>=0 && Value<4 ? Value : 0;
    }

    inline void Rotate(int32 Id)
    {
        if(!GConfig || GGameUserSettingsIni.IsEmpty())return;
        const int32 Next=(Steps(Id)+1)%4;
        GConfig->SetInt(Section(Id),*FString::FromInt(Id),Next,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
}
