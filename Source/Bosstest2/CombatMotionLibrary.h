// 전투 모션을 선택하고 실행하는 공통 동작을 한곳에 둡니다.
// 몬스터마다 같은 절차를 반복 작성하지 않도록 관련 자산과 재생을 처리합니다.

#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CombatMotionLibrary.generated.h"
class USkeletalMeshComponent;
class UAnimSequenceBase;
class UAnimMontage;

UCLASS()
class BOSSTEST2_API UCombatMotionLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    static bool ConfigureNPC(USkeletalMeshComponent* Mesh,bool bDragon=false);
    static UAnimMontage* PlayAction(USkeletalMeshComponent* Mesh,UAnimSequenceBase* Animation,float Rate=1,
        float BlendIn=0.12f,float BlendOut=0.18f,bool bHoldLastFrame=false,FName Slot=TEXT("DefaultSlot"),float StartPosition=0);
    static void StopAction(USkeletalMeshComponent* Mesh,float BlendOut=0.18f,FName Slot=TEXT("DefaultSlot"));
    static void SetActionPosition(USkeletalMeshComponent* Mesh,float Position);
};
