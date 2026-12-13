#pragma once
#include "CoreMinimal.h"
#include "GCivilStrategy.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Misc/LexFromString.h"

// Separate fictional island sandbox. Never mutates the normal campaign.
struct FGSandbox
{
    int64 Money=1000000, Resources=100000;
    int32 Day=1, Research=0, Facilities=1;
    bool bGod=true,bInstantBuild=false,bInstantProduction=false,bUnlockAll=false;
    FString Execute(const FString& Input)
    {
        TArray<FString> Args;Input.ParseIntoArrayWS(Args);
        if(Args.IsEmpty())return TEXT("Komut girin.");
        const FString Cmd=Args[0].ToUpper();
        if(Cmd==TEXT("HELP"))return TEXT("GODMODE | MONEY <miktar> | RESOURCES <miktar> | INSTANTBUILD | INSTANTPRODUCTION | MAXRESEARCH | UNLOCKALL | RESET");
        if(Cmd==TEXT("MONEY")||Cmd==TEXT("RESOURCES"))
        {
            int64 N=0;
            if(Args.Num()!=2||!LexTryParseString(N,*Args[1])||N<1||N>1000000000LL)return TEXT("Geçerli miktar: 1–1000000000");
            auto& V=Cmd==TEXT("MONEY")?Money:Resources;
            V=FMath::Min<int64>(1000000000000LL,V+N);
            return TEXT("Sandbox bakiyesi güncellendi.");
        }
        if(Args.Num()!=1)return TEXT("Bu komut parametre almaz.");
        if(Cmd==TEXT("GODMODE")){bGod=!bGod;return bGod?TEXT("God Mode açık"):TEXT("God Mode kapalı");}
        if(Cmd==TEXT("INSTANTBUILD")){bInstantBuild=!bInstantBuild;return bInstantBuild?TEXT("Anında inşaat açık"):TEXT("Anında inşaat kapalı");}
        if(Cmd==TEXT("INSTANTPRODUCTION")){bInstantProduction=!bInstantProduction;return bInstantProduction?TEXT("Hızlı üretim açık"):TEXT("Hızlı üretim kapalı");}
        if(Cmd==TEXT("MAXRESEARCH")){Research=100;return TEXT("Araştırma seviyesi 100");}
        if(Cmd==TEXT("UNLOCKALL")){bUnlockAll=true;return TEXT("Sandbox tesis sınırı açıldı.");}
        if(Cmd==TEXT("RESET")){*this=FGSandbox{};return TEXT("Aetheria sıfırlandı.");}
        return TEXT("Bilinmeyen komut. HELP yazın.");
    }
    bool Build()
    {
        if(Facilities+Pending>=(bUnlockAll?1000:100)||(!bGod&&(Money<20000||Resources<50)))return false;
        if(!bGod){Money-=20000;Resources-=50;}
        if(bGod||bInstantBuild)++Facilities;
        else if(Pending<10)++Pending;
        else {Money+=20000;Resources+=50;return false;}
        return true;
    }
    int32 Pending=0;
    void Advance()
    {
        if(Day>=1000000)return;
        ++Day;
        if(Pending>0){--Pending;++Facilities;}
        Money=FMath::Min<int64>(1000000000000LL,Money+Facilities*1000LL);
        Resources=FMath::Min<int64>(1000000000000LL,Resources+Facilities*(bInstantProduction?200LL:20LL));
    }
    static FString Path(){return FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("SaveGames/AetheriaSandbox.txt"));}
    bool Save() const
    {
        const FString File=Path();IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
        const bool Written=FFileHelper::SaveStringToFile(FString::Printf(TEXT("1 %lld %lld %d %d %d %d %d %d %d %d"),static_cast<long long>(Money),static_cast<long long>(Resources),Day,Research,Facilities,Pending,int32(bGod),int32(bInstantBuild),int32(bInstantProduction),int32(bUnlockAll)),*(File+TEXT(".tmp")));
        if(!Written)return false;
        if(IFileManager::Get().FileExists(*File)&&IFileManager::Get().Copy(*(File+TEXT(".bak")),*File)!=COPY_OK)return false;
        return IFileManager::Get().Move(*File,*(File+TEXT(".tmp")),true,true);
    }
    bool Load()
    {
        const int64 Size=IFileManager::Get().FileSize(*Path());
        if(Size<=0||Size>4096)return false;
        FString Raw;if(!FFileHelper::LoadFileToString(Raw,*Path()))return false;
        TArray<FString> A;Raw.ParseIntoArrayWS(A);if(A.Num()!=11||A[0]!=TEXT("1"))return false;
        FGSandbox S;int32 G=0,B=0,P=0,U=0;
        if(!LexTryParseString(S.Money,*A[1])||!LexTryParseString(S.Resources,*A[2])||!LexTryParseString(S.Day,*A[3])||!LexTryParseString(S.Research,*A[4])||!LexTryParseString(S.Facilities,*A[5])||!LexTryParseString(S.Pending,*A[6])||!LexTryParseString(G,*A[7])||!LexTryParseString(B,*A[8])||!LexTryParseString(P,*A[9])||!LexTryParseString(U,*A[10]))return false;
        if(S.Money<0||S.Money>1000000000000LL||S.Resources<0||S.Resources>1000000000000LL||S.Day<1||S.Day>1000000||S.Research<0||S.Research>100||S.Facilities<1||S.Facilities>1000||S.Pending<0||S.Pending>10||S.Facilities+S.Pending>(U?1000:100)||G<0||G>1||B<0||B>1||P<0||P>1||U<0||U>1)return false;
        S.bGod=G!=0;S.bInstantBuild=B!=0;S.bInstantProduction=P!=0;S.bUnlockAll=U!=0;*this=S;return true;
    }
};
