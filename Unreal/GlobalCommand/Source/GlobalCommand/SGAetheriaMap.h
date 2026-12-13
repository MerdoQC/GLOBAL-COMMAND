#pragma once
#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

// Fictional island diagram, independent of the real-world atlas.
class SGAetheriaMap : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SGAetheriaMap) {} SLATE_END_ARGS()
    void Construct(const FArguments&) {}
    virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(640,300);}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const FVector2D S=G.GetLocalSize();
        const auto Paint=G.ToPaintGeometry();
        auto Line=[&](const TArray<FVector2D>& Points,FLinearColor Color,float Width)
        {
            FSlateDrawElement::MakeLines(Out,Layer,Paint,Points,ESlateDrawEffect::None,Color,true,Width);
        };
        auto P=[&](double X,double Y){return FVector2D(X*S.X,Y*S.Y);};
        FSlateDrawElement::MakeBox(Out,Layer,Paint,FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,FLinearColor(.035f,.12f,.17f));
        ++Layer;
        for(int32 I=1;I<12;++I)Line({P(I/12.,0),P(I/12.,1)},FLinearColor(.08f,.20f,.25f),1);
        for(int32 I=1;I<6;++I)Line({P(0,I/6.),P(1,I/6.)},FLinearColor(.08f,.20f,.25f),1);
        ++Layer;
        TArray<FVector2D> Coast;
        for(int32 I=0;I<=96;++I)
        {
            const double A=2.*PI*I/96.;
            const double R=1.+.12*FMath::Sin(5.*A)+.08*FMath::Cos(3.*A);
            Coast.Add(P(.50+.29*R*FMath::Cos(A),.50+.33*R*FMath::Sin(A)));
        }
        Line(Coast,FLinearColor(.55f,.72f,.48f),3);
        ++Layer;
        Line({P(.37,.60),P(.50,.47),P(.65,.34)},FLinearColor(.56f,.56f,.48f),2);
        Line({P(.50,.47),P(.64,.65)},FLinearColor(.56f,.56f,.48f),2);
        ++Layer;
        auto Marker=[&](double X,double Y,FLinearColor C)
        {
            const auto V=P(X,Y);Line({V-FVector2D(5,0),V+FVector2D(5,0)},C,3);
            Line({V-FVector2D(0,5),V+FVector2D(0,5)},C,3);
        };
        Marker(.50,.47,FLinearColor(1,.78f,.2f));Marker(.37,.60,FLinearColor(.6f,.85f,.6f));Marker(.65,.34,FLinearColor(.6f,.85f,.6f));Marker(.64,.65,FLinearColor(.6f,.85f,.6f));
        return Layer;
    }
};
