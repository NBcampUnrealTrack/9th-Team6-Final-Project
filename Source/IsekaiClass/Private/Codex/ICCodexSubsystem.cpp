#include "Codex/ICCodexSubsystem.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Data/Text/ICLocalization.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Text/ICTextLibrary.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "UI/Framework/ICText.h"
#include "World/ICAtlasCatalog.h"
#include "Algo/Count.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Internationalization/StringTable.h"

UICDefinitionSubsystem* UICCodexSubsystem::Definitions() const{return GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();}
FText UICCodexSubsystem::DefinitionText(const FString& Key,FName Fallback) const
{
    auto* Strings=LoadObject<UStringTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Definitions.ST_IC_Definitions"));
    const auto Text=UICTextLibrary::ResolveText(Strings,Key);return Text.bSuccess?Text.Text:Fallback.IsNone()?FText::GetEmpty():FText::FromName(Fallback);
}
FText UICCodexSubsystem::ItemName(FName ID) const
{FICDefinitionResult R;const auto* Item=Definitions()->Find<FICItemRow>(ID,R);return Item&&!Item->DisplayName.IsEmpty()?Item->DisplayName:DefinitionText(Item?Item->NameKey:FString(),ID);}
int32 UICCodexSubsystem::GetPetEssence(int32 Index) const
{return Index>=0?GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState().Codex.PetEssence.FindRef(Index):0;}
bool UICCodexSubsystem::IsPetUnlocked(int32 Index) const
{
    if (Index >= 1000) return GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>()->IsPetAlive(Index) && FindPet(Index);
    const auto& Codex=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->GetCodexState();
    return Index>=0&&Codex.UnlockedPets.Contains(Index)&&FindPet(Index);
}
bool UICCodexSubsystem::AddPetEssence(int32 Index,int32 Amount)
{
    if(Index>=1000||!FindPet(Index)||Amount<=0)return false;auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();auto Next=State->ExportState();
    if(!Next.bPlayerCreated)return false;
    auto& Count=Next.Codex.PetEssence.FindOrAdd(Index);Count=static_cast<int32>(FMath::Min<int64>(MAX_int32,int64(Count)+Amount));
    return State->CommitGameplayTransaction(Next,FGuid::NewGuid());
}
const FICMonsterRow* UICCodexSubsystem::FindPet(int32 Index) const
{
    if(Index<0)return nullptr;for(const auto* Pet:PetDefinitions())if(Pet->PetCodexIndex==Index)return Pet;return nullptr;
}
TArray<const FICMonsterRow*> UICCodexSubsystem::PetDefinitions() const
{
    TArray<const FICMonsterRow*> Pets;TArray<FName> IDs;Definitions()->GetDefinitionIDs(EICDefinitionType::Monster,IDs);IDs.Sort(FNameLexicalLess());FICDefinitionResult R;
    for(FName ID:IDs)if(const auto* Row=Definitions()->Find<FICMonsterRow>(ID,R);Row&&Row->PetCodexIndex>=0&&!Row->bDeprecated)Pets.Add(Row);
    const auto World = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();
    for (const auto& Pair : World.Codex.Individuals)
    {
        const auto* Template = Definitions()->Find<FICMonsterRow>(Pair.Value.Monster, R);
        if (!Template) continue;
        auto& Cached = IndividualRows.FindOrAdd(Pair.Key);
        if (!Cached) Cached = MakeUnique<FICMonsterRow>();
        *Cached = *Template;
        Cached->ID = FName(*FString::Printf(TEXT("PET_INDIVIDUAL_%d"), Pair.Key));
        Cached->PetCodexIndex = Pair.Key;
        Cached->PetName = FText::AsCultureInvariant(Pair.Value.Name);
        GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>()->BuildIndividual(Pair.Value, *Cached);
        Pets.Add(Cached.Get());
    }
    Pets.Sort([](const FICMonsterRow& A,const FICMonsterRow& B){return A.PetCodexIndex<B.PetCodexIndex;});
    return Pets;
}
TArray<const FICMonsterRow*> UICCodexSubsystem::PetSpecies() const
{auto Rows=PetDefinitions();Rows.RemoveAll([](const auto* R){return R->PetCodexIndex>=1000;});return Rows;}
TArray<FName> UICCodexSubsystem::GetPetIDs() const
{TArray<FName> IDs;for(const auto* Pet:PetSpecies())IDs.Add(Pet->ID);return IDs;}
FText UICCodexSubsystem::PetUsageText(int32 Index) const
{
    const auto State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();TArray<FText> Names;
    for(FName Member:GetPartyMembers())if(State.Codex.CharacterPets.FindRef(Member)==Index&&State.Codex.CharacterPets.Contains(Member))Names.Add(CharacterName(Member));
    return Names.IsEmpty()?FText::GetEmpty():FText::Format(NSLOCTEXT("ICCodex","PetInUse","사용중: {0}"),FText::Join(FText::FromString(TEXT(", ")),Names));
}
FText UICCodexSubsystem::PetName(int32 Index) const
{const auto* Row=FindPet(Index);return Row?(!Row->PetName.IsEmpty()?Row->PetName:DefinitionText(Row->NameKey,Row->ID)):FText::Format(NSLOCTEXT("ICCodex","PetSlotName","펫 {0}"),FText::AsNumber(Index+1));}
FText UICCodexSubsystem::PetBuffText(int32 Index) const
{
    const auto* Row=FindPet(Index);if(Row&&!Row->PetBuffDescription.IsEmpty())return Row->PetBuffDescription;
    TArray<FText> Lines;if(Row)for(const auto& M:Row->PetBuffs)
        Lines.Add(FText::FromString(FString::Printf(TEXT("%s  %+.2f  (%+.1f%%)"),*StaticEnum<EICStat>()->GetNameStringByValue(int64(M.Stat)),M.Flat,M.Percent*100)));
    return Lines.IsEmpty()?ICText::Get(TEXT("PetRosterNoBonus")):FText::Join(FText::FromString(TEXT("\n")),Lines);
}
TArray<FName> UICCodexSubsystem::GetPartyMembers() const
{
    const auto World=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();TArray<FName> Result;
    if(World.Characters.Contains(UICWorldStateSubsystem::PlayerId()))Result.Add(UICWorldStateSubsystem::PlayerId());
    for(int32 I=0;I<3;++I)for(const auto& Pair:World.Characters)
        if(Pair.Value.Kind==EICCharacterKind::Recruitable&&Pair.Value.Mode==EICCharacterMode::Companion&&Pair.Value.PartySlot==I){Result.Add(Pair.Key);break;}
    return Result;
}
FText UICCodexSubsystem::CharacterName(FName ID) const
{
    if(ID==UICWorldStateSubsystem::PlayerId())return FText::AsCultureInvariant(GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState().PlayerName);
    FICDefinitionResult R;const auto* NPC=Definitions()->Find<FICNPCRow>(ID,R);return DefinitionText(NPC?NPC->NameKey:FString(),ID);
}
UTexture2D* UICCodexSubsystem::CharacterPortrait(FName ID) const
{
    FICDefinitionResult R;if(ID==UICWorldStateSubsystem::PlayerId())
    {const auto World=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();const auto* P=Definitions()->Find<FICPlayerPresetRow>(World.Preset==1?TEXT("PRESET_PLAYER_F"):TEXT("PRESET_PLAYER_M"),R);return P?P->Portrait.LoadSynchronous():nullptr;}
    const auto* NPC=Definitions()->Find<FICNPCRow>(ID,R);return NPC?NPC->Portrait.LoadSynchronous():nullptr;
}
int32 UICCodexSubsystem::GetEquippedPet(FName ID) const
{const auto Data=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();const auto* Index=Data.Codex.CharacterPets.Find(ID);return Index?*Index:INDEX_NONE;}
UTexture2D* UICCodexSubsystem::GetEquippedPetPortrait(FName ID) const
{const int32 Index=GetEquippedPet(ID);const auto* Row=IsPetUnlocked(Index)?FindPet(Index):nullptr;return Row?Row->Portrait.LoadSynchronous():nullptr;}
bool UICCodexSubsystem::EquipPet(int32 Index,FName ID)
{
    if(Index<1000||!IsPetUnlocked(Index)||!GetPartyMembers().Contains(ID))return false;
    auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();if(!State->FlushParticipants())return false;
    auto Next=State->ExportState();
    if (Index==Next.Codex.Tracking.Pet || Index==Next.Codex.FarmPet) return false;
    for (const auto& Pair : Next.Codex.Breeding)
        if (!Pair.Value.bAtlasJob&&(Pair.Value.ParentA==Index || Pair.Value.ParentB==Index)) return false;
    for (const auto& Pair : Next.Codex.CharacterPets)
        if (Pair.Value==Index && Pair.Key!=ID) return false;
    Next.Codex.CharacterPets.Add(ID,Index);return State->CommitGameplayTransaction(Next,FGuid::NewGuid());
}
bool UICCodexSubsystem::UnequipPet(FName ID)
{
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if (!State->FlushParticipants()) return false;
    auto Next = State->ExportState();
    if (!Next.Codex.CharacterPets.Remove(ID)) return false;
    return State->CommitGameplayTransaction(Next, FGuid::NewGuid());
}
bool UICCodexSubsystem::HasAcquiredItem(FName ID) const
{return GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState().Codex.AcquiredItemIDs.Contains(ID);}
bool UICCodexSubsystem::IsRecipeKnown(FName ID) const
{FICDefinitionResult R;const auto* Recipe=Definitions()->Find<FICRecipeRow>(ID,R);return Recipe&&(Recipe->bUnlockedByDefault||GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState().UnlockedRecipeIDs.Contains(ID));}
EICWeaponFamily UICCodexSubsystem::SkillFamily(const FICSkillRow& Skill) const
{if(Skill.RequiredWeaponFamily!=EICWeaponFamily::None)return Skill.RequiredWeaponFamily;FICDefinitionResult R;FName ClassID=Skill.ClassID;if(ClassID.IsNone()&&!Skill.NPCID.IsNone())if(const auto* NPC=Definitions()->Find<FICNPCRow>(Skill.NPCID,R))ClassID=NPC->ClassID;const auto* Class=Definitions()->Find<FICClassRow>(ClassID,R);return Class?Class->WeaponFamily:EICWeaponFamily::None;}
TArray<FName> UICCodexSubsystem::SkillCells() const
{
    TArray<FName> Cells,IDs;Definitions()->GetDefinitionIDs(EICDefinitionType::Skill,IDs);IDs.Sort(FNameLexicalLess());FICDefinitionResult R;
    for(FName ID:IDs)if(const auto* S=Definitions()->Find<FICSkillRow>(ID,R);S&&S->OwnerType!=EICSkillOwner::Monster&&!S->bDeprecated&&!S->bTestOnly&&SkillFamily(*S)!=EICWeaponFamily::None)Cells.Add(ID);
    return Cells;
}
TArray<FName> UICCodexSubsystem::EquippedSkills() const
{
    const auto World=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->GetSnapshot(UICWorldStateSubsystem::PlayerId());
    TArray<FName> Result;Result.SetNum(4);auto IDs=World.UnlockedSkillIDs.Array();IDs.Sort(FNameLexicalLess());FICDefinitionResult R;
    for(int32 I=0;I<4;++I)
    {const auto Family=EICWeaponFamily(I+1);if(const auto* ID=World.EquippedWeaponSkills.Find(Family)){Result[I]=*ID;continue;}
     for(FName ID:IDs)if(const auto* Skill=Definitions()->Find<FICSkillRow>(ID,R);Skill&&SkillFamily(*Skill)==Family){Result[I]=ID;break;}}
    return Result;
}
bool UICCodexSubsystem::SetPlayerSkill(FName ID,FText& Error)
{
    auto* PC=GetWorld()?GetWorld()->GetFirstPlayerController():nullptr;auto* Player=PC?Cast<AICPlayerCharacter>(PC->GetPawn()):nullptr;FICDefinitionResult R;
    const auto* S=Definitions()->Find<FICSkillRow>(ID,R);if(!Player||!Player->Inventory||!S||S->OwnerType==EICSkillOwner::Monster)return false;
    const auto Family=SkillFamily(*S);const auto Weapons=Player->Inventory->GetWeaponLoadout();const int32 I=int32(Family)-1;
    if(!Weapons.IsValidIndex(I)||Weapons[I].IsEmpty()){Error=NSLOCTEXT("ICCodex","WeaponMissing","해당 무기가 장착 안되어있습니다.");return false;}
    auto* ASC=Player->GetICAbilitySystem();if(!ASC||!ASC->EquipWeaponSkill(Family,ID)){Error=NSLOCTEXT("ICCodex","SkillLocked","아직 획득하지 않은 스킬입니다.");return false;}
    // Keep GAS and save state in sync, including when the menu pauses the game clock.
    if(auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>())
    {auto Snapshot=State->GetSnapshot(UICWorldStateSubsystem::PlayerId());Snapshot.EquippedWeaponSkills=ASC->Capture().EquippedWeaponSkills;Snapshot.Equipment.Reset();if(!State->SetCharacterState(Snapshot))return false;}
    Error=FText::GetEmpty();return true;
}
bool UICCodexSubsystem::IsSkillUnlocked(FName ID) const
{
    if(ID.IsNone())return false;
    const auto* PC=GetWorld()?GetWorld()->GetFirstPlayerController():nullptr;
    const auto* Player=PC?Cast<AICPlayerCharacter>(PC->GetPawn()):nullptr;
    const auto* ASC=Player?Player->GetICAbilitySystem():nullptr;
    if(ASC)return ASC->Capture().UnlockedSkillIDs.Contains(ID);
    return GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->GetSnapshot(UICWorldStateSubsystem::PlayerId()).UnlockedSkillIDs.Contains(ID);
}
bool UICCodexSubsystem::IsPlayerSkillEquipped(FName ID) const
{return !ID.IsNone()&&EquippedSkills().Contains(ID);}
bool UICCodexSubsystem::UnsetPlayerSkill(FName ID)
{
    if(!IsPlayerSkillEquipped(ID))return false;FICDefinitionResult R;const auto* Skill=Definitions()->Find<FICSkillRow>(ID,R);
    auto* PC=GetWorld()?GetWorld()->GetFirstPlayerController():nullptr;auto* Player=PC?Cast<AICPlayerCharacter>(PC->GetPawn()):nullptr;auto* ASC=Player?Player->GetICAbilitySystem():nullptr;
    if(!Skill||!ASC||!ASC->EquipWeaponSkill(SkillFamily(*Skill),NAME_None))return false;
    auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();auto Snapshot=State->GetSnapshot(UICWorldStateSubsystem::PlayerId());Snapshot.Equipment.Reset();Snapshot.EquippedWeaponSkills=ASC->Capture().EquippedWeaponSkills;
    return State->SetCharacterState(Snapshot);
}
TArray<FName> UICCodexSubsystem::ProductItems(int32 Category) const
{
    if(Category<0||Category>5) return {};
    TSet<FName> Items;
    TSet<FName> Timber;
    auto* D=Definitions();
    TArray<FName> IDs;
    FICDefinitionResult Result;
    const auto ProductTab=[](EICLifeActivity Activity) -> int32
    {
        switch(Activity)
        {
        case EICLifeActivity::Gathering: return 0;
        case EICLifeActivity::Harvesting: return 1;
        case EICLifeActivity::Fishing: return 2;
        case EICLifeActivity::Mining: return 3;
        case EICLifeActivity::Woodcutting: return 5;
        default: return INDEX_NONE;
        }
    };
    const auto Add=[&](const TArray<FICItemAmount>& Yields,int32 Tab)
    {
        for(const auto& Yield:Yields)
        {
            if(Tab==5) Timber.Add(Yield.ItemID);
            if(Tab==Category) Items.Add(Yield.ItemID);
        }
    };
    D->GetDefinitionIDs(EICDefinitionType::Resource,IDs);
    for(FName ID:IDs)
        if(const auto* Row=D->Find<FICResourceRow>(ID,Result);Row&&!Row->bDeprecated)
            Add(Row->Yields,ProductTab(Row->Activity));
    IDs.Reset();
    D->GetDefinitionIDs(EICDefinitionType::Crop,IDs);
    for(FName ID:IDs)
        if(const auto* Row=D->Find<FICCropRow>(ID,Result);Row&&!Row->bDeprecated)
            Add(Row->HarvestYields,1);
    if(Category==2)
    {
        IDs.Reset();
        D->GetDefinitionIDs(EICDefinitionType::Fish,IDs);
        for(FName ID:IDs)
            if(const auto* Row=D->Find<FICFishRow>(ID,Result);Row&&!Row->bDeprecated)
                Items.Add(Row->ItemID);
    }
    IDs.Reset();
    D->GetDefinitionIDs(EICDefinitionType::Production,IDs);
    for(FName ID:IDs)
        if(const auto* Row=D->Find<FICProductionRow>(ID,Result);Row&&!Row->bDeprecated)
            Add(Row->Results,ProductTab(Row->Activity));
    IDs.Reset();
    D->GetDefinitionIDs(EICDefinitionType::Item,IDs);
    for(FName ID:IDs)
    {
        const auto* Row=D->Find<FICItemRow>(ID,Result);
        if(!Row||Row->bDeprecated) continue;
        if(Row->CodexProductCategory!=EICCodexProductCategory::Automatic)
        {
            Items.Remove(ID);
            int32 Tab=int32(Row->CodexProductCategory)-1;
            if(Tab==0&&Timber.Contains(ID)) Tab=5;
            if(Tab==Category) Items.Add(ID);
        }
        else if((Row->Category==EPlayerItemCategory::Gathering&&Category==0&&!Timber.Contains(ID))
            ||(Row->Category==EPlayerItemCategory::Fish&&Category==2)) Items.Add(ID);
    }
    auto Sorted=Items.Array();
    Sorted.RemoveAll([&](FName ID)
    {
        const auto* Item=D->Find<FICItemRow>(ID,Result);
        return !Item||Item->bDeprecated;
    });
    Sorted.Sort(FNameLexicalLess());
    return Sorted;
}
FText UICCodexSubsystem::FishingProductDescription(FName ItemID) const
{
    auto* D=Definitions();
    FICDefinitionResult Result;
    TArray<FName> PointIDs;
    D->GetDefinitionIDs(EICDefinitionType::FishingPoint,PointIDs);
    PointIDs.Sort(FNameLexicalLess());
    const auto Time=[](int32 Minute)
    {
        return FText::FromString(FString::Printf(TEXT("%02d:%02d"),Minute/60,Minute%60));
    };
    const auto Window=[&Time](int32 Start,int32 End)
    {
        if(Start==End) return ICText::Get(TEXT("AtlasCodexAllDay"));
        return FText::Format(FText::FromString(TEXT("{0}–{1}")),Time(Start),Time(End));
    };
    FNumberFormattingOptions Probability;
    Probability.MaximumFractionalDigits=2;
    const auto EntryLabel=[&](const FICFishingPointRow& Point,int32 Start,int32 End,double Chance)
    {
        return FText::Format(FText::FromString(TEXT("{0}   {1}   {2}")),DefinitionText(Point.NameKey,Point.ID),
            Window(Start,End),FText::AsPercent(Chance,&Probability));
    };
    TArray<FText> Lines;
    for(FName ID : PointIDs)
    {
        const auto* Point=D->Find<FICFishingPointRow>(ID,Result);
        if(!Point||Point->bDeprecated||!Point->bWaterArea||Point->FishSelections.IsEmpty()) continue;
        const double LootChance=Point->RegionalItems.IsEmpty()?0.:Point->RegionalItemChance;
        const int32 LootSlots=Algo::CountIf(Point->RegionalItems,[ItemID](const FICItemAmount& Item){return Item.ItemID==ItemID;});
        if(LootChance>0.&&LootSlots>0)
            Lines.Add(EntryLabel(*Point,Point->OpensAtMinute,Point->ClosesAtMinute,LootChance*LootSlots/Point->RegionalItems.Num()));
        for(const auto& Entry:Point->FishSelections)
        {
            const auto* Fish=D->Find<FICFishRow>(Entry.FishID,Result);
            if(!Fish||Fish->ItemID!=ItemID||Entry.Weight<=0.) continue;
            double Weight=0.;
            for(const auto& Candidate:Point->FishSelections) Weight+=Candidate.ActiveWeight(Entry.OpensAtMinute);
            if(Weight>0.)
                Lines.Add(EntryLabel(*Point,Entry.OpensAtMinute,Entry.ClosesAtMinute,(1.-LootChance)*Entry.Weight/Weight));
        }
    }
    if(Lines.IsEmpty()) return FText::GetEmpty();
    Lines.Insert(ICText::Get(TEXT("AtlasCodexFishingWaters")),0);
    return FText::Join(FText::FromString(TEXT("\n")),Lines);
}

