// 지역 이동이나 국경 접근 시 도착 주변의 월드 구역을 미리 읽습니다.
// 월드 파티션은 구역을 나누어 로드하며, 이 코드는 필요한 구역이 준비됐는지 판단합니다.

#pragma once
#include "Engine/World.h"
#include "WorldPartition/WorldPartitionSubsystem.h"
#include "WorldPartition/WorldPartitionStreamingSource.h"

// Hold the destination active until teleport and companion placement finish.
// The map's existing loading overlay is shown before this synchronous barrier.
class FICDestinationStreaming final : public IWorldPartitionStreamingSourceProvider
{
public:
    FICDestinationStreaming(UWorld* InWorld, const FVector& Location, bool bBlockOnSlowLoading = true,
        FName SourceName = TEXT("IC_Destination"), EStreamingSourcePriority Priority = EStreamingSourcePriority::Highest,
        float RadiusCm = 0.f, EStreamingSourceTargetState InitialState = EStreamingSourceTargetState::Activated)
        : World(InWorld), At(Location), Name(SourceName), SourcePriority(Priority), Radius(RadiusCm),
          bBlockOnSlowStreaming(bBlockOnSlowLoading), TargetState(InitialState)
    {
        if (World && World->IsPartitionedWorld())
        {
            Partition = World->GetSubsystem<UWorldPartitionSubsystem>();
            if (Partition) Partition->RegisterStreamingSourceProvider(this);
        }
    }
    ~FICDestinationStreaming()
    {
        if (Partition) Partition->UnregisterStreamingSourceProvider(this);
    }
    bool Load()
    {
        if (!Partition) return true;
        World->BlockTillLevelStreamingCompleted();
        return Partition->IsStreamingCompleted(this);
    }
    bool IsReady() const { return !Partition || Partition->IsStreamingCompleted(this); }
    void ActivateForArrival()
    {
        // 확인 단계의 작은 반경에서, 도착 후 플레이어가 필요로 할 그리드 기본 범위로 확장합니다.
        // 반경이 너무 작으면 IsReady가 참이어도 도착 직후 주변 셀을 다시 급하게 읽게 됩니다.
        Radius = 0.f;
        TargetState = EStreamingSourceTargetState::Activated;
    }
    const FVector& GetLocation() const { return At; }
    virtual bool GetStreamingSource(FWorldPartitionStreamingSource& Out) const override
    {
        Out = FWorldPartitionStreamingSource(Name, At, FRotator::ZeroRotator,
            TargetState, bBlockOnSlowStreaming, SourcePriority, false);
        // 경계 예측에서만 원본 셀을 요청합니다. 원경 HLOD 선택은 플레이어 소스에 맡깁니다.
        if (Name == TEXT("IC_RegionAhead") && TargetState == EStreamingSourceTargetState::Loaded)
            Out.TargetGrids.Add(TEXT("MainGrid"));
        if (Radius > 0.f)
        {
            auto& Shape = Out.Shapes.AddDefaulted_GetRef();
            Shape.bUseGridLoadingRange = false;
            Shape.Radius = Radius;
        }
        return true;
    }
private:
    UWorld* World = nullptr;
    UWorldPartitionSubsystem* Partition = nullptr;
    FVector At;
    FName Name;
    EStreamingSourcePriority SourcePriority;
    float Radius;
    bool bBlockOnSlowStreaming;
    EStreamingSourceTargetState TargetState;
};
