// NPC 대화 분기와 선택지에 필요한 표 형식입니다.
// 누가 어떤 대사를 하고 어떤 조건에서 다음 대사로 이어지는지 게임에 전달합니다.

#pragma once

#include "CoreMinimal.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "ICDialogueRow.generated.h"

class UAnimMontage;
class ULevelSequence;

UENUM(BlueprintType)
enum class EICDialogueExpression : uint8
{
    Neutral UMETA(DisplayName="기본"),
    Joy UMETA(DisplayName="기쁨"),
    Smile UMETA(DisplayName="미소"),
    Angry UMETA(DisplayName="화남"),
    Sad UMETA(DisplayName="슬픔"),
    Surprised UMETA(DisplayName="놀람"),
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICDialogueChoice
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") FName ChoiceID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") FString TextKey;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") FName NextNodeID;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICDialogueNode
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") FName NodeID;
    // CHR_PLAYER identifies an explicit player line. None remains an unspecified speaker.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") FName SpeakerNPCID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") FString TextKey;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") FName NextNodeID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") TArray<FICDialogueChoice> Choices;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation") TSoftObjectPtr<UAnimMontage> GestureMontage;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation")
    EICDialogueExpression Expression = EICDialogueExpression::Neutral;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation",
        meta=(ClampMin="0.0", ClampMax="1.0", EditCondition="Expression != EICDialogueExpression::Neutral"))
    float ExpressionStrength = .5f;
};

USTRUCT(BlueprintType)
struct ISEKAICLASS_API FICDialogueRow : public FICDefinitionRow
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") FName NPCID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") FName EntryNodeID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") FICConditionGroup Availability;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") int32 SelectionPriority = 0;
    /** Present the authored dialogue pages as a full-screen story. Closing early never completes Talk. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") bool bFullScreenText = false;
    /** Plays before the first line. Interrupted playback never reports a Talk completion. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cinematic") TSoftObjectPtr<ULevelSequence> OpeningCinematic;
    /** Sequence binding tag -> NPC ID. CHR_PLAYER binds the current player pawn. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cinematic") TMap<FName, FName> CinematicNPCBindings;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") TArray<FICDialogueNode> Nodes;
};