TArray<FName> UICCodexSubsystem::Recipes(int32 Category) const
{
    TArray<FName> IDs,Result;Definitions()->GetDefinitionIDs(EICDefinitionType::Recipe,IDs);FICDefinitionResult R;
    for(FName ID:IDs)if(const auto* Recipe=Definitions()->Find<FICRecipeRow>(ID,R);Recipe&&!Recipe->bDeprecated&&!Recipe->bTestOnly)
        if((Recipe->Type==EPlayerRecipeType::Cook?1:0)==Category)Result.Add(ID);
    Result.Sort(FNameLexicalLess());return Result;
}
FText UICCodexSubsystem::SkillDescription(FName ID) const
{
    FICDefinitionResult R;const auto* Skill=Definitions()->Find<FICSkillRow>(ID,R);if(!Skill)return FText::GetEmpty();
    FString Text=DefinitionText(Skill->DescriptionKey).ToString();
    Text+=FString::Printf(TEXT("\n\nMP %d   재사용 %.1f초   시전 %.1f초"),Skill->MPCost,Skill->CooldownPlaySeconds,Skill->CastPlaySeconds);
    for(const auto& Hit:Skill->Hits)if(const auto* Effect=Definitions()->Find<FICSkillEffectRow>(Hit.EffectID,R))
    {
        const auto& M=Effect->Magnitude;
        if(Effect->Kind==EICSkillEffectKind::Damage||Effect->Kind==EICSkillEffectKind::Heal)
            Text+=FString::Printf(TEXT("\n%s: %s × %.1f%% + %.1f"),Effect->Kind==EICSkillEffectKind::Heal?TEXT("회복"):TEXT("피해"),*StaticEnum<EICStat>()->GetNameStringByValue(int64(M.SourceStat)),M.Coefficient*100,M.FlatAmount);
        else if(Effect->ReviveHPRatio>0)Text+=FString::Printf(TEXT("\n부활 HP %.1f%%"),Effect->ReviveHPRatio*100);
        else if(Effect->MovementDistanceCm>0)Text+=FString::Printf(TEXT("\n이동 거리 %.1fm"),Effect->MovementDistanceCm/100);
        for(FName StatusID:Effect->AppliedStatusEffectIDs)if(const auto* Status=Definitions()->Find<FICStatusEffectRow>(StatusID,R))
        {
            const bool Shield=Status->Kind==EICStatusKind::Shield;const auto& Amount=Shield?Status->InitialShieldMagnitude:Status->PeriodicMagnitude;
            Text+=FText::Format(NSLOCTEXT("ICCodex","StatusMagnitude","\n{0}: {1} × {2}% + {3} · {4}초"),
                Shield?NSLOCTEXT("ICCodex","Shield","보호막"):NSLOCTEXT("ICCodex","PeriodicRecovery","지속 회복"),
                FText::FromString(StaticEnum<EICStat>()->GetNameStringByValue(int64(Amount.SourceStat))),FText::AsNumber(Amount.Coefficient*100),
                FText::AsNumber(Amount.FlatAmount),FText::AsNumber(Status->DurationPlaySeconds)).ToString();
            if(!Shield)Text+=FText::Format(NSLOCTEXT("ICCodex","PeriodicInterval"," ({0}초마다)"),FText::AsNumber(Status->TickIntervalPlaySeconds)).ToString();
        }
    }
    return FText::FromString(Text.TrimStartAndEnd());
}
FText UICCodexSubsystem::RecipeDescription(FName ID) const
{
    FICDefinitionResult R;const auto* Row=Definitions()->Find<FICRecipeRow>(ID,R);if(!Row)return FText::GetEmpty();
    if(!IsRecipeKnown(ID))
    {
        for(FName RegionID:ICAtlas::RegionIDs())for(FName ChestID:ICAtlas::ChestIDs(RegionID))
        {
            const auto* Chest=ICAtlas::Chest(ChestID);
            const auto* Reward=Chest?ICAtlas::ChestReward(Chest->RewardID):nullptr;
            if(Reward&&Reward->UnlockRecipeIDs.Contains(ID))
                return ICText::FormatText(TEXT("TreasureRecipeSource"),ICAtlas::Region(RegionID)->GetDisplayName());
        }
        return ICText::Get(TEXT("TreasureRecipeLocked"));
    }
    auto Ingredients=Row->Ingredients,Results=Row->Results;auto Tools=Row->Tools;double Duration=Row->WorkDurationPlaySeconds,SP=Row->SPCost;
    if(const auto* Production=Definitions()->Find<FICProductionRow>(Row->ProductionID,R))
    {if(Ingredients.IsEmpty()&&Row->IngredientGroups.IsEmpty())for(const auto& M:Production->Materials)Ingredients.Add(M.Item);if(Results.IsEmpty())Results=Production->Results;if(Tools.IsEmpty())Tools=Production->Tools;}
    FString Text=DefinitionText(Row->DescriptionKey).ToString()+TEXT("\n\n재료");
    if(Ingredients.IsEmpty()&&Row->IngredientGroups.IsEmpty())Text+=TEXT("\n없음");else for(const auto& I:Ingredients)Text+=FString::Printf(TEXT("\n%s × %d"),*ItemName(I.ItemID).ToString(),I.Count);
    for(const auto& Group:Row->IngredientGroups)Text+=FText::Format(NSLOCTEXT("ICCodex","AnyIngredient","\n{0} × {1} (종류 혼합 가능)"),Group.DisplayName,FText::AsNumber(Group.Count)).ToString();
    if(!Tools.IsEmpty()){Text+=TEXT("\n\n필요 도구");for(const auto& I:Tools)Text+=FString::Printf(TEXT("\n%s × %d"),*ItemName(I.ItemID).ToString(),I.Count);}
    Text+=TEXT("\n\n제작 결과");for(const auto& I:Results)Text+=FString::Printf(TEXT("\n%s × %d"),*ItemName(I.ItemID).ToString(),I.Count);
    Text+=FString::Printf(TEXT("\n\n제작 시간 %.1f초   SP %.1f"),Duration,SP);return FText::FromString(Text.TrimStartAndEnd());
}

