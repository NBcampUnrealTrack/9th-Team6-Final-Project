#pragma once
#include "CoreMinimal.h"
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

USTRUCT(BlueprintType)
struct FICCodexState
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) TSet<FName> AcquiredItemIDs;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) TSet<FName> OpenedTreasureIDs;
    /** Stable zero-based slots, 0..54, assigned explicitly in the monster DT. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) TMap<int32,int32> PetEssence;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,SaveGame) TMap<FName,int32> CharacterPets;
    UPROPERTY(SaveGame) FICPetTrackJob Tracking;
    UPROPERTY(SaveGame) TMap<FGuid, FICPetBreedJob> Breeding;
    UPROPERTY(SaveGame) TMap<int32, FICPetIndividual> Individuals;
    UPROPERTY(SaveGame) TMap<int32, int32> PetLastCareDay;
    UPROPERTY(SaveGame) TMap<FGuid, int32> FenceCarePets;
    UPROPERTY(SaveGame) int32 FarmPet = INDEX_NONE;
    UPROPERTY(SaveGame) int32 FarmLastWorkDay = INDEX_NONE;
    UPROPERTY(SaveGame) int32 NextIndividualID = 1000;
};
