// HUD의 단축 슬롯 여러 개를 만들고 입력 정보를 연결합니다.
// 실제 가방 슬롯에 따라 각 칸의 아이콘과 사용 상태를 갱신합니다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ICQuickSlotsWidget.generated.h"

class UICWorldStateSubsystem;
class UTexture2D;
struct FICItemRow;

UCLASS(Blueprintable)
class ISEKAICLASS_API UICQuickSlotsWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="QuickSlots") void RefreshQuickSlots();
    static UTexture2D* ResolveHUDIcon(const FICItemRow* Item);
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativePreConstruct() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
private:
    UPROPERTY(Transient) TObjectPtr<UICWorldStateSubsystem> BoundState;
};
