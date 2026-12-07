#include "Save/Compatibility/ICPetRosterMigration.h"
#include "World/State/ICWorldStateTypes.h"
#include "Data/Rows/Combat/ICMonsterRows.h"
#include "Engine/DataTable.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"

void ICPetRosterMigration::Normalize(FICWorldState& W,double Minute)
{
    auto& C=W.Codex;if(C.PetRosterVersion>=2)return;
    auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_Monster.DT_IC_Monster"));
    if(!Table)return;
    TMap<int32,int32> Converted;
    const auto Convert=[&](int32& ID)
    {
        if(ID<0||ID>=1000)return;
        if(const int32* Existing=Converted.Find(ID)){ID=*Existing;return;}
        for(const auto& Pair:Table->GetRowMap())
        {
            const auto* R=reinterpret_cast<const FICMonsterRow*>(Pair.Value);
            if(R->PetCodexIndex!=ID)continue;
            if(C.NextIndividualID>=MAX_int32)return;
            FICPetIndividual Pet;Pet.Monster=R->ID;Pet.Region=R->RegionID;Pet.Name=R->PetName.IsEmpty()?R->ID.ToString():R->PetName.ToString();
            Pet.bAtlasPermanent=true;Pet.ColorSource=Pet.FaceSource=Pet.Monster;
            const int32 NewID=C.NextIndividualID++;C.Individuals.Add(NewID,Pet);C.UnlockedPets.Add(ID);Converted.Add(ID,NewID);ID=NewID;return;
        }
    };
    for(const auto& P:C.Individuals)C.NextIndividualID=FMath::Max(C.NextIndividualID,P.Key==MAX_int32?MAX_int32:P.Key+1);
    for(auto& P:C.CharacterPets)Convert(P.Value);
    if(C.Tracking.ID.IsValid())Convert(C.Tracking.Pet);
    Convert(C.FarmPet);
    for(auto& P:C.FenceCarePets)Convert(P.Value);
    for(auto& P:C.Breeding)
    {
        auto& J=P.Value;
        if(J.bAtlasJob)
        {
            // Already-paid eggs are preserved as ready claims, never charged again.
            J.bAtlasJob=false;J.bLegacyHatch=true;J.ParentA=J.ParentB=INDEX_NONE;J.ReadyAtMinute=FMath::Max(.001,Minute);
        }
        else {Convert(J.ParentA);Convert(J.ParentB);}
        J.Pending.bAtlasPermanent=true;J.LifeMinutes=0;
    }
    for(auto& P:C.Individuals)P.Value.bAtlasPermanent=true;
    // Preserve earned achievement history, but never carry retired refund progress into cross-region breeding.
    const FName ChangedAchievement=TEXT("ACH_V3_BREED_35");
    if(const auto* Old=W.AchievementProgressJSON.Find(ChangedAchievement))
    {
        TSharedPtr<FJsonObject> Progress;bool Completed=false;
        if(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(*Old),Progress)&&Progress)
            Progress->TryGetBoolField(TEXT("completed"),Completed);
        if(!Completed)W.AchievementProgressJSON.Remove(ChangedAchievement);
    }
    C.LegacyOwnedAllowance=FMath::Max(10,C.Individuals.Num());C.PetRosterVersion=2;
}
