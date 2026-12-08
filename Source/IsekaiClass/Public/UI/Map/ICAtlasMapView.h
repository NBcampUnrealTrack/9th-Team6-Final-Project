#pragma once

#include "Blueprint/UserWidget.h"
#include "World/ICAtlasCatalog.h"
#include "ICAtlasMapView.generated.h"

class UTexture2D;

DECLARE_DELEGATE_OneParam(FICAtlasTravel, FName);

UCLASS()
class ISEKAICLASS_API UICAtlasMapView : public UUserWidget
{
    GENERATED_BODY()

public:
    void Configure(FName CurrentWarp = NAME_None, const TArray<FName>& LoadedWarps = {}, bool bRevealDiscovery=false);
    void RefreshDiscovery();
    void ShowWorldMap();
    FName SelectedRegion() const;
    bool HandleNavigation(FKey Key, bool bRepeat = false);
    FICAtlasTravel OnTravel;
    FSimpleDelegate OnRegionChanged;

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& Geometry, float Delta) override;
    virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
        FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
    virtual FReply NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual void NativeOnMouseLeave(const FPointerEvent& Event) override;

private:
    FBox2D FrameRect(const FGeometry& Geometry) const;
    FBox2D ArtRect(const FGeometry& Geometry) const;
    FBox2D CaptionRect(int32 Index, const FBox2D& Frame, const FBox2D& Art, FSlateFontInfo& Font) const;
    int32 RegionAt(const FGeometry& Geometry, FVector2D Position) const;
    void Select(int32 Index);
    void UpdateHover(int32 Index);
    void BuildFog();
    bool MayTravel(int32 Index) const;

    UPROPERTY(Transient) TObjectPtr<UTexture2D> Artwork;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> FogArtwork;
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
    int32 KeyboardRegion = INDEX_NONE;
    bool bDiscoveryLoaded = false;
};
