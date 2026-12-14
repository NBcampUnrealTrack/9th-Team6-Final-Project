// 그림 원본을 Unreal 텍스처로 가져오고 아이템 아이콘에 연결합니다.
// 아이콘 파일과 아이템 ID를 연결한 목록을 받아 에셋이나 데이터가 맞는지 검사하는 실행 경로도 있습니다.

#pragma once

#include "Commandlets/Commandlet.h"
#include "ICProductionIconsCommandlet.generated.h"

/** Imports item PNGs and keeps the live item DataTable and its CSV in sync. */
UCLASS()
class UICProductionIconsCommandlet : public UCommandlet
{
    GENERATED_BODY()

public:
    UICProductionIconsCommandlet();
    virtual int32 Main(const FString& Params) override;
};
