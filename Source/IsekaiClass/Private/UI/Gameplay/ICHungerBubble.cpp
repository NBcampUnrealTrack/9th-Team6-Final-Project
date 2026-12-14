// 허기 상태에서 플레이어에게 보여 줄 말풍선이나 안내를 관리합니다.
// 내부 생존 수치를 읽어 화면 표시가 필요한 때에만 보여 줍니다.

#include "UI/Gameplay/ICHungerBubble.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"

FVector2D UICHungerBubble::GetBubbleSize() const
{
    return IMG_HungerBubble ? FVector2D(IMG_HungerBubble->GetBrush().GetImageSize()) : FVector2D(99.0, 79.5);
}

bool UICHungerBubble::BuildLayout(UWidgetTree& Tree)
{
    static const TCHAR* AssetPath = TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/HUD/T_IC_HUD_HungerBubble.T_IC_HUD_HungerBubble");
    auto* Texture = LoadObject<UTexture2D>(nullptr, AssetPath);
    if (!Texture) return false;
    auto* Image = Tree.ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IMG_HungerBubble"));
    FSlateBrush Brush;
    Brush.SetResourceObject(Texture);
    Brush.SetImageSize(FVector2D(99.0, 79.5));
    Brush.DrawAs = ESlateBrushDrawType::Image;
    // 원본의 투명 여백을 제외한다. 1254×1254 원본의 픽셀 좌표이다.
    Brush.SetUVRegion(FBox2D(FVector2D(172, 268) / 1254.0, FVector2D(1065, 991) / 1254.0));
    Image->SetBrush(Brush);
    Tree.RootWidget = Image;
    return true;
}
