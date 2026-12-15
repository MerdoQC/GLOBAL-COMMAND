#pragma once
#include "CoreMinimal.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Components/AudioComponent.h"

// Optional audio assets. Missing content never prevents arena play.
namespace GCArenaAudio
{
    inline void Cue(UObject* Context,const TCHAR* Name)
    {
        if(!IsValid(Context))return;
        const FString Path=FString::Printf(TEXT("/Game/Audio/Arena/%s.%s"),Name,Name);
        if(auto* Sound=LoadObject<USoundBase>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet))
            UGameplayStatics::PlaySound2D(Context,Sound,0.65f);
    }
    inline bool InitLoop(UAudioComponent* Component,const TCHAR* Name)
    {
        if(!Component)return false;
        const FString Path=FString::Printf(TEXT("/Game/Audio/Arena/%s.%s"),Name,Name);
        if(auto* Sound=LoadObject<USoundBase>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet))
        {Component->SetSound(Sound);return true;}
        return false;
    }
    inline void UpdateLoop(UAudioComponent* Component,float Intensity,bool bEnabled)
    {
        if(!Component)return;
        if(!bEnabled||Intensity<0.03f){if(Component->IsPlaying())Component->Stop();return;}
        Component->SetVolumeMultiplier(FMath::Lerp(0.10f,0.45f,Intensity));
        Component->SetPitchMultiplier(FMath::Lerp(0.8f,1.35f,Intensity));
        if(!Component->IsPlaying())Component->Play();
    }
}
