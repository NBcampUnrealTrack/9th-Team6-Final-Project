// 보스 설정과 테스트 배치에 필요한 연결을 에디터에서 검사합니다.
// 패턴이나 에셋 참조가 있을 것으로 기대하는 항목을 확인하는 검증 도구입니다.

#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Core/ICGameMode.h"
#include "Team6BossValidation.generated.h"

UCLASS()
class BOSSTEST2_API ATeam6BossValidationGameMode : public AICGameMode
{
    GENERATED_BODY()
public:
    ATeam6BossValidationGameMode();
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;
private:
    bool bWaitingForTestPlayer=true;
    float TestStartupElapsed=0.f;
};

UCLASS()
class BOSSTEST2_API UTeam6BossValidation : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable) static bool EnsureBossDefinition();
    UFUNCTION(BlueprintPure) static float ReadGASHealth(AActor* Actor);
    UFUNCTION(BlueprintPure) static bool IsGASAlive(AActor* Actor);
    UFUNCTION(BlueprintCallable) static bool ApplyGASDamage(AActor* Target,float Amount,AActor* Source);
    UFUNCTION(BlueprintCallable) static bool RequestPlayerAttack(AActor* Player,AActor* Target);
    UFUNCTION(BlueprintCallable) static bool RestoreTestPlayer(AActor* Player);
    UFUNCTION(BlueprintPure) static bool IsBossDefeatRecorded(AActor* Boss);
};
