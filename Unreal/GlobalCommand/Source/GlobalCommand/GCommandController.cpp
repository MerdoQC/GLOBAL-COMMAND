#include "GCommandController.h"
#include "Misc/CommandLine.h"
#include "GBattle.h"
#include "GCombat.h"
#include "GAirCombat.h"
#include "Misc/Parse.h"
#include "GArenaLandscape.h"
#include "GReadyScene.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/Level.h"
#include "Misc/PackageName.h"
#include "SGAetheriaMap.h"
#include "GArcadeFlight.h"
#include "GArcadeSea.h"
#include "GArcadeGround.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GDisplayHangar.h"
#include "Engine/World.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SSlider.h"
#include "GCivilSave.h"
#include "GCivilAI.h"
#include "SGWorldGlobe.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SBoxPanel.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateColorBrush.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/IInputProcessor.h"
#include "InputCoreTypes.h"
#include "Input/Events.h"

namespace
{
// An opaque solid brush rather than the default translucent Slate border texture.
const FSlateColorBrush CommandSolidBrush(FLinearColor::White);
class SGHangarOrbit final : public SImage
{
public:
    SLATE_BEGIN_ARGS(SGHangarOrbit) : _Image(nullptr) {}
        SLATE_ARGUMENT(const FSlateBrush*, Image)
        SLATE_ARGUMENT(AGDisplayHangar*, Hangar)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Target=Args._Hangar;
        SImage::Construct(SImage::FArguments().Image(Args._Image));
    }
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& E) override
    {
        if(E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
        if(Target.IsValid())Target->SetAutoRotate(false);
        return FReply::Handled().CaptureMouse(AsShared());
    }
    virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& E) override
    {
        return E.GetEffectingButton()==EKeys::LeftMouseButton&&HasMouseCapture()?FReply::Handled().ReleaseMouseCapture():FReply::Unhandled();
    }
    virtual FReply OnMouseMove(const FGeometry&,const FPointerEvent& E) override
    {
        if(!HasMouseCapture()||!Target.IsValid())return FReply::Unhandled();
        const FVector2D D=E.GetCursorDelta();
        Target->Orbit(float(D.X)*0.45f,float(D.Y)*0.003f);
        return FReply::Handled();
    }
    virtual FReply OnMouseWheel(const FGeometry&,const FPointerEvent& E) override
    {
        if(!Target.IsValid())return FReply::Unhandled();
        Target->SetZoom(FMath::Lerp(1700.f,650.f,FMath::Clamp(Target->ZoomValue()+E.GetWheelDelta()*0.08f,0.f,1.f)));
        return FReply::Handled();
    }
private:
    TWeakObjectPtr<AGDisplayHangar> Target;
};
class FGSandboxShortcut final : public IInputProcessor
{
public:
    TFunction<bool()> Open;
    virtual void Tick(const float DeltaTime,FSlateApplication& App,TSharedRef<ICursor> Cursor) override {}
    virtual bool HandleKeyDownEvent(FSlateApplication& App,const FKeyEvent& Event) override
    { return Event.GetKey()==EKeys::F10&&!Event.IsRepeat()&&Open&&Open(); }
};
}
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Notifications/SProgressBar.h"

void AGCommandController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController() || !GEngine || !GEngine->GameViewport) return;
    Campaign = FGCivilStrategy::CreateCampaign();
    for (const auto& Entity : FGCivilStrategy::PlayableEntities())
        TradePartners.Add(MakeShared<FString>(Entity.Code + TEXT(" | ") + Entity.Name));
    TradePartners.Sort([](const TSharedPtr<FString>& A,const TSharedPtr<FString>& B){return *A<*B;});
    for (const TCHAR* Product : {TEXT("Gıda"),TEXT("Hammadde"),TEXT("Tüketim ürünleri")})
        TradeProducts.Add(MakeShared<FString>(Product));
    for (const TCHAR* Region : {TEXT("Tümü"),TEXT("Afrika"),TEXT("Asya"),TEXT("Avrupa"),TEXT("Kuzey Amerika"),TEXT("Güney Amerika"),TEXT("Okyanusya")})
        RegionOptions.Add(MakeShared<FString>(Region));
    WorldGlobe = SNew(SGWorldGlobe).OnCountryPicked_Lambda([this](const FString& Code)
    {
        const FString EntityCode=FGCivilStrategy::ResolveEntity(Code);
        if (Campaign.Contains(EntityCode))
        {
            PickCountry(EntityCode);
        }
        else Notice=TEXT("Bu harita bölgesi yönetim kataloğunda yok.");
    });
    SAssignNew(CommandWidget, SBorder)
        .BorderImage(&CommandSolidBrush)
        .BorderBackgroundColor(FLinearColor(0.025f,0.045f,0.075f,1))
        .Padding(0)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBorder).BorderImage(&CommandSolidBrush).Padding(FMargin(18,12))
                .BorderBackgroundColor(FLinearColor(0.012f,0.025f,0.045f,1))
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [ SNew(STextBlock).Text(FText::FromString(TEXT("GLOBAL COMMAND"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",26)) ]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(28,0).VAlign(VAlign_Center)
                    [ SNew(STextBlock).Text_Lambda([this]()
                        {
                            if(bSandboxView)return FText::FromString(FString::Printf(TEXT("AET | Gün %d | Hazine %lld"),Sandbox.Day,static_cast<long long>(Sandbox.Money)));
                            const auto* State = Campaign.Find(SelectedCode);
                            return State ? FText::FromString(FString::Printf(TEXT("Gün %d     |     Hazine: %lld     |     Gelir: +%lld / gün"), State->Day, static_cast<long long>(State->Treasury), static_cast<long long>(FGCivilStrategy::DailyIncome(*State)))) : FText::GetEmpty();
                        }) ]
                    + SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
                    [ SNew(SButton).Text(FText::FromString(TEXT("Performans"))).OnClicked_Lambda([this]()
                        {
                            if(auto* Settings=GEngine?GEngine->GetGameUserSettings():nullptr)
                            {
                                Settings->SetOverallScalabilityLevel(0);
                                Settings->SetResolutionScaleValueEx(65.f);
                                Settings->SetFrameRateLimit(60.f);
                                Settings->ApplySettings(false);
                                Settings->SaveSettings();
                                Notice=TEXT("Performans profili uygulandı: %65 render, 60 FPS sınırı.");
                            }
                            return FReply::Handled();
                        }) ]
                    + SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
                    [ SNew(SButton).Text(FText::FromString(TEXT("Dengeli"))).OnClicked_Lambda([this]()
                        {
                            if(auto* Settings=GEngine?GEngine->GetGameUserSettings():nullptr)
                            {
                                Settings->SetOverallScalabilityLevel(1);
                                Settings->SetShadowQuality(0);
                                Settings->SetGlobalIlluminationQuality(0);
                                Settings->SetReflectionQuality(0);
                                Settings->SetResolutionScaleValueEx(75.f);
                                Settings->SetFrameRateLimit(60.f);
                                Settings->ApplySettings(false);
                                Settings->SaveSettings();
                                Notice=TEXT("Dengeli profil uygulandı: %75 render, 60 FPS sınırı.");
                            }
                            return FReply::Handled();
                        }) ]
                    + SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
                    [ SNew(SButton).Text(FText::FromString(TEXT("Ultra"))).OnClicked_Lambda([this](){
                        if(auto* Settings=GEngine?GEngine->GetGameUserSettings():nullptr)
                        {Settings->SetOverallScalabilityLevel(3);Settings->SetResolutionScaleValueEx(100.f);Settings->SetFrameRateLimit(0.f);Settings->ApplySettings(false);Settings->SaveSettings();Notice=TEXT("Ultra kalite profili uygulandı.");}
                        return FReply::Handled();}) ]
                    + SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
                    [ SNew(SButton).Text(FText::FromString(TEXT("Kaydet"))).OnClicked(FOnClicked::CreateUObject(this,&AGCommandController::SaveCampaign)) ]
                    + SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
                    [ SNew(SButton).Text(FText::FromString(TEXT("Yükle"))).OnClicked(FOnClicked::CreateUObject(this,&AGCommandController::LoadCampaign)) ]
                    + SHorizontalBox::Slot().AutoWidth()
                    [ SNew(SButton).ButtonColorAndOpacity(FLinearColor(.12f,.52f,.63f,1)).ContentPadding(FMargin(15,8)).Text(FText::FromString(TEXT("Sonraki gün  >"))).OnClicked(FOnClicked::CreateUObject(this,&AGCommandController::AdvanceDay)) ]
                ]
            ]
            + SVerticalBox::Slot().FillHeight(1)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SBox).WidthOverride(232)
                    [
                        SNew(SBorder).BorderImage(&CommandSolidBrush).Padding(14).BorderBackgroundColor(FLinearColor(0.035f,0.065f,0.105f,1))
                        [
                            SNew(SVerticalBox)
                            + SVerticalBox::Slot().AutoHeight().Padding(0,8,0,12)
                            [ SNew(STextBlock).Text(FText::FromString(TEXT("YÖNETİM"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",18)) ]
                            + SVerticalBox::Slot().AutoHeight().Padding(0,12,0,8)
                            [ SNew(SButton).HAlign(HAlign_Left).ContentPadding(FMargin(12,10))
                                .ButtonColorAndOpacity(FLinearColor(0.12f,0.36f,0.48f,1))
                                .Text_Lambda([this](){return FText::FromString(bCountryPanelOpen?TEXT("Ülkeler  −"):TEXT("Ülkeler  +"));})
                                .OnClicked_Lambda([this](){bCountryPanelOpen=!bCountryPanelOpen;return FReply::Handled();}) ]
                            + SVerticalBox::Slot().FillHeight(1)
                            [ SNew(SVerticalBox).Visibility_Lambda([this](){return bCountryPanelOpen?EVisibility::Visible:EVisibility::Collapsed;})
                            + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)
                            [
                                SNew(SComboBox<TSharedPtr<FString>>)
                                .OptionsSource(&RegionOptions)
                                .OnGenerateWidget_Lambda([](TSharedPtr<FString> Item)
                                { return SNew(STextBlock).Text(FText::FromString(Item.IsValid()?*Item:FString())); })
                                .OnSelectionChanged_Lambda([this](TSharedPtr<FString> Item,ESelectInfo::Type)
                                { if(Item.IsValid()) { RegionFilter = *Item; RefreshCountryList(); } })
                                [ SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(RegionFilter.IsEmpty()?TEXT("1. Bölge seçin"):RegionFilter); }) ]
                            ]
                            + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)
                            [
                                SNew(SSearchBox).HintText(FText::FromString(TEXT("Ülke veya kod ara")))
                                .OnTextChanged_Lambda([this](const FText& Value)
                                { CountryQuery = Value.ToString().TrimStartAndEnd(); RefreshCountryList(); })
                            ]
                            + SVerticalBox::Slot().FillHeight(1)
                            [ SNew(SScrollBox) + SScrollBox::Slot() [ SAssignNew(CountryList,SVerticalBox) ] ]
                            ]
                            + SVerticalBox::Slot().AutoHeight()
                            [ SNew(SButton).HAlign(HAlign_Left).ContentPadding(FMargin(12,5)).ButtonColorAndOpacity(FLinearColor(0.16f,0.28f,0.40f,1)).Text(FText::FromString(TEXT("Genel bakış"))).OnClicked_Lambda([this](){ bArenaView=false; bNewsView=false; bSandboxView=false; bWorldView=false; bEconomyView=false; bTradeView=false; bDiplomacyView=false; bHangarView=false; Refresh(); return FReply::Handled(); }) ]
                            + SVerticalBox::Slot().AutoHeight().Padding(0,4)
                            [ SNew(SButton).HAlign(HAlign_Left).ContentPadding(FMargin(12,5)).ButtonColorAndOpacity(FLinearColor(0.16f,0.28f,0.40f,1)).Text(FText::FromString(TEXT("Dünya görünümü"))).OnClicked_Lambda([this](){ bArenaView=false; bNewsView=false; bSandboxView=false; bWorldView=true; bEconomyView=false; bTradeView=false; bDiplomacyView=false; bHangarView=false; Refresh(); return FReply::Handled(); }) ]
                            + SVerticalBox::Slot().AutoHeight().Padding(0,4)
                            [ SNew(SButton).HAlign(HAlign_Left).ContentPadding(FMargin(12,5)).ButtonColorAndOpacity(FLinearColor(0.16f,0.28f,0.40f,1)).Text(FText::FromString(TEXT("Ekonomi ve üretim"))).OnClicked_Lambda([this](){ bArenaView=false; bNewsView=false; bSandboxView=false; bEconomyView=true; bWorldView=false; bTradeView=false; bDiplomacyView=false; bHangarView=false; Refresh(); return FReply::Handled(); }) ]
                            + SVerticalBox::Slot().AutoHeight().Padding(0,4)
                            [ SNew(SButton).HAlign(HAlign_Left).ContentPadding(FMargin(12,5)).ButtonColorAndOpacity(FLinearColor(0.16f,0.28f,0.40f,1)).Text(FText::FromString(TEXT("Ticaret"))).OnClicked_Lambda([this](){ bArenaView=false; bNewsView=false; bSandboxView=false; bTradeView=true; bWorldView=false; bEconomyView=false; bDiplomacyView=false; bHangarView=false; Refresh(); return FReply::Handled(); }) ]
                            + SVerticalBox::Slot().AutoHeight().Padding(0,4)
                            [ SNew(SButton).HAlign(HAlign_Left).ContentPadding(FMargin(12,5)).ButtonColorAndOpacity(FLinearColor(0.16f,0.28f,0.40f,1)).Text(FText::FromString(TEXT("Diplomasi"))).OnClicked_Lambda([this](){ bArenaView=false; bNewsView=false; bSandboxView=false; bDiplomacyView=true; bTradeView=false; bWorldView=false; bEconomyView=false; bHangarView=false; Refresh(); return FReply::Handled(); }) ]
                            + SVerticalBox::Slot().AutoHeight().Padding(0,4)
                            [ SNew(SButton).HAlign(HAlign_Left).ContentPadding(FMargin(12,5)).Text_Lambda([this](){return FText::FromString(FString::Printf(TEXT("News | Talepler: %d"),AidRequests.Num()));}).OnClicked_Lambda([this](){bArenaView=false;bSandboxView=false;bNewsView=true;bHangarView=false;bWorldView=false;bEconomyView=false;bTradeView=false;bDiplomacyView=false;Refresh();return FReply::Handled();}) ]
                            + SVerticalBox::Slot().AutoHeight().Padding(0,4)
                            [ SNew(SButton).HAlign(HAlign_Left).ContentPadding(FMargin(12,5)).ButtonColorAndOpacity(FLinearColor(0.16f,0.28f,0.40f,1)).Text(FText::FromString(TEXT("3D Hangar"))).OnClicked_Lambda([this](){ bArenaView=false; bNewsView=false; bSandboxView=false; bHangarView=true; bWorldView=false; bEconomyView=false; bTradeView=false; bDiplomacyView=false; Refresh(); return FReply::Handled(); }) ]
                            + SVerticalBox::Slot().AutoHeight().Padding(0,4)
                            [ SNew(SButton).HAlign(HAlign_Left).ContentPadding(FMargin(12,5)).ButtonColorAndOpacity(FLinearColor(.12f,.36f,.48f,1)).Text(FText::FromString(TEXT("ARENA | 4v4"))).OnClicked_Lambda([this](){bSandboxView=false;bNewsView=false;bWorldView=false;bEconomyView=false;bTradeView=false;bDiplomacyView=false;bHangarView=false;bArenaView=true;bArenaVehicleSelection=false;Refresh();return FReply::Handled();}) ]
                            + SVerticalBox::Slot().AutoHeight()
                            [ SNew(SButton).HAlign(HAlign_Left).ContentPadding(FMargin(12,5)).ButtonColorAndOpacity(FLinearColor(0.16f,0.28f,0.40f,1)).Text(FText::FromString(TEXT("Aetheria | Sandbox"))).OnClicked_Lambda([this](){if(Campaign.Contains(SelectedCode)){bSandboxView=true;Refresh();}return FReply::Handled();}) ]
                            + SVerticalBox::Slot().AutoHeight().Padding(0,10)
                            [ SNew(SBorder).BorderImage(&CommandSolidBrush).BorderBackgroundColor(FLinearColor(0.10f,0.18f,0.25f,1)).Padding(12)
                                [ SNew(STextBlock).AutoWrapText(true).Font(FCoreStyle::GetDefaultFontStyle("Regular",14)).Text_Lambda([this](){
                                    for(const auto& C:FGCivilStrategy::PlayableEntities())if(C.Code==SelectedCode)return FText::FromString(C.Name+TEXT("\n")+C.Capital+TEXT(" | ")+C.Region);
                                    return FText::GetEmpty();}) ] ]
                            + SVerticalBox::Slot().AutoHeight()
                            [ SNew(STextBlock).Text(FText::FromString(TEXT("GLOBAL COMMAND | STRATEGY"))).ColorAndOpacity(FSlateColor(FLinearColor::Gray)) ]
                        ]
                    ]
                ]
                + SHorizontalBox::Slot().FillWidth(1)
                [
                    SNew(SScrollBox)
                    + SScrollBox::Slot().Padding(24)
                    [ SAssignNew(Details,SVerticalBox) ]
                ]
            ]
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBorder).BorderImage(&CommandSolidBrush).BorderBackgroundColor(FLinearColor(0.012f,0.025f,0.045f,1)).Padding(FMargin(18,8))
                [ SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(Notice.IsEmpty()?TEXT("Hazır. Ekonomik değerler oyun senaryosuna aittir."):Notice); }) ]
            ]
        ];
    GEngine->GameViewport->AddViewportWidgetContent(CommandWidget.ToSharedRef(), 20);
    bShowMouseCursor = true;
    FInputModeUIOnly InputMode;
    InputMode.SetWidgetToFocus(CommandWidget);
    SetInputMode(InputMode);
    RefreshCountryList();
    Refresh();
    if(FSlateApplication::IsInitialized())
    {
        auto Shortcut=MakeShared<FGSandboxShortcut>();
        Shortcut->Open=[this](){return OpenSandboxConsole();};
        SandboxInput=Shortcut;
        FSlateApplication::Get().RegisterInputPreProcessor(SandboxInput);
    }
    // Unattended diagnostics (Tools/Run-Diagnostics.ps1):
    //   -GCAutoArena=Air|Ground|Sea   enters that arena a few seconds after start-up
    //   -GCAutoVehicle=<catalog id>   picks the vehicle (17 = Type23, 18 = Nimitz, 14 = T72 ...)
    //   -GCAutoTests                  toggles render features one by one and logs the fps of each
    // Does nothing unless -GCAutoArena is on the command line.
    // -GCAutoCombat opens the tank combat arena (first / third person) straight away.
    if(FParse::Param(FCommandLine::Get(),TEXT("GCAutoCombat"))&&GetWorld())
    {
        FTimerHandle CombatHandle;
        GetWorld()->GetTimerManager().SetTimer(CombatHandle,FTimerDelegate::CreateWeakLambda(this,[this]()
        {
            if(GEngine&&GEngine->GameViewport&&CommandWidget.IsValid())GEngine->GameViewport->RemoveViewportWidgetContent(CommandWidget.ToSharedRef());
            if(auto* Arena=GetWorld()->SpawnActor<AGCombatArena>(FVector::ZeroVector,FRotator::ZeroRotator))SetViewTargetWithBlend(Arena,0.f);
            SetInputMode(FInputModeGameOnly());
            bShowMouseCursor=false;
            UE_LOG(LogTemp,Display,TEXT("GC: combat arena opened"));
        }),3.f,false);
        for(float At:{10.f,40.f})
        {
            FTimerHandle ShotHandle;
            GetWorld()->GetTimerManager().SetTimer(ShotHandle,FTimerDelegate::CreateWeakLambda(this,[this]()
            {
                ConsoleCommand(TEXT("HighResShot 1280x720"),false);
            }),At,false);
        }
    }
    // -GCAutoAir opens the air combat arena (cockpit / chase camera) straight away.
    if(FParse::Param(FCommandLine::Get(),TEXT("GCAutoAir"))&&GetWorld())
    {
        FTimerHandle AirHandle;
        GetWorld()->GetTimerManager().SetTimer(AirHandle,FTimerDelegate::CreateWeakLambda(this,[this]()
        {
            if(GEngine&&GEngine->GameViewport&&CommandWidget.IsValid())GEngine->GameViewport->RemoveViewportWidgetContent(CommandWidget.ToSharedRef());
            if(auto* Arena=GetWorld()->SpawnActor<AGAirCombat>(FVector::ZeroVector,FRotator::ZeroRotator))SetViewTargetWithBlend(Arena,0.f);
            SetInputMode(FInputModeGameOnly());
            bShowMouseCursor=false;
            UE_LOG(LogTemp,Display,TEXT("GC: air arena opened"));
        }),3.f,false);
        for(float At:{10.f,30.f})
        {
            FTimerHandle ShotHandle;
            GetWorld()->GetTimerManager().SetTimer(ShotHandle,FTimerDelegate::CreateWeakLambda(this,[this]()
            {
                ConsoleCommand(TEXT("HighResShot 1280x720"),false);
            }),At,false);
        }
    }
    // -GCAutoBattle opens the tactical battle (tanks / helicopters / ships) straight away.
    if(FParse::Param(FCommandLine::Get(),TEXT("GCAutoBattle"))&&GetWorld())
    {
        FTimerHandle BattleHandle;
        GetWorld()->GetTimerManager().SetTimer(BattleHandle,FTimerDelegate::CreateWeakLambda(this,[this]()
        {
            if(GEngine&&GEngine->GameViewport&&CommandWidget.IsValid())GEngine->GameViewport->RemoveViewportWidgetContent(CommandWidget.ToSharedRef());
            if(auto* Battle=GetWorld()->SpawnActor<AGBattle>(FVector::ZeroVector,FRotator::ZeroRotator))SetViewTargetWithBlend(Battle,0.f);
            SetInputMode(FInputModeGameOnly());
            bShowMouseCursor=false;
            UE_LOG(LogTemp,Display,TEXT("GC: battle opened"));
        }),3.f,false);
        for(float At:{8.f,30.f,60.f})
        {
            FTimerHandle ShotHandle;
            GetWorld()->GetTimerManager().SetTimer(ShotHandle,FTimerDelegate::CreateWeakLambda(this,[this]()
            {
                ConsoleCommand(TEXT("HighResShot 1280x720"),false);
            }),At,false);
        }
    }
    FString AutoArena;
    if(FParse::Value(FCommandLine::Get(),TEXT("GCAutoArena="),AutoArena)&&GetWorld())
    {
        int32 AutoVehicle=INDEX_NONE;
        FParse::Value(FCommandLine::Get(),TEXT("GCAutoVehicle="),AutoVehicle);
        const bool bAutoTests=FParse::Param(FCommandLine::Get(),TEXT("GCAutoTests"));
        FTimerHandle AutoHandle;
        GetWorld()->GetTimerManager().SetTimer(AutoHandle,FTimerDelegate::CreateWeakLambda(this,[this,AutoArena,AutoVehicle,bAutoTests]()
        {
            EGMatchMode Mode=EGMatchMode::Air;
            if(AutoArena.Equals(TEXT("Ground"),ESearchCase::IgnoreCase))Mode=EGMatchMode::Ground;
            else if(AutoArena.Equals(TEXT("Sea"),ESearchCase::IgnoreCase))Mode=EGMatchMode::Sea;
            if(SelectedCode.IsEmpty())
            {
                for(const auto& Pair:Campaign){SelectedCode=Pair.Key;break;}
                if(Campaign.Contains(TEXT("TR")))SelectedCode=TEXT("TR");
            }
            UE_LOG(LogTemp,Display,TEXT("GC: auto arena %s as %s"),*AutoArena,*SelectedCode);
            OpenArenaVehicleSelection(Mode);
            if(AutoVehicle!=INDEX_NONE)
            {
                if(AvailableModels.Contains(AutoVehicle))PendingArenaVehicle=AutoVehicle;
                else UE_LOG(LogTemp,Warning,TEXT("GC: vehicle %d not available in this arena"),AutoVehicle);
            }
            UE_LOG(LogTemp,Display,TEXT("GC: vehicle id %d"),PendingArenaVehicle);
            LaunchArena(Mode);
            ConsoleCommand(TEXT("HighResShot 1280x720"),false);
            if(!bAutoTests)return;
            struct FStep{const TCHAR* Name;const TCHAR* On;const TCHAR* Off;};
            static const FStep Steps[]={
                {TEXT("baseline"),TEXT(""),TEXT("")},
                {TEXT("screenpercent25"),TEXT("r.ScreenPercentage 25"),TEXT("r.ScreenPercentage 75")},
                {TEXT("landscape"),TEXT("show Landscape"),TEXT("show Landscape")},
                {TEXT("translucency"),TEXT("show Translucency"),TEXT("show Translucency")},
                {TEXT("staticmeshes"),TEXT("show StaticMeshes"),TEXT("show StaticMeshes")},
                {TEXT("dynamicshadows"),TEXT("show DynamicShadows"),TEXT("show DynamicShadows")},
                {TEXT("lighting"),TEXT("show Lighting"),TEXT("show Lighting")},
                {TEXT("atmosphere"),TEXT("show Atmosphere"),TEXT("show Atmosphere")},
                {TEXT("postprocess"),TEXT("show PostProcessing"),TEXT("show PostProcessing")},
                {TEXT("fog"),TEXT("show Fog"),TEXT("show Fog")},
                {TEXT("nanite_off"),TEXT("r.Nanite 0"),TEXT("r.Nanite 1")},
                {TEXT("vt_off"),TEXT("r.VT.Enable 0"),TEXT("r.VT.Enable 1")},
            };
            for(int32 I=0;I<UE_ARRAY_COUNT(Steps);++I)
            {
                const float T0=15.f+I*9.f;
                FTimerHandle H1,H2;
                TSharedRef<uint64> Start=MakeShared<uint64>(0);
                GetWorld()->GetTimerManager().SetTimer(H1,FTimerDelegate::CreateWeakLambda(this,[this,I,Start]()
                {
                    if(Steps[I].On[0])ConsoleCommand(Steps[I].On,false);
                    *Start=GFrameCounter;
                }),T0,false);
                GetWorld()->GetTimerManager().SetTimer(H2,FTimerDelegate::CreateWeakLambda(this,[this,I,Start]()
                {
                    UE_LOG(LogTemp,Display,TEXT("GC: TEST %s fps=%.1f"),Steps[I].Name,(GFrameCounter-*Start)/6.0);
                    if(Steps[I].Off[0])ConsoleCommand(Steps[I].Off,false);
                }),T0+6.f,false);
            }
        }),4.f,false);
    }
}

