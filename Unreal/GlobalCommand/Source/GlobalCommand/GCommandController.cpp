#include "GCommandController.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SBoxPanel.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Notifications/SProgressBar.h"

void AGCommandController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController() || !GEngine || !GEngine->GameViewport) return;
    Campaign = FGCivilStrategy::CreateCampaign();
    for (const FGCivilCountry& Country : FGCivilStrategy::Countries())
        CountryOptions.Add(MakeShared<FString>(Country.Code + TEXT(" | ") + Country.Name));
    CountryOptions.Sort([](const TSharedPtr<FString>& A, const TSharedPtr<FString>& B)
    { return *A < *B; });
    SAssignNew(CommandWidget, SBorder)
        .BorderBackgroundColor(FLinearColor(0.085f,0.095f,0.105f,1))
        .Padding(0)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBorder).Padding(FMargin(18,12))
                .BorderBackgroundColor(FLinearColor(0.045f,0.05f,0.055f,1))
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [ SNew(STextBlock).Text(FText::FromString(TEXT("GLOBAL COMMAND"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",20)) ]
                    + SHorizontalBox::Slot().FillWidth(1).Padding(28,0).VAlign(VAlign_Center)
                    [ SNew(STextBlock).Text_Lambda([this]()
                        {
                            const auto* State = Campaign.Find(SelectedCode);
                            return State ? FText::FromString(FString::Printf(TEXT("Gün %d     |     Hazine: %lld     |     Gelir: +%d / gün"), State->Day, static_cast<long long>(State->Treasury), 1000 + State->Development*50)) : FText::GetEmpty();
                        }) ]
                    + SHorizontalBox::Slot().AutoWidth()
                    [ SNew(SButton).Text(FText::FromString(TEXT("Sonraki gün  >"))).OnClicked(this,&AGCommandController::AdvanceDay) ]
                ]
            ]
            + SVerticalBox::Slot().FillHeight(1)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SBox).WidthOverride(240)
                    [
                        SNew(SBorder).Padding(14).BorderBackgroundColor(FLinearColor(0.06f,0.07f,0.08f,1))
                        [
                            SNew(SVerticalBox)
                            + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,10)
                            [ SNew(STextBlock).Text(FText::FromString(TEXT("ÜLKELER"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",12)) ]
                            + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)
                            [
                                SNew(SSearchBox).HintText(FText::FromString(TEXT("Ülke veya kod ara")))
                                .OnTextChanged_Lambda([this](const FText& Value)
                                {
                                    const FString Query = Value.ToString().TrimStartAndEnd();
                                    if (Query.IsEmpty()) return;
                                    for (const auto& Country : FGCivilStrategy::Countries())
                                        if (Country.Code.Equals(Query,ESearchCase::IgnoreCase) || Country.Name.Equals(Query,ESearchCase::IgnoreCase))
                                        { SelectedCode = Country.Code; Notice.Reset(); Refresh(); break; }
                                })
                            ]
                            + SVerticalBox::Slot().AutoHeight()
                            [
                                SNew(SComboBox<TSharedPtr<FString>>)
                                .OptionsSource(&CountryOptions)
                                .OnGenerateWidget_Lambda([](TSharedPtr<FString> Item)
                                { return SNew(STextBlock).Text(FText::FromString(Item.IsValid() ? *Item : FString())); })
                                .OnSelectionChanged_Lambda([this](TSharedPtr<FString> Item,ESelectInfo::Type)
                                { if (Item.IsValid()) { SelectedCode=Item->Left(2); Notice.Reset(); Refresh(); } })
                                [ SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(SelectedCode + TEXT("  /  Ülke değiştir")); }) ]
                            ]
                            + SVerticalBox::Slot().AutoHeight().Padding(0,24,0,8)
                            [ SNew(STextBlock).Text(FText::FromString(TEXT("YÖNETİM"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",12)) ]
                            + SVerticalBox::Slot().AutoHeight()
                            [ SNew(STextBlock).Text(FText::FromString(TEXT("  Genel bakış / Yatırımlar"))).ColorAndOpacity(FSlateColor(FLinearColor(0.73f,0.79f,0.64f,1))) ]
                            + SVerticalBox::Slot().FillHeight(1)
                            [ SNew(SSpacer) ]
                            + SVerticalBox::Slot().AutoHeight()
                            [ SNew(STextBlock).Text(FText::FromString(TEXT("Sivil senaryo • V2"))).ColorAndOpacity(FSlateColor(FLinearColor::Gray)) ]
                        ]
                    ]
                ]
                + SHorizontalBox::Slot().FillWidth(1)
                [
                    SNew(SScrollBox)
                    + SScrollBox::Slot().Padding(28)
                    [ SAssignNew(Details,SVerticalBox) ]
                ]
            ]
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBorder).Padding(FMargin(18,8))
                [ SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(Notice.IsEmpty()?TEXT("Hazır. Ekonomik değerler oyun senaryosuna aittir."):Notice); }) ]
            ]
        ];
    GEngine->GameViewport->AddViewportWidgetContent(CommandWidget.ToSharedRef(), 20);
    bShowMouseCursor = true;
    FInputModeUIOnly InputMode;
    InputMode.SetWidgetToFocus(CommandWidget);
    SetInputMode(InputMode);
    Refresh();
}

void AGCommandController::Refresh()
{
    if (!Details.IsValid()) return;
    Details->ClearChildren();
    const FGCivilState* State = Campaign.Find(SelectedCode);
    if (!State) return;
    for (const auto& Country : FGCivilStrategy::Countries())
        if (Country.Code == SelectedCode)
        {
            Details->AddSlot().AutoHeight().Padding(0,8)
            [ SNew(STextBlock).Text(FText::FromString(Country.Name + TEXT(" | ") + Country.Capital + TEXT(" | ") + Country.Region)).Font(FCoreStyle::GetDefaultFontStyle("Bold",24)) ];
            break;
        }
    Details->AddSlot().AutoHeight().Padding(0,16,0,8)
    [ SNew(STextBlock).Text(FText::FromString(TEXT("Kalkınma yatırımları"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",17)) ];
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
                .OnClicked(this,&AGCommandController::Invest,Field) ]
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

FReply AGCommandController::AdvanceDay()
{
    auto* State = Campaign.Find(SelectedCode);
    Notice = State && FGCivilStrategy::Advance(*State) ? TEXT("Bir gün ilerledi.") : TEXT("Takvim ilerletilemedi.");
    Refresh();
    return FReply::Handled();
}

void AGCommandController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (CommandWidget.IsValid() && GEngine && GEngine->GameViewport)
        GEngine->GameViewport->RemoveViewportWidgetContent(CommandWidget.ToSharedRef());
    CommandWidget.Reset();
    Details.Reset();
    Super::EndPlay(EndPlayReason);
}
