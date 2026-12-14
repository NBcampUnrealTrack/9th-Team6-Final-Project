// 플레이어와 동료의 파티 상태 및 함께 있을 때 적용되는 효과를 계산합니다.
// 동료가 바뀌면 효과 재계산에 필요한 정보를 전투 코드에 제공합니다.

#pragma once
#include "CoreMinimal.h"
struct FICWorldState;
struct FICCharacterState;
struct FICSynergyRow;
class UICDefinitionSubsystem;
class UICAbilitySystemComponent;
namespace ICPartyStatus
{
    ISEKAICLASS_API TArray<const FICSynergyRow*> ActiveSynergies(const FICWorldState&,UICDefinitionSubsystem*,const UICAbilitySystemComponent* Recipient=nullptr);
    ISEKAICLASS_API uint32 CompositionKey(const FICWorldState&);
    ISEKAICLASS_API bool HasBuff(const FICCharacterState&,const FICWorldState&,UICDefinitionSubsystem*);
    ISEKAICLASS_API FText Describe(const FICCharacterState&,const FICWorldState&,UICDefinitionSubsystem*,double PlaySecond,const UICAbilitySystemComponent* Recipient=nullptr);
}