void AGCommandController::RefreshCountryList()
{
    if (!CountryList.IsValid()) return;
    CountryList->ClearChildren();
    if(RegionFilter.IsEmpty()){CountryList->AddSlot().AutoHeight().Padding(4,8)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("Önce bölge seçin.")))];return;}
    TArray<const FGCivilCountry*> Matches;
    for (const auto& Country : FGCivilStrategy::PlayableEntities())
    {
        if (!RegionFilter.IsEmpty() && RegionFilter!=TEXT("Tümü") && !Country.Region.Contains(RegionFilter)) continue;
        if (!CountryQuery.IsEmpty() && !Country.Name.Contains(CountryQuery) && !Country.Code.Contains(CountryQuery) && !Country.Capital.Contains(CountryQuery))
        {
            bool bMemberMatch=false;
            for (const auto& Member : FGCivilStrategy::Countries())
                if (FGCivilStrategy::ResolveEntity(Member.Code)==Country.Code &&
                    (Member.Name.Contains(CountryQuery)||Member.Code.Contains(CountryQuery)||Member.Capital.Contains(CountryQuery)))
                { bMemberMatch=true; break; }
            if (!bMemberMatch) continue;
        }
        Matches.Add(&Country);
    }
    Matches.Sort([](const FGCivilCountry& A,const FGCivilCountry& B){ return A.Name < B.Name; });
    CountryList->AddSlot().AutoHeight().Padding(2,6)[SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d yönetim birimi"),Matches.Num())))];
    for (const auto* Country : Matches)
    {
        const FString Code = Country->Code;
        CountryList->AddSlot().AutoHeight().Padding(0,1)
        [ SNew(SButton).HAlign(HAlign_Left).ContentPadding(FMargin(8,6)).Text(FText::FromString(Country->Name))
            .ToolTipText(FText::FromString(Code + TEXT(" | ") + Country->Capital))
            .ButtonColorAndOpacity_Lambda([this,Code](){ return SelectedCode==Code ? FLinearColor(0.48f,0.57f,0.36f,1) : FLinearColor::White; })
            .OnClicked_Lambda([this,Code](){ PickCountry(Code); return FReply::Handled(); }) ];
    }
}

