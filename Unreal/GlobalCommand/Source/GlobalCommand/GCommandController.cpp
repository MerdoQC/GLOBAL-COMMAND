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
        .BorderBackgroundColor(FLinearColor(0.025f,0.05f,0.09f,1.0f))
        .Padding(32)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)
            [ SNew(STextBlock).Text(FText::FromString(TEXT("GLOBAL COMMAND / V2"))) .Font(FCoreStyle::GetDefaultFontStyle("Bold",32)) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,16)
            [ SNew(STextBlock).Text(FText::FromString(TEXT("SIVIL STRATEJI MERKEZI | Kurgusal ekonomik degerler"))) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,16)
            [
                SNew(SComboBox<TSharedPtr<FString>>)
                .OptionsSource(&CountryOptions)
                .OnGenerateWidget_Lambda([](TSharedPtr<FString> Item)
                { return SNew(STextBlock).Text(FText::FromString(Item.IsValid() ? *Item : FString())); })
                .OnSelectionChanged_Lambda([this](TSharedPtr<FString> Item, ESelectInfo::Type)
                {
                    if (Item.IsValid()) { SelectedCode = Item->Left(2); Notice.Reset(); Refresh(); }
                })
                [ SNew(STextBlock).Text_Lambda([this]()
                    { return FText::FromString(SelectedCode + TEXT(" / Ulke sec")); }) ]
            ]
            + SVerticalBox::Slot().AutoHeight()
            [ SAssignNew(Details, SVerticalBox) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,16)
            [ SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(Notice); }) ]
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
    Details->AddSlot().AutoHeight().Padding(0,8)
    [ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("Gun: %d   |   Butce: %lld kredi"), State->Day, static_cast<long long>(State->Treasury)))) ];
    const auto AddInvestment = [this](const TCHAR* Name, int32 Score, EGCivilInvestment Field)
    {
        Details->AddSlot().AutoHeight().Padding(0,6)
        [ SNew(SButton).Text(FText::FromString(FString::Printf(TEXT("%s: %d / 100  |  Yatirim: 10.000 kredi"), Name, Score))).OnClicked(this, &AGCommandController::Invest, Field) ];
    };
    AddInvestment(TEXT("Egitim"), State->Education, EGCivilInvestment::Education);
    AddInvestment(TEXT("Altyapi"), State->Infrastructure, EGCivilInvestment::Infrastructure);
    AddInvestment(TEXT("Sivil gelisim"), State->Development, EGCivilInvestment::Development);
    Details->AddSlot().AutoHeight().Padding(0,12)
    [ SNew(SButton).Text(FText::FromString(TEXT("Bir gun ilerlet"))).OnClicked(this, &AGCommandController::AdvanceDay) ];
}

FReply AGCommandController::Invest(EGCivilInvestment Field)
{
    auto* State = Campaign.Find(SelectedCode);
    Notice = State && FGCivilStrategy::Invest(*State, Field) ? TEXT("Yatirim tamamlandi.") : TEXT("Yatirim reddedildi.");
    Refresh();
    return FReply::Handled();
}

FReply AGCommandController::AdvanceDay()
{
    auto* State = Campaign.Find(SelectedCode);
    Notice = State && FGCivilStrategy::Advance(*State) ? TEXT("Takvim ilerledi.") : TEXT("Takvim ilerletilemedi.");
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
