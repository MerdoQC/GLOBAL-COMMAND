#include "SGWorldGlobe.h"
#include "GCivilStrategy.h"
#include "Rendering/DrawElements.h"
#include "Input/Reply.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"

namespace
{
// Approximate civilian atlas label positions, not territorial boundaries.
struct FAtlasMarker { const TCHAR* Code; double Lat, Lon; };
const FAtlasMarker Markers[] = {
    {TEXT("AD"),42.5,1.5},
    {TEXT("LI"),47.1,9.5},
    {TEXT("SM"),43.9,12.5},
    {TEXT("VA"),41.9,12.5},
    {TEXT("CV"),15,-23.6},
    {TEXT("KM"),-11.7,43.3},
    {TEXT("ST"),0.3,6.7},
    {TEXT("SC"),-4.6,55.5},
    {TEXT("AG"),17.1,-61.8},
    {TEXT("BB"),13.1,-59.6},
    {TEXT("DM"),15.3,-61.4},
    {TEXT("GD"),12.1,-61.7},
    {TEXT("KN"),17.3,-62.7},
    {TEXT("LC"),14,-61},
    {TEXT("VC"),13.2,-61.2},
    {TEXT("KI"),1.4,173},
    {TEXT("MH"),7.1,171.4},
    {TEXT("FM"),6.9,158.2},
    {TEXT("NR"),-0.5,166.9},
    {TEXT("PW"),7.5,134.6},
    {TEXT("WS"),-13.8,-171.8},
    {TEXT("TO"),-21.1,-175.2},
    {TEXT("TV"),-8.5,179.2},
    {TEXT("SG"),1.35,103.8},
    {TEXT("BH"),26.1,50.5},
    {TEXT("MT"),35.9,14.4},
    {TEXT("MC"),43.7,7.4},
    {TEXT("MV"),4.2,73.5},
    {TEXT("MU"),-20.2,57.5}
};
bool ProjectMarker(const FAtlasMarker& M,double Yaw,double Pitch,FVector2D Center,double R,FVector2D& Out)
{
    const double Lat=FMath::DegreesToRadians(M.Lat), Lon=FMath::DegreesToRadians(M.Lon)+Yaw;
    const double X=FMath::Cos(Lat)*FMath::Sin(Lon), Y=FMath::Sin(Lat), Z=FMath::Cos(Lat)*FMath::Cos(Lon);
    Out=Center+FVector2D(X*R,-(Y*FMath::Cos(Pitch)-Z*FMath::Sin(Pitch))*R);
    return Y*FMath::Sin(Pitch)+Z*FMath::Cos(Pitch)>0.05;
}
struct FBorderRing { FString Code; TArray<FIntPoint> Points; };
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable:4883)
#pragma optimize("", off)
#endif
const TArray<FBorderRing>& Borders()
{
    static const TArray<FBorderRing> Data = {
#include "GCivilBorders.inl"
    };
    return Data;
}
#if defined(_MSC_VER)
#pragma optimize("", on)
#pragma warning(pop)
#endif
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
        const FString Entity=FGCivilStrategy::ResolveEntity(Ring.Code);
        const bool bSelected=Entity==SelectedCountry;
        const bool bPlayer=PlayerFronts.Contains(Entity), bOther=OtherFronts.Contains(Entity);
        const FLinearColor BorderColor=bSelected?FLinearColor(1,.79f,.25f,1):
            bPlayer?FLinearColor(1,.16f,.05f,1):bOther?FLinearColor(.16f,.8f,1,1):FLinearColor(.69f,.75f,.57f,1);
        const float Width=bSelected||bPlayer||bOther?2.6f:1.15f;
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
            else { Line(Segment,BorderColor,Width); Segment.Reset(); }
        }
        Line(Segment,BorderColor,Width);
    }
    TArray<FVector2D> Rim;
    for(int32 I=0;I<=128;++I){const double A=I*2*PI/128;Rim.Add(Center+R*FVector2D(FMath::Cos(A),FMath::Sin(A)));}
    Line(Rim,FLinearColor(0.54f,0.66f,0.67f,1),1.5f);
    ++Layer;
    for(const auto& M:Markers)
    {
        FVector2D Position;
        if(!ProjectMarker(M,Yaw,Pitch,Center,R,Position)) continue;
        const FString Code=FGCivilStrategy::ResolveEntity(M.Code);
        const bool Selected=Code==SelectedCountry;
        const bool bPlayer=PlayerFronts.Contains(Code), bOther=OtherFronts.Contains(Code);
        const FLinearColor Color=Selected?FLinearColor(1,.79f,.25f,1):bPlayer?FLinearColor(1,.16f,.05f,1):
            bOther?FLinearColor(.16f,.8f,1,1):Code.Len()==3?FLinearColor(.34f,.75f,.80f,1):FLinearColor(.9f,.9f,.8f,1);
        const double Half=Selected||bPlayer||bOther?6:4;
        TArray<FVector2D> Diamond={Position+FVector2D(0,-Half),Position+FVector2D(Half,0),Position+FVector2D(0,Half),Position+FVector2D(-Half,0),Position+FVector2D(0,-Half)};
        Line(Diamond,Color,2);
    }
    return Layer;
}
FReply SGWorldGlobe::OnMouseButtonDown(const FGeometry&,const FPointerEvent& E)
{
    if(E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
    DragDistance=0;
    return FReply::Handled().CaptureMouse(AsShared());
}
FReply SGWorldGlobe::OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E)
{
    if(E.GetEffectingButton()!=EKeys::LeftMouseButton || !HasMouseCapture()) return FReply::Unhandled();
    if(DragDistance<5)
    {
        const FVector2D Size=G.GetLocalSize();
        const double R=FMath::Min(Size.X,Size.Y)*0.44*Zoom;
        if(R>0)
        {
            const FVector2D Local=G.AbsoluteToLocal(E.GetScreenSpacePosition());
            FString MarkerCode;
            double Best=100.0;
            for(const auto& M:Markers)
            {
                FVector2D Position;
                if(!ProjectMarker(M,Yaw,Pitch,Size*0.5,R,Position)) continue;
                const double Distance=FVector2D::DistSquared(Local,Position);
                if(Distance<Best){Best=Distance;MarkerCode=FGCivilStrategy::ResolveEntity(M.Code);}
            }
            if(!MarkerCode.IsEmpty())
            {
                OnCountryPicked.ExecuteIfBound(MarkerCode);
                return FReply::Handled().ReleaseMouseCapture();
            }
            const FVector2D P=(Local-Size*0.5)/R;
            const double X=P.X, V=-P.Y, D=1-X*X-V*V;
            if(D>=0)
            {
                const double Depth=FMath::Sqrt(D);
                const double Y=V*FMath::Cos(Pitch)+Depth*FMath::Sin(Pitch);
                const double Z=-V*FMath::Sin(Pitch)+Depth*FMath::Cos(Pitch);
                const double Lat=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Y,-1.0,1.0)))*100;
                const double Lon=FMath::RadiansToDegrees(FMath::Atan2(X,Z)-Yaw);
                const double L=(FMath::Fmod(Lon+540.0,360.0)-180.0)*100;
                TSet<FString> Hits;
                for(const auto& Ring:Borders())
                {
                    bool Inside=false;
                    for(int32 I=0,J=Ring.Points.Num()-1;I<Ring.Points.Num();J=I++)
                    {
                        const auto A=Ring.Points[I], B=Ring.Points[J];
                        if((A.Y>Lat)!=(B.Y>Lat) && L<(double(B.X)-A.X)*(Lat-A.Y)/(double(B.Y)-A.Y)+A.X) Inside=!Inside;
                    }
                    if(Inside){ if(Hits.Contains(Ring.Code)) Hits.Remove(Ring.Code); else Hits.Add(Ring.Code); }
                }
                if(Hits.Num()==1) for(const FString& Code:Hits) OnCountryPicked.ExecuteIfBound(Code);
            }
        }
    }
    return FReply::Handled().ReleaseMouseCapture();
}
FReply SGWorldGlobe::OnMouseMove(const FGeometry&,const FPointerEvent& E)
{
    if(!HasMouseCapture()) return FReply::Unhandled();
    DragDistance+=E.GetCursorDelta().Size();
    Yaw=FMath::Fmod(Yaw+E.GetCursorDelta().X*0.008,2.0*PI);
    Pitch=FMath::Clamp(Pitch+E.GetCursorDelta().Y*0.008,-1.5,1.5);
    Invalidate(EInvalidateWidgetReason::Paint); return FReply::Handled();
}
FReply SGWorldGlobe::OnMouseWheel(const FGeometry&,const FPointerEvent& E)
{
    Zoom=FMath::Clamp(Zoom+E.GetWheelDelta()*0.1,0.65,1.1);
    Invalidate(EInvalidateWidgetReason::Paint); return FReply::Handled();
}
