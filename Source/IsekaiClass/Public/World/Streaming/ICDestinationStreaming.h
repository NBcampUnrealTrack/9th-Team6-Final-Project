#pragma once
#include "Engine/World.h"
#include "WorldPartition/WorldPartitionSubsystem.h"
#include "WorldPartition/WorldPartitionStreamingSource.h"

// Hold the destination active until teleport and companion placement finish.
// The map's existing loading overlay is shown before this synchronous barrier.
class FICDestinationStreaming final : public IWorldPartitionStreamingSourceProvider
{
public:
    FICDestinationStreaming(UWorld* InWorld, const FVector& Location, bool bBlockOnSlowLoading = true)
        : World(InWorld), At(Location), bBlockOnSlowStreaming(bBlockOnSlowLoading)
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
    virtual bool GetStreamingSource(FWorldPartitionStreamingSource& Out) const override
    {
        Out = FWorldPartitionStreamingSource(TEXT("IC_Destination"), At, FRotator::ZeroRotator,
            EStreamingSourceTargetState::Activated, bBlockOnSlowStreaming, EStreamingSourcePriority::Highest, false);
        return true;
    }
private:
    UWorld* World = nullptr;
    UWorldPartitionSubsystem* Partition = nullptr;
    FVector At;
    bool bBlockOnSlowStreaming;
};
