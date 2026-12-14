// NPC 호감도를 하트 등 화면에서 읽기 쉬운 형태로 표시합니다.
// 실제 호감도 숫자를 받아 채워진 하트와 표시 상태를 갱신합니다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ICAffinityHeartsWidget.generated.h"

UCLASS(Blueprintable)
class ISEKAICLASS_API UICAffinityHeartsWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Affinity", meta=(ClampMin="0", ClampMax="500"))
    int32 Affinity = 0;
    UFUNCTION(BlueprintCallable, Category="Affinity") void SetAffinity(int32 Value);
protected:
    virtual void NativePreConstruct() override;
private:
    void RefreshHearts();
};