TArray<FName> UICCodexSubsystem::GetNPCIDs() const
{
    TArray<FName> IDs;Definitions()->GetDefinitionIDs(EICDefinitionType::NPC,IDs);FICDefinitionResult R;
    IDs.RemoveAll([&](FName ID){const auto* NPC=Definitions()->Find<FICNPCRow>(ID,R);return !NPC||NPC->Type==EICNPCType::Background;});
    IDs.Sort(FNameLexicalLess());return IDs;
}

int32 UICCodexSubsystem::NPCAffinity(FName ID) const
{
    auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if(State->GetStoredCharacter(ID))return State->GetSnapshot(ID).Affinity;
    FICDefinitionResult R;const auto* NPC=Definitions()->Find<FICNPCRow>(ID,R);return NPC?NPC->InitialAffinity:0;
}

FText UICCodexSubsystem::NPCDescription(FName ID) const
{
    FICDefinitionResult R;const auto* NPC=Definitions()->Find<FICNPCRow>(ID,R);if(!NPC)return FText::GetEmpty();
    const auto Character=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->GetSnapshot(ID);
    const auto Relationship=FText::Format(NSLOCTEXT("ICCodex","NPCAffinity","호감도 {0} / 500"),FText::AsNumber(NPCAffinity(ID)));
    FText Detail=DefinitionText(NPC->DescriptionKey);
    if(NPC->bRecruitable)
    {
        const auto Status=Character.Mode==EICCharacterMode::Companion?NSLOCTEXT("ICCodex","NPCInParty","현재 동료"):
            NPCAffinity(ID)>=300?NSLOCTEXT("ICCodex","NPCRecruitReady","동료 편입 가능"):
            NSLOCTEXT("ICCodex","NPCRecruitNeedsAffinity","동료 편입에 호감도 300 필요");
        const auto* Combat=Definitions()->Find<FICRecruitCombatRow>(NPC->RecruitCombatID,R);
        const auto* Skill=Combat?Definitions()->Find<FICSkillRow>(Combat->UniqueSkillID,R):nullptr;
        const FText SkillName=Skill?DefinitionText(Skill->NameKey,Skill->ID):FText::GetEmpty();
        return FText::Format(NSLOCTEXT("ICCodex","NPCRecruitDetail","{0}\n\n{1}\n{2}\n고유 스킬: {3}"),Detail,Relationship,Status,SkillName);
    }
    return FText::Format(NSLOCTEXT("ICCodex","NPCResidentDetail","{0}\n\n{1}\n마을 주민"),Detail,Relationship);
}
