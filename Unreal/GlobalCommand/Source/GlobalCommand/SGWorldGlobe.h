#pragma once
#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

// Lightweight orthographic globe preview, without invented political borders.
class SGWorldGlobe : public SLeafWidget
{
public:
    DECLARE_DELEGATE_OneParam(FOnCountryPicked, const FString&);
    SLATE_BEGIN_ARGS(SGWorldGlobe) {}
        SLATE_EVENT(FOnCountryPicked, OnCountryPicked)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args) { OnCountryPicked = Args._OnCountryPicked; }
    void SetFronts(const TSet<FString>& Player,const TSet<FString>& Other)
    {
        PlayerFronts=Player; OtherFronts=Other;
        Invalidate(EInvalidateWidgetReason::Paint);
    }
    void SetSelectedCountry(const FString& Code) { SelectedCountry=Code; Invalidate(EInvalidateWidgetReason::Paint); }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(640,440); }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnMouseMove(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnMouseWheel(const FGeometry&,const FPointerEvent&) override;
private:
    FOnCountryPicked OnCountryPicked;
    FString SelectedCountry;
    TSet<FString> PlayerFronts,OtherFronts;
    double DragDistance=0;
    double Yaw=0, Pitch=0.25, Zoom=1;
};
