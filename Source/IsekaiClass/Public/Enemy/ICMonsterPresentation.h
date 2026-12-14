// 몬스터의 외형과 자세를 실제 스폰 상태 및 전투 상태에 맞춥니다.
// 연출용 메시와 애니메이션을 선택해 몬스터가 플레이에서 올바르게 표시되도록 합니다.

#pragma once
#include "CoreMinimal.h"

class USkeletalMeshComponent;
struct FICMonsterRow;

namespace ICMonsterPresentation
{
    // The existing ten normal monsters have a median authored height of 160.49 cm.
    // Use one stable reference for field monsters and both companion categories.
    inline constexpr double NormalFieldHeightCm=160.;
    inline constexpr double NormalPetRatio=.35;
    inline constexpr double RegionalBossPetRatio=.5;
    FBoxSphereBounds VisualBounds(const USkeletalMeshComponent* Mesh);
    double VisualHeight(const USkeletalMeshComponent* Mesh);
    double PetHeight(const FICMonsterRow& Definition);
    bool FitHeight(USkeletalMeshComponent* Mesh,double HeightCm);
    void SetFeetHeight(USkeletalMeshComponent* Mesh,double WorldZ);
    void ApplyMaterialOverrides(USkeletalMeshComponent& Mesh,const FICMonsterRow& Definition);
    bool ConfigurePetMesh(USkeletalMeshComponent& Visual,const FICMonsterRow& Definition);
}
