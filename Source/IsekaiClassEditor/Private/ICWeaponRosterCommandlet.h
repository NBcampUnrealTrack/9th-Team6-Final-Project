// 검증된 무기 목록과 연결 데이터를 Unreal 데이터 표에 반영합니다.
// 수정 전 CSV·수정 후 CSV와 현재 에셋을 비교해 지정된 필드만 바꾸고 검증 모드로 다시 확인할 수 있습니다.

#pragma once

#include "Commandlets/Commandlet.h"
#include "ICWeaponRosterCommandlet.generated.h"

/** Applies only fields changed in the backed-up and staged weapon-roster CSVs. */
UCLASS()
class UICWeaponRosterCommandlet : public UCommandlet
{
    GENERATED_BODY()

public:
    UICWeaponRosterCommandlet();
    int32 Main(const FString& Params) override;
};
