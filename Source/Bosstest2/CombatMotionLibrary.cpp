// 전투 모션을 선택하고 실행하는 공통 동작을 한곳에 둡니다.
// 몬스터마다 같은 절차를 반복 작성하지 않도록 관련 자산과 재생을 처리합니다.

#include "CombatMotionLibrary.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Engine/SkeletalMesh.h"

bool UCombatMotionLibrary::ConfigureNPC(USkeletalMeshComponent* Mesh,bool bDragon)
{
    // The boss handoff deliberately excludes the ordinary dragon test setup.
    if(bDragon || !Mesh || !Mesh->GetSkeletalMeshAsset()) return false;
    const TCHAR* Path=TEXT("/Game/BossTest/Animation/ABP_ResearchSevarog.ABP_ResearchSevarog_C");
    UClass* Class=LoadClass<UAnimInstance>(nullptr,Path);
    if(!Mesh || !Class) return false;
    if(Mesh->GetAnimClass()!=Class) Mesh->SetAnimInstanceClass(Class);
    if(UAnimInstance* Instance=Mesh->GetAnimInstance()) Instance->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
    return Mesh->GetAnimInstance()!=nullptr;
}

UAnimMontage* UCombatMotionLibrary::PlayAction(USkeletalMeshComponent* Mesh,UAnimSequenceBase* Animation,float Rate,
    float BlendIn,float BlendOut,bool bHoldLastFrame,FName Slot,float StartPosition)
{
    if(!Mesh || !Animation || !Mesh->GetSkeletalMeshAsset() ||
        Animation->GetSkeleton()!=Mesh->GetSkeletalMeshAsset()->GetSkeleton()) return nullptr;
    UAnimInstance* Instance=Mesh->GetAnimInstance();
    if(!Instance || Mesh->GetAnimationMode()!=EAnimationMode::AnimationBlueprint) return nullptr;
    UAnimMontage* Montage=UAnimMontage::CreateSlotAnimationAsDynamicMontage(Animation,Slot,BlendIn,BlendOut,1,1);
    if(!Montage) return nullptr;
    Montage->bEnableAutoBlendOut=!bHoldLastFrame;
    Instance->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
    // UE enforces one montage per slot group only when this flag is true.
    // Leaving held death montages active makes them return after the revival fades out.
    if(Instance->Montage_Play(Montage,FMath::Max(0.05f,Rate),EMontagePlayReturnType::MontageLength,StartPosition,true)<=0) return nullptr;
    return Montage;
}

void UCombatMotionLibrary::StopAction(USkeletalMeshComponent* Mesh,float BlendOut,FName Slot)
{
    if(Mesh && Mesh->GetAnimInstance()) Mesh->GetAnimInstance()->StopSlotAnimation(BlendOut,Slot);
}
void UCombatMotionLibrary::SetActionPosition(USkeletalMeshComponent* Mesh,float Position)
{
    if(Mesh && Mesh->GetAnimInstance())
        if(UAnimMontage* Montage=Mesh->GetAnimInstance()->GetCurrentActiveMontage())
            Mesh->GetAnimInstance()->Montage_SetPosition(Montage,Position);
}
