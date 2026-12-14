// 캐릭터를 따라가는 카메라의 거리와 위치 보정을 담당합니다.
// 팔 길이나 충돌 상태에 따라 카메라 위치가 조정되도록 엔진의 카메라 지지대를 확장합니다.

#include "Player/Character/ICCameraSpringArm.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "NPC/Character/ICNPCBase.h"
#include "World/State/ICWorldStateSubsystem.h"

FVector UICCameraSpringArm::BlendLocations(const FVector& Desired,const FVector& Hit,bool bHit,float DeltaTime)
{
    const FVector Origin=GetComponentLocation()+TargetOffset;
    FVector SafeLocation=bHit?Hit:Desired;
    if (bHit)
    {
        const UWorld* World = GetWorld();
        const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
        const auto* State = GameInstance ? GameInstance->GetSubsystem<UICWorldStateSubsystem>() : nullptr;
        if (State)
        {
            FCollisionQueryParams Query(SCENE_QUERY_STAT(ICCompanionCameraProbe), false, GetOwner());
            const FCollisionShape Probe = FCollisionShape::MakeSphere(ProbeSize);
            SafeLocation = Desired;
            for (;;)
            {
                FHitResult Obstruction;
                if (!World->SweepSingleByChannel(Obstruction, Origin, Desired, FQuat::Identity, ProbeChannel, Probe, Query))
                    break;
                const auto* NPC = Cast<AICNPCBase>(Obstruction.GetActor());
                const auto* Member = NPC ? State->GetStoredCharacter(NPC->GetCharacterID()) : nullptr;
                if (!Member || Member->Mode != EICCharacterMode::Companion || Member->PartySlot < 0)
                {
                    SafeLocation = Obstruction.Location;
                    break;
                }
                Query.AddIgnoredActor(NPC);
            }
        }
    }
    const FVector Offset=SafeLocation-Origin;
    const float SafeDistance=Offset.Size();
    // Retract immediately for collision; ease only outward, never beyond the safe trace.
    PreviousDistance=PreviousDistance<0.f||SafeDistance<PreviousDistance?SafeDistance:
        FMath::FInterpTo(PreviousDistance,SafeDistance,DeltaTime,8.f);
    return Origin+Offset.GetSafeNormal()*FMath::Min(PreviousDistance,SafeDistance);
}
