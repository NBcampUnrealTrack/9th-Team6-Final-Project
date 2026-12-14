// 동료 목록과 현재 파티 구성을 화면에 표시합니다.
// 파티가 달라지면 동료의 이름과 상태를 다시 반영합니다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ICCompanionGroupWidget.generated.h"

class UICWorldStateSubsystem;

UCLASS(Blueprintable)
class ISEKAICLASS_API UICCompanionGroupWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Companions") void RefreshCompanions();
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativePreConstruct() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
private:
    UPROPERTY(Transient) TObjectPtr<UICWorldStateSubsystem> BoundState;
    bool bRefreshing = false;
    UFUNCTION() void CharacterChanged(FName CharacterID);
};
