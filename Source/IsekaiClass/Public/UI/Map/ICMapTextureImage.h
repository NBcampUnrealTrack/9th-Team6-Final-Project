// 지역 지도 텍스처를 지도 위젯에 표시하는 부분입니다.
// 텍스처와 화면 배치 정보를 맞춰 확대나 이동 때 올바르게 보이도록 합니다.

#pragma once
#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "ICMapTextureImage.generated.h"
class UTexture2D;
class SICMapTextureImage;

enum class EICMinimapMarker : uint8 { Monster, Boss, RecipeChest, ItemChest, GrowthChest, Quest };

struct FICMinimapMarker
{
    FVector2D Offset; // Relative to the centre, in map diameters.
    EICMinimapMarker Type;

    bool operator==(const FICMinimapMarker&) const = default;
};

struct FICMinimapView
{
    FVector2D CenterUV{.5, .5};
    FVector2D RightUV = FVector2D::ZeroVector;
    FVector2D DownUV = FVector2D::ZeroVector;
    FVector2D Forward{1, 0};
    double WidthCm = 16250.;
    TOptional<double> PlayerAngle;
    TOptional<FVector2D> PortalDirection; // Unit direction in the camera-up minimap.
    TArray<FICMinimapMarker> Markers;

    FVector2D ProjectOffset(FVector2D WorldOffset) const;
    FVector2D SampleUV(FVector2D Offset) const;
    bool operator==(const FICMinimapView&) const = default;
};

/** Paints rectangular map images and the HUD's circular minimap. */
UCLASS()
class ISEKAICLASS_API UICMapTextureImage : public UWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Map image") TObjectPtr<UTexture2D> Texture;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Map image") bool bFadeEdges=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Map image") FVector2D UVMin=FVector2D::ZeroVector;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Map image") FVector2D UVMax=FVector2D(1.0,1.0);
    UFUNCTION(BlueprintCallable) void SetTexture(UTexture2D* Value);
    UFUNCTION(BlueprintCallable) void SetUVRegion(FVector2D Min,FVector2D Max);
    void SetMinimapView(FICMinimapView View);
    const TOptional<FICMinimapView>& GetMinimapView() const { return MinimapView; }
    /** Clip geometry, not the requested UV window, so map edges never stretch under markers. */
    static bool ClipUVRegion(FVector2D Min,FVector2D Max,FVector2D& LocalMin,FVector2D& LocalMax);
    virtual void SynchronizeProperties() override;
    virtual void ReleaseSlateResources(bool Children) override;
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
private:
    TSharedPtr<SICMapTextureImage> Image;
    TOptional<FICMinimapView> MinimapView;
};
