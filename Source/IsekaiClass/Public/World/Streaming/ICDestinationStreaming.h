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
        float RadiusCm = 0.f)
        : World(InWorld), At(Location), Name(SourceName), SourcePriority(Priority), Radius(RadiusCm), bBlockOnSlowStreaming(bBlockOnSlowLoading)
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
    const FVector& GetLocation() const { return At; }
    virtual bool GetStreamingSource(FWorldPartitionStreamingSource& Out) const override
    {
        Out = FWorldPartitionStreamingSource(Name, At, FRotator::ZeroRotator,
            EStreamingSourceTargetState::Activated, bBlockOnSlowStreaming, SourcePriority, false);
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
};
