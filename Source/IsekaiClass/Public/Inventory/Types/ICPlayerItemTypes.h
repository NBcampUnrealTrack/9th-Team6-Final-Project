// 플레이어 아이템을 표현하는 공통 자료형을 연결합니다.
// 가방과 아이템 처리 코드가 사용하는 정의를 한곳에서 참조할 수 있게 합니다.

#pragma once
#include "CoreMinimal.h"
#include "Inventory/Types/ICInventoryTypes.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "ICPlayerItemTypes.generated.h"

USTRUCT(BlueprintType)
struct FPlayerEquipmentStats
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) TArray<FICStatModifier> Modifiers;
    UPROPERTY(BlueprintReadOnly) float Attack=0.f;
    UPROPERTY(BlueprintReadOnly) float Defense=0.f;
    UPROPERTY(BlueprintReadOnly) float MaxHP=0.f;
    UPROPERTY(BlueprintReadOnly) float MaxMP=0.f;
    UPROPERTY(BlueprintReadOnly) float MaxSP=0.f;
    UPROPERTY(BlueprintReadOnly) float AttackSpeed=0.f;
    UPROPERTY(BlueprintReadOnly) float MoveSpeed=0.f;
    UPROPERTY(BlueprintReadOnly) float CriticalRate=0.f;
};
