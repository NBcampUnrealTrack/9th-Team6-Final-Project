// UI 화면의 위젯 블루프린트 에셋을 준비하거나 검사합니다.
// 게임 코드를 불러 화면을 사용하는 방식과 에디터에서 위젯 배치를 고치는 작업을 연결하는 도구입니다.

#pragma once

#include "Commandlets/Commandlet.h"
#include "ICWidgetBlueprintsCommandlet.generated.h"

/** Inspects the project UI assets and installs the missing editable templates with -Apply. */
UCLASS()
class UICWidgetBlueprintsCommandlet : public UCommandlet
{
    GENERATED_BODY()

public:
    UICWidgetBlueprintsCommandlet();
    virtual int32 Main(const FString& Params) override;
};
