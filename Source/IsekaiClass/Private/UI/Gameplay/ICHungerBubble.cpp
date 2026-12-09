#include "UI/Gameplay/ICHungerBubble.h"

#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/Images/SImage.h"

UICHungerBubble::UICHungerBubble(const FObjectInitializer& Initializer)
    : Super(Initializer)
{
    static ConstructorHelpers::FObjectFinder<UTexture2D> Art(
        TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/HUD/T_IC_HUD_HungerBubble.T_IC_HUD_HungerBubble"));
    BubbleTexture = Art.Object;
}

TSharedRef<SWidget> UICHungerBubble::RebuildWidget()
{
    BubbleBrush.SetResourceObject(BubbleTexture);
    BubbleBrush.SetImageSize(DisplaySize());
    BubbleBrush.DrawAs = ESlateBrushDrawType::Image;
    // Trim the transparent padding in the approved 1254 × 1254 source for head-relative placement.
    BubbleBrush.SetUVRegion(FBox2D(FVector2D(172, 268) / 1254.0, FVector2D(1065, 991) / 1254.0));
    return SNew(SImage).Image(&BubbleBrush);
}
