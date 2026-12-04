#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "World/State/Types/ICCodexStateTypes.h"
#include "ICPetActivitySubsystem.generated.h"

class USkeletalMeshComponent;
struct FICMonsterRow;
struct FICWorldState;
struct FICPetActivityRow;

UCLASS()
class ISEKAICLASS_API UICPetActivitySubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    static const FICPetActivityRow* Rules(FName Region);
    TArray<FName> TrackingRegions() const;
    TArray<int32> IdlePets() const;
    bool StartTracking(int32 Pet, FName Region);
    bool ClaimTracking();
    bool StartBreeding(FGuid Fence, int32 ParentA, int32 ParentB);
    bool ClaimHatch(FGuid Fence, const FString& Name);
    bool CancelBreeding(FGuid Fence);
    bool BreedReady(const FICPetBreedJob& Job) const;
    bool TrackingReady(const FICPetTrackJob& Job) const;
    bool IsPetAlive(int32 Index) const;
    bool CareForPet(FGuid Fence, int32 Pet);
    bool AssignFarmPet(int32 Pet);
    void BuildIndividual(const FICPetIndividual& Individual, FICMonsterRow& Out) const;
    void ApplyAppearance(USkeletalMeshComponent& Visual, int32 Index) const;
    void ApplyAppearance(USkeletalMeshComponent& Visual, const FICPetIndividual& Pet) const;

private:
    UFUNCTION() void OnClock();
    UFUNCTION() void OnPlay(double Seconds);
    UFUNCTION() void OnRestore();

    FICPetIndividual Parent(int32 Index, const FICWorldState& World) const;
    FICPetIndividual Generate(const FICPetIndividual& A, const FICPetIndividual& B, const FICPetActivityRow& Rule, FName Region) const;
    void AnnounceReadiness();
    void TendFarm();

    TSet<FGuid> AnnouncedHatches;
    FGuid AnnouncedTracking;
    double NextCheckAt = 0;
};
