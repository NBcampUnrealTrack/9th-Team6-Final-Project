// 지역 지도와 지도 위의 오브젝트 표시를 관리합니다.
// 월드 좌표를 지도 좌표로 바꾸어 표식이나 경로를 화면의 맞는 위치에 보여 줍니다.

#pragma once

#include "Blueprint/UserWidget.h"
#include "World/ICAtlasCatalog.h"
#include "ICAtlasMapView.generated.h"

class UTexture2D;
class UButton;
class SICAtlasMapCanvas;
class UICAtlasMapView;

/** Draws the data-driven terrain and discovery masks inside the atlas WBP. */
UCLASS()
class ISEKAICLASS_API UICAtlasMapCanvas : public UWidget
{
    GENERATED_BODY()

public:
    void SetView(UICAtlasMapView* View);
    virtual void ReleaseSlateResources(bool bReleaseChildren) override;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atlas") TObjectPtr<UTexture2D> Terrain;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Atlas") TObjectPtr<UTexture2D> DiscoveryMask;

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;

private:
    TWeakObjectPtr<UICAtlasMapView> AtlasView;
    TSharedPtr<SICAtlasMapCanvas> Canvas;
};

DECLARE_DELEGATE_OneParam(FICAtlasTravel, FName);

UCLASS()
class ISEKAICLASS_API UICAtlasMapView : public UUserWidget
{
    GENERATED_BODY()

public:
    static UICAtlasMapView* Create(APlayerController* PC);
    static void BuildLayout(UWidgetTree* Tree);
    void Configure(FName CurrentWarp = NAME_None, const TArray<FName>& LoadedWarps = {}, bool bRevealDiscovery=false);
    void SetDestinations(const TArray<FName>& LoadedWarps);
    void RefreshDiscovery();
    UFUNCTION() void ShowWorldMap();
    FName SelectedRegion() const;
    FName SelectedWarp() const;
    bool CanTravelToSelection() const { return MayTravel(Selected); }
    bool HandleNavigation(FKey Key, bool bRepeat = false);
    FICAtlasTravel OnTravel;
    FSimpleDelegate OnRegionChanged;

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& Geometry, float Delta) override;
    virtual FReply NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual void NativeOnMouseCaptureLost(const FCaptureLostEvent& Event) override;
    virtual void NativeOnMouseLeave(const FPointerEvent& Event) override;

private:
    friend class SICAtlasMapCanvas;
    int32 PaintMap(const FGeometry& Geometry, FSlateWindowElementList& Elements, int32 Layer) const;
    void UpdateBackButton(const FGeometry& Geometry);
    FBox2D FrameRect(const FGeometry& Geometry) const;
    FBox2D ArtRect(const FGeometry& Geometry) const;
    FBox2D CaptionRect(int32 Index, const FBox2D& Frame, const FBox2D& Art, FSlateFontInfo& Font) const;
    int32 RegionAt(const FGeometry& Geometry, FVector2D Position) const;
    void Select(int32 Index);
    void UpdateHover(int32 Index, bool bPlaySound = false);
    bool IsTravelMap() const { return !SourceWarp.IsNone(); }
    void BuildFog();
    bool MayTravel(int32 Index) const;

    UPROPERTY(Transient) TObjectPtr<UICAtlasMapCanvas> MapCanvas;
    UPROPERTY(Transient) TObjectPtr<UButton> BackButton;
    FSlateBrush ArtBrush;
    FSlateBrush FogBrush;
    TArray<uint8> FogAlpha;
    TArray<uint8> DiscoveryFogFrom, DiscoveryFogBlend;
    float DiscoveryElapsed=0.f;
    TArray<uint8> HoverAlpha;
    TArray<FICAtlasRegionRow> Regions;
    TSet<FName> Known;
    TSet<FName> OpenWarps;
    TSet<FName> Destinations;
    FName SourceWarp;
    int32 Selected = INDEX_NONE;
    int32 Hovered = INDEX_NONE;
    int32 Pressed = INDEX_NONE;
    int32 KeyboardRegion = INDEX_NONE;
    bool bDiscoveryLoaded = false;
};
