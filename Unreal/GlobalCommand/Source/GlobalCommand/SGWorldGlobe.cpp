#include "SGWorldGlobe.h"
#include "Rendering/DrawElements.h"
#include "Input/Reply.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"

namespace
{
struct FBorderRing { FString Code; TArray<FIntPoint> Points; };
const TArray<FBorderRing>& Borders()
{
    static const TArray<FBorderRing> Data = {
#include "GCivilBorders.inl"
    };
    return Data;
}
}

int32 SGWorldGlobe::OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const
{
    const FVector2D Size=G.GetLocalSize(), Center=Size*0.5;
    const double R=FMath::Min(Size.X,Size.Y)*0.44*Zoom;
    if(R<=0) return Layer;
    const auto Paint=G.ToPaintGeometry();
    const FLinearColor Grid(0.24f,0.40f,0.44f,1);
    auto Line=[&](const TArray<FVector2D>& P,FLinearColor Color,float Width)
    {
        if(P.Num()>1) FSlateDrawElement::MakeLines(Out,Layer,Paint,P,ESlateDrawEffect::None,Color,true,Width);
    };
    // Fill by horizontal chords, avoiding texture and mesh dependencies.
    for(int32 I=-64;I<=64;++I)
    {
        const double Y=I/64.0, X=FMath::Sqrt(FMath::Max(0.0,1-Y*Y));
        TArray<FVector2D> P={Center+FVector2D(-X*R,Y*R),Center+FVector2D(X*R,Y*R)};
        Line(P,FLinearColor(0.055f,0.12f,0.15f,1),float(R/64+1));
    }
    ++Layer;
    auto Curve=[&](bool Latitude,double Fixed)
    {
        TArray<FVector2D> Segment;
        for(int32 I=0;I<=180;++I)
        {
            const double T=I/180.0;
            const double Lat=Latitude?Fixed:(T-0.5)*PI;
            const double Lon=(Latitude?(T*2-1)*PI:Fixed)+Yaw;
            const double X=FMath::Cos(Lat)*FMath::Sin(Lon);
            const double Y=FMath::Sin(Lat), Z=FMath::Cos(Lat)*FMath::Cos(Lon);
            const double V=Y*FMath::Cos(Pitch)-Z*FMath::Sin(Pitch);
            const double Depth=Y*FMath::Sin(Pitch)+Z*FMath::Cos(Pitch);
            if(Depth>=0) Segment.Add(Center+FVector2D(X*R,-V*R));
            else { Line(Segment,Grid,1); Segment.Reset(); }
        }
        Line(Segment,Grid,1);
    };
    for(int32 D=-60;D<=60;D+=30) Curve(true,FMath::DegreesToRadians(double(D)));
    for(int32 D=-180;D<180;D+=30) Curve(false,FMath::DegreesToRadians(double(D)));
    ++Layer;
    for (const auto& Ring : Borders())
    {
        TArray<FVector2D> Segment;
        for (const FIntPoint& Point : Ring.Points)
        {
            const double Lat=FMath::DegreesToRadians(Point.Y/100.0);
            const double Lon=FMath::DegreesToRadians(Point.X/100.0)+Yaw;
            const double X=FMath::Cos(Lat)*FMath::Sin(Lon);
            const double Y=FMath::Sin(Lat), Z=FMath::Cos(Lat)*FMath::Cos(Lon);
            const double V=Y*FMath::Cos(Pitch)-Z*FMath::Sin(Pitch);
            const double Depth=Y*FMath::Sin(Pitch)+Z*FMath::Cos(Pitch);
            if (Depth>=0) Segment.Add(Center+FVector2D(X*R,-V*R));
            else { Line(Segment,FLinearColor(0.69f,0.75f,0.57f,1),1.15f); Segment.Reset(); }
        }
        Line(Segment,FLinearColor(0.69f,0.75f,0.57f,1),1.15f);
    }
    TArray<FVector2D> Rim;
    for(int32 I=0;I<=128;++I){const double A=I*2*PI/128;Rim.Add(Center+R*FVector2D(FMath::Cos(A),FMath::Sin(A)));}
    Line(Rim,FLinearColor(0.54f,0.66f,0.67f,1),1.5f);
    return Layer;
}
FReply SGWorldGlobe::OnMouseButtonDown(const FGeometry&,const FPointerEvent& E)
{ return E.GetEffectingButton()==EKeys::LeftMouseButton ? FReply::Handled().CaptureMouse(AsShared()) : FReply::Unhandled(); }
FReply SGWorldGlobe::OnMouseButtonUp(const FGeometry&,const FPointerEvent& E)
{ return E.GetEffectingButton()==EKeys::LeftMouseButton && HasMouseCapture()?FReply::Handled().ReleaseMouseCapture():FReply::Unhandled(); }
FReply SGWorldGlobe::OnMouseMove(const FGeometry&,const FPointerEvent& E)
{
    if(!HasMouseCapture()) return FReply::Unhandled();
    Yaw=FMath::Fmod(Yaw+E.GetCursorDelta().X*0.008,2.0*PI);
    Pitch=FMath::Clamp(Pitch+E.GetCursorDelta().Y*0.008,-1.5,1.5);
    Invalidate(EInvalidateWidgetReason::Paint); return FReply::Handled();
}
FReply SGWorldGlobe::OnMouseWheel(const FGeometry&,const FPointerEvent& E)
{
    Zoom=FMath::Clamp(Zoom+E.GetWheelDelta()*0.1,0.65,1.1);
    Invalidate(EInvalidateWidgetReason::Paint); return FReply::Handled();
}