void AGCommandController::PickCountry(const FString& Code)
{
    if(!Campaign.Contains(Code))return;
    if(SelectedCode.IsEmpty()){PendingCountry=Code;bSandboxView=false;Refresh();return;}
    PartnerCode=Code;
    bArenaView=false;
    bNewsView=false;
    bCountryPanelOpen=false;
    bSandboxView=false;bWorldView=false;bEconomyView=false;bTradeView=false;bHangarView=false;bDiplomacyView=true;
    Refresh();
}
FString AGCommandController::CountryLabel(const FString& Code) const
{
    for(const auto& C:FGCivilStrategy::PlayableEntities())if(C.Code==Code)return C.Name;
    return Code;
}
void AGCommandController::ApplyDiplomaticDecision(int32 Decision)
{
    auto* State=Campaign.Find(SelectedCode);
    if(!State||SelectedCode==PartnerCode||!Campaign.Contains(PartnerCode)||Decision<0||Decision>2)return;
    const int32 Before=Diplomacy.Get(SelectedCode,PartnerCode).Trust;
    const FString Partner=CountryLabel(PartnerCode);
    const FString SelectedCountryName=CountryLabel(SelectedCode);
    if(Decision==0)
    {
        if(!Diplomacy.Improve(Campaign,SelectedCode,PartnerCode)){Notice=TEXT("İşbirliği işlemi reddedildi.");return;}
        RecordEvent(Partner+TEXT(" işbirliği teklifini kabul etti."),SelectedCode,PartnerCode);
    }
    else if(Decision==1)
    {
        if(Before<=0){Notice=TEXT("İlişki zaten en düşük seviyede.");return;}
        Diplomacy.AdjustTrust(SelectedCode,PartnerCode,-15);
        RecordEvent(SelectedCountryName+TEXT(" diplomatik protesto yayınladı. ")+Partner+TEXT(" karşı açıklama yaptı."),SelectedCode,PartnerCode);
    }
    else
    {
        if(Before>=90){Notice=TEXT("Arabuluculuğa ihtiyaç yok.");return;}
        if(State->Treasury<2500){Notice=TEXT("Yetersiz bütçe.");return;}
        State->Treasury-=2500;
        Diplomacy.AdjustTrust(SelectedCode,PartnerCode,8);
        RecordEvent(Partner+TEXT(" arabuluculuk görüşmesine katıldı."),SelectedCode,PartnerCode);
    }
    // Abstract, fictional civilian reactions derived only from simulated trust.
    TArray<FString> Codes;Campaign.GetKeys(Codes);Codes.Sort();
    int32 Count=0;
    for(const auto& Other:Codes)
    {
        if(Other==SelectedCode||Other==PartnerCode)continue;
        const int32 Bias=Diplomacy.Get(Other,PartnerCode).Trust-Diplomacy.Get(Other,SelectedCode).Trust;
        if(FMath::Abs(Bias)<15)continue;
        if(Decision==1)
        {
            const int32 Change=Bias>0?-3:2;
            Diplomacy.AdjustTrust(Other,SelectedCode,Change);
            RecordEvent(CountryLabel(Other)+(Change<0?TEXT(" protestoyu eleştirdi."):TEXT(" açıklamaya diplomatik destek verdi.")),SelectedCode,PartnerCode,Other);
        }
        else
        {
            Diplomacy.AdjustTrust(Other,SelectedCode,1);
            RecordEvent(CountryLabel(Other)+TEXT(" görüşmeleri olumlu karşıladı."),SelectedCode,PartnerCode,Other);
        }
        if(++Count>=3)break;
    }
    const int32 After=Diplomacy.Get(SelectedCode,PartnerCode).Trust;
    if(Before>=40&&After<40)
        RecordEvent(Partner+TEXT(" ikili ticari ilişkileri askıya aldı."),SelectedCode,PartnerCode);
    if(Before<40&&After>=40)
        RecordEvent(Partner+TEXT(" ticaret görüşmelerini yeniden açtı."),SelectedCode,PartnerCode);
    Notice=TEXT("Diplomatik olay günlüğü güncellendi.");
    Refresh();
}
void AGCommandController::RecordEvent(const FString& Message,const FString& A,const FString& B,const FString& C)
{
    const auto* State=Campaign.Find(SelectedCode);
    const FString Entry=FString::Printf(TEXT("Gün %d | %s"),State?State->Day:1,*Message);
    EventLog.Insert(Entry,0);
    if(EventLog.Num()>40)EventLog.SetNum(40);
    TSet<FString> Participants;
    for(const FString& Code:{A,B,C})if(!Code.IsEmpty()&&Campaign.Contains(Code))Participants.Add(Code);
    for(const auto& Code:Participants)
    {
        auto& Feed=CountryNews.FindOrAdd(Code);
        Feed.Insert(Entry,0);
        if(Feed.Num()>5)Feed.SetNum(5);
    }
}
void AGCommandController::ShowCountryNews()
{
    Details->AddSlot().AutoHeight().Padding(0,16)
    [SNew(STextBlock).Text(FText::FromString(CountryLabel(PartnerCode)+TEXT(" | Son 5 gelişme"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",21))];
    const auto* Feed=CountryNews.Find(PartnerCode);
    if(!Feed||Feed->IsEmpty())
    {
        Details->AddSlot().AutoHeight().Padding(0,6)[SNew(STextBlock).Text(FText::FromString(TEXT("Bu ülkeyle ilgili henüz haber yok.")))];
    }
    else for(const auto& Entry:*Feed)
    {
        Details->AddSlot().AutoHeight().Padding(0,5)
        [SNew(SBorder).BorderImage(&CommandSolidBrush).BorderBackgroundColor(FLinearColor(.06f,.11f,.17f,1)).Padding(10)
            [SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(Entry))]];
    }
    Details->AddSlot().AutoHeight().Padding(0,8)[SNew(SButton).Text(FText::FromString(TEXT("Tüm dünya haberleri"))).OnClicked_Lambda([this](){bNewsView=true;bDiplomacyView=false;bTradeView=false;bEconomyView=false;bWorldView=false;bHangarView=false;Refresh();return FReply::Handled();})];
}
void AGCommandController::Refresh()
{
    if (!Details.IsValid()) return;
    Details->ClearChildren();
    SandboxConsole.Reset();
    if(bSandboxView){if(IsValid(Hangar.Get()))Hangar->SetPreviewVisible(false);ShowSandbox();return;}
    if(WorldGlobe.IsValid())
    {
        auto Globe=StaticCastSharedPtr<SGWorldGlobe>(WorldGlobe);
        Globe->SetSelectedCountry(SelectedCode);
        TSet<FString> Mine,Other;
        for(const auto& Pair:Campaign)for(const auto& F:Pair.Value.Fronts)if(F.Active())
        {
            if(Pair.Key==SelectedCode)Mine.Add(F.Rival);
            else {Other.Add(Pair.Key);Other.Add(F.Rival);}
        }
        Globe->SetFronts(Mine,Other);
    }
    const FGCivilState* State = Campaign.Find(SelectedCode);
    if (!State)
    {
        Details->AddSlot().AutoHeight().Padding(0,12)[SNew(STextBlock).Text(FText::FromString(TEXT("Yeni oyun | Ülke seçimi"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",30))];
        Details->AddSlot().AutoHeight().Padding(0,8)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("Ülkeler menüsünden bölge ve ülke seçin. Onayladıktan sonra oyun boyunca yalnızca bu ülkeyi yönetebilirsiniz.")))];
        if(Campaign.Contains(PendingCountry))
        {
            FString Name=PendingCountry;
            for(const auto& C:FGCivilStrategy::PlayableEntities())if(C.Code==PendingCountry)Name=C.Name;
            Details->AddSlot().AutoHeight().Padding(0,12)[SNew(STextBlock).Text(FText::FromString(Name)).Font(FCoreStyle::GetDefaultFontStyle("Bold",24))];
            Details->AddSlot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("Bu ülkeyle oyuna başla"))).OnClicked_Lambda([this](){
                if(SelectedCode.IsEmpty()&&Campaign.Contains(PendingCountry)){SelectedCode=PendingCountry;PendingCountry.Reset();bCountryPanelOpen=false;bSandboxView=false;bWorldView=false;bEconomyView=false;bTradeView=false;bDiplomacyView=false;bHangarView=false;RecordEvent(TEXT("Yeni yönetim başladı: ")+SelectedCode);Refresh();}
                return FReply::Handled();})];
        }
        return;
    }
    for (const auto& Country : FGCivilStrategy::PlayableEntities())
        if (Country.Code == SelectedCode)
        {
            Details->AddSlot().AutoHeight().Padding(0,8)
            [ SNew(STextBlock).Text(FText::FromString(Country.Name + TEXT(" | ") + Country.Capital + TEXT(" | ") + Country.Region)).Font(FCoreStyle::GetDefaultFontStyle("Bold",30)) ];
            break;
        }
    Details->AddSlot().AutoHeight().Padding(0,4)[SNew(STextBlock).Text(FText::FromString(TEXT("Yönetilen ülke sabit | Diğer ülkeler diplomasi ortağıdır.")))];
    const auto Members = FGCivilStrategy::CoalitionMembers(SelectedCode);
    if (!Members.IsEmpty())
    {
        Details->AddSlot().AutoHeight().Padding(0,4)[SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("Ekonomik avantajlar: gelir +%d%% | gıda +%d%% | hammadde +%d%% | imalat +%d%%"),State->IncomeBonus,State->FoodBonus,State->MaterialsBonus,State->GoodsBonus)))];
        TArray<FString> Names;
        for (const auto& Country : FGCivilStrategy::Countries())
            if (Members.Contains(Country.Code)) Names.Add(Country.Name);
        Details->AddSlot().AutoHeight().Padding(0,8)
        [ SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("Kurgusal koalisyon | Üyeler: ") + FString::Join(Names,TEXT(", ")))) ];
    }
    if(bArenaView){if(IsValid(Hangar.Get()))Hangar->SetPreviewVisible(false);if(bArenaVehicleSelection)ShowArenaVehicleSelection();else ShowArenaMenu();return;}
    if(bNewsView){if(IsValid(Hangar.Get()))Hangar->SetPreviewVisible(false);ShowNews();return;}
    if (bHangarView) { ShowHangar(); return; }
    if(IsValid(Hangar.Get())) Hangar->SetPreviewVisible(false);
    if (bWorldView && WorldGlobe.IsValid())
    {
        Details->AddSlot().AutoHeight().Padding(0,8)[SNew(STextBlock).Text(FText::FromString(TEXT("Dünya | Tıkla: ülke incele · Sürükle: döndür · Tekerlek: yakınlaştır")))];
        Details->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(440)[WorldGlobe.ToSharedRef()]];
        ShowCampaignFront();
        Details->AddSlot().AutoHeight().Padding(0,8)[SNew(STextBlock).Text(FText::FromString(TEXT("Natural Earth 1:110m • Fiili sınırlar, genelleştirilmiş gösterim. Küçük ülkeler için sol listeyi kullan.")))];
        return;
    }
    if (bDiplomacyView) { ShowCampaignFront(); ShowDiplomacy(); return; }
    if (bTradeView) { ShowTrade(); return; }
    ShowDebtLedger(SelectedCode);
    if (bEconomyView)
    {
        Details->AddSlot().AutoHeight().Padding(0,12)[SNew(STextBlock).Text(FText::FromString(TEXT("Kaynak stokları"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",21))];
        auto StockRow=[this](const TCHAR* Label,int64 Value)
        {
            Details->AddSlot().AutoHeight().Padding(0,6)
            [ SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(FText::FromString(Label))]
                + SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(FText::AsNumber(Value))] ];
            Details->AddSlot().AutoHeight()[SNew(SSeparator)];
        };
        StockRow(TEXT("Gıda"),State->Food);
        StockRow(TEXT("Hammadde"),State->Materials);
        StockRow(TEXT("Tüketim ürünleri"),State->ConsumerGoods);
        Details->AddSlot().AutoHeight().Padding(0,20,0,8)[SNew(STextBlock).Text(FText::FromString(TEXT("Üretim tesisleri"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",21))];
        auto Facility=[this,State](const TCHAR* Label,int32 Level,bool bFarm)
        {
            Details->AddSlot().AutoHeight().Padding(0,6)
            [SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%s   |   Adet: %d"),Label,Level)))]
                + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("İnşa et")))
                    .ToolTipText(FText::FromString(TEXT("20.000 kredi + 50 hammadde; tarım 3 gün, imalat 5 gün")))
                    .IsEnabled(FGCivilStrategy::CanBuild(*State,bFarm))
                    .OnClicked(FOnClicked::CreateUObject(this,&AGCommandController::BuildFacility,bFarm))]];
        };
        Facility(TEXT("Tarım tesisi"),State->Farms,true);
        Facility(TEXT("İmalat tesisi"),State->Workshops,false);
        Details->AddSlot().AutoHeight().Padding(0,20,0,8)
        [SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("İnşaat kuyruğu (%d/5)"),State->BuildQueue.Num()))).Font(FCoreStyle::GetDefaultFontStyle("Bold",21))];
        int32 TotalDays=0;
        for(int32 I=0;I<State->BuildQueue.Num();++I)
        {
            const auto& Job=State->BuildQueue[I];
            TotalDays+=Job.DaysLeft;
            Details->AddSlot().AutoHeight().Padding(0,5)
            [SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1)
                [SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d. %s | %s | Tamamlanma: %d gün"),I+1,Job.bFarm?TEXT("Tarım"):TEXT("İmalat"),I==0?TEXT("İnşaatta"):TEXT("Bekliyor"),TotalDays)))]
                + SHorizontalBox::Slot().AutoWidth()
                [SNew(SButton).Text(FText::FromString(TEXT("İptal"))).ToolTipText(FText::FromString(TEXT("Kalan iş oranında kaynak iadesi"))).OnClicked(FOnClicked::CreateUObject(this,&AGCommandController::CancelFacility,I))]];
        }
        if(State->BuildQueue.IsEmpty()) Details->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("Bekleyen inşaat yok.")))];

        Details->AddSlot().AutoHeight().Padding(0,12)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(FString::Printf(TEXT("Günlük kapasite: %d gıda, %d hammadde, en fazla %d tüketim ürünü."),FGCivilStrategy::DailyFood(*State),FGCivilStrategy::DailyMaterials(*State),FGCivilStrategy::DailyGoodsCapacity(*State))))];
        return;
    }
    Details->AddSlot().AutoHeight().Padding(0,16,0,8)
    [ SNew(STextBlock).Text(FText::FromString(TEXT("Kalkınma yatırımları"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",21)) ];
    Details->AddSlot().AutoHeight().Padding(0,0,0,12)
    [ SNew(STextBlock).Text(FText::FromString(TEXT("Her yatırım 10.000 kredi tutar; ilgili göstergeyi 5 puan artırır."))) ];
    const auto AddInvestment = [this,State](const TCHAR* Name,int32 Score,EGCivilInvestment Field)
    {
        Details->AddSlot().AutoHeight().Padding(0,8)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth()
            [ SNew(SBox).WidthOverride(155).VAlign(VAlign_Center)
                [ SNew(STextBlock).Text(FText::FromString(Name)) ] ]
            + SHorizontalBox::Slot().FillWidth(1).Padding(8,0).VAlign(VAlign_Center)
            [ SNew(SProgressBar).Percent(float(Score)/100.f).FillColorAndOpacity(FLinearColor(0.40f,0.53f,0.34f,1)) ]
            + SHorizontalBox::Slot().AutoWidth().Padding(12,0).VAlign(VAlign_Center)
            [ SNew(STextBlock).Text(FText::AsNumber(Score)) ]
            + SHorizontalBox::Slot().AutoWidth()
            [ SNew(SButton).Text(FText::FromString(TEXT("Yatırım yap")))
                .IsEnabled(State->Treasury>=10000 && Score<100)
                .OnClicked(FOnClicked::CreateUObject(this,&AGCommandController::Invest,Field)) ]
        ];
        Details->AddSlot().AutoHeight()[SNew(SSeparator)];
    };
    AddInvestment(TEXT("Eğitim"),State->Education,EGCivilInvestment::Education);
    AddInvestment(TEXT("Altyapı"),State->Infrastructure,EGCivilInvestment::Infrastructure);
    AddInvestment(TEXT("Ekonomik gelişim"),State->Development,EGCivilInvestment::Development);

}

FReply AGCommandController::Invest(EGCivilInvestment Field)
{
    auto* State = Campaign.Find(SelectedCode);
    Notice = State && FGCivilStrategy::Invest(*State, Field) ? TEXT("Yatırım tamamlandı.") : TEXT("Yatırım reddedildi.");
    Refresh();
    return FReply::Handled();
}

FReply AGCommandController::BuildFacility(bool bFarm)
{
    auto* State=Campaign.Find(SelectedCode);
    Notice=State && FGCivilStrategy::Build(*State,bFarm)?TEXT("Tesis inşaat kuyruğuna eklendi."):TEXT("İnşaat için kaynak yetersiz veya tesis sınırına ulaşıldı.");
    Refresh();
    return FReply::Handled();
}

FReply AGCommandController::CancelFacility(int32 Index)
{
    auto* State=Campaign.Find(SelectedCode);
    Notice=State&&FGCivilStrategy::CancelBuild(*State,Index)?TEXT("İnşaat iptal edildi; kalan kaynaklar iade edildi."):TEXT("İptal başarısız.");
    Refresh();
    return FReply::Handled();
}

FReply AGCommandController::AdvanceDay()
{
    if(bSandboxView){Sandbox.Advance();Refresh();return FReply::Handled();}
    if(!Campaign.Contains(SelectedCode)){Notice=TEXT("Önce ülkenizi seçin.");return FReply::Handled();}
    auto Next = Campaign;
    bool bOK = true;
    for (auto& Pair : Next) if (!FGCivilStrategy::Advance(Pair.Value)) { bOK = false; break; }
    if(bOK)
    {
        auto NextDiplomacy=Diplomacy;
        const auto Report=FGCivilAI::Advance(Next,NextDiplomacy,SelectedCode);
        Campaign=MoveTemp(Next);Diplomacy=MoveTemp(NextDiplomacy);
        AdvanceAidRequests();
        AdvanceFinance();
        RecordEvent(FString::Printf(TEXT("Dünya ekonomisi: %d ticaret, %d yeni anlaşma."),Report.Trades,Report.Agreements));
        Notice=FString::Printf(TEXT("Gün ilerledi | AI: %d yatırım, %d inşaat, %d ticaret, %d ilişki, %d anlaşma"),Report.Investments,Report.Builds,Report.Trades,Report.Relations,Report.Agreements);
        AdvanceCampaignFronts(true);
    }
    else Notice=TEXT("Takvim ilerletilemedi.");
    Refresh();
    return FReply::Handled();
}

void AGCommandController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    CloseArenaSession();
    if(SandboxInput.IsValid()&&FSlateApplication::IsInitialized())FSlateApplication::Get().UnregisterInputPreProcessor(SandboxInput);
    SandboxInput.Reset();SandboxConsole.Reset();
    if (CommandWidget.IsValid() && GEngine && GEngine->GameViewport)
        GEngine->GameViewport->RemoveViewportWidgetContent(CommandWidget.ToSharedRef());
    if(FlightHUD.IsValid()&&GEngine&&GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(FlightHUD.ToSharedRef());
    FlightHUD.Reset();
    if(IsValid(Flight.Get())) Flight->Destroy();
    for(const auto& A:FlightArena) if(IsValid(A.Get())) A->Destroy();
    FlightArena.Reset();
    CommandWidget.Reset();
    Details.Reset();
    CountryList.Reset();
    WorldGlobe.Reset();
    HangarBrush.SetResourceObject(nullptr);
    if(IsValid(Hangar.Get())) Hangar->Destroy();
    Hangar=nullptr;
    if(SeaHUD.IsValid()&&GEngine&&GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(SeaHUD.ToSharedRef());
    SeaHUD.Reset();
    if(IsValid(Sea.Get())) Sea->Destroy();
    for(const auto& A:SeaArena) if(IsValid(A.Get())) A->Destroy();
    SeaArena.Reset();
    if(GroundHUD.IsValid()&&GEngine&&GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(GroundHUD.ToSharedRef());
    GroundHUD.Reset();
    if(IsValid(Ground.Get())) Ground->Destroy();
    for(const auto& A:GroundArena) if(IsValid(A.Get())) A->Destroy();
    GroundArena.Reset();
    Super::EndPlay(EndPlayReason);
}

void AGCommandController::ShowTrade()
{
    Details->AddSlot().AutoHeight().Padding(0,12)
    [ SNew(STextBlock).Text(FText::FromString(TEXT("Ticaret pazarı"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",21)) ];
    Details->AddSlot().AutoHeight().Padding(0,6)
    [ SNew(SHorizontalBox)
      + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)
      [ SNew(SButton).Text(FText::FromString(TEXT("Alış"))).OnClicked_Lambda([this](){ bSell=false; return FReply::Handled(); }) ]
      + SHorizontalBox::Slot().AutoWidth()
      [ SNew(SButton).Text(FText::FromString(TEXT("Satış"))).OnClicked_Lambda([this](){ bSell=true; return FReply::Handled(); }) ]
      + SHorizontalBox::Slot().FillWidth(1).Padding(16,0)
      [ SNew(STextBlock).Text_Lambda([this](){return FText::FromString(bSell?TEXT("Satış işlemi"):TEXT("Alış işlemi"));}) ] ];
    Details->AddSlot().AutoHeight().Padding(0,8)
    [ SNew(SComboBox<TSharedPtr<FString>>).OptionsSource(&TradePartners)
      .OnGenerateWidget_Lambda([](TSharedPtr<FString> Item){return SNew(STextBlock).Text(FText::FromString(Item.IsValid()?*Item:FString()));})
      .OnSelectionChanged_Lambda([this](TSharedPtr<FString> Item,ESelectInfo::Type){if(Item.IsValid()) {FString Left,Right; if(Item->Split(TEXT(" | "),&Left,&Right)) PartnerCode=Left;}})
      [ SNew(STextBlock).Text_Lambda([this](){for(const auto& E:FGCivilStrategy::PlayableEntities()) if(E.Code==PartnerCode) return FText::FromString(E.Name); return FText::FromString(TEXT("Ortak seç"));}) ] ];
    Details->AddSlot().AutoHeight().Padding(0,8)
    [ SNew(SComboBox<TSharedPtr<FString>>).OptionsSource(&TradeProducts)
      .OnGenerateWidget_Lambda([](TSharedPtr<FString> Item){return SNew(STextBlock).Text(FText::FromString(Item.IsValid()?*Item:FString()));})
      .OnSelectionChanged_Lambda([this](TSharedPtr<FString> Item,ESelectInfo::Type){int32 I=TradeProducts.IndexOfByKey(Item);if(I>=0)TradeResource=static_cast<EGCivilResource>(I);})
      [ SNew(STextBlock).Text_Lambda([this](){return FText::FromString(*TradeProducts[int32(TradeResource)]);}) ] ];
    Details->AddSlot().AutoHeight().Padding(0,8)
    [ SNew(SSpinBox<int32>).MinValue(1).MaxValue(10000).Value_Lambda([this](){return TradeQuantity;}).OnValueChanged_Lambda([this](int32 V){TradeQuantity=FMath::Clamp(V,1,10000);}) ];
    Details->AddSlot().AutoHeight().Padding(0,12)
    [ SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]()
      {
        const auto* Buyer=Campaign.Find(bSell?PartnerCode:SelectedCode);
        const auto* Seller=Campaign.Find(bSell?SelectedCode:PartnerCode);
        if(!Buyer||!Seller||Buyer==Seller) return FText::FromString(TEXT("Farklı bir ticaret ortağı seçin."));
        const int32 Price=FGCivilStrategy::Quote(*Seller,TradeResource,Diplomacy.Get(SelectedCode,PartnerCode).bTradeAgreement);
        return FText::FromString(FString::Printf(TEXT("Satıcı stoku: %lld | Birim fiyat: %d | Toplam: %lld kredi | Alıcı bütçesi: %lld"),
            static_cast<long long>(FGCivilStrategy::Stock(*Seller,TradeResource)),Price,static_cast<long long>(int64(Price)*TradeQuantity),static_cast<long long>(Buyer->Treasury)));
      }) ];
    Details->AddSlot().AutoHeight().Padding(0,8)
    [ SNew(SButton).Text(FText::FromString(TEXT("İşlemi onayla")))
      .IsEnabled_Lambda([this](){const auto* B=Campaign.Find(bSell?PartnerCode:SelectedCode);const auto* S=Campaign.Find(bSell?SelectedCode:PartnerCode);return B&&S&&B!=S&&Diplomacy.Get(SelectedCode,PartnerCode).Trust>=40&&FGCivilStrategy::CanTrade(*B,*S,TradeResource,TradeQuantity,Diplomacy.Get(SelectedCode,PartnerCode).bTradeAgreement);})
      .OnClicked(FOnClicked::CreateUObject(this,&AGCommandController::ExecuteTrade)) ];
}

FReply AGCommandController::ExecuteTrade()
{
    if(Diplomacy.Get(SelectedCode,PartnerCode).Trust<40)
    {
        Notice=TEXT("Ticari ilişkiler askıda. Önce diplomatik görüşme gerekli.");
        RecordEvent(CountryLabel(PartnerCode)+TEXT(" ticaret talebini reddetti."),SelectedCode,PartnerCode);
        return FReply::Handled();
    }
    auto* B=Campaign.Find(bSell?PartnerCode:SelectedCode);
    auto* S=Campaign.Find(bSell?SelectedCode:PartnerCode);
    if(B&&S&&B!=S&&FGCivilStrategy::Trade(*B,*S,TradeResource,TradeQuantity,Diplomacy.Get(SelectedCode,PartnerCode).bTradeAgreement))
    {
        const int32 Day=Campaign.FindChecked(SelectedCode).Day;
        const bool bBonus=LastTradeTrustDay.FindRef(PartnerCode)!=Day;
        if(bBonus){Diplomacy.AdjustTrust(SelectedCode,PartnerCode,2);LastTradeTrustDay.Add(PartnerCode,Day);}
        RecordEvent(CountryLabel(PartnerCode)+(bBonus?TEXT(" ile ticaret tamamlandı (+2 güven)."):TEXT(" ile ticaret tamamlandı.")),SelectedCode,PartnerCode);
        Notice=bBonus?TEXT("Ticaret tamamlandı. İlişki +2."):TEXT("Ticaret tamamlandı. Günlük ilişki bonusu kullanıldı.");
    }
    else Notice=TEXT("İşlem reddedildi.");
    return FReply::Handled();
}

void AGCommandController::ShowDiplomacy()
{
    Details->AddSlot().AutoHeight().Padding(0,12)
    [ SNew(STextBlock).Text(FText::FromString(TEXT("Diplomatik ilişkiler"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",21)) ];
    Details->AddSlot().AutoHeight().Padding(0,8)
    [ SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("Kurgusal sivil senaryo: bütün ikili ilişkiler başlangıçta nötrdür."))) ];
    Details->AddSlot().AutoHeight().Padding(0,8)
    [ SNew(SComboBox<TSharedPtr<FString>>).OptionsSource(&TradePartners)
      .OnGenerateWidget_Lambda([](TSharedPtr<FString> Item){return SNew(STextBlock).Text(FText::FromString(Item.IsValid()?*Item:FString()));})
      .OnSelectionChanged_Lambda([this](TSharedPtr<FString> Item,ESelectInfo::Type){if(Item.IsValid()){FString Left,Right;if(Item->Split(TEXT(" | "),&Left,&Right)){PartnerCode=Left;Refresh();}}})
      [ SNew(STextBlock).Text_Lambda([this](){for(const auto& E:FGCivilStrategy::PlayableEntities())if(E.Code==PartnerCode)return FText::FromString(E.Name);return FText::FromString(TEXT("Ortak seç"));}) ] ];
    ShowCountryProfile();
    Details->AddSlot().AutoHeight().Padding(0,8)
    [ SNew(STextBlock).Text_Lambda([this](){if(SelectedCode==PartnerCode)return FText::FromString(TEXT("Başka bir yönetim birimi seçin."));const auto R=Diplomacy.Get(SelectedCode,PartnerCode);return FText::FromString(FString::Printf(TEXT("Güven: %d / 100 | Ticaret anlaşması: %s"),R.Trust,R.bTradeAgreement?TEXT("Etkin"):TEXT("Yok")));}) ];
    Details->AddSlot().AutoHeight().Padding(0,6)
    [ SNew(SButton).Text(FText::FromString(TEXT("Sivil işbirliği geliştir (+10 güven / 5.000 kredi)")))
      .IsEnabled_Lambda([this](){const auto* A=Campaign.Find(SelectedCode);return A&&Campaign.Contains(PartnerCode)&&SelectedCode!=PartnerCode&&A->Treasury>=5000&&Diplomacy.Get(SelectedCode,PartnerCode).Trust<100;})
      .OnClicked_Lambda([this](){ApplyDiplomaticDecision(0);return FReply::Handled();}) ];
    Details->AddSlot().AutoHeight().Padding(0,6)
    [ SNew(SButton).Text_Lambda([this](){return FText::FromString(Diplomacy.Get(SelectedCode,PartnerCode).bTradeAgreement?TEXT("Ticaret anlaşmasını sonlandır"):TEXT("Ticaret anlaşması yap (%10 indirim)"));})
      .IsEnabled_Lambda([this](){return SelectedCode!=PartnerCode&&Campaign.Contains(PartnerCode)&&Diplomacy.Get(SelectedCode,PartnerCode).Trust>=70;})
      .OnClicked_Lambda([this](){const bool Enable=!Diplomacy.Get(SelectedCode,PartnerCode).bTradeAgreement;if(Diplomacy.SetAgreement(Campaign,SelectedCode,PartnerCode,Enable)){RecordEvent(CountryLabel(PartnerCode)+(Enable?TEXT(" ticaret anlaşmasını kabul etti."):TEXT(" ile ticaret anlaşması sona erdi.")),SelectedCode,PartnerCode);Notice=TEXT("Anlaşma durumu güncellendi.");Refresh();}else Notice=TEXT("İşlem reddedildi.");return FReply::Handled();}) ];
    Details->AddSlot().AutoHeight().Padding(0,8)
    [SNew(SButton).Text(FText::FromString(TEXT("Diplomatik protesto yayınla (-15 güven)")))
        .IsEnabled_Lambda([this](){return SelectedCode!=PartnerCode&&Campaign.Contains(PartnerCode)&&Diplomacy.Get(SelectedCode,PartnerCode).Trust>0;})
        .OnClicked_Lambda([this](){ApplyDiplomaticDecision(1);return FReply::Handled();})];
    Details->AddSlot().AutoHeight().Padding(0,8)
    [SNew(SButton).Text(FText::FromString(TEXT("Arabuluculuk öner (2.500 kredi)")))
        .IsEnabled_Lambda([this](){return SelectedCode!=PartnerCode&&Campaign.Contains(PartnerCode);})
        .OnClicked_Lambda([this](){ApplyDiplomaticDecision(2);return FReply::Handled();})];
    Details->AddSlot().AutoHeight().Padding(0,8)
    [SNew(STextBlock).Text_Lambda([this](){return FText::FromString(Diplomacy.Get(SelectedCode,PartnerCode).Trust<40?TEXT("Ticari durum: Askıda"):TEXT("Ticari durum: Açık"));})];
    ShowCountryNews();

}

FReply AGCommandController::SaveCampaign()
{
    if(bSandboxView){Notice=Sandbox.Save()?TEXT("Aetheria kaydedildi."):TEXT("Sandbox kayıt hatası.");return FReply::Handled();}
    if(!Campaign.Contains(SelectedCode)){Notice=TEXT("Önce ülkenizi seçin.");return FReply::Handled();}
    Notice=FGCivilSave::Save(Campaign,Diplomacy,SelectedCode)?TEXT("Oyun yerel olarak kaydedildi."):TEXT("Kayıt başarısız.");
    return FReply::Handled();
}

FReply AGCommandController::LoadCampaign()
{
    if(bSandboxView){Notice=Sandbox.Load()?TEXT("Aetheria yüklendi."):TEXT("Sandbox kaydı geçersiz.");Refresh();return FReply::Handled();}
    auto LoadedCampaign=Campaign;
    auto LoadedDiplomacy=Diplomacy;
    FString LoadedCode;
    if(FGCivilSave::Load(LoadedCampaign,LoadedDiplomacy,LoadedCode)&&(SelectedCode.IsEmpty()||SelectedCode==LoadedCode))
    {
        Campaign=MoveTemp(LoadedCampaign);Diplomacy=MoveTemp(LoadedDiplomacy);SelectedCode=LoadedCode;PendingCountry.Reset();EventLog.Reset();CountryNews.Reset();AidRequests.Reset();LastAidDay.Reset();LastTradeTrustDay.Reset();LastFinanceDay.Reset();RecordEvent(TEXT("Kayıt yüklendi."));
        Notice=TEXT("Kayıt yüklendi.");
        RefreshCountryList();
        Refresh();
    }
    else Notice=TEXT("Geçerli kayıt bulunamadı. Mevcut oyun korundu.");
    return FReply::Handled();
}

void AGCommandController::ShowHangar()
{
    if(!IsValid(Hangar.Get()) && GetWorld())
        Hangar=GetWorld()->SpawnActor<AGDisplayHangar>(AGDisplayHangar::StaticClass(),FVector(0,0,-20000),FRotator::ZeroRotator);
    if(!IsValid(Hangar.Get()) || !Hangar->Target())
    {
        Details->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("3D önizleme başlatılamadı.")))];
        return;
    }
    Hangar->SetPreviewVisible(true);
    HangarBrush.SetResourceObject(Hangar->Target());
    HangarBrush.ImageSize=FVector2D(800,450);
    HangarBrush.DrawAs=ESlateBrushDrawType::Image;
    Details->AddSlot().AutoHeight().Padding(0,12)[SNew(STextBlock).Text(FText::FromString(TEXT("Araç inceleme | Model kataloğu"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",21))];

    const TCHAR* GroupLabels[]={TEXT("Hava sergisi"),TEXT("Kara sergisi"),TEXT("Deniz sergisi"),TEXT("Sivil prototipler")};
    for(int32 Group=0;Group<4;++Group)
    {
        Details->AddSlot().AutoHeight().Padding(0,8)[SNew(STextBlock).Text(FText::FromString(GroupLabels[Group])).Font(FCoreStyle::GetDefaultFontStyle("Bold",16))];
        for(int32 Offset=0;Offset<AGDisplayHangar::Catalog(Group).Num();Offset+=2)
        {
            auto Row=SNew(SHorizontalBox);
            for(int32 J=Offset;J<Offset+2;++J)
            {
                const auto& List=AGDisplayHangar::Catalog(Group);
                if(!List.IsValidIndex(J))continue;
                const int32 I=List[J];
                Row->AddSlot().FillWidth(1).Padding(0,2,6,2)
                [SNew(SButton).Text(FText::FromString(AGDisplayHangar::ModelName(I)))
                    .IsEnabled_Lambda([this,I](){return IsValid(Hangar.Get())&&Hangar->CurrentModel()!=I;})
                    .OnClicked_Lambda([this,I](){if(IsValid(Hangar.Get()))Hangar->SelectModel(I);return FReply::Handled();})];
            }
            Details->AddSlot().AutoHeight()[Row];
        }
    }
    Details->AddSlot().AutoHeight().Padding(0,6)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("Sergi modelleri: CC BY 4.0. Kaynaklar: Sketchfab; k.botond431, andertan, Jeyhun1985, HEAVYCLOUD, buh, SIpriv, 42manako, Uxman, Muhamad Mirza Arrafi. Model kredileri dağıtım paketindeki MODEL_CREDITS.md dosyasında.")))];
    Details->AddSlot().AutoHeight().Padding(0,8)
    [SNew(STextBlock).Text_Lambda([this](){return IsValid(Hangar.Get())?FText::FromString(FString(AGDisplayHangar::ModelName(Hangar->CurrentModel()))+TEXT(" | ")+AGDisplayHangar::ModelDescription(Hangar->CurrentModel())):FText::GetEmpty();})];
    Details->AddSlot().AutoHeight().Padding(0,6)
    [SNew(STextBlock).Text_Lambda([this](){return FText::FromString(IsValid(Hangar.Get())&&Hangar->IsImportedModel()?TEXT("Kaynak: Aktarılmış 3D model"):(IsValid(Hangar.Get())&&Hangar->CurrentModel()>=6?TEXT("Model henüz aktarılmadı"):TEXT("Kaynak: Geometrik prototip")));})];
    Details->AddSlot().AutoHeight().Padding(0,6)
    [SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)[SNew(STextBlock).Text(FText::FromString(TEXT("Model detay seviyesi")))] 
        + SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)[SNew(SButton).Text(FText::FromString(TEXT("Otomatik"))).OnClicked_Lambda([this](){if(IsValid(Hangar.Get()))Hangar->SetDetailLevel(0);return FReply::Handled();})]
        + SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)[SNew(SButton).Text(FText::FromString(TEXT("Yüksek"))).OnClicked_Lambda([this](){if(IsValid(Hangar.Get()))Hangar->SetDetailLevel(1);return FReply::Handled();})]
        + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Düşük"))).OnClicked_Lambda([this](){if(IsValid(Hangar.Get()))Hangar->SetDetailLevel(3);return FReply::Handled();})]];
    Details->AddSlot().AutoHeight().Padding(0,8)[SNew(STextBlock).Text(FText::FromString(TEXT("Sol tuşla sürükle: döndür | Tekerlek: yakınlaştır")))];
    Details->AddSlot().AutoHeight().Padding(0,8)
    [SNew(SBox).HAlign(HAlign_Center)[SNew(SGHangarOrbit).Image(&HangarBrush).Hangar(Hangar.Get())]];
    Details->AddSlot().AutoHeight().Padding(0,8)
    [SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)
        [SNew(SButton).Text_Lambda([this](){return FText::FromString(IsValid(Hangar.Get())&&Hangar->IsAutoRotate()?TEXT("Döndürmeyi durdur"):TEXT("Otomatik döndür"));})
          .OnClicked_Lambda([this](){if(IsValid(Hangar.Get()))Hangar->SetAutoRotate(!Hangar->IsAutoRotate());return FReply::Handled();})]
        + SHorizontalBox::Slot().AutoWidth().Padding(0,0,16,0)
        [SNew(SButton).Text(FText::FromString(TEXT("Kamerayı sıfırla"))).OnClicked_Lambda([this](){if(IsValid(Hangar.Get()))Hangar->ResetCamera();return FReply::Handled();})]
        + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)
        [SNew(STextBlock).Text(FText::FromString(TEXT("Kamera yüksekliği")))]
        + SHorizontalBox::Slot().FillWidth(1)
        [SNew(SSlider).Value(0.31f).OnValueChanged_Lambda([this](float V){if(IsValid(Hangar.Get()))Hangar->SetElevation(FMath::Lerp(0.08f,0.95f,V));})]];

}

FReply AGCommandController::StartFlight()
{
    if(!Campaign.Contains(SelectedCode)){Notice=TEXT("Önce ülkenizi seçin.");return FReply::Handled();}
    if(!GetWorld()||!GEngine||!GEngine->GameViewport||!CommandWidget.IsValid()||IsValid(Flight.Get())||IsValid(Sea.Get())||IsValid(Ground.Get())) return FReply::Handled();
    FVector Center(0,0,200000);
    const FString Site=GCReadyScene::Find(GetWorld(),0,Center);
    Flight=GetWorld()->SpawnActor<AGArcadeFlight>(AGArcadeFlight::StaticClass(),Center,FRotator::ZeroRotator);
    if(!IsValid(Flight.Get())) {Notice=TEXT("Uçuş arenası başlatılamadı.");return FReply::Handled();}
    if(IsValid(Hangar.Get())) Hangar->SetPreviewVisible(false);
    ActiveSite=Site;
    if(!Site.IsEmpty())Flight->Tags.Add(TEXT("GC.ReadyScene"));
    if(Site.IsEmpty())if(auto* Landscape=GetWorld()->SpawnActor<AGArenaLandscape>(Center,FRotator::ZeroRotator))
    {
        FlightArena.Add(Landscape);
        Landscape->Build(0);
    }
    UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(Site.IsEmpty()&&Mesh)
    {
        auto AddBlock=[this,Mesh,Center,Base](FVector Offset,FVector Scale,FLinearColor Color=FLinearColor(0.32f,0.37f,0.32f))
        {
            auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(Center+Offset,FRotator::ZeroRotator);
            if(!A) return;
            auto* C=A->GetStaticMeshComponent();
            C->SetMobility(EComponentMobility::Movable);
            C->SetStaticMesh(Mesh);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            if(Base){if(auto* M=UMaterialInstanceDynamic::Create(Base,C)){M->SetVectorParameterValue(TEXT("Color"),Color);C->SetMaterial(0,M);}}
            A->SetActorScale3D(Scale);
            FlightArena.Add(A);
        };
        AddBlock(FVector(0,0,-1500),FVector(150,150,1),FLinearColor(.22f,.30f,.21f));
        AddBlock(FVector(0,0,-1435),FVector(85,12,.10),FLinearColor(.09f,.11f,.12f));
        for(int32 I=-7;I<=7;++I)
            AddBlock(FVector(I*520,0,-1428),FVector(2.8,.18,.025),FLinearColor(.80f,.80f,.73f));
        for(float Side:{-1.f,1.f})
            for(int32 I=0;I<5;++I)
                AddBlock(FVector(-3500+I*1700,Side*5700,-1250),FVector(12,12,5),FLinearColor(.18f,.24f,.18f));

        // Low-cost runway edge markings and terminal silhouette.
        for(float Side:{-1.f,1.f})
        {
            AddBlock(FVector(0,Side*575,-1427),FVector(85,.08,.025),FLinearColor(.82f,.82f,.73f));
            for(int32 I=0;I<8;++I)
                AddBlock(FVector(-3900+I*1100,Side*640,-1420),FVector(.14,.14,.18),FLinearColor(.35f,.67f,.85f));
        }
        AddBlock(FVector(-2500,2300,-1250),FVector(16,8,4),FLinearColor(.31f,.36f,.40f));
        AddBlock(FVector(-2500,2300,-1040),FVector(16.4,8.4,.2),FLinearColor(.13f,.18f,.21f));
        for(float X:{-4200.f,4200.f}) for(float Y:{-4200.f,4200.f})
            AddBlock(FVector(X,Y,-1180),FVector(0.6,0.6,5));
        // Visible checkpoint frames. Decorative only; scoring uses the pawn's ordered checkpoint logic.
        for(const FVector& Gate:AGArcadeFlight::GateOffsets())
        {
            AddBlock(Gate+FVector(0,-350,0),FVector(0.18,0.18,7));
            AddBlock(Gate+FVector(0,350,0),FVector(0.18,0.18,7));
            AddBlock(Gate+FVector(0,0,350),FVector(0.18,7,0.18));
            AddBlock(Gate+FVector(0,0,-350),FVector(0.18,7,0.18));
        }
    }
    // Color-coded collectible orbs, separate from the checkpoint task.
    UStaticMesh* OrbMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if(OrbMesh)
    {
        int32 OrbIndex=0;
        for(const FVector& Offset:AGArcadeFlight::OrbOffsets())
        {
            auto* Orb=GetWorld()->SpawnActor<AStaticMeshActor>(Center+Offset,FRotator::ZeroRotator);
            if(Orb)
            {
                auto* C=Orb->GetStaticMeshComponent();
                C->SetMobility(EComponentMobility::Movable);
                C->SetStaticMesh(OrbMesh);
                C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Orb->SetActorScale3D(FVector(2.5));
                Orb->Tags.Add(FName(*FString::Printf(TEXT("GCOrb%d"),OrbIndex)));
                Orb->SetActorHiddenInGame(true);
                FlightArena.Add(Orb);
            }
            ++OrbIndex;
        }
    }
    // Seven physical arcade participants, indexed by the shared roster.
    ArenaBots.Reset();ArenaBots.SetNum(7);
    ArenaBotDistance.Init(0.f,7);ArenaBotLastPosition.Init(Center,7);
    for(int32 I=0;I<7;++I)
    {
        auto* Demo=GetWorld()->SpawnActor<AGArcadeFlight>(AGArcadeFlight::StaticClass(),Center,FRotator::ZeroRotator);
        if(!Demo) continue;
        const float Phase=float(I)*2.f*PI/7.f;
        const float Radius=1800.f+float(I%3)*450.f;
        const FVector Initial=Center+FVector(FMath::Cos(Phase)*Radius,FMath::Sin(Phase)*Radius,350.f);
        if(!Site.IsEmpty())Demo->Tags.Add(TEXT("GC.ReadyScene"));
        Demo->SetDemoRoute(Phase,Radius);
        Demo->SetActorLocation(Initial);
        Demo->Tags.Add(FName(*FString::Printf(TEXT("GCArenaSlot%d"),I+1)));
        Demo->Tags.Add(I<3?FName(TEXT("GCBlueTeam")):FName(TEXT("GCRedTeam")));
        ArenaBots[I]=Demo;ArenaBotLastPosition[I]=Initial;
        FlightArena.Add(Demo);
    }
    // A separate fictional race opponent, hidden until a race is selected.
    auto* Rival=GetWorld()->SpawnActor<AGArcadeFlight>(AGArcadeFlight::StaticClass(),Center,FRotator::ZeroRotator);
    if(Rival){Rival->Tags.Add(TEXT("GCRaceRival"));Rival->SetActorHiddenInGame(true);FlightArena.Add(Rival);}
    CommandWidget->SetVisibility(EVisibility::Collapsed);
    Flight->OnChallengeUpdated.BindLambda([this]()
    {
        if(!IsValid(Flight.Get())) return;
        for(const auto& A:FlightArena)
        {
            if(!IsValid(A.Get())) continue;
            if(A->ActorHasTag(TEXT("GCRaceRival"))&&(Flight->IsOrbChallenge()||!Flight->ChallengeActive()||Flight->GatesPassed()==0))
            {if(auto* R=Cast<AGArcadeFlight>(A.Get()))R->StopRaceRival();A->SetActorHiddenInGame(true);}
            for(int32 I=0;I<AGArcadeFlight::OrbOffsets().Num();++I)
                if(A->ActorHasTag(FName(*FString::Printf(TEXT("GCOrb%d"),I))))
                    A->SetActorHiddenInGame(!Flight->IsOrbChallenge()||Flight->OrbCollected(I));
        }
    });
    Possess(Flight.Get());
    SetViewTarget(Flight.Get());
    SAssignNew(FlightHUD,SVerticalBox)
      + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(16)
      [SNew(SBorder).Padding(10)
        [SNew(SVerticalBox)
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text(FText::FromString(TEXT("KURGUSAL UÇUŞ ARENASI")))]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){return IsValid(Flight.Get())?FText::FromString(FString::Printf(TEXT("Güç %d%%  |  Hız %.1f m/s  |  Yön %03d°  |  ΔH %+.1f m"),FMath::RoundToInt(Flight->PowerPercent()*100),2.5f+7.f*Flight->SpeedPercent(),Flight->FlightHeading(),Flight->RelativeAltitude())):FText::GetEmpty();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text(FText::FromString(TEXT("W/S güç | A/D dönüş | ↑/↓ eğim | Sağ fare bakış | C kamera | V eksen | R tekrar")))]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){return IsValid(Flight.Get())?FText::FromString(FString(TEXT("Kamera: "))+Flight->CameraName()):FText::GetEmpty();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){
             if(!IsValid(Flight.Get())) return FText::GetEmpty();
             const TCHAR* Status=Flight->ChallengeWon()?TEXT("Tamamlandı"):Flight->ChallengeActive()?TEXT("Devam ediyor"):Flight->TimeRemaining()<=0?TEXT("Süre doldu"):TEXT("Serbest uçuş");
             return FText::FromString(FString::Printf(TEXT("%s | %s %d/5 | Puan %d | Süre %d sn"),Status,Flight->IsOrbChallenge()?TEXT("Küre"):TEXT("Geçit"),Flight->IsOrbChallenge()?Flight->OrbCount():Flight->GatesPassed(),Flight->Score(),FMath::CeilToInt(Flight->TimeRemaining())));
          })]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text(FText::FromString(TEXT("Arcade enerji")))]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SProgressBar).Percent_Lambda([this](){return IsValid(Flight.Get())?Flight->EnergyPercent():0.f;})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){
             if(!IsValid(Flight.Get())) return FText::GetEmpty();
             const bool Orbs=Flight->IsOrbChallenge();
             const float Best=Flight->BestTime(Orbs);
             return FText::FromString(FString::Printf(TEXT("Oturum rekoru: %d | En iyi süre: %s | Başarılı görev: %d"),Flight->BestScore(Orbs),* (Best>0.f?FString::Printf(TEXT("%.1f sn"),Best):FString(TEXT("-"))),Flight->CompletedRuns()));
          })]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Enerji düellosu"))).OnClicked_Lambda([this](){if(IsValid(Flight.Get()))Flight->StartDuel();return FReply::Handled();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SVerticalBox).Visibility_Lambda([this](){return IsValid(Flight.Get())&&Flight->IsDuel()?EVisibility::Visible:EVisibility::Collapsed;})
            + SVerticalBox::Slot().AutoHeight()
            [SNew(STextBlock).Text_Lambda([this](){return IsValid(Flight.Get())?FText::FromString(FString::Printf(TEXT("Kalkan %d | Rakip %d | Şarj %d/3 | %d sn"),Flight->PlayerShield(),Flight->OpponentShield(),Flight->DuelCharge(),FMath::CeilToInt(Flight->DuelTime()))):FText::GetEmpty();})]
            + SVerticalBox::Slot().AutoHeight()
            [SNew(SProgressBar).Percent_Lambda([this](){return IsValid(Flight.Get())?Flight->PlayerShield()/100.f:0.f;})]
            + SVerticalBox::Slot().AutoHeight()
            [SNew(SProgressBar).Percent_Lambda([this](){return IsValid(Flight.Get())?Flight->OpponentShield()/100.f:0.f;})]
            + SVerticalBox::Slot().AutoHeight()
            [SNew(STextBlock).Text_Lambda([this](){return IsValid(Flight.Get())?FText::FromString(Flight->DuelMessage()):FText::GetEmpty();})]
            + SVerticalBox::Slot().AutoHeight()
            [SNew(SHorizontalBox)
              + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Enerji"))).IsEnabled_Lambda([this](){return IsValid(Flight.Get())&&Flight->DuelActive();}).OnClicked_Lambda([this](){if(IsValid(Flight.Get()))Flight->DuelChoice(0);return FReply::Handled();})]
              + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Savunma"))).IsEnabled_Lambda([this](){return IsValid(Flight.Get())&&Flight->DuelActive();}).OnClicked_Lambda([this](){if(IsValid(Flight.Get()))Flight->DuelChoice(1);return FReply::Handled();})]
              + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Şarj"))).IsEnabled_Lambda([this](){return IsValid(Flight.Get())&&Flight->DuelActive();}).OnClicked_Lambda([this](){if(IsValid(Flight.Get()))Flight->DuelChoice(2);return FReply::Handled();})]]]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){return IsValid(Flight.Get())?FText::FromString(FString::Printf(TEXT("%s | %s"),AGDisplayHangar::ModelName(Flight->ArenaModelId()!=INDEX_NONE?Flight->ArenaModelId():Flight->AircraftModel()*3),Flight->HasImportedVisual()?TEXT("Detaylı model"):TEXT("Geometrik prototip"))):FText::GetEmpty();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SHorizontalBox).Visibility_Lambda([this](){return bManagedArena?EVisibility::Collapsed:EVisibility::Visible;})
            + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Aero A-100"))).IsEnabled_Lambda([this](){return IsValid(Flight.Get())&&!Flight->ChallengeActive()&&!Flight->DuelActive();}).OnClicked_Lambda([this](){if(IsValid(Flight.Get()))Flight->SelectAircraft(0);return FReply::Handled();})]
            + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Aero A-200"))).IsEnabled_Lambda([this](){return IsValid(Flight.Get())&&!Flight->ChallengeActive()&&!Flight->DuelActive();}).OnClicked_Lambda([this](){if(IsValid(Flight.Get()))Flight->SelectAircraft(1);return FReply::Handled();})]]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Değişken görev"))).OnClicked_Lambda([this](){if(IsValid(Flight.Get()))Flight->StartVariableChallenge(FMath::Rand());return FReply::Handled();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){return IsValid(Flight.Get())?FText::FromString(Flight->ScenarioName()):FText::GetEmpty();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Serbest uçuş"))).OnClicked_Lambda([this](){if(IsValid(Flight.Get()))Flight->FreeFlight();return FReply::Handled();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Parkuru başlat / yeniden dene"))).OnClicked_Lambda([this](){if(IsValid(Flight.Get()))Flight->StartChallenge();return FReply::Handled();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Küre toplama görevi"))).OnClicked_Lambda([this](){if(IsValid(Flight.Get()))Flight->StartOrbChallenge();return FReply::Handled();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){
              for(const auto& A:FlightArena)
                  if(IsValid(A.Get())&&A->ActorHasTag(TEXT("GCRaceRival")))
                      if(auto* R=Cast<AGArcadeFlight>(A.Get());R&&R->IsRaceRival())
                          return FText::FromString(FString::Printf(TEXT("Rakip: %s | Puan: %d | Bitiş: %.1f sn"),R->RivalStatus(),R->RivalScore(),R->RivalFinishTime()));
              return FText::FromString(TEXT("Rakip yarışı: kapalı"));
          })]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Kolay yarış"))).OnClicked_Lambda([this](){if(IsValid(Flight.Get())){Flight->StartChallenge();for(const auto& A:FlightArena)if(IsValid(A.Get())&&A->ActorHasTag(TEXT("GCRaceRival")))if(auto* R=Cast<AGArcadeFlight>(A.Get())){R->StartRaceRival(0);R->SetActorHiddenInGame(false);}}return FReply::Handled();})]
            + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Normal yarış"))).OnClicked_Lambda([this](){if(IsValid(Flight.Get())){Flight->StartChallenge();for(const auto& A:FlightArena)if(IsValid(A.Get())&&A->ActorHasTag(TEXT("GCRaceRival")))if(auto* R=Cast<AGArcadeFlight>(A.Get())){R->StartRaceRival(1);R->SetActorHiddenInGame(false);}}return FReply::Handled();})]
            + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Zor yarış"))).OnClicked_Lambda([this](){if(IsValid(Flight.Get())){Flight->StartChallenge();for(const auto& A:FlightArena)if(IsValid(A.Get())&&A->ActorHasTag(TEXT("GCRaceRival")))if(auto* R=Cast<AGArcadeFlight>(A.Get())){R->StartRaceRival(2);R->SetActorHiddenInGame(false);}}return FReply::Handled();})]]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Senkronize gösteri uçuşu"))).OnClicked_Lambda([this](){for(const auto& A:FlightArena)if(auto* Demo=Cast<AGArcadeFlight>(A.Get()))Demo->SetShowFormation(true);return FReply::Handled();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Bağımsız gösteri rotaları"))).OnClicked_Lambda([this](){for(const auto& A:FlightArena)if(auto* Demo=Cast<AGArcadeFlight>(A.Get()))Demo->SetShowFormation(false);return FReply::Handled();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Kamera değiştir"))).OnClicked_Lambda([this](){if(IsValid(Flight.Get())) Flight->CycleCamera();return FReply::Handled();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Komuta merkezine dön"))).OnClicked(FOnClicked::CreateUObject(this,&AGCommandController::StopFlight))]]];
    GEngine->GameViewport->AddViewportWidgetContent(FlightHUD.ToSharedRef(),30);
    FInputModeGameAndUI Mode;
    Mode.SetHideCursorDuringCapture(false);
    SetInputMode(Mode);
    bShowMouseCursor=true;
    return FReply::Handled();
}
FReply AGCommandController::StopFlight()
{
    CloseArenaSession();
    if(FlightHUD.IsValid()&&GEngine&&GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(FlightHUD.ToSharedRef());
    FlightHUD.Reset();
    UnPossess();
    SetViewTarget(this);
    if(IsValid(Flight.Get())) { Flight->SetActorTickEnabled(false); Flight->Destroy(); }
    Flight=nullptr;
    for(const auto& A:FlightArena) if(IsValid(A.Get())) { A->SetActorTickEnabled(false); A->Destroy(); }
    FlightArena.Reset();
    if(CommandWidget.IsValid())
    {
        CommandWidget->SetVisibility(EVisibility::Visible);
        FInputModeUIOnly Mode;
        Mode.SetWidgetToFocus(CommandWidget);
        SetInputMode(Mode);
    }
    bShowMouseCursor=true;
    Refresh();
    return FReply::Handled();
}

void AGCommandController::ReleaseCoast()
{
    if(IsValid(CoastStream.Get()))
    {
        CoastStream->SetShouldBeVisible(false);
        CoastStream->SetShouldBeLoaded(false);
        CoastStream->SetIsRequestingUnloadAndRemoval(true);
    }
    CoastStream=nullptr;
}

// gc.CoastalMap 1 = stream the heavy Fab coastal landscape for the sea arena; 0 (default) = built-in light sea arena.
static TAutoConsoleVariable<int32> CVarCoastalMap(TEXT("gc.CoastalMap"),0,TEXT("Use the Fab coastal landscape for the sea arena (heavy on integrated GPUs)."),ECVF_Default);

bool AGCommandController::PrepareCoast(FVector& Origin)
{
    UWorld* World=GetWorld();
    const FString Path=TEXT("/Game/FC_Coastal_Landscape/Maps/Map_CoastalLandscape");
    const bool bHere=World->GetMapName().EndsWith(TEXT("Map_CoastalLandscape"));
    if(!bHere)
    {
        if(!FPackageName::DoesPackageExist(Path))return false;
        bool bLoaded=false;
        CoastStream=ULevelStreamingDynamic::LoadLevelInstance(World,Path,FVector(0,0,300000),FRotator::ZeroRotator,bLoaded);
        if(!bLoaded||!CoastStream){ReleaseCoast();return false;}
        World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
        if(!CoastStream->IsLevelVisible()){ReleaseCoast();return false;}
        if(!GCReadyScene::Find(World,1,Origin).IsEmpty()){Origin.Z+=30;return true;}
    }
    UStaticMeshComponent* Surface=nullptr;
    double Area=0.;
    for(TActorIterator<AActor> It(World);It;++It)
    {
        if(!bHere&&It->GetLevel()!=CoastStream->GetLoadedLevel())continue;
        TInlineComponentArray<UStaticMeshComponent*> Meshes;
        It->GetComponents(Meshes);
        for(auto* C:Meshes)
        {
            if(!C||!C->GetStaticMesh()||!C->IsVisible())continue;
            const auto E=C->Bounds.BoxExtent;
            if(E.X<5500||E.Y<5500||E.Z>FMath::Min(E.X,E.Y)*.05)continue;
            const FString Label=It->GetName()+C->GetStaticMesh()->GetName()+GetNameSafe(C->GetMaterial(0));
            const bool bWater=Label.Contains(TEXT("Sea"))||Label.Contains(TEXT("Water"))||Label.Contains(TEXT("Ocean"));
            const double Rank=E.X*E.Y*(bWater?1000.:1.);
            if(Rank>Area){Area=Rank;Surface=C;}
        }
    }
    if(!Surface){ReleaseCoast();return false;}
    const FVector Mid=Surface->Bounds.Origin, E=Surface->Bounds.BoxExtent;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(GCCoast),false);
    Query.AddIgnoredComponent(Surface);
    for(int32 Ring=0;Ring<=6;++Ring)
    for(int32 X=-Ring;X<=Ring;++X)for(int32 Y=-Ring;Y<=Ring;++Y)
    {
        if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))!=Ring)continue;
        const FVector P=Mid+FVector(X*(E.X-5400.)/7.,Y*(E.Y-5400.)/7.,0);
        bool bClear=true;
        for(int32 J=0;J<9&&bClear;++J)
        {
            const FVector Q=P+FVector((J%3-1)*5100,(J/3-1)*5100,0);
            bClear=!World->LineTraceTestByChannel(Q+FVector(0,0,150000),Q-FVector(0,0,80),ECC_Visibility,Query);
        }
        if(bClear){Origin=P+FVector(0,0,30);return true;}
    }
    ReleaseCoast();
    return false;
}

