// 선택한 프리셋을 플레이어의 메시와 애니메이션에 적용합니다.
// 캐릭터가 쓰는 모습과 뼈대 애니메이션을 함께 갱신할 때 사용합니다.

#pragma once
#include "CoreMinimal.h"
class USkeletalMeshComponent;
class USkeletalMesh;
class UAnimInstance;

namespace ICPlayerAppearance
{
    bool IsFirstPoseReady(USkeletalMeshComponent* Component);
    bool PrepareFirstPose(USkeletalMeshComponent* Component);
    bool Apply(USkeletalMeshComponent* Component,USkeletalMesh* Mesh,TSubclassOf<UAnimInstance> AnimClass,const FTransform& Transform);
}
