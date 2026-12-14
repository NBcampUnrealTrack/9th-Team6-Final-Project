// 맵에서 특정 배경음악을 지정할 수 있는 구역입니다.
// 플레이어가 구역에 들어가거나 나가는 사건으로 배경음악 시스템에 상태가 전달됩니다.

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ICBGMZone.generated.h"
class UBoxComponent;

/** Place a box over a village/dungeon/etc. No collision or overlap event setup is needed. */
UCLASS(Blueprintable)
class ISEKAICLASS_API AICBGMZone : public AActor
{
    GENERATED_BODY()
public:
    AICBGMZone();
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<UBoxComponent> Bounds;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="BGM",meta=(GetOptions="GetMusicRows")) FName MusicRowID=TEXT("BGM_Village");
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="BGM") int32 Priority=10;
    UFUNCTION(BlueprintPure,Category="BGM") bool ContainsPosition(FVector Position) const;
    UFUNCTION() TArray<FName> GetMusicRows() const;
};
