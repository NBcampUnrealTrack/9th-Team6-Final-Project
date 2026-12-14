// 펫 관련 콘텐츠를 구성하는 데이터 행의 형식을 정의합니다.
// 표에 있는 펫 활동 설정을 코드가 일정한 이름과 자료형으로 읽을 수 있게 합니다.

#pragma once

#include "Engine/DataTable.h"
#include "ICPetActivityRows.generated.h"

class USkeletalMesh;
class UTexture2D;
class UStaticMesh;

USTRUCT(BlueprintType)
struct FICPetTrackDrop
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Item;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Count = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double Weight = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double DurationSeconds = 1200;
};

USTRUCT(BlueprintType)
struct FICPetActivityRow : public FTableRowBase
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FICPetTrackDrop> Tracking;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double BreedMinutes = 10080;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double PetLifeMinutes = 14400;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double MutationChance = .01;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double RegionalBossChance = .0001;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 GeneStart = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 GeneEnd = 10;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> RegionalBossPool;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName FenceItem;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> FenceMesh;
};

USTRUCT(BlueprintType)
struct FICPetBossPaletteRow : public FTableRowBase
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TSoftObjectPtr<UTexture2D>> RegionalColors;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TSoftObjectPtr<UTexture2D>> FinalColors;
};

USTRUCT(BlueprintType)
struct FICPetGeneRow : public FTableRowBase
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Rank = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Strength = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Constitution = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Intelligence = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<USkeletalMesh> Body;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UTexture2D> Color;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UTexture2D> Face;
};
