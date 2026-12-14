// 기존 맵을 새 월드 파티션 맵으로 전환하는 에디터용 명령입니다.
// 검색·보고 단계와 실제 에셋 저장 단계를 구분하며 원본 및 변환 대상 맵 경로가 중요합니다.

#pragma once
#include "Commandlets/WorldPartitionConvertCommandlet.h"
#include "ICWorldPartitionConvertCommandlet.generated.h"

// UE-353028: landscape ownership must be persistent before PartitionLandscape.
// This only reparents loaded objects; the engine's -ConversionSuffix save keeps
// the source world and its streaming levels intact on disk.
UCLASS()
class UICWorldPartitionConvertCommandlet : public UWorldPartitionConvertCommandlet
{
    GENERATED_BODY()
public:
    UICWorldPartitionConvertCommandlet(const FObjectInitializer& ObjectInitializer);
    virtual int32 Main(const FString& Params) override;
protected:
    virtual bool PrepareStreamingLevelForConversion(ULevelStreaming* StreamingLevel) override;
    virtual bool GetAdditionalLevelsToConvert(ULevel* Level, TArray<ULevel*>& SubLevels) override;
    virtual void PerformAdditionalWorldCleanup(UWorld* World) const override;
    virtual void PerformAdditionalActorChanges(AActor* Actor) const override;
private:
    // The engine conversion pass keeps a raw actor list across CollectGarbage.
    // Retain newly reparented/externalized actors until the save pass completes.
    UPROPERTY(Transient) TArray<TObjectPtr<AActor>> ConversionActors;
    TMap<TWeakObjectPtr<AActor>, FString> ConversionActorNames;
    UPROPERTY(Transient) TObjectPtr<UWorld> ConversionWorld;
    bool bOwnPhysicsScene = false;
    bool bForceInitializedWorld = false;
    bool bPreparedSavePackages = false;
};
