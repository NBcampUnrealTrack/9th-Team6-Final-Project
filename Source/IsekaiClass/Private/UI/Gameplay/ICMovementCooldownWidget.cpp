// 회피나 이동 동작의 재사용 대기 상태를 표시합니다.
// 실제 전투 또는 이동 시스템의 남은 시간을 읽어 UI를 갱신합니다.

#include "UI/Gameplay/ICMovementCooldownWidget.h"
#include "UI/Gameplay/ICGameplayLayout.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/PanelWidget.h"
#include "HAL/PlatformTime.h"
#include "Rendering/DrawElementTypes.h"
#include "Widgets/SLeafWidget.h"

class SICRadialCooldown : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SICRadialCooldown) {} SLATE_END_ARGS()
    void Construct(const FArguments&) {}
    float Progress = 1, Thickness = 14;
    float StartAngle=0,SweepAngle=360;
    FLinearColor Fill;
    FLinearColor Track = FLinearColor::Transparent;
    float RotationPeriod = 0.f;
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(UICRadialCooldownBar::Diameter); }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
        FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool) const override
    {
        const FVector2D Size=Geometry.GetLocalSize();
        const float Width=FMath::Clamp(Thickness,1.f,float(FMath::Min(Size.X,Size.Y)*.45));
        const float Radius=FMath::Max(0.,FMath::Min(Size.X,Size.Y)*.5-Width*.5-1);
        const auto DrawArc=[&](float Angle, float Sweep, FLinearColor Color, int32 Z)
        {
            if (Sweep <= 0 || Radius <= 0 || Color.A <= 0) return;
            const int32 Segments = FMath::Max(1, FMath::CeilToInt(128 * Sweep / 360.f));
            TArray<FVector2D> Points;Points.Reserve(Segments+1);
            for(int32 Index=0;Index<=Segments;++Index)
                Points.Add(Size*.5+UICRadialCooldownBar::ClockwisePoint((Angle+Sweep*Index/Segments)/360.f)*Radius);
            FSlateDrawElement::MakeLines(Elements,Z,Geometry.ToPaintGeometry(),Points,
                ESlateDrawEffect::None,Color*Style.GetColorAndOpacityTint(),true,Width);
        };
        const bool bDrawTrack = Track.A > 0.f;
        if (bDrawTrack) DrawArc(0.f, 360.f, Track, Layer);
        // MoviePlayer paints this from its loading thread while the game clock is stopped.
        const float Angle = RotationPeriod > 0.f
            ? StartAngle + 360.f * float(FMath::Fmod(FPlatformTime::Seconds(), double(RotationPeriod)) / RotationPeriod)
            : StartAngle;
        const int32 ArcLayer = Layer + int32(bDrawTrack);
        DrawArc(Angle, SweepAngle * Progress, Fill, ArcLayer);
        return ArcLayer;
    }
};

FVector2D UICRadialCooldownBar::ClockwisePoint(float Fraction)
{
    const double Angle=2*PI*Fraction;
    return {FMath::Sin(Angle),-FMath::Cos(Angle)};
}

TSharedRef<SWidget> UICRadialCooldownBar::RebuildWidget()
{
    Ring=SNew(SICRadialCooldown);
    SynchronizeProperties();
    return Ring.ToSharedRef();
}

void UICRadialCooldownBar::SynchronizeProperties()
{
    Super::SynchronizeProperties();
    if(!Ring)return;
    Ring->Progress=FMath::IsFinite(Progress)?FMath::Clamp(Progress,0.f,1.f):0.f;
    Ring->Thickness=Thickness;Ring->Fill=FillColor;Ring->StartAngle=StartAngleDegrees;Ring->SweepAngle=SweepAngleDegrees;
    Ring->Track = TrackColor;
    Ring->RotationPeriod = RotationPeriod;
    Ring->ForceVolatile(RotationPeriod > 0.f);
    Ring->Invalidate(EInvalidateWidgetReason::Paint);
}

void UICRadialCooldownBar::SetProgress(float Value)
{
    const float Clamped=FMath::IsFinite(Value)?FMath::Clamp(Value,0.f,1.f):0.f;
    if(Progress==Clamped)return;
    Progress=Clamped;SynchronizeProperties();
}

void UICRadialCooldownBar::ReleaseSlateResources(bool bReleaseChildren)
{
    Super::ReleaseSlateResources(bReleaseChildren);Ring.Reset();
}

void UICMovementCooldownWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    RefreshCooldown();
}

void UICMovementCooldownWidget::NativePreConstruct()
{
    Super::NativePreConstruct();RefreshCooldown();
}

void UICMovementCooldownWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);RefreshCooldown();
}

void UICMovementCooldownWidget::RefreshCooldown()
{
    const auto* Player=Cast<AICPlayerCharacter>(GetOwningPlayerPawn());
    const auto* ASC=Player?Player->GetICAbilitySystem():nullptr;
    RemainingSeconds=ASC?ASC->GetMovementCooldownRemaining():0;
    Progress=ASC?ASC->GetMovementCooldownProgress():1.f;
    bReady=RemainingSeconds<=0;
    bool bShow=ASC&&ASC->IsAlive()&&!bReady;
    if(bShow)
    {
        if(auto* Placement=Cast<UCanvasPanelSlot>(Slot))
        {
            FVector2D Screen;
            bShow=GetParent()&&UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(
                GetOwningPlayer(),Player->GetActorLocation(),Screen,false);
            if(bShow)
            {
                const auto ViewportGeometry=UWidgetLayoutLibrary::GetViewportWidgetGeometry(this);
                Placement->SetPosition(GetParent()->GetCachedGeometry().AbsoluteToLocal(ViewportGeometry.LocalToAbsolute(Screen)));
            }
        }
    }
    if(auto* Bar=Cast<UICRadialCooldownBar>(GetWidgetFromName(TEXT("RING_Cooldown"))))
    {
        Bar->SetProgress(IsDesignTime()?.6f:Progress);
        // Keep the transparent owner ticking so a later dash can reveal the arc again.
        Bar->SetVisibility(bShow||IsDesignTime()?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);
    }
}
