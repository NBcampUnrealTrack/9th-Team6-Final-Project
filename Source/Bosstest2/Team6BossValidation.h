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
