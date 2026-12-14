// 무기를 꺼내거나 넣는 애니메이션에서 처리 시점을 알립니다.
// 타임라인에 지정한 때에 장착 화면과 무기 상태를 맞춥니다.

#include "Combat/Animation/ICWeaponAnimNotify.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/ActiveMontageInstanceScope.h"
#include "Animation/AnimNotifyQueue.h"

void UICWeaponAnimNotify::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
    Super::Notify(MeshComp, Animation, EventReference);
    auto* Player = MeshComp ? Cast<AICPlayerCharacter>(MeshComp->GetOwner()) : nullptr;
    const auto* Context = EventReference.GetContextData<UE::Anim::FAnimNotifyMontageInstanceContext>();
    if (Player && Context) Player->NotifyWeaponVisibility(Context->MontageInstanceID, bDraw);
}

FString UICWeaponAnimNotify::GetNotifyName_Implementation() const
{
    return bDraw ? TEXT("Draw weapon") : TEXT("Put away weapon");
}
