// 손에 붙는 무기 모델과 그 무기에서 시작하는 공격 위치를 관리합니다.
// 장착 데이터로 외형과 길이를 정하고, 활은 손잡이 중심·활시위·화살이 출발할 위치를 계산합니다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ICWeaponActor.generated.h"

class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;
class UMaterialInstanceDynamic;
struct FICEquipmentRow;

USTRUCT(BlueprintType)
struct FICBowStringPresentation
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> Material;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector RestCenter = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector HandleCenter = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float GripRollDegrees = 180.f;
};

/** Reusable weapon behavior. Blueprint children provide the mesh and its grip/tip calibration. */
UCLASS(Blueprintable)
class ISEKAICLASS_API AICWeaponActor : public AActor
{
    GENERATED_BODY()
public:
    AICWeaponActor();
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Tick(float DeltaSeconds) override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<USceneComponent> Grip;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Visual;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<USceneComponent> Muzzle;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Geometry") FVector LengthAxis = FVector::UpVector;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Geometry", meta=(ClampMin="0",ClampMax="1")) float HandleFraction = .2f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Geometry") bool bAutoMuzzleAtTip = true;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Geometry", meta=(ClampMin="0")) float MeleeReachAllowanceCm = 70.f;
    void Configure(const FICEquipmentRow& Definition, bool bUseBlueprintGeometry = false);
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Bow") TMap<TObjectPtr<UStaticMesh>, FICBowStringPresentation> BowStrings;
    /** Presentation only: called when an arrow is actually released. */
    void ReleaseBowString();
    bool TryGetArrowRest(FVector& OutLocation) const;
    UFUNCTION(BlueprintPure, Category="Weapon|Bow") FVector GetBowStringCenter() const;
    UFUNCTION(BlueprintPure, Category="Weapon") float GetScaledLengthCm() const;
    UFUNCTION(BlueprintPure, Category="Weapon") float GetMeleeReachCm() const;
    UFUNCTION(BlueprintPure, Category="Weapon") FVector GetMuzzleLocation() const;
    UFUNCTION(BlueprintPure, Category="Weapon") void GetBladeTrace(FVector& Start, FVector& End) const;
private:
    void RefreshGeometry();
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> BowStringMaterial;
    FVector BowHandleCenter = FVector::ZeroVector;
    FVector BowStringRestCenter = FVector::ZeroVector;
    FVector BowStringOffset = FVector::ZeroVector;
    bool bTrackBowGrip = false;
    int32 ReleasedBowMontage = INDEX_NONE;
};