FReply AGCommandController::StartSea()
{
    if(!Campaign.Contains(SelectedCode)){Notice=TEXT("Önce ülkenizi seçin.");return FReply::Handled();}
    if(!GetWorld()||!GEngine||!GEngine->GameViewport||!CommandWidget.IsValid()||IsValid(Sea.Get())||IsValid(Flight.Get())||IsValid(Ground.Get())) return FReply::Handled();
    FVector Center(0,0,300000);
    FString Site=GCReadyScene::Find(GetWorld(),1,Center);
    if(!Site.IsEmpty())Center.Z+=30.;
    else if(CVarCoastalMap.GetValueOnGameThread()!=0&&PrepareCoast(Center))Site=TEXT("Map_CoastalLandscape");
    else if(CVarCoastalMap.GetValueOnGameThread()!=0){Notice=TEXT("Kıyı yüklenemedi veya açık su bulunamadı. Kıyı haritasında GC.Coastal.Sea işareti gerekli.");return FReply::Handled();}
    Sea=GetWorld()->SpawnActor<AGArcadeSea>(AGArcadeSea::StaticClass(),Center,FRotator::ZeroRotator);
    if(!IsValid(Sea.Get())) {ReleaseCoast();Notice=TEXT("Deniz arenası başlatılamadı.");return FReply::Handled();}
    if(IsValid(Hangar.Get())) Hangar->SetPreviewVisible(false);
    ActiveSite=Site;
    if(!Site.IsEmpty())Sea->Tags.Add(TEXT("GC.ReadyScene"));
    if(Site.IsEmpty())if(auto* Landscape=GetWorld()->SpawnActor<AGArenaLandscape>(Center,FRotator::ZeroRotator))
    {
        SeaArena.Add(Landscape);
        Landscape->Build(1);
    }
    UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(Site.IsEmpty()&&Mesh)
    {
        auto Block=[this,Mesh,Base,Center](FVector Offset,FVector Scale,FLinearColor Color)
        {
            auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(Center+Offset,FRotator::ZeroRotator);
            if(!A) return;
            auto* C=A->GetStaticMeshComponent();
            C->SetMobility(EComponentMobility::Movable);
            C->SetStaticMesh(Mesh);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            if(Base)
            {
                auto* M=UMaterialInstanceDynamic::Create(Base,C);
                if(M){M->SetVectorParameterValue(TEXT("Color"),Color);C->SetMaterial(0,M);}
            }
            A->SetActorScale3D(Scale);
            SeaArena.Add(A);
        };
        Block(FVector(0,0,-80),FVector(150,150,1),FLinearColor(0.035f,0.15f,0.24f));
        for(float X:{-4500.f,4500.f}) for(float Y:{-4500.f,4500.f})
            Block(FVector(X,Y,0),FVector(1,1,1.5),FLinearColor(0.9f,0.52f,0.08f));
        const FLinearColor Concrete(0.25f,0.28f,0.29f), Sand(0.53f,0.46f,0.31f), Green(0.19f,0.31f,0.20f);
        Block(FVector(0,4200,-5),FVector(22,3,1),Concrete);
        Block(FVector(0,4550,0),FVector(34,5,1.2),Concrete);
        for(float X:{-800.f,0.f,800.f})
        {
            Block(FVector(X,3900,-10),FVector(2,6,0.8),Concrete);
            Block(FVector(X,4560,100),FVector(3,2,2),FLinearColor(0.46f,0.48f,0.49f));
        }
        for(float X:{-1000.f,-500.f,0.f,500.f,1000.f})
            Block(FVector(X,4060,65),FVector(0.22,0.22,0.8),FLinearColor(0.9f,0.52f,0.08f));
        Block(FVector(-3600,-3600,-20),FVector(12,10,1.4),Sand);
        Block(FVector(-3600,-3600,45),FVector(9,7,0.5),Green);
        Block(FVector(-3600,-3600,155),FVector(1.4,1.4,2),Concrete);
        Block(FVector(-3600,-3600,280),FVector(1.8,1.8,0.5),FLinearColor(0.85f,0.48f,0.12f));
        for(const FVector& P:AGArcadeSea::CoursePoints())
            Block(P+FVector(0,0,30),FVector(0.45,0.45,1.4),FLinearColor(0.95f,0.65f,0.1f));
        // Decorative shallow-water bands, beyond the navigable play area.
        for(int32 I=0;I<4;++I)
        {
            Block(FVector(0,-5200-I*520,-29),FVector(145,5,.018),FLinearColor(.035f+.012f*I,.15f+.025f*I,.24f+.025f*I));
            Block(FVector(-5200-I*520,0,-28),FVector(5,100,.018),FLinearColor(.035f+.012f*I,.15f+.025f*I,.24f+.025f*I));
        }
        for(int32 I=0;I<5;++I)
        {
            const float X=-1400.f+I*700.f;
            Block(FVector(X,4850,140),FVector(5.5,3.5,2.8),FLinearColor(.28f,.33f,.36f));
            Block(FVector(X,4850,286),FVector(5.8,3.8,.15),FLinearColor(.12f,.15f,.17f));
            Block(FVector(X,4668,100),FVector(2.7,.08,1.5),FLinearColor(.09f,.12f,.14f));
        }
        // Port facade bands and dock edge markings, entirely decorative.
        for(int32 I=0;I<5;++I)
        {
            const float X=-1400.f+I*700.f;
            Block(FVector(X,4665,225),FVector(4.5,.09,.55),FLinearColor(.12f,.29f,.37f));
        }
        Block(FVector(0,4050,48),FVector(21,.12,.04),FLinearColor(.88f,.64f,.16f));
        const FVector Dock=AGArcadeSea::DockPoint();
        for(float Side:{-1.f,1.f})
        {
            Block(Dock+FVector(Side*300,0,-24),FVector(0.12,6,0.06),FLinearColor(0.15f,0.8f,0.3f));
            Block(Dock+FVector(0,Side*300,-24),FVector(6,0.12,0.06),FLinearColor(0.15f,0.8f,0.3f));
        }
    }
    ArenaBots.Reset();ArenaBots.SetNum(7);
    ArenaBotDistance.Init(0.f,7);ArenaBotLastPosition.Init(Center,7);
    for(int32 I=0;I<7;++I)
    {
        auto* Demo=GetWorld()->SpawnActor<AGArcadeSea>(AGArcadeSea::StaticClass(),Center,FRotator::ZeroRotator);
        if(!Demo)continue;
        const float Phase=float(I)*2.f*PI/7.f;
        const float Radius=1800.f+float(I%3)*500.f;
        const FVector Initial=Center+FVector(FMath::Cos(Phase)*Radius,FMath::Sin(Phase)*Radius,0);
        if(!Site.IsEmpty())Demo->Tags.Add(TEXT("GC.ReadyScene"));
        Demo->SetDemoRoute(Phase,Radius);Demo->SetActorLocation(Initial);
        Demo->Tags.Add(FName(*FString::Printf(TEXT("GCArenaSlot%d"),I+1)));
        Demo->Tags.Add(I<3?FName(TEXT("GCBlueTeam")):FName(TEXT("GCRedTeam")));
        ArenaBots[I]=Demo;ArenaBotLastPosition[I]=Initial;SeaArena.Add(Demo);
    }
    auto* Rival=GetWorld()->SpawnActor<AGArcadeSea>(AGArcadeSea::StaticClass(),Center,FRotator::ZeroRotator);
    if(Rival)
    {
        Rival->Tags.Add(TEXT("GCSeaRival"));Rival->SetActorHiddenInGame(true);SeaArena.Add(Rival);
        Sea->OnMissionChanged.BindLambda([this]()
        {
            if(!IsValid(Sea.Get()))return;
            for(const auto& A:SeaArena)
                if(IsValid(A.Get())&&A->ActorHasTag(TEXT("GCSeaRival")))
                    if(auto* R=Cast<AGArcadeSea>(A.Get()))
                    {
                        if(!Sea->IsRegatta()){R->StopRegattaRival();R->SetActorHiddenInGame(true);}
                        else if(R->IsHidden()){R->StartRegattaRival(Sea->RegattaDifficulty());R->SetActorHiddenInGame(false);}
                    }
        });
    }
    CommandWidget->SetVisibility(EVisibility::Collapsed);
    Possess(Sea.Get());
    SetViewTarget(Sea.Get());
    SAssignNew(SeaHUD,SVerticalBox)
      + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(16)
      [SNew(SBorder).Padding(10)
        [SNew(SVerticalBox)
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text(FText::FromString(TEXT("KURGUSAL DENİZ ARENASI")))]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){return IsValid(Sea.Get())?FText::FromString(FString::Printf(TEXT("Hız: %d%% | Yön: %.0f°"),FMath::RoundToInt(Sea->SpeedPercent()*100),Sea->HeadingDegrees())):FText::GetEmpty();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SProgressBar).Percent_Lambda([this](){return IsValid(Sea.Get())?Sea->SpeedPercent():0.f;})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){return IsValid(Sea.Get())?FText::FromString(FString::Printf(TEXT("Gövde: %d%% | Çarpışma: %d"),FMath::RoundToInt(Sea->HullCondition()*100),Sea->ImpactCount())):FText::GetEmpty();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SProgressBar).Percent_Lambda([this](){return IsValid(Sea.Get())?Sea->HullCondition():0.f;})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){return IsValid(Sea.Get())?FText::FromString(FString::Printf(TEXT("Oturum rekorları: Parkur %d | Yanaşma %d"),Sea->BestCourseScore(),Sea->BestDockScore())):FText::GetEmpty();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text(FText::FromString(TEXT("W/S güç | A/D yön | V eksen | Space dur | C kamera | R sıfırla")))]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){return IsValid(Sea.Get())?FText::FromString(FString(TEXT("Kamera: "))+Sea->CameraName()):FText::GetEmpty();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){return IsValid(Sea.Get())?FText::FromString(FString(TEXT("Gemi: "))+Sea->ModelName()+TEXT(" | ")+(Sea->HasImportedVisual()?TEXT("Detaylı model"):TEXT("Geometrik prototip"))):FText::GetEmpty();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SHorizontalBox).Visibility_Lambda([this](){return bManagedArena?EVisibility::Collapsed:EVisibility::Visible;})
             + SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)
             [SNew(SButton).Text(FText::FromString(TEXT("Maris M-40"))).IsEnabled_Lambda([this](){return IsValid(Sea.Get())&&!Sea->MissionActive();}).OnClicked_Lambda([this](){if(IsValid(Sea.Get()))Sea->SelectModel(0);return FReply::Handled();})]
             + SHorizontalBox::Slot().AutoWidth()
             [SNew(SButton).Text(FText::FromString(TEXT("Maris M-70"))).IsEnabled_Lambda([this](){return IsValid(Sea.Get())&&!Sea->MissionActive();}).OnClicked_Lambda([this](){if(IsValid(Sea.Get()))Sea->SelectModel(1);return FReply::Handled();})]]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){
              if(!IsValid(Sea.Get())) return FText::GetEmpty();
              if(Sea->MissionMode()==0) return FText::FromString(TEXT("Serbest seyir"));
              if(Sea->MissionMode()==3)return FText::FromString(FString::Printf(TEXT("Filo rekabeti | Tur %d/5 | %d sn"),Sea->PointsPassed(),FMath::CeilToInt(Sea->TimeRemaining())));
              const TCHAR* Status=Sea->MissionWon()?TEXT("Tamamlandı"):Sea->MissionActive()?TEXT("Devam ediyor"):Sea->HullCondition()<=0.f?TEXT("Gemi devre dışı"):TEXT("Süre doldu");
              return FText::FromString(FString::Printf(TEXT("%s | %d/5 | Puan %d | %d sn"),Status,Sea->PointsPassed(),Sea->Score(),FMath::CeilToInt(Sea->TimeRemaining())));
          })]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SProgressBar).Percent_Lambda([this](){return IsValid(Sea.Get())&&Sea->MissionMode()==2?Sea->DockProgress():0.f;})
             .Visibility_Lambda([this](){return IsValid(Sea.Get())&&Sea->MissionMode()==2?EVisibility::Visible:EVisibility::Collapsed;})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Şamandıra parkuru"))).OnClicked_Lambda([this](){if(IsValid(Sea.Get()))Sea->StartCourse();return FReply::Handled();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Kolay yarış"))).OnClicked_Lambda([this](){if(IsValid(Sea.Get()))Sea->StartRegatta(0);return FReply::Handled();})]
            + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Normal yarış"))).OnClicked_Lambda([this](){if(IsValid(Sea.Get()))Sea->StartRegatta(1);return FReply::Handled();})]
            + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Zor yarış"))).OnClicked_Lambda([this](){if(IsValid(Sea.Get()))Sea->StartRegatta(2);return FReply::Handled();})]]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){
              if(!IsValid(Sea.Get())||!Sea->IsRegatta())return FText::GetEmpty();
              for(const auto& A:SeaArena)if(IsValid(A.Get())&&A->ActorHasTag(TEXT("GCSeaRival")))
                  if(auto* R=Cast<AGArcadeSea>(A.Get()))
                  {
                      const float P=Sea->PlayerFinishTime(),T=R->RivalTime();
                      const TCHAR* Result=P>0&&T>0?(FMath::IsNearlyEqual(P,T,0.1f)?TEXT("Berabere"):P<T?TEXT("Kazandın"):TEXT("Rakip kazandı")):!Sea->MissionActive()&&!Sea->MissionWon()?TEXT("Görev başarısız"):TEXT("Sonuç bekleniyor");
                      return FText::FromString(FString::Printf(TEXT("Rakip %d/5 | %s | Sen %.1f sn | Rakip %.1f sn | %s"),R->RivalPoints(),R->RivalStatus(),P,T,Result));
                  }
              return FText::FromString(TEXT("Rakip başlatılamadı"));
          })]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Filo rekabeti"))).OnClicked_Lambda([this](){if(IsValid(Sea.Get()))Sea->StartFleetContest();return FReply::Handled();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SVerticalBox).Visibility_Lambda([this](){return IsValid(Sea.Get())&&Sea->MissionMode()==3?EVisibility::Visible:EVisibility::Collapsed;})
            + SVerticalBox::Slot().AutoHeight()
            [SNew(STextBlock).Text_Lambda([this](){return IsValid(Sea.Get())?FText::FromString(FString::Printf(TEXT("Sen %d | Rakip %d | Jeton %d/4 | Rezerv %d/2"),Sea->FleetPoints(),Sea->FleetOpponentPoints(),Sea->FleetTokens(),Sea->FleetReserve())):FText::GetEmpty();})]
            + SVerticalBox::Slot().AutoHeight()
            [SNew(STextBlock).Text_Lambda([this](){return IsValid(Sea.Get())?FText::FromString(Sea->FleetNotice()):FText::GetEmpty();})]
            + SVerticalBox::Slot().AutoHeight()
            [SNew(SHorizontalBox)
              + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Puan topla"))).IsEnabled_Lambda([this](){return IsValid(Sea.Get())&&Sea->MissionActive();}).OnClicked_Lambda([this](){if(IsValid(Sea.Get()))Sea->FleetChoice(0);return FReply::Handled();})]
              + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Rezerv"))).IsEnabled_Lambda([this](){return IsValid(Sea.Get())&&Sea->MissionActive();}).OnClicked_Lambda([this](){if(IsValid(Sea.Get()))Sea->FleetChoice(1);return FReply::Handled();})]
              + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Yenile"))).IsEnabled_Lambda([this](){return IsValid(Sea.Get())&&Sea->MissionActive();}).OnClicked_Lambda([this](){if(IsValid(Sea.Get()))Sea->FleetChoice(2);return FReply::Handled();})]]]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Limana yanaşma"))).OnClicked_Lambda([this](){if(IsValid(Sea.Get()))Sea->StartDocking();return FReply::Handled();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Değişken görev"))).OnClicked_Lambda([this](){if(IsValid(Sea.Get()))Sea->StartVariableChallenge(FMath::Rand());return FReply::Handled();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){return IsValid(Sea.Get())?FText::FromString(Sea->ScenarioName()):FText::GetEmpty();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Serbest seyir"))).OnClicked_Lambda([this](){if(IsValid(Sea.Get()))Sea->FreeSailing();return FReply::Handled();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Kamera değiştir"))).OnClicked_Lambda([this](){if(IsValid(Sea.Get()))Sea->CycleCamera();return FReply::Handled();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Komuta merkezine dön"))).OnClicked(FOnClicked::CreateUObject(this,&AGCommandController::StopSea))]]];
    GEngine->GameViewport->AddViewportWidgetContent(SeaHUD.ToSharedRef(),30);
    FInputModeGameAndUI Mode;
    Mode.SetHideCursorDuringCapture(false);
    SetInputMode(Mode);
    bShowMouseCursor=true;
    return FReply::Handled();
}
FReply AGCommandController::StopSea()
{
    CloseArenaSession();
    if(SeaHUD.IsValid()&&GEngine&&GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(SeaHUD.ToSharedRef());
    SeaHUD.Reset();
    UnPossess();
    SetViewTarget(this);
    if(IsValid(Sea.Get())) { Sea->SetActorTickEnabled(false); Sea->Destroy(); }
    Sea=nullptr;
    for(const auto& A:SeaArena) if(IsValid(A.Get())) { A->SetActorTickEnabled(false); A->Destroy(); }
    SeaArena.Reset();
    if(CommandWidget.IsValid())
    {
        CommandWidget->SetVisibility(EVisibility::Visible);
        FInputModeUIOnly Mode;
        Mode.SetWidgetToFocus(CommandWidget);
        SetInputMode(Mode);
    }
    bShowMouseCursor=true;
    Refresh();
    return FReply::Handled();
}

FReply AGCommandController::StartGround()
{
    if(!Campaign.Contains(SelectedCode)){Notice=TEXT("Önce ülkenizi seçin.");return FReply::Handled();}
    if(!GetWorld()||!GEngine||!GEngine->GameViewport||!CommandWidget.IsValid()||IsValid(Ground.Get())||IsValid(Sea.Get())||IsValid(Flight.Get())) return FReply::Handled();
    FVector Center(0,0,400000);
    const FString Site=GCReadyScene::Find(GetWorld(),2,Center);
    Ground=GetWorld()->SpawnActor<AGArcadeGround>(AGArcadeGround::StaticClass(),Center,FRotator::ZeroRotator);
    if(!IsValid(Ground.Get())) return FReply::Handled();
    if(IsValid(Hangar.Get())) Hangar->SetPreviewVisible(false);
    ActiveSite=Site;
    if(!Site.IsEmpty())Ground->Tags.Add(TEXT("GC.ReadyScene"));
    if(Site.IsEmpty())if(auto* Landscape=GetWorld()->SpawnActor<AGArenaLandscape>(Center,FRotator::ZeroRotator))
    {
        GroundArena.Add(Landscape);
        Landscape->Build(2);
    }
    UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(Site.IsEmpty()&&Mesh)
    {
        auto Block=[this,Mesh,Base,Center](FVector Offset,FVector Scale,FLinearColor Color)
        {
            auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(Center+Offset,FRotator::ZeroRotator);
            if(!A)return;
            auto* C=A->GetStaticMeshComponent();
            C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            if(Base){auto* M=UMaterialInstanceDynamic::Create(Base,C);if(M){M->SetVectorParameterValue(TEXT("Color"),Color);C->SetMaterial(0,M);}}
            A->SetActorScale3D(Scale);GroundArena.Add(A);
        };
        Block(FVector(0,0,-120),FVector(100,100,1),FLinearColor(0.27f,0.31f,0.22f));
        Block(FVector(0,0,-67),FVector(90,9,0.06),FLinearColor(0.12f,0.13f,0.14f));
        Block(FVector(0,0,-67),FVector(9,90,0.06),FLinearColor(0.12f,0.13f,0.14f));
        // Road markings and perimeter scenery stay outside the scoring/collision areas.
        for(int32 I=-8;I<=8;++I)
        {
            if(I==0)continue;
            Block(FVector(I*500,0,-61),FVector(2.5,.10,.025),FLinearColor(.78f,.76f,.62f));
            Block(FVector(0,I*500,-61),FVector(.10,2.5,.025),FLinearColor(.78f,.76f,.62f));
        }
        for(float Side:{-1.f,1.f})
            for(int32 I=0;I<6;++I)
            {
                const float X=-4000.f+I*1600.f;
                Block(FVector(X,Side*5100,110),FVector(9,7,3.6),FLinearColor(.33f,.35f,.31f));
                Block(FVector(X,Side*5100,300),FVector(9.4,7.4,.22),FLinearColor(.15f,.18f,.19f));
            }
        // Road edges and simple contrasting warehouse facades.
        for(float Side:{-1.f,1.f})
        {
            for(int32 I=0;I<6;++I)
            {
                const float X=-4000.f+I*1600.f;
                Block(FVector(X,Side*4750,110),FVector(5,.1,1.7),FLinearColor(.13f,.19f,.22f));
            }
            for(float Sign:{-1.f,1.f})
            {
                Block(FVector(Sign*2475,Side*445,-61),FVector(40.5,.075,.02),FLinearColor(.70f,.72f,.66f));
                Block(FVector(Side*445,Sign*2475,-61),FVector(.075,40.5,.02),FLinearColor(.70f,.72f,.66f));
            }
        }
        for(const FVector& P:AGArcadeGround::Stops()) Block(P+FVector(0,0,-60),FVector(6,6,0.1),FLinearColor(0.8f,0.55f,0.1f));
        Block(AGArcadeGround::Garage()+FVector(0,0,-60),FVector(7,7,0.1),FLinearColor(0.15f,0.65f,0.25f));
        for(const FVector& P:AGArcadeGround::ContestZones())
            Block(P+FVector(0,0,-56),FVector(7,7,0.06),FLinearColor(0.12f,0.40f,0.85f));
        for(const FVector& O:AGArcadeGround::Obstacles())
            Block(O+FVector(0,0,20),FVector(3.5,3.5,1.8),FLinearColor(0.5f,0.35f,0.16f));
    }
    ArenaBots.Reset();ArenaBots.SetNum(7);
    ArenaBotDistance.Init(0.f,7);ArenaBotLastPosition.Init(Center,7);
    for(int32 I=0;I<7;++I)
    {
        auto* Demo=GetWorld()->SpawnActor<AGArcadeGround>(AGArcadeGround::StaticClass(),Center,FRotator::ZeroRotator);
        if(!Demo)continue;
        const float Phase=float(I)*2.f*PI/7.f;
        const float Radius=3600.f+float(I%3)*200.f;
        const FVector Initial=Center+FVector(FMath::Cos(Phase)*Radius,FMath::Sin(Phase)*Radius,0);
        if(!Site.IsEmpty())Demo->Tags.Add(TEXT("GC.ReadyScene"));
        Demo->SetDemoRoute(Phase,Radius);Demo->SetActorLocation(Initial);
        Demo->Tags.Add(FName(*FString::Printf(TEXT("GCArenaSlot%d"),I+1)));
        Demo->Tags.Add(I<3?FName(TEXT("GCBlueTeam")):FName(TEXT("GCRedTeam")));
        ArenaBots[I]=Demo;ArenaBotLastPosition[I]=Initial;GroundArena.Add(Demo);
    }
    auto* Rival=GetWorld()->SpawnActor<AGArcadeGround>(AGArcadeGround::StaticClass(),Center,FRotator::ZeroRotator);
    if(Rival)
    {
        Rival->Tags.Add(TEXT("GCGroundRival"));Rival->SetActorHiddenInGame(true);GroundArena.Add(Rival);
        Ground->OnRallyChanged.BindLambda([this]()
        {
            if(!IsValid(Ground.Get()))return;
            for(const auto& A:GroundArena)
                if(IsValid(A.Get())&&A->ActorHasTag(TEXT("GCGroundRival")))
                    if(auto* R=Cast<AGArcadeGround>(A.Get()))
                    {
                        if(!Ground->IsRally()){R->StopRallyRival();R->SetActorHiddenInGame(true);}
                        else if(R->IsHidden()){R->StartRallyRival(Ground->RallyDifficulty());R->SetActorHiddenInGame(false);}
                    }
        });
    }
    CommandWidget->SetVisibility(EVisibility::Collapsed);
    Possess(Ground.Get());SetViewTarget(Ground.Get());
    SAssignNew(GroundHUD,SVerticalBox)
    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(16)
    [SNew(SBorder).Padding(10)
      [SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("KARA ARENASI")))]
        + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("W/S sürüş | A/D gövde | Q/E üst | V eksen | Z/X ayrım | C kamera")))]
        + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text_Lambda([this](){
            if(!IsValid(Ground.Get()))return FText::GetEmpty();
            const TCHAR* Status=Ground->Mode()==0?TEXT("Serbest sürüş"):Ground->Won()?TEXT("Tamamlandı"):Ground->Active()?TEXT("Devam ediyor"):TEXT("Başarısız");
            return FText::FromString(FString::Printf(TEXT("%s | Hız %d%% | Nokta %d | Süre %d sn"),Status,FMath::RoundToInt(Ground->SpeedPercent()*100),Ground->Progress(),FMath::CeilToInt(Ground->TimeLeft())));
        })]
        + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text_Lambda([this](){
            if(!IsValid(Ground.Get()))return FText::GetEmpty();
            return FText::FromString(FString::Printf(TEXT("%s | %s | Puan %d | Çarpışma %d"),Ground->VehicleName(),Ground->OnRoad()?TEXT("Yol"):TEXT("Arazi"),Ground->Score(),Ground->CollisionCount()));
        })]
        + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text_Lambda([this](){return IsValid(Ground.Get())?FText::FromString(Ground->HasImportedVisual()?TEXT("Detaylı model"):TEXT("Geometrik prototip")):FText::GetEmpty();})]
        + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("Araç kondisyonu")))]
        + SVerticalBox::Slot().AutoHeight()[SNew(SProgressBar).Percent_Lambda([this](){return IsValid(Ground.Get())?Ground->VehicleCondition():0.f;})]
        + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text_Lambda([this](){
            return IsValid(Ground.Get())&&Ground->Mode()!=0&&Ground->Mode()!=3&&!Ground->Active()&&!Ground->Won()?FText::FromString(Ground->FailureReason()):FText::GetEmpty();
        })]
        + SVerticalBox::Slot().AutoHeight()
        [SNew(SHorizontalBox).Visibility_Lambda([this](){return bManagedArena?EVisibility::Collapsed:EVisibility::Visible;})
          + SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)[SNew(SButton).Text(FText::FromString(TEXT("Terra T-60"))).IsEnabled_Lambda([this](){return IsValid(Ground.Get())&&!Ground->Active();}).OnClicked_Lambda([this](){if(IsValid(Ground.Get()))Ground->SelectVehicle(0);return FReply::Handled();})]
          + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Terra T-80"))).IsEnabled_Lambda([this](){return IsValid(Ground.Get())&&!Ground->Active();}).OnClicked_Lambda([this](){if(IsValid(Ground.Get()))Ground->SelectVehicle(1);return FReply::Handled();})]]
        + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("Yük kondisyonu")))]
        + SVerticalBox::Slot().AutoHeight()[SNew(SProgressBar).Percent_Lambda([this](){return IsValid(Ground.Get())?Ground->CargoCondition():0.f;})]
        + SVerticalBox::Slot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("Teslimat görevi"))).OnClicked_Lambda([this](){if(IsValid(Ground.Get()))Ground->StartDelivery();return FReply::Handled();})]
        + SVerticalBox::Slot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("Sürüş parkuru"))).OnClicked_Lambda([this](){if(IsValid(Ground.Get()))Ground->StartTrial();return FReply::Handled();})]
        + SVerticalBox::Slot().AutoHeight()
        [SNew(SHorizontalBox)
          + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Kolay ralli"))).OnClicked_Lambda([this](){if(IsValid(Ground.Get()))Ground->StartRally(0);return FReply::Handled();})]
          + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Normal ralli"))).OnClicked_Lambda([this](){if(IsValid(Ground.Get()))Ground->StartRally(1);return FReply::Handled();})]
          + SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Zor ralli"))).OnClicked_Lambda([this](){if(IsValid(Ground.Get()))Ground->StartRally(2);return FReply::Handled();})]]
        + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text_Lambda([this](){
            if(!IsValid(Ground.Get())||!Ground->IsRally())return FText::GetEmpty();
            for(const auto& A:GroundArena)if(IsValid(A.Get())&&A->ActorHasTag(TEXT("GCGroundRival")))
                if(auto* R=Cast<AGArcadeGround>(A.Get()))
                {
                    const float P=Ground->PlayerFinishTime(),T=R->RivalFinishTime();
                    const TCHAR* Result=P>0.f&&T>0.f?(FMath::IsNearlyEqual(P,T,0.1f)?TEXT("Berabere"):P<T?TEXT("Kazandın"):TEXT("Rakip kazandı")):!Ground->Active()&&!Ground->Won()?TEXT("Görev başarısız"):TEXT("Yarış sonucu bekleniyor");
                    return FText::FromString(FString::Printf(TEXT("Rakip %d/4 | Sen %.1f sn | Rakip %.1f sn | %s"),R->RivalProgress(),P,T,Result));
                }
            return FText::FromString(TEXT("Rakip başlatılamadı"));
        })]
        + SVerticalBox::Slot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("Bölge puan rekabeti"))).OnClicked_Lambda([this](){if(IsValid(Ground.Get()))Ground->StartZoneContest();return FReply::Handled();})]
        + SVerticalBox::Slot().AutoHeight()
        [SNew(SVerticalBox).Visibility_Lambda([this](){return IsValid(Ground.Get())&&Ground->Mode()==3?EVisibility::Visible:EVisibility::Collapsed;})
          + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text_Lambda([this](){
              if(!IsValid(Ground.Get()))return FText::GetEmpty();
              return FText::FromString(FString::Printf(TEXT("Bölge %d/3 | Sen %d | Rakip %d"),Ground->ZoneIndex(),Ground->Score(),Ground->RivalZoneScore()));
          })]
          + SVerticalBox::Slot().AutoHeight()[SNew(SProgressBar).Percent_Lambda([this](){return IsValid(Ground.Get())?Ground->ZoneHold():0.f;})]
          + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text_Lambda([this](){return IsValid(Ground.Get())?FText::FromString(Ground->ZoneResult()):FText::GetEmpty();})]]
        + SVerticalBox::Slot().AutoHeight()
          [SNew(SButton).Text(FText::FromString(TEXT("Değişken görev"))).OnClicked_Lambda([this](){if(IsValid(Ground.Get()))Ground->StartVariableChallenge(FMath::Rand());return FReply::Handled();})]
          + SVerticalBox::Slot().AutoHeight()
          [SNew(STextBlock).Text_Lambda([this](){return IsValid(Ground.Get())?FText::FromString(Ground->ScenarioName()):FText::GetEmpty();})]
          + SVerticalBox::Slot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("Serbest sürüş"))).OnClicked_Lambda([this](){if(IsValid(Ground.Get()))Ground->FreeDrive();return FReply::Handled();})]
        + SVerticalBox::Slot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("Komuta merkezine dön"))).OnClicked(FOnClicked::CreateUObject(this,&AGCommandController::StopGround))]]];
    GEngine->GameViewport->AddViewportWidgetContent(GroundHUD.ToSharedRef(),30);
    FInputModeGameAndUI Mode;Mode.SetHideCursorDuringCapture(false);SetInputMode(Mode);bShowMouseCursor=true;
    return FReply::Handled();
}
FReply AGCommandController::StopGround()
{
    CloseArenaSession();
    if(GroundHUD.IsValid()&&GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(GroundHUD.ToSharedRef());
    GroundHUD.Reset();UnPossess();
    SetViewTarget(this);
    if(IsValid(Ground.Get())) { Ground->SetActorTickEnabled(false); Ground->Destroy(); }
    Ground=nullptr;
    for(const auto& A:GroundArena) if(IsValid(A.Get())) { A->SetActorTickEnabled(false); A->Destroy(); }
    GroundArena.Reset();
    if(CommandWidget.IsValid()){CommandWidget->SetVisibility(EVisibility::Visible);FInputModeUIOnly Mode;Mode.SetWidgetToFocus(CommandWidget);SetInputMode(Mode);}
    bShowMouseCursor=true;Refresh();return FReply::Handled();
}

void AGCommandController::ShowSandbox()
{
    Details->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("AETHERIA REPUBLIC | Aether City"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",22))];
    Details->AddSlot().AutoHeight().Padding(0,8)[SNew(STextBlock).Text(FText::FromString(TEXT("Kurgusal ada • Normal kampanyadan bağımsız sandbox")))];
    Details->AddSlot().AutoHeight().Padding(0,8)[SNew(SBox).HeightOverride(300)[SNew(SGAetheriaMap)]];
    Details->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("Sarı: Aether City | Yeşil: sivil gelişim bölgeleri | Şematik harita")))];
    Details->AddSlot().AutoHeight().Padding(0,8)[SNew(STextBlock).Text_Lambda([this](){return FText::FromString(FString::Printf(TEXT("Gün %d | Hazine %lld | Kaynak %lld | Tesis %d | Bekleyen %d | Araştırma %d"),Sandbox.Day,static_cast<long long>(Sandbox.Money),static_cast<long long>(Sandbox.Resources),Sandbox.Facilities,Sandbox.Pending,Sandbox.Research));})];
    Details->AddSlot().AutoHeight().Padding(0,8)[SNew(STextBlock).Text_Lambda([this](){return FText::FromString(FString::Printf(TEXT("God Mode: %s | İnşaat: %s | Üretim: %s"),Sandbox.bGod?TEXT("Açık"):TEXT("Kapalı"),Sandbox.bInstantBuild?TEXT("Anında"):TEXT("Normal"),Sandbox.bInstantProduction?TEXT("Hızlı"):TEXT("Normal")));})];
    Details->AddSlot().AutoHeight().Padding(0,8)[SNew(SButton).Text(FText::FromString(TEXT("Tesis kur"))).OnClicked_Lambda([this](){Notice=Sandbox.Build()?TEXT("İnşaat emri kabul edildi."):TEXT("Tesis sınırı veya kaynak yetersiz.");return FReply::Handled();})];
    Details->AddSlot().AutoHeight().Padding(0,8)[SAssignNew(SandboxConsole,SEditableTextBox).HintText(FText::FromString(TEXT("F10 | HELP | Komut yaz ve Enter'a bas"))).OnTextCommitted_Lambda([this](const FText& Value,ETextCommit::Type Commit){if(Commit==ETextCommit::OnEnter)Notice=Sandbox.Execute(Value.ToString());})];
    Details->AddSlot().AutoHeight().Padding(0,8)[SNew(SButton).Text(FText::FromString(TEXT("Normal kampanyaya dön"))).OnClicked_Lambda([this](){bSandboxView=false;Refresh();return FReply::Handled();})];
}

