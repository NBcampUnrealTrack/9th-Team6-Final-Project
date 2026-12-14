// 현재 입력 장치에 맞는 버튼 이름과 아이콘을 선택합니다.
// 같은 상호작용도 키보드와 패드에서 각자 누를 키로 표시할 수 있게 합니다.

#pragma once

#include "CoreMinimal.h"
#include "Input/ICInputTypes.h"

class AICPlayerController;
class ULocalPlayer;
class UTextBlock;
class UUserWidget;

/** Shared device-aware prompts. Input hints never control pointer availability. */
namespace ICInputPresentation
{
    bool UsesGamepad(const ULocalPlayer* Player);
    FText KeyLabel(FKey Key);
    FText CommandLabel(const AICPlayerController* Controller, EICInputCommand Command, int32 Slot = 0);
    FText ForDevice(const AICPlayerController* Controller, const FText& Keyboard, const FText& Gamepad);
    /** Gamepad templates may use {Accept}, {Back}, {FaceLeft} and {FaceTop}. */
    void SetHint(UTextBlock* Label, AICPlayerController* Controller, const FText& Keyboard, const FText& Gamepad);
    void RefreshHints(ULocalPlayer* Player);
    void BindTreeHints(UUserWidget* Widget);
}
