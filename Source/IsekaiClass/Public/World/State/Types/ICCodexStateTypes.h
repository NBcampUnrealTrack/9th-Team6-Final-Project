// 발견한 항목과 펫 기록 등 도감에 쌓이는 상태의 형식을 정의합니다.
// 도감을 열 때 플레이어가 실제로 확인한 항목을 다시 표시할 수 있게 합니다.

#pragma once
#include "CoreMinimal.h"
#include "Data/Rows/Common/ICDefinitionTypes.h"
#include "ICCodexStateTypes.generated.h"

USTRUCT()
struct FICPetIndividual
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) FString Name;
    UPROPERTY(SaveGame) FName Region;
    UPROPERTY(SaveGame) FName Monster;
    UPROPERTY(SaveGame) FIntVector Genes = FIntVector::ZeroValue;
    UPROPERTY(SaveGame) FSoftObjectPath BossColor;
    UPROPERTY(SaveGame) double ExpiresAtMinute = 0;
    UPROPERTY(SaveGame) bool bAtlasPermanent = false;
    UPROPERTY(SaveGame) bool bRare = false;
    UPROPERTY(SaveGame) bool bGenetic = false;
    UPROPERTY(SaveGame) FName ColorSource;
    UPROPERTY(SaveGame) FName FaceSource;
    UPROPERTY(SaveGame) TArray<FICStatModifier> InheritedStats;
    UPROPERTY(SaveGame) int32 ParentA = INDEX_NONE;
    UPROPERTY(SaveGame) int32 ParentB = INDEX_NONE;
};

USTRUCT()
struct FICPetBreedJob
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) int32 ParentA = INDEX_NONE;
    UPROPERTY(SaveGame) int32 ParentB = INDEX_NONE;
    UPROPERTY(SaveGame) double ReadyAtMinute = 0;
    UPROPERTY(SaveGame) double LifeMinutes = 0;
    UPROPERTY(SaveGame) FICPetIndividual Pending;
    UPROPERTY(SaveGame) bool bAtlasJob = false;
    UPROPERTY(SaveGame) double ReadyAtPlaySecond = 0;
    UPROPERTY(SaveGame) bool bLegacyHatch = false;
};

USTRUCT()
struct FICPetTrackJob
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) FGuid ID;
    UPROPERTY(SaveGame) int32 Pet = INDEX_NONE;
    UPROPERTY(SaveGame) FName Region;
    UPROPERTY(SaveGame) FName Item;
    UPROPERTY(SaveGame) int32 Count = 0;
    UPROPERTY(SaveGame) double ReadyAtSecond = 0;
};

USTRUCT()
struct FICNPCGiftDiscovery
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) TSet<FName> Items;
};

USTRUCT(BlueprintType)
struct FICCodexState
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) TSet<FName> AcquiredItemIDs;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) TSet<FName> OpenedTreasureIDs;
    UPROPERTY(SaveGame) TSet<FName> TalkedNPCs;
    UPROPERTY(SaveGame) TMap<FName, FICNPCGiftDiscovery> PreferredGifts;
    /** Stable species indices below 1000, assigned explicitly in the monster DT. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) TMap<int32,int32> PetEssence;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) TSet<int32> UnlockedPets;
    UPROPERTY(SaveGame) TSet<FName> UnlockedRarePets;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) TMap<FName,int32> CharacterPets;
    UPROPERTY(SaveGame) FICPetTrackJob Tracking;
    UPROPERTY(SaveGame) TMap<FGuid, FICPetBreedJob> Breeding;
    UPROPERTY(SaveGame) TMap<int32, FICPetIndividual> Individuals;
    UPROPERTY(SaveGame) TMap<int32, int32> PetLastCareDay;
    UPROPERTY(SaveGame) TMap<FGuid, int32> FenceCarePets;
    UPROPERTY(SaveGame) int32 FarmPet = INDEX_NONE;
    UPROPERTY(SaveGame) int32 FarmLastWorkDay = INDEX_NONE;
    UPROPERTY(SaveGame) int32 NextIndividualID = 1000;
    UPROPERTY(SaveGame) int32 PetRosterVersion = 0;
    UPROPERTY(SaveGame) int32 LegacyOwnedAllowance = 10;

    void PreservePetUnlocks()
    {
        // Discovery is explicitly recorded only when synthesis succeeds.
    }
};