bool AGCommandController::OpenSandboxConsole()
{
    if(!bSandboxView||!CommandWidget.IsValid()||IsValid(Flight.Get())||IsValid(Sea.Get())||IsValid(Ground.Get()))return false;
    if(!SandboxConsole.IsValid())Refresh();
    if(!SandboxConsole.IsValid())return false;
    FSlateApplication::Get().SetKeyboardFocus(SandboxConsole,EFocusCause::SetDirectly);
    return true;
}

void AGCommandController::ShowCountryProfile()
{
    const auto* P=Campaign.Find(PartnerCode);
    if(!P)return;
    Details->AddSlot().AutoHeight().Padding(0,14)[SNew(STextBlock).Text(FText::FromString(CountryLabel(PartnerCode)+TEXT(" | Ülke profili"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",24))];
    Details->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("Kurgusal oyun göstergeleri • gerçek ülke verileri değildir")))];
    auto Bar=[this](const FString& Label,int32 Value,FLinearColor Color)
    {
        const int32 V=FMath::Clamp(Value,0,100);
        Details->AddSlot().AutoHeight().Padding(0,5)
        [SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(170)[SNew(STextBlock).Text(FText::FromString(Label))]]
            +SHorizontalBox::Slot().FillWidth(1).Padding(8,0)[SNew(SProgressBar).Percent(float(V)/100.f).FillColorAndOpacity(Color)]
            +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d%%"),V))) ]];
    };
    const FLinearColor Blue(.13f,.55f,.82f),Green(.19f,.72f,.45f),Red(.85f,.25f,.2f);
    Bar(TEXT("Zenginlik"),int32(FMath::Clamp<int64>(P->Treasury/10000,0,100)),Blue);
    Bar(TEXT("Hammadde"),int32(FMath::Clamp<int64>(P->Materials/20,0,100)),Blue);
    Bar(TEXT("Maden kapasitesi"),P->Infrastructure,Blue);
    Bar(TEXT("Tarım"),FMath::Clamp(P->Farms,0,20)*5,Blue);
    Bar(TEXT("Teknoloji"),P->Education,Blue);
    const int32 Trust=Diplomacy.Get(SelectedCode,PartnerCode).Trust;
    if(SelectedCode!=PartnerCode)Bar(TEXT("Bizim ilişkimiz"),Trust,Trust>=40?Green:Red);
    Details->AddSlot().AutoHeight().Padding(0,8)[SNew(SButton).Text(FText::FromString(TEXT("Ticaret ekranına git"))).IsEnabled(SelectedCode!=PartnerCode&&Trust>=40).OnClicked_Lambda([this](){bNewsView=false;bDiplomacyView=false;bTradeView=true;Refresh();return FReply::Handled();})];
    ShowCountryTransactions();
    if(CountryTransactionTab==2)ShowDebtLedger(PartnerCode);
    TArray<FString> Keys;Campaign.GetKeys(Keys);Keys.Remove(PartnerCode);
    Keys.Sort([this](const FString& A,const FString& B){const int32 X=Diplomacy.Get(PartnerCode,A).Trust,Y=Diplomacy.Get(PartnerCode,B).Trust;return X==Y?A<B:X>Y;});
    Details->AddSlot().AutoHeight().Padding(0,12)[SNew(STextBlock).Text(FText::FromString(TEXT("En iyi 5 ilişki"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",18))];
    for(int32 I=0;I<FMath::Min(5,Keys.Num());++I)Bar(CountryLabel(Keys[I]),Diplomacy.Get(PartnerCode,Keys[I]).Trust,Green);
    Details->AddSlot().AutoHeight().Padding(0,12)[SNew(STextBlock).Text(FText::FromString(TEXT("En düşük 5 ilişki"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",18))];
    for(int32 I=0;I<FMath::Min(5,Keys.Num());++I){const FString& K=Keys[Keys.Num()-1-I];Bar(CountryLabel(K),Diplomacy.Get(PartnerCode,K).Trust,Red);}
}
void AGCommandController::AdvanceAidRequests()
{
    const auto* SelectedCountryState=Campaign.Find(SelectedCode);if(!SelectedCountryState)return;
    TArray<FString> Expired;
    for(const auto& R:AidRequests)if(SelectedCountryState->Day>R.Value+5)Expired.Add(R.Key);
    for(const auto& K:Expired){AidRequests.Remove(K);Diplomacy.AdjustTrust(SelectedCode,K,-2);RecordEvent(CountryLabel(K)+TEXT(" yardım talebine yanıt alamadı."),K,SelectedCode);}
    TArray<FString> Keys;Campaign.GetKeys(Keys);Keys.Sort();
    // Fictional economic stress and relations only; no real-world capabilities.
    if(Keys.Num()>2&&SelectedCountryState->Day%3==0)
    {
        FRandomStream RNG(SelectedCountryState->Day*31);
        const FString A=Keys[RNG.RandRange(0,Keys.Num()-1)],B=Keys[RNG.RandRange(0,Keys.Num()-1)];
        if(A!=B&&A!=SelectedCode&&B!=SelectedCode){Diplomacy.AdjustTrust(A,B,-12);RecordEvent(CountryLabel(A)+TEXT(" ile ")+CountryLabel(B)+TEXT(" arasında kurgusal ticaret anlaşmazlığı çıktı."),A,B);}
    }
    // Independent civilian relief decisions between non-player entities.
    if(SelectedCountryState->Day%3==0)
    {
        for(const auto& Recipient:Keys)
        {
            if(Recipient==SelectedCode)continue;
            bool bStress=false;
            for(const auto& Other:Keys)if(Other!=Recipient&&Diplomacy.Get(Recipient,Other).Trust<40){bStress=true;break;}
            if(!bStress)continue;
            if(LastAidDay.Contains(Recipient)&&SelectedCountryState->Day-LastAidDay.FindRef(Recipient)<10)continue;
            FString Donor;int32 Best=59;
            for(const auto& Candidate:Keys)
            {
                if(Candidate==Recipient||Candidate==SelectedCode)continue;
                const int32 Trust=Diplomacy.Get(Recipient,Candidate).Trust;
                if(Trust>Best){Donor=Candidate;Best=Trust;}
            }
            if(Donor.IsEmpty())continue;
            auto& From=Campaign.FindChecked(Donor);auto& To=Campaign.FindChecked(Recipient);
            RecordEvent(CountryLabel(Recipient)+TEXT(", ")+CountryLabel(Donor)+TEXT(" ülkesinden ekonomik yardım istedi."),Recipient,Donor);
            if(From.Treasury>=30000&&To.Treasury<=1000000000000000LL-5000)
            {
                From.Treasury-=5000;To.Treasury+=5000;
                Diplomacy.AdjustTrust(Recipient,Donor,4);
                RecordEvent(CountryLabel(Donor)+TEXT(", ")+CountryLabel(Recipient)+TEXT(" ülkesine 5.000 kredi yardım sağladı (+4 güven)."),Recipient,Donor);
            }
            else
            {
                Diplomacy.AdjustTrust(Recipient,Donor,-2);
                RecordEvent(CountryLabel(Donor)+TEXT(", ")+CountryLabel(Recipient)+TEXT(" ülkesinin yardım talebini reddetti (-2 güven)."),Recipient,Donor);
            }
            // Record independent relief separately unless a player request is eligible.
            if(Diplomacy.Get(Recipient,SelectedCode).Trust<60)LastAidDay.Add(Recipient,SelectedCountryState->Day);
            break;
        }
    }
    for(const auto& K:Keys)
    {
        if(K==SelectedCode||AidRequests.Contains(K)||Diplomacy.Get(K,SelectedCode).Trust<60||AidRequests.Num()>=3)continue;
        if(LastAidDay.Contains(K)&&SelectedCountryState->Day-LastAidDay.FindRef(K)<10)continue;
        bool bTension=false;
        for(const auto& E:Keys)if(E!=K&&E!=SelectedCode&&Diplomacy.Get(K,E).Trust<40){bTension=true;break;}
        if(!bTension)continue;
        AidRequests.Add(K,SelectedCountryState->Day);LastAidDay.Add(K,SelectedCountryState->Day);
        RecordEvent(CountryLabel(K)+TEXT(", ")+CountryLabel(SelectedCode)+TEXT(" ülkesinden ekonomik yardım talep etti."),K,SelectedCode);
    }
}
void AGCommandController::ResolveAid(const FString& Requester,int32 Choice)
{
    if(!AidRequests.Contains(Requester)||Requester==SelectedCode)return;
    auto* P=Campaign.Find(SelectedCode);auto* R=Campaign.Find(Requester);
    if(!P||!R||Choice<0||Choice>3)return;
    if(Choice==0){if(P->Treasury<10000||R->Treasury>1000000000000000LL-10000)return;P->Treasury-=10000;R->Treasury+=10000;}
    if(Choice==1){if(P->Materials<50||R->Materials>1000000000000000LL-50)return;P->Materials-=50;R->Materials+=50;}
    if(Choice==2){if(P->ConsumerGoods<25||R->ConsumerGoods>1000000000000000LL-25)return;P->ConsumerGoods-=25;R->ConsumerGoods+=25;}
    AidRequests.Remove(Requester);
    Diplomacy.AdjustTrust(SelectedCode,Requester,Choice==3?-5:8);
    const TCHAR* Outcomes[]={TEXT("10.000 kredi gönderdi (+8 güven)."),TEXT("50 hammadde gönderdi (+8 güven)."),TEXT("25 sivil ekipman gönderdi (+8 güven)."),TEXT("yardım talebini reddetti (-5 güven).")};
    RecordEvent(CountryLabel(SelectedCode)+TEXT(" / ")+CountryLabel(Requester)+TEXT(": ")+Outcomes[Choice],Requester,SelectedCode);
    Refresh();
}
void AGCommandController::ShowNews()
{
    Details->AddSlot().AutoHeight().Padding(0,12)[SNew(STextBlock).Text(FText::FromString(TEXT("NEWS | Dünya gündemi"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",30))];
    Details->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("Kurgusal senaryo • Yardım talepleri 5 gün geçerlidir.")))];
    for(const auto& R:AidRequests)
    {
        const FString K=R.Key;
        Details->AddSlot().AutoHeight().Padding(0,12)[SNew(STextBlock).Text(FText::FromString(CountryLabel(K)+TEXT(" yardım talep ediyor"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",20))];
        auto Row=SNew(SHorizontalBox);
        const TCHAR* Labels[]={TEXT("10.000 kredi"),TEXT("50 hammadde"),TEXT("25 sivil ekipman"),TEXT("Reddet")};
        for(int32 I=0;I<4;++I)Row->AddSlot().AutoWidth().Padding(0,0,6,0)[SNew(SButton).Text(FText::FromString(Labels[I])).IsEnabled_Lambda([this,I](){const auto* P=Campaign.Find(SelectedCode);return P&&(I==0?P->Treasury>=10000:I==1?P->Materials>=50:I==2?P->ConsumerGoods>=25:true);}).OnClicked_Lambda([this,K,I](){ResolveAid(K,I);return FReply::Handled();})];
        Details->AddSlot().AutoHeight()[Row];
    }
    Details->AddSlot().AutoHeight().Padding(0,16)[SNew(STextBlock).Text(FText::FromString(TEXT("Son olaylar"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",21))];
    for(const auto& E:EventLog)Details->AddSlot().AutoHeight().Padding(0,6)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(E))];
}

void AGCommandController::ShowDebtLedger(const FString& Country)
{
    if(!Campaign.Contains(Country))return;
    int64 Borrowed=0,Lent=0;
    TArray<FString> Rows;
    TArray<FString> Keys;Diplomacy.DebtEntries().GetKeys(Keys);Keys.Sort();
    for(const auto& K:Keys)
    {
        FString A,B;if(!K.Split(TEXT("|"),&A,&B))continue;
        const int64 Amount=Diplomacy.DebtEntries().FindChecked(K);
        if(A==Country){Borrowed+=Amount;Rows.Add(CountryLabel(B)+TEXT(" | Borç: ")+FText::AsNumber(Amount).ToString());}
        if(B==Country){Lent+=Amount;Rows.Add(CountryLabel(A)+TEXT(" | Alacak: ")+FText::AsNumber(Amount).ToString());}
    }
    Details->AddSlot().AutoHeight().Padding(0,12)[SNew(STextBlock).Text(FText::FromString(CountryLabel(Country)+TEXT(" | Borç ve alacaklar"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",21))];
    Details->AddSlot().AutoHeight().Padding(0,4)[SNew(STextBlock).Text(FText::FromString(TEXT("Toplam borç: ")+FText::AsNumber(Borrowed).ToString()+TEXT(" | Toplam alacak: ")+FText::AsNumber(Lent).ToString()+TEXT(" kredi")))];
    if(Rows.IsEmpty())Details->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("Kayıtlı borç veya alacak yok.")))];
    for(const auto& Row:Rows)Details->AddSlot().AutoHeight().Padding(0,4)[SNew(STextBlock).Text(FText::FromString(Row))];
}
void AGCommandController::ShowCountryTransactions()
{
    const auto* P=Campaign.Find(PartnerCode);if(!P)return;
    auto Tabs=SNew(SHorizontalBox);
    const TCHAR* Titles[]={TEXT("Kaynak"),TEXT("Teknoloji"),TEXT("Finans")};
    for(int32 I=0;I<3;++I)Tabs->AddSlot().FillWidth(1).Padding(0,0,6,0)[SNew(SButton).Text(FText::FromString(Titles[I])).IsEnabled(CountryTransactionTab!=I).OnClicked_Lambda([this,I](){CountryTransactionTab=I;Refresh();return FReply::Handled();})];
    Details->AddSlot().AutoHeight().Padding(0,12)[Tabs];
    auto Line=[this](const FString& V){Details->AddSlot().AutoHeight().Padding(0,5)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(V))];};
    if(CountryTransactionTab==0)
    {
        Line(TEXT("Gıda stoku: ")+FText::AsNumber(P->Food).ToString());
        Line(TEXT("Hammadde stoku: ")+FText::AsNumber(P->Materials).ToString());
        Line(TEXT("Tüketim ürünü stoku: ")+FText::AsNumber(P->ConsumerGoods).ToString());
        if(SelectedCode!=PartnerCode)
            Details->AddSlot().AutoHeight().Padding(0,6)[SNew(SButton).Text(FText::FromString(TEXT("Satın alma / satış talebi"))).IsEnabled(Diplomacy.Get(SelectedCode,PartnerCode).Trust>=40).OnClicked_Lambda([this](){bSell=false;bDiplomacyView=false;bTradeView=true;bNewsView=false;Refresh();return FReply::Handled();})];
    }
    else if(CountryTransactionTab==1)
    {
        Line(FString::Printf(TEXT("Eğitim: %d / 100 | Altyapı: %d / 100 | Gelişim: %d / 100"),P->Education,P->Infrastructure,P->Development));
        Line(TEXT("Bağımsız teknoloji lisansları henüz etkin değil."));
    }
    else
    {
        Line(TEXT("Hazine: ")+FText::AsNumber(P->Treasury).ToString()+TEXT(" kredi"));
        if(SelectedCode==PartnerCode)return;
        Line(TEXT("Faizsiz oyun kredileri; tutar girip işlem talebi gönderin. Borçlar geri ödenene kadar kayıtta kalır."));
        Details->AddSlot().AutoHeight().Padding(0,8)[SNew(SSpinBox<int32>).MinValue(1).MaxValue(1000000000).Value_Lambda([this](){return FinanceAmount;}).OnValueChanged_Lambda([this](int32 V){FinanceAmount=FMath::Clamp(V,1,1000000000);})];
        const TCHAR* Actions[]={TEXT("Borç al"),TEXT("Hibe iste"),TEXT("Borç ver"),TEXT("Yardım gönder"),TEXT("Borcu geri öde")};
        for(int32 I=0;I<5;++I)Details->AddSlot().AutoHeight().Padding(0,4)[SNew(SButton).Text(FText::FromString(Actions[I])).OnClicked_Lambda([this,I](){ExecuteFinance(I);return FReply::Handled();})];
    }
}
void AGCommandController::ExecuteFinance(int32 Action)
{
    auto* P=Campaign.Find(SelectedCode);auto* Other=Campaign.Find(PartnerCode);
    if(!P||!Other||P==Other||Action<0||Action>4)return;
    const int64 Amount=FinanceAmount;
    const int32 Trust=Diplomacy.Get(SelectedCode,PartnerCode).Trust;
    const FString Target=CountryLabel(PartnerCode),SelectedCountryName=CountryLabel(SelectedCode);
    bool OK=false;
    if(Action==4)OK=Diplomacy.Repay(Campaign,SelectedCode,PartnerCode,Amount);
    else if(Action==0&&Trust>=60&&Other->Treasury>=Amount*2)OK=Diplomacy.Transfer(Campaign,PartnerCode,SelectedCode,Amount,true);
    else if(Action==1&&Trust>=80&&Other->Treasury>=Amount*4)OK=Diplomacy.Transfer(Campaign,PartnerCode,SelectedCode,Amount,false);
    else if(Action==2&&Trust>=40&&Other->Treasury<Amount*4)OK=Diplomacy.Transfer(Campaign,SelectedCode,PartnerCode,Amount,true);
    else if(Action==3)OK=Diplomacy.Transfer(Campaign,SelectedCode,PartnerCode,Amount,false);
    const TCHAR* Labels[]={TEXT("borç alma"),TEXT("hibe"),TEXT("borç verme"),TEXT("yardım"),TEXT("geri ödeme")};
    Notice=SelectedCountryName+TEXT(" / ")+Target+TEXT(" | ")+Labels[Action]+TEXT(" | ")+FText::AsNumber(Amount).ToString()+(OK?TEXT(" kredi: tamamlandı."):TEXT(" kredi: reddedildi veya bakiye yetersiz."));
    if(OK&&LastFinanceDay.FindRef(PartnerCode)!=P->Day)
    {Diplomacy.AdjustTrust(SelectedCode,PartnerCode,Action==3?5:2);LastFinanceDay.Add(PartnerCode,P->Day);}
    RecordEvent(Notice,SelectedCode,PartnerCode);Refresh();
}
void AGCommandController::AdvanceFinance()
{
    const auto* SelectedCountryState=Campaign.Find(SelectedCode);if(!SelectedCountryState||SelectedCountryState->Day%7!=0)return;
    TArray<FString> Keys;Campaign.GetKeys(Keys);Keys.Sort();
    for(const auto& Borrower:Keys)
    {
        if(Borrower==SelectedCode)continue;
        const auto& B=Campaign.FindChecked(Borrower);
        if(B.Treasury>=40000)continue;
        for(const auto& Lender:Keys)
        {
            if(Lender==Borrower||Lender==SelectedCode||Diplomacy.Get(Borrower,Lender).Trust<65||Diplomacy.Debt(Borrower,Lender)>0)continue;
            if(Campaign.FindChecked(Lender).Treasury<100000)continue;
            if(Diplomacy.Transfer(Campaign,Lender,Borrower,20000,true))
            {Diplomacy.AdjustTrust(Borrower,Lender,2);RecordEvent(CountryLabel(Borrower)+TEXT(", ")+CountryLabel(Lender)+TEXT(" ülkesinden 20.000 kredi borç aldı."),Borrower,Lender);return;}
        }
    }
}


void AGCommandController::AdvanceCampaignFronts(bool bDay)
{
    TSet<FString> Busy;
    for(auto& Pair:Campaign)
    {
        for(auto& F:Pair.Value.Fronts)
        {
            if(!F.Active())continue;
            if(Pair.Key==SelectedCode&&F.Rival==JoinedRival)continue;
            F.SimulateSeconds(Pair.Value.Day,bDay?60:1);
            if(!F.Active())ResolveCampaignFront(Pair.Key,F);
            else {Busy.Add(Pair.Key);Busy.Add(F.Rival);}
        }
    }
    if(!bDay)return;
    // One independent AI pairing per day. Prefer low trust; protect trade partners.
    TArray<FString> Pool;
    for(const auto& Pair:Campaign)
        if(Pair.Key!=SelectedCode&&!Busy.Contains(Pair.Key))Pool.Add(Pair.Key);
    if(Pool.Num()<2)return;
    Pool.Sort();
    const int32 Day=Campaign.FindChecked(SelectedCode).Day;
    const FString A=Pool[Day%Pool.Num()];
    FString B;
    int32 Lowest=61;
    for(int32 I=1;I<Pool.Num();++I)
    {
        const auto& Candidate=Pool[(Day%Pool.Num()+I)%Pool.Num()];
        const auto Relation=Diplomacy.Get(A,Candidate);
        if(!Relation.bTradeAgreement&&Relation.Trust<Lowest)
        {
            Lowest=Relation.Trust;
            B=Candidate;
        }
    }
    if(!B.IsEmpty()&&Campaign.FindChecked(A).OpenFront(B))
        RecordEvent(CountryLabel(A)+TEXT(" • ")+CountryLabel(B)+TEXT(" arasında yeni cephe açıldı."),A,B);
}

void AGCommandController::ResolveCampaignFront(const FString& OwnerCode,const FGCampaignFront& F)
{
    auto Credit=[this](const FString& Code,int32 Amount){
        auto& Funds=Campaign.FindChecked(Code).Treasury;
        const int64 Before=Funds;
        Funds=FMath::Min<int64>(1000000000000000LL,Funds+Amount);
        return int32(Funds-Before);
    };
    const int32 Bonus=Credit(OwnerCode,F.Blue>F.Red?1500:F.Blue==F.Red?500:0);
    const int32 Other=Credit(F.Rival,F.Red>F.Blue?1500:F.Blue==F.Red?500:0);
    const FString Result=FString::Printf(TEXT("%s %d – %d %s  •  +%d / +%d kredi"),
        *CountryLabel(OwnerCode),F.Blue,F.Red,*CountryLabel(F.Rival),Bonus,Other);
    if(OwnerCode==SelectedCode)Notice=Result;
    RecordEvent(Result,OwnerCode,F.Rival);
}

void AGCommandController::ShowCampaignFront()
{
    const auto* SelectedCountryState=Campaign.Find(SelectedCode);
    if(!SelectedCountryState)return;
    auto Line=[this](const FString& Label){
        Details->AddSlot().AutoHeight().Padding(4,5)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(Label))];
    };
    int32 Count=0;
    for(const auto& F:SelectedCountryState->Fronts)if(F.Active())++Count;
    Line(FString::Printf(TEXT("CEPHELER  •  %d / %d   |   Sarı: ülken   Kırmızı: rakip   Mavi: diğer cepheler"),Count,FGCivilState::MaxFronts));
    if(PartnerCode!=SelectedCode&&Campaign.Contains(PartnerCode)&&!SelectedCountryState->HasFront(PartnerCode)&&Count<FGCivilState::MaxFronts)
    {
        const FString Target=PartnerCode;
        Details->AddSlot().AutoHeight().Padding(4,6)
        [SNew(SButton).ContentPadding(10).Text(FText::FromString(FString(TEXT("Cephe aç  /  "))+CountryLabel(Target)))
            .OnClicked_Lambda([this,Target](){
                auto* P=Campaign.Find(SelectedCode);
                if(P&&Target!=SelectedCode&&Campaign.Contains(Target)&&P->OpenFront(Target))
                {
                    Notice=CountryLabel(SelectedCode)+TEXT(" • ")+CountryLabel(Target)+TEXT(" cephesi açıldı.");
                    RecordEvent(Notice,SelectedCode,Target);
                    Refresh();
                }
                return FReply::Handled();
            })];
    }
    else if(Count<FGCivilState::MaxFronts)Line(TEXT("Yeni cephe için haritadan başka bir ülke seç."));
    Line(TEXT("Bir gün 60 saniye ilerletir. Zafer +1500, beraberlik +500 kredi."));
    for(const auto& F:SelectedCountryState->Fronts)
    {
        Line(FString::Printf(TEXT("%s  |  %s  %d : %d  %s  •  %02d:%02d"),
            F.Active()?TEXT("SAVAŞA DAHİL OL"):TEXT("SONUÇ"),*CountryLabel(SelectedCode),F.Blue,F.Red,
            *CountryLabel(F.Rival),F.Seconds/60,F.Seconds%60));
        if(!F.Active())continue;
        const FString Rival=F.Rival;
        const bool Allowed[]={F.AirOpen(SelectedCode),true,F.SeaOpen(SelectedCode)};
        const TCHAR* Labels[]={TEXT("Hava"),TEXT("Kara"),TEXT("Deniz")};
        auto Row=SNew(SHorizontalBox);
        for(int32 I=0;I<3;++I)
            Row->AddSlot().FillWidth(1).Padding(4)
            [SNew(SButton).ContentPadding(10).IsEnabled(Allowed[I]).Text(FText::FromString(Labels[I]))
                .OnClicked_Lambda([this,I,Rival](){return JoinScenario(static_cast<EGMatchMode>(I),Rival);})];
        Details->AddSlot().AutoHeight()[Row];
        if(!Allowed[0])Line(TEXT("Hava kapalı • Taraflardan birinin oyun envanterinde uçak yok."));
        if(!Allowed[2])Line(TEXT("Deniz kapalı • İki tarafın da açık denize kıyısı olmalı."));
    }
    for(const auto& Pair:Campaign)if(Pair.Key!=SelectedCode)
        for(const auto& F:Pair.Value.Fronts)if(F.Active())
            Line(FString::Printf(TEXT("DÜNYA  |  %s  %d : %d  %s  •  %02d:%02d"),
                *CountryLabel(Pair.Key),F.Blue,F.Red,*CountryLabel(F.Rival),F.Seconds/60,F.Seconds%60));
}

FReply AGCommandController::JoinScenario(EGMatchMode Mode,const FString& Rival)
{
    if(bManagedArena || uint8(Mode)>uint8(EGMatchMode::Sea))return FReply::Handled();
    const auto* P=Campaign.Find(SelectedCode);
    if(!P||!Campaign.Contains(Rival))return FReply::Handled();
    const auto* Found=P->Fronts.FindByPredicate([&Rival](const FGCampaignFront& Item){return Item.Active()&&Item.Rival==Rival;});
    if(!Found)return FReply::Handled();
    const auto& F=*Found;
    FGScenarioRules Rules;
    Rules.bWater=F.SeaOpen(SelectedCode);
    Rules.bAir=F.AirOpen(SelectedCode);
    if(!Rules.Allows(Mode))return FReply::Handled();
    if(!PrepareModels(Mode))return FReply::Handled();
    for(int32 I:AvailableModels)
        Rules.Equipment.Add(FGScenarioEquipment{Mode,FString::FromInt(I)});

    FGMatchManager SeedMatch;
    if(!SeedMatch.StartArena(Mode))return FReply::Handled();
    auto Snapshot=SeedMatch.Get();
    Snapshot.Remaining=F.Seconds;
    Snapshot.Blue=F.Blue;
    Snapshot.Red=F.Red;
    FGMatchManager Joined;
    if(!Joined.Join(Snapshot,0) ||
       !ScenarioPlayer.Begin(Snapshot.Id,Rules,FMath::Rand()))return FReply::Handled();
    PendingArenaVehicle=FCString::Atoi(*ScenarioPlayer.GetAssignedId());
    LaunchArena(Mode);
    if(!bManagedArena){ScenarioPlayer.End(Snapshot.Id);return FReply::Handled();}
    JoinedRival=Rival;
    ArenaMatch=MoveTemp(Joined);
    if(IsValid(Flight.Get()))Flight->StartDuel();
    return FReply::Handled();
}

void AGCommandController::ShowReentry()
{
    if(!GEngine||!GEngine->GameViewport||ReentryHUD.IsValid()||!ScenarioPlayer.VehicleLost())return;
    auto Panel=SNew(SVerticalBox);
    Panel->AddSlot().AutoHeight().Padding(12)
        [SNew(STextBlock).Text(FText::FromString(TEXT("Araç devre dışı • Maç sürüyor. Yeniden katılmak için araç seç.")))];
    for(const auto& Item:ScenarioPlayer.Choices())
    {
        const int32 Index=FCString::Atoi(*Item.VehicleId);
        Panel->AddSlot().AutoHeight().Padding(8)
        [SNew(SButton).ContentPadding(12)
            .Text(FText::FromString(AGDisplayHangar::ModelName(Index)))
            .OnClicked_Lambda([this,Item,Index](){
                if(!bManagedArena||ArenaMatch.GetStatus()!=EGMatchStatus::Running||
                   !ScenarioPlayer.Rejoin(Item.VehicleId))return FReply::Handled();
                PendingArenaVehicle=Index;
                if(IsValid(Flight.Get())){Flight->SetArenaModel(Index);Flight->StartDuel();}
                else if(IsValid(Ground.Get())){Ground->FreeDrive();Ground->SetArenaModel(Index);}
                else if(IsValid(Sea.Get())){Sea->FreeSailing();Sea->SetArenaModel(Index);}
                ArenaLastActivityScore=0;
                if(ReentryHUD.IsValid()&&GEngine&&GEngine->GameViewport)
                    GEngine->GameViewport->RemoveViewportWidgetContent(ReentryHUD.ToSharedRef());
                ReentryHUD.Reset();
                FInputModeGameAndUI Input;Input.SetHideCursorDuringCapture(false);SetInputMode(Input);
                return FReply::Handled();
            })];
    }
    SAssignNew(ReentryHUD,SBorder).BorderImage(&CommandSolidBrush)
        .BorderBackgroundColor(FLinearColor(.02f,.04f,.08f,.88f))
        .HAlign(HAlign_Center).VAlign(VAlign_Center)[Panel];
    GEngine->GameViewport->AddViewportWidgetContent(ReentryHUD.ToSharedRef(),32);
    FInputModeUIOnly Input;SetInputMode(Input);
    bShowMouseCursor=true;
}

void AGCommandController::ShowArenaMenu()
{
    Details->AddSlot().AutoHeight().Padding(0,12)[SNew(STextBlock).Text(FText::FromString(TEXT("ARENA | Oyun modları"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",30))];
    Details->AddSlot().AutoHeight().Padding(0,6)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("Geliştirme önizlemesi: mevcut 3D eğitim arenaları ve 4v4 kadro altyapısı. Hava, kara ve deniz: 7 fiziksel rota botu ve hareket puanı önizlemesi. Takım davranışı henüz tamamlanmadı.")))];
    const TCHAR* Names[]={TEXT("AIR BATTLE | Hava"),TEXT("TANK BATTLE | Kara"),TEXT("NAVAL BATTLE | Deniz"),TEXT("INFANTRY BATTLE | Piyade (hazırlanıyor)")};
    for(int32 Row=0;Row<2;++Row)
    {
        auto Cards=SNew(SHorizontalBox);
        for(int32 Col=0;Col<2;++Col)
        {
            const int32 I=Row*2+Col;
            Cards->AddSlot().FillWidth(1).Padding(4)
            [SNew(SBorder).BorderImage(&CommandSolidBrush).BorderBackgroundColor(FLinearColor(.07f,.13f,.20f,1)).Padding(18)
                [SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Names[I])).Font(FCoreStyle::GetDefaultFontStyle("Bold",19))]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,8)[SNew(STextBlock).Text(FText::FromString(TEXT("4v4 kadro | Kurgusal arena")))]
                    +SVerticalBox::Slot().AutoHeight()[SNew(SButton).Text(FText::FromString(I==3?TEXT("Henüz hazır değil"):TEXT("Arenayı aç"))).IsEnabled(I!=3).OnClicked_Lambda([this,I](){return OpenArenaVehicleSelection(static_cast<EGMatchMode>(I));})]]];
        }
        Details->AddSlot().AutoHeight()[Cards];
    }
    Details->AddSlot().AutoHeight().Padding(4,12)[SNew(SButton).ContentPadding(12).Text(FText::FromString(TEXT("RANDOM BATTLE | Hazır 3 moddan rastgele seç"))).OnClicked_Lambda([this](){return OpenArenaVehicleSelection(static_cast<EGMatchMode>(FMath::RandRange(0,2)));})];
    ShowCampaignFront();
    const auto& Roster=ArenaMatch.Get().Slots;
    if(Roster.Num()==8)
    {
        auto Columns=SNew(SHorizontalBox);
        for(int32 Team=0;Team<2;++Team)
        {
            auto List=SNew(SVerticalBox);
            List->AddSlot().AutoHeight().Padding(4)[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",18)).Text(FText::FromString(Team==0?TEXT("MAVİ TAKIM"):TEXT("KIRMIZI TAKIM"))).ColorAndOpacity(FSlateColor(Team==0?FLinearColor(.3f,.65f,1.f):FLinearColor(1.f,.35f,.35f)))];
            for(const auto& Slot:Roster)if(Slot.Team==Team)
                List->AddSlot().AutoHeight().Padding(4)[SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%s | %s | %d puan"),*Slot.Name,Slot.bPlayer?TEXT("Oyuncu"):TEXT("Rota botu"),Slot.Points)))];
            Columns->AddSlot().FillWidth(1).Padding(4)[List];
        }
        Details->AddSlot().AutoHeight()[Columns];
    }
    if(ArenaMatch.GetStatus()==EGMatchStatus::Finished||ArenaMatch.GetStatus()==EGMatchStatus::Cancelled)
    {
        const auto& Last=ArenaMatch.Get();
        Details->AddSlot().AutoHeight().Padding(4,12)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(FString::Printf(TEXT("Son oturum: %s | %d sn | Mavi %d : %d Kırmızı | Kişisel puan %d"),ArenaMatch.GetStatus()==EGMatchStatus::Finished?TEXT("Süre tamamlandı"):TEXT("İptal edildi"),300-Last.Remaining,Last.Blue,Last.Red,ArenaPlayerPoints)))];
    }
}
FReply AGCommandController::LaunchArena(EGMatchMode Mode)
{
    if(!Campaign.Contains(SelectedCode)||!GetWorld()||!GEngine||!GEngine->GameViewport||IsValid(Flight.Get())||IsValid(Sea.Get())||IsValid(Ground.Get())||uint8(Mode)>uint8(EGMatchMode::Sea))return FReply::Handled();
    if(!AvailableModels.Contains(PendingArenaVehicle)||!AGDisplayHangar::Catalog(int32(Mode)).Contains(PendingArenaVehicle)
       ||!AGDisplayHangar::ResolveMesh(PendingArenaVehicle))return FReply::Handled();
    if(!ArenaMatch.StartArena(Mode))return FReply::Handled();
    if(Mode==EGMatchMode::Air)StartFlight();
    else if(Mode==EGMatchMode::Ground)StartGround();
    else StartSea();
    if(!IsValid(Flight.Get())&&!IsValid(Ground.Get())&&!IsValid(Sea.Get()))
    {ArenaMatch.Cancel();if(Mode!=EGMatchMode::Sea)Notice=TEXT("Arena başlatılamadı.");Refresh();return FReply::Handled();}
    int32 NextVisual=0;
    auto Dress=[this,&NextVisual](auto* Vehicle,auto* Controlled){
        if(!IsValid(Vehicle))return;
        const int32 Id=Vehicle==Controlled?PendingArenaVehicle:AvailableModels[NextVisual++%AvailableModels.Num()];
        Vehicle->SetArenaModel(Id);
    };
    if(IsValid(Flight.Get()))Flight->SetArenaModel(PendingArenaVehicle);
    if(IsValid(Ground.Get()))Ground->SetArenaModel(PendingArenaVehicle);
    if(IsValid(Sea.Get()))Sea->SetArenaModel(PendingArenaVehicle);
    for(const auto& Actor:FlightArena)Dress(Cast<AGArcadeFlight>(Actor.Get()),Flight.Get());
    for(const auto& Actor:GroundArena)Dress(Cast<AGArcadeGround>(Actor.Get()),Ground.Get());
    for(const auto& Actor:SeaArena)Dress(Cast<AGArcadeSea>(Actor.Get()),Sea.Get());
    bArenaVehicleSelection=false;
    bManagedArena=true;
    ArenaLastActivityScore=0;ArenaPlayerPoints=0;
    SAssignNew(ArenaScoreHUD,SVerticalBox).Visibility(EVisibility::HitTestInvisible)
        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,16)
        [SNew(SBorder).BorderImage(&CommandSolidBrush).BorderBackgroundColor(FLinearColor(.03f,.06f,.10f,.94f)).Padding(14)
            [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",18)).Text_Lambda([this](){
                const auto& M=ArenaMatch.Get();
                return FText::FromString(FString::Printf(TEXT("%s | %02d:%02d | Mavi %d : %d Kırmızı | %s"),ArenaMatch.GetEntry()==EGMatchEntry::CampaignJoin?TEXT("SENARYO"):TEXT("ARENA"),M.Remaining/60,M.Remaining%60,M.Blue,M.Red,ActiveSite.IsEmpty()?TEXT("Test alanı"):*ActiveSite));})]];
    GEngine->GameViewport->AddViewportWidgetContent(ArenaScoreHUD.ToSharedRef(),31);
    GetWorld()->GetTimerManager().SetTimer(ArenaClock,this,&AGCommandController::TickArenaClock,1.f,true);
    return FReply::Handled();
}
void AGCommandController::TickArenaClock()
{
    if(!bManagedArena)return;
    // Existing arcade challenge score is sampled without awarding points for resets.
    int32 Activity=0;
    if(IsValid(Flight.Get()))Activity=Flight->Score();
    else if(IsValid(Sea.Get()))Activity=Sea->Score();
    else if(IsValid(Ground.Get()))Activity=Ground->Score();
    if(ArenaMatch.GetEntry()==EGMatchEntry::CampaignJoin &&
       ScenarioPlayer.GetState()==EGScenarioPlayerState::Assigned &&
       ((IsValid(Flight.Get())&&Flight->IsDuel()&&Flight->PlayerShield()<=0)||
        (IsValid(Ground.Get())&&Ground->VehicleCondition()<=0.f)||
        (IsValid(Sea.Get())&&Sea->HullCondition()<=0.f)))ShowReentry();
    if(!ReentryHUD.IsValid() && Activity>ArenaLastActivityScore)
    {
        if(ArenaMatch.AddPoint(0))++ArenaPlayerPoints;
    }
    ArenaLastActivityScore=Activity;
    // Route activity preview shared by all three physical arcade arenas.
    for(int32 I=0;I<ArenaBots.Num();++I)
    {
        auto* Bot=ArenaBots[I].Get();
        if(!IsValid(Bot)||Bot->IsHidden())continue;
        const FVector Now=Bot->GetActorLocation();
        const float Travel=FVector::Dist(Now,ArenaBotLastPosition[I]);
        ArenaBotLastPosition[I]=Now;
        if(Travel>0.f&&Travel<2000.f)ArenaBotDistance[I]+=Travel;
        if(ArenaBotDistance[I]>=5000.f)
        {
            ArenaBotDistance[I]-=5000.f;
            ArenaMatch.AddPoint(I+1);
        }
    }
    if(ArenaMatch.GetEntry()==EGMatchEntry::CampaignJoin)AdvanceCampaignFronts(false);
    ArenaMatch.Advance(1);
    if(ArenaMatch.GetStatus()!=EGMatchStatus::Finished)return;
    Notice=TEXT("Arena önizleme süresi tamamlandı.");
    if(IsValid(Flight.Get()))StopFlight();
    else if(IsValid(Sea.Get()))StopSea();
    else if(IsValid(Ground.Get()))StopGround();
    else CloseArenaSession();
}
void AGCommandController::CloseArenaSession()
{
    ReleaseCoast();
    ActiveSite.Reset();
    if(GetWorld())GetWorld()->GetTimerManager().ClearTimer(ArenaClock);
    if(ArenaScoreHUD.IsValid()&&GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(ArenaScoreHUD.ToSharedRef());
    ArenaScoreHUD.Reset();
    ArenaBots.Reset();ArenaBotDistance.Reset();ArenaBotLastPosition.Reset();
    if(ReentryHUD.IsValid()&&GEngine&&GEngine->GameViewport)
        GEngine->GameViewport->RemoveViewportWidgetContent(ReentryHUD.ToSharedRef());
    ReentryHUD.Reset();
    ScenarioPlayer.End(ArenaMatch.Get().Id);
    if(bManagedArena&&ArenaMatch.GetEntry()==EGMatchEntry::CampaignJoin)
    {
        auto* SelectedCountryState=Campaign.Find(SelectedCode);
        if(SelectedCountryState)for(auto& F:SelectedCountryState->Fronts)
        {
            if(!F.Active()||F.Rival!=JoinedRival)continue;
            const auto& M=ArenaMatch.Get();
            F.Seconds=M.Remaining;
            F.Blue=M.Blue;
            F.Red=M.Red;
            if(!F.Active())ResolveCampaignFront(SelectedCode,F);
            break;
        }
    }
    JoinedRival.Reset();
    if(bManagedArena)ArenaMatch.Cancel();
    bManagedArena=false;
}

bool AGCommandController::PrepareModels(EGMatchMode Mode)
{
    AvailableModels.Reset();
    for(const int32 Id:AGDisplayHangar::Catalog(int32(Mode)))
        if(AGDisplayHangar::ResolveMesh(Id))AvailableModels.Add(Id);
    if(!AvailableModels.IsEmpty())return true;
    Notice=TEXT("Bu kategori için Content/Exhibition altında kullanılabilir hangar modeli bulunamadı.");
    Refresh();
    return false;
}

FReply AGCommandController::OpenArenaVehicleSelection(EGMatchMode Mode)
{
    if(!Campaign.Contains(SelectedCode)||uint8(Mode)>uint8(EGMatchMode::Sea))return FReply::Handled();
    if(!PrepareModels(Mode))return FReply::Handled();
    PendingArenaMode=Mode;
    const int32 Last=IsValid(Hangar.Get())?Hangar->CurrentModel():INDEX_NONE;
    PendingArenaVehicle=AvailableModels.Contains(Last)?Last:AvailableModels[0];
    bArenaVehicleSelection=true;
    if(!IsValid(Hangar.Get())&&GetWorld())
        Hangar=GetWorld()->SpawnActor<AGDisplayHangar>(AGDisplayHangar::StaticClass(),FVector(0,0,-20000),FRotator::ZeroRotator);
    if(IsValid(Hangar.Get()))
    {
        Hangar->SelectModel(PendingArenaVehicle);
        Hangar->ResetCamera();Hangar->SetAutoRotate(false);
    }
    Refresh();return FReply::Handled();
}
void AGCommandController::ShowArenaVehicleSelection()
{
    Details->AddSlot().AutoHeight().Padding(0,8)[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",26)).Text(FText::FromString(TEXT("ARAÇ SEÇİMİ | SHOWROOM")))];
    if(IsValid(Hangar.Get())&&Hangar->Target())
    {
        Hangar->SetPreviewVisible(true);
        HangarBrush.SetResourceObject(Hangar->Target());
        HangarBrush.ImageSize=FVector2D(800,450);HangarBrush.DrawAs=ESlateBrushDrawType::Image;
        Details->AddSlot().AutoHeight().Padding(0,4)[SNew(SBox).HAlign(HAlign_Center)[SNew(SGHangarOrbit).Image(&HangarBrush).Hangar(Hangar.Get())]];
        Details->AddSlot().AutoHeight().Padding(0,4)[SNew(STextBlock).Text(FText::FromString(TEXT("Sol tuşu basılı tut ve sürükle | Tekerlek: yakınlaştır")))];
        Details->AddSlot().AutoHeight().Padding(0,4)[SNew(SButton).Text(FText::FromString(TEXT("Kamerayı sıfırla"))).OnClicked_Lambda([this](){if(IsValid(Hangar.Get()))Hangar->ResetCamera();return FReply::Handled();})];
    }
    else Details->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("3D önizleme kullanılamıyor.")))];
    auto Cards=SNew(SHorizontalBox);
    for(const int32 Model:AvailableModels)
    {
        Cards->AddSlot().FillWidth(1).Padding(4)
        [SNew(SButton).Text(FText::FromString(AGDisplayHangar::ModelName(Model)))
            .IsEnabled_Lambda([this,Model](){return PendingArenaVehicle!=Model;})
            .OnClicked_Lambda([this,Model](){PendingArenaVehicle=Model;if(IsValid(Hangar.Get()))Hangar->SelectModel(Model);return FReply::Handled();})];
    }
    Details->AddSlot().AutoHeight().Padding(0,8)[Cards];
    Details->AddSlot().AutoHeight().Padding(0,6)[SNew(STextBlock).Text_Lambda([this](){
        const int32 Model=PendingArenaVehicle;
        return FText::FromString(FString(AGDisplayHangar::ModelName(Model))+TEXT(" | ")+AGDisplayHangar::ModelDescription(Model));})];
    Details->AddSlot().AutoHeight().Padding(0,6)[SNew(SButton).Text(FText::FromString(TEXT("BU ARAÇLA BAŞLA"))).OnClicked_Lambda([this](){return LaunchArena(PendingArenaMode);})];
    Details->AddSlot().AutoHeight().Padding(0,6)[SNew(SButton).Text(FText::FromString(TEXT("RASTGELE ARAÇ")))
        .IsEnabled(AvailableModels.Num()>1).OnClicked_Lambda([this](){
            const int32 Count=AvailableModels.Num();
            if(Count<2)return FReply::Handled();
            const int32 Current=AvailableModels.IndexOfByKey(PendingArenaVehicle);
            PendingArenaVehicle=AvailableModels[(Current+FMath::RandRange(1,Count-1))%Count];
            if(IsValid(Hangar.Get()))Hangar->SelectModel(PendingArenaVehicle);
            return FReply::Handled();})];
    Details->AddSlot().AutoHeight().Padding(0,6)[SNew(SButton).Text(FText::FromString(TEXT("GERİ"))).OnClicked_Lambda([this](){bArenaVehicleSelection=false;Refresh();return FReply::Handled();})];
}
