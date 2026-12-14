// 물고기 종류와 낚시 결과를 구성하는 데이터를 정의합니다.
// 수역과 시간대의 후보를 결정한 뒤 아이템 보상이나 낚시 동작에 연결하는 데 쓰입니다.

#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "ICFishRow.generated.h"


USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICFishRow : public FICDefinitionRow
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation") TSoftClassPtr<AActor> FishActorClass;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation") TSoftObjectPtr<class USkeletalMesh> SkeletalMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation") TSoftClassPtr<class UAnimInstance> AnimationClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fish")
    FName ItemID;


    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fish")
    FName RegionID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double CatchSPCost = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 CompletionMasteryXP = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double CatchPlaySeconds = 10;


    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fish")
    TArray<FName> AllowedFishingPointIDs;


    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fish")
    TArray<FName> AcceptedBaitItemIDs;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation")
    TSoftObjectPtr<UTexture2D> Icon;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation")
    TSoftObjectPtr<UStaticMesh> Mesh;
};
