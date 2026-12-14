// 아이템 단축 슬롯 한 칸의 아이콘, 수량과 입력 안내를 보여 줍니다.
// 가방과 연결된 슬롯 상태를 읽어 빈 칸과 사용 가능한 칸을 구분합니다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ICQuickSlotWidget.generated.h"

class UTexture2D;

UCLASS(Blueprintable)
class ISEKAICLASS_API UICQuickSlotWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly, Category="QuickSlot") FName ItemID;
    UPROPERTY(BlueprintReadOnly, Category="QuickSlot") int32 Count = 0;
    UPROPERTY(BlueprintReadOnly, Category="QuickSlot") TObjectPtr<UTexture2D> Icon;
    UFUNCTION(BlueprintCallable, Category="QuickSlot") void SetItem(FName InItemID, int32 InCount, UTexture2D* InIcon);
    UPROPERTY(BlueprintReadWrite,Category="QuickSlot") int32 SlotNumber=1;
    void SetSlotNumber(int32 Number){SlotNumber=Number;RefreshPresentation();}
protected:
    virtual void NativePreConstruct() override;
    virtual void NativeTick(const FGeometry& Geometry,float DeltaSeconds) override;
private:
    bool bGamepadHints=false;
    void RefreshPresentation();
    void RefreshCooldown();
};
