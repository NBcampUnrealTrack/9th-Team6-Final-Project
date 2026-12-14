// 허기 상태에서 플레이어에게 보여 줄 말풍선이나 안내를 관리합니다.
// 내부 생존 수치를 읽어 화면 표시가 필요한 때에만 보여 줍니다.

#pragma once

#include "Blueprint/UserWidget.h"
#include "ICHungerBubble.generated.h"

class UImage;
class UWidgetTree;

/** WBP_IC_HungerBubble owns the image, crop and on-screen size. The controller tracks the player. */
UCLASS(Blueprintable)
class ISEKAICLASS_API UICHungerBubble : public UUserWidget
{
    GENERATED_BODY()

public:
    FVector2D GetBubbleSize() const;
    static bool BuildLayout(UWidgetTree& Tree);

private:
    // 디자이너에서 이미지와 Brush Image Size를 수정한다. 바인딩 이름은 유지한다.
    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UImage> IMG_HungerBubble;
};
