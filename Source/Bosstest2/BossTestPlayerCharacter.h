// 보스 전투를 시험하는 플레이어 캐릭터를 구현합니다.
// 테스트 맵에서 이동과 공격을 사용할 수 있도록 기본 동작을 제공합니다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BossTestPlayerCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UAnimSequenceBase;
class UAnimInstance;
class ABossTestProjectile;
class UMaterialInterface;
class UMaterialInstanceDynamic;

UCLASS(Blueprintable)
class BOSSTEST2_API ABossTestPlayerCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    ABossTestPlayerCharacter();
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual float TakeDamage(float Amount,const FDamageEvent& Event,AController* EventInstigator,AActor* Causer) override;

    UFUNCTION(BlueprintCallable, Category="Test Player|Combat")
    void FireProjectile();

    UFUNCTION(BlueprintCallable, Category="Test Player|Dash")
    bool StartDash();
    UFUNCTION(BlueprintPure, Category="Test Player|Dash")
    bool IsDashing() const { return bDashing; }
    UFUNCTION(BlueprintPure, Category="Test Player|Dash")
    float GetDashCooldownRemaining() const;

    UFUNCTION(BlueprintPure,Category="Test Player|Hit Feedback")
    float GetHitFeedbackRemaining() const;
    UFUNCTION(BlueprintPure,Category="Test Player|Hit Feedback")
    float GetLastHitDamage() const { return LastHitDamage; }
    UFUNCTION(BlueprintPure,Category="Test Player|Hit Feedback")
    float GetTotalDamageTaken() const { return TotalDamageTaken; }
    UFUNCTION(BlueprintPure,Category="Test Player|Hit Feedback")
    int32 GetReceivedHitCount() const { return ReceivedHitCount; }
    const FString& GetLastHitLabel() const { return LastHitLabel; }

protected:
    virtual void BeginPlay() override;

private:
    void MoveForward(float Value);
    void MoveRight(float Value);
    void Turn(float Value);
    void LookUp(float Value);
    void StartJump();
    void UpdateDash();
    void FinishDash();
    void HandleDashInput() { StartDash(); }

    UPROPERTY(VisibleAnywhere, Category="Test Player|Camera")
    TObjectPtr<USpringArmComponent> CameraArm;

    UPROPERTY(VisibleAnywhere, Category="Test Player|Camera")
    TObjectPtr<UCameraComponent> Camera;

    UPROPERTY(EditDefaultsOnly, Category="Test Player|Combat")
    TSubclassOf<ABossTestProjectile> ProjectileClass;

    UPROPERTY(EditDefaultsOnly, Category="Test Player|Combat", meta=(ClampMin="0.0", Units="Seconds"))
    float FireCooldown = 0.45f;

    UPROPERTY(EditDefaultsOnly, Category="Test Player|Animation")
    TObjectPtr<UAnimSequenceBase> RangedAttackAnimation;

    UPROPERTY(EditDefaultsOnly, Category="Test Player|Dash")
    TObjectPtr<UAnimSequenceBase> DashAnimation;
    UPROPERTY(EditDefaultsOnly,Category="Test Player|Animation")
    TObjectPtr<UAnimSequenceBase> HitReactionAnimation;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> PreviousOverlayMaterial;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> HitOverlayMaterial;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Test Player|Dash", meta=(AllowPrivateAccess="true",ClampMin="50"))
    float DashDistance = 500.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Test Player|Dash", meta=(AllowPrivateAccess="true",ClampMin="0.05"))
    float DashDuration = 0.2f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Test Player|Dash", meta=(AllowPrivateAccess="true",ClampMin="0.2"))
    float DashCooldown = 0.8f;

    double NextFireTime = 0.0;
    FVector DashDirection = FVector::ForwardVector;
    double DashEndTime = 0.0;
    double NextDashTime = 0.0;
    float SavedWalkSpeed = 500.0f;
    bool bDashing = false;
    double LastHitTime = -100.0;
    float LastHitDamage = 0.0f;
    float TotalDamageTaken = 0.0f;
    int32 ReceivedHitCount = 0;
    FString LastHitLabel;
    bool bHitOverlayVisible = false;
};
