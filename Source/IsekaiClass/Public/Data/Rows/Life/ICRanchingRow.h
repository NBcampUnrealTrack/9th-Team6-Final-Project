// 가축 종류, 돌보는 조건과 생산물을 저장하는 표 형식입니다.
// 목축 활동 결과와 도감에 표시할 가축 정보를 읽을 때 사용됩니다.

#pragma once
#include "CoreMinimal.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "ICRanchingRow.generated.h"

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICRanchProduct
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ItemID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="1")) int32 Count = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.0")) double Weight = 1;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICRanchingRow : public FICDefinitionRow
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftClassPtr<AActor> AnimalActorClass;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<class USkeletalMesh> Mesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftClassPtr<class UAnimInstance> AnimationClass;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<class UAnimationAsset> IdleAnimation;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TSoftObjectPtr<class UAnimSequence> DeathAnimation;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,meta=(ClampMin="0.1")) float SlaughterSeconds=1.5f;
    /** Player gathering duration; death/fade presentation follows successful completion. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,meta=(ClampMin="0.1")) float HarvestSeconds=5.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform MeshTransform;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="1")) float MaxHP=30;
    /** Hunting rewards use the same drop-table format as monsters. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName DropTableID;
    /** Zero leaves a defeated animal absent until a new game. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0")) double RespawnGameMinutes=0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICItemAmount> Products;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICRanchProduct> WeightedProducts;
    /** When enabled, each entry's Weight is its own chance in [0, 1]. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bIndependentHarvest = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double SPCost = 5;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 CompletionMasteryXP = 8;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName RegionID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="1")) double ProductionIntervalGameMinutes=1440;
};
