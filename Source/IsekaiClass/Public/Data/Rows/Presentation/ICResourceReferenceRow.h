// 생활 자원에 연결되는 참조 정보를 보관하는 데이터 행입니다.
// 자원과 관련 에셋·정의의 연결을 별도로 읽어야 할 때 사용합니다.

#pragma once

#include "CoreMinimal.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "ICResourceReferenceRow.generated.h"

class USkeleton;

UENUM(BlueprintType)
enum class EICResourceKind : uint8
{
    SkeletalMesh , StaticMesh , Material , Texture , Animation , AnimationBlueprint ,
    Montage , Rig , Retargeter , VFX , Sound , BGM , MapTexture , LevelSequence , Blueprint , Other
};


USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICResourceReferenceRow : public FICDefinitionRow
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Resource") EICResourceKind Kind = EICResourceKind::Other;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Resource") TSoftObjectPtr<UObject> Asset;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Resource") TArray<FICDefinitionRef> UsedBy;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Character") TSoftObjectPtr<USkeleton> Skeleton;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Character") FName SkeletonGroup;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Character") TArray<FName> RequiredSockets;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Character") TArray<FName> RequiredNotifyNames;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Specification", meta=(Units="cm")) FVector DimensionsCm = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Specification") FVector ImportScale = FVector::OneVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Specification") FString AxisAndGripNotes;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Provenance") FString SourceURL;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Provenance") FString License;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Provenance") FString Attribution;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Verification") bool bVerifiedInRepresentativeScene = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Verification") bool bVerifiedForCooking = false;
};
