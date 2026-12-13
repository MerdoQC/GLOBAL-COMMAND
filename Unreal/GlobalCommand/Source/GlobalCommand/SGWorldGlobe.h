#pragma once
#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

// Lightweight orthographic globe preview, without invented political borders.
class SGWorldGlobe : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SGWorldGlobe) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&) {}
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(640,440); }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnMouseMove(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnMouseWheel(const FGeometry&,const FPointerEvent&) override;
private:
    double Yaw=0, Pitch=0.25, Zoom=1;
};
