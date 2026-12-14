#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "Engine/StreamableManager.h"
#include "ICCombatAssetCache.generated.h"

struct FICSkillRow;
struct FICCombatPresentation;
class UAnimMontage;

// 월드가 바뀌면 이전 지역의 연출 참조도 해제합니다. 저장 데이터에는 포함되지 않습니다.
UCLASS()
class UICCombatAssetCache : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    static void Request(UWorld* World, TArray<FSoftObjectPath> Paths, TFunction<void()> Ready = {});
    static void Prepare(UWorld* World, const FICCombatPresentation& Presentation, UAnimMontage* Montage);
    static void PrepareSkill(UWorld* World, const FICSkillRow& Skill);
private:
#if WITH_EDITOR
    // 한 월드의 요청을 합쳐 같은 프레임에 여러 연출을 준비하지 않습니다.
    TMap<FSoftObjectPath, double> PendingSystems;
    void PumpSystems();
#endif
    TArray<TSharedPtr<FStreamableHandle>> Recent;
};
