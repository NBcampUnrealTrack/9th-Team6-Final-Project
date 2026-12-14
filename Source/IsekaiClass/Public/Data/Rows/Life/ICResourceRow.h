// 맵의 채집 자원에 연결할 오브젝트, 산출물과 재생 조건을 정의합니다.
// 플레이어가 자원을 클릭하거나 상호작용할 때 작업과 보상 정보를 찾는 원본입니다.

#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Data/Rows/Life/ICProductionTypes.h"
#include "ICResourceRow.generated.h"


USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICResourceRow : public FICDefinitionRow
{
    GENERATED_BODY()


    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Resource")
    EICLifeActivity Activity = EICLifeActivity::Gathering;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Resource")
    FName RegionID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Resource")
    FName ProductionID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gathering")
    FICItemAmount RareYield;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gathering", meta=(ClampMin="0.0", ClampMax="1.0"))
    double RareChance = 0.0;

    /** Award the rare item alongside the normal yield, as with seeds from wild crops. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gathering")
    bool bAddRareYield = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Resource")
    TArray<FName> PlacementAnchorIDs;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Resource")
    TArray<FICItemAmount> Yields;


    UPROPERTY(meta=(DeprecatedProperty,DeprecationMessage="Use RegenerationGameMinutes."))
    double RegenerationPlaySeconds = 300.0;

    /** Respawn uses the game calendar, including sleep and time skips. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Resource", meta=(ClampMin="0.0", Units="min"))
    double RegenerationGameMinutes = 120.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation")
    TSoftClassPtr<AActor> ResourceActorClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation")
    TSoftObjectPtr<UStaticMesh> AvailableMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation")
    TSoftObjectPtr<UStaticMesh> DepletedMesh;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Presentation") FTransform VisualTransform;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Presentation") TSoftObjectPtr<class UGeometryCollection> OreCollection;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Presentation") TSoftObjectPtr<class UMaterialInterface> MaterialOverride;
};
