#pragma once

#include "Blueprint/UserWidget.h"
#include "ICHungerBubble.generated.h"

UCLASS()
class ISEKAICLASS_API UICHungerBubble : public UUserWidget
{
    GENERATED_BODY()

public:
    explicit UICHungerBubble(const FObjectInitializer& Initializer);
    static FVector2D DisplaySize() { return FVector2D(99.0, 79.5); }

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;

private:
    UPROPERTY()
    TObjectPtr<class UTexture2D> BubbleTexture;
    UPROPERTY(Transient)
    FSlateBrush BubbleBrush;
};
