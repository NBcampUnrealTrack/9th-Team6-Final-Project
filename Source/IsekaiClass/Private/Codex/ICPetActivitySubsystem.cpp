// 사육과 펫 활동의 규칙을 실행하고 결과를 기록합니다.
// 유효한 대상과 슬롯인지 확인한 다음 펫 상태와 관련 보상을 갱신합니다.

#include "Codex/ICPetActivitySubsystem.h"
#include "Codex/ICPetFence.h"
#include "Life/Production/ICLifeMasterySubsystem.h"
#include "Life/Production/ICAtlasAchievementLibrary.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Debug/ICDebugCheatText.h"

#include "Codex/ICCodexSubsystem.h"
#include "Codex/ICPetActivityRows.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Rewards/ICRewardRows.h"
#include "Data/Text/ICLocalization.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Life/World/ICPlayerHomeActors.h"
#include "Inventory/Rewards/ICRewardService.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Time/ICTimeSubsystem.h"
#include "World/ICAtlasCatalog.h"
#include "World/State/ICWorldStateSubsystem.h"

namespace
{
const FICPetGeneRow* Gene(int32 Rank)
{
    auto* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/IsekaiClass/Data/DataTable/World/DT_IC_PetGene.DT_IC_PetGene"));
    return Table ? Table->FindRow<FICPetGeneRow>(FName(*FString::FromInt(Rank)), TEXT("Pet genes"), false) : nullptr;
}

FSoftObjectPath BossColor(FName Monster, bool bFinal)
{
    auto* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/IsekaiClass/Data/DataTable/World/DT_IC_PetBossPalette.DT_IC_PetBossPalette"));
    const auto* Row = Table ? Table->FindRow<FICPetBossPaletteRow>(Monster, TEXT("Boss palette"), false) : nullptr;
    if (!Row) return {};
    const auto& Options = bFinal ? Row->FinalColors : Row->RegionalColors;
    return Options.IsEmpty() ? FSoftObjectPath{} : Options[FMath::RandRange(0, Options.Num() - 1)].ToSoftObjectPath();
}
}

const FICPetActivityRow* UICPetActivitySubsystem::Rules(FName Region)
{
    auto* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/IsekaiClass/Data/DataTable/World/DT_IC_PetActivity.DT_IC_PetActivity"));
    return Table ? Table->FindRow<FICPetActivityRow>(Region, TEXT("Pet activity"), false) : nullptr;
}

void UICPetActivitySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    auto* State = Collection.InitializeDependency<UICWorldStateSubsystem>();
    auto* Time = Collection.InitializeDependency<UICTimeSubsystem>();
    State->OnWorldRestored.AddUniqueDynamic(this, &ThisClass::OnRestore);
    Time->OnClockChanged.AddUniqueDynamic(this, &ThisClass::OnClock);
    Time->OnPlaySecondsAdvanced.AddUniqueDynamic(this, &ThisClass::OnPlay);
}

void UICPetActivitySubsystem::Deinitialize()
{
    if (auto* Time = GetGameInstance()->GetSubsystem<UICTimeSubsystem>())
    {
        Time->OnClockChanged.RemoveAll(this);
        Time->OnPlaySecondsAdvanced.RemoveAll(this);
    }
    if (auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>())
        State->OnWorldRestored.RemoveAll(this);
    Super::Deinitialize();
}

TArray<FName> UICPetActivitySubsystem::TrackingRegions() const
{
    const auto World = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();
    TArray<FName> Result;
    for (FName ID : ICAtlas::RegionIDs())
        if (World.UnlockedWarps.Contains(ICAtlas::Region(ID)->WarpID))
            if (const auto* Rule = Rules(ID); Rule && !Rule->Tracking.IsEmpty()) Result.Add(ID);
    return Result;
}

TArray<int32> UICPetActivitySubsystem::IdlePets() const
{
    const auto World = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();
    auto* Codex = GetGameInstance()->GetSubsystem<UICCodexSubsystem>();
    TSet<int32> Busy;
    for (const auto& Pair : World.Codex.CharacterPets) Busy.Add(Pair.Value);
    if (World.Codex.Tracking.ID.IsValid()) Busy.Add(World.Codex.Tracking.Pet);
    if (World.Codex.FarmPet != INDEX_NONE) Busy.Add(World.Codex.FarmPet);
    for (const auto& Pair : World.Codex.Breeding)
    {
        Busy.Add(Pair.Value.ParentA);
        Busy.Add(Pair.Value.ParentB);
    }
    TArray<int32> Result;
    for (const auto* Pet : Codex->PetDefinitions())
        if (Pet->PetCodexIndex>=1000 && !Busy.Contains(Pet->PetCodexIndex) && Codex->IsPetUnlocked(Pet->PetCodexIndex))
            Result.Add(Pet->PetCodexIndex);
    return Result;
}

bool UICPetActivitySubsystem::CareForPet(FGuid Fence, int32 Pet)
{
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if (!State->FlushParticipants()) return false;
    auto World = State->ExportState();
    const auto* Piece = World.PlayerHouse.Find(Fence);
    if (!Piece || Piece->Kind != EICHousePiece::PetFence || World.PlayerHouse.PlotTier < 2 ||
        World.Codex.Breeding.Contains(Fence) || (!IdlePets().Contains(Pet) && World.Codex.FarmPet != Pet)) return false;
    const int32 Day = FMath::FloorToInt(GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute / 1440.);
    const int32* LastDay = World.Codex.PetLastCareDay.Find(Pet);
    if (LastDay && *LastDay >= Day) return false;
    World.Codex.PetLastCareDay.Add(Pet, Day);
    World.Codex.FenceCarePets.Add(Fence, Pet);
    if (auto* Individual = World.Codex.Individuals.Find(Pet))
        Individual->ExpiresAtMinute += 1440.;
    return State->CommitGameplayTransaction(World, FGuid::NewGuid());
}

bool UICPetActivitySubsystem::AssignFarmPet(int32 Pet)
{
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if (!State->FlushParticipants()) return false;
    auto World = State->ExportState();
    if (World.PlayerHouse.PlotTier < 3 || (Pet != INDEX_NONE && !IdlePets().Contains(Pet))) return false;
    World.Codex.FarmPet = Pet;
    return State->CommitGameplayTransaction(World, FGuid::NewGuid());
}

void UICPetActivitySubsystem::TendFarm()
{
    auto* World = GetWorld();
    auto* Player = World ? Cast<AICPlayerController>(World->GetFirstPlayerController()) : nullptr;
    if (!Player || !Player->bCreated || Player->IsDead() || Player->bInCombat || Player->bInDialogue || Player->bInEvent) return;
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    const auto& Pets = State->GetCodexState();
    const int32 Pet = Pets.FarmPet;
    const int32 Day = FMath::FloorToInt(GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute / 1440.);
    if (State->GetPlayerHouse().PlotTier < 3 || Pet == INDEX_NONE || Pets.FarmLastWorkDay == Day ||
        !GetGameInstance()->GetSubsystem<UICCodexSubsystem>()->IsPetUnlocked(Pet)) return;
    for (TActorIterator<AICFarmPlot> Plot(World); Plot; ++Plot)
        if (Plot->PointID.ToString().StartsWith(TEXT("HOUSE_FIELD_")) && Plot->IsHarvestable())
        {
            FText Failure;
            Plot->CompletePlayerAction(Player, NAME_None, Failure, Day);
            return;
        }
}

bool UICPetActivitySubsystem::StartTracking(int32 Pet, FName Region)
{
    const auto* Rule = Rules(Region);
    if (!Rule || !IdlePets().Contains(Pet) || !TrackingRegions().Contains(Region)) return false;
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if (!State->FlushParticipants()) return false;
    auto World = State->ExportState();
    if (World.Codex.Tracking.ID.IsValid()) return false;

    double Total = 0;
    for (const auto& Drop : Rule->Tracking) Total += FMath::Max(0., Drop.Weight);
    if (!FMath::IsFinite(Total) || Total <= 0) return false;
    double Roll = FMath::FRand() * Total;
    for (const auto& Drop : Rule->Tracking)
    {
        if (Drop.Weight <= 0) continue;
        Roll -= Drop.Weight;
        if (Roll >= 0) continue;
        FICDefinitionResult Result;
        if (!GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>()->Find<FICItemRow>(Drop.Item, Result) ||
            Drop.Count < 1 || !FMath::IsFinite(Drop.DurationSeconds) || Drop.DurationSeconds <= 0) return false;
        auto& Job = World.Codex.Tracking;
        Job.ID = FGuid::NewGuid();
        Job.Pet = Pet;
        Job.Region = Region;
        Job.Item = Drop.Item;
        Job.Count = Drop.Count;
        Job.ReadyAtSecond = GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond + Drop.DurationSeconds;
        return State->CommitGameplayTransaction(World, FGuid::NewGuid());
    }
    return false;
}

bool UICPetActivitySubsystem::TrackingReady(const FICPetTrackJob& Job) const
{
    return Job.ID.IsValid() && GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond >= Job.ReadyAtSecond;
}

bool UICPetActivitySubsystem::ClaimTracking()
{
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if (!State->FlushParticipants()) return false;
    auto World = State->ExportState();
    const auto Job = World.Codex.Tracking;
    if (!TrackingReady(Job)) return false;
    FICRewardRow Reward;
    auto& Item = Reward.Items.AddDefaulted_GetRef();
    Item.ItemID = Job.Item;
    Item.Count = Job.Count;
    if (!FICRewardService::ApplyFixedReward(World, Reward, GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>())) return false;
    World.Codex.Tracking = {};
    return State->CommitGameplayTransaction(World, Job.ID);
}

FICPetIndividual UICPetActivitySubsystem::Parent(int32 Index, const FICWorldState& World) const
{
    if (const auto* Existing = World.Codex.Individuals.Find(Index)) return *Existing;
    const auto* Row = GetGameInstance()->GetSubsystem<UICCodexSubsystem>()->FindPet(Index);
    FICPetIndividual Result;
    if (!Row) return Result;
    Result.Region = Row->RegionID;
    Result.Monster = Row->ID;
    if (Row->Kind == EICMonsterKind::Normal)
    {
        const auto* Rule = Rules(Result.Region);
        const int32 Min = Rule ? FMath::Clamp(Rule->GeneStart, 1, 10) : 1;
        const int32 Max = Rule ? FMath::Clamp(Rule->GeneEnd, Min, 10) : 3;
        const int32 Count = Max - Min + 1;
        Result.Genes = FIntVector(Index % Count + Min, (Index + 1) % Count + Min, (Index + 2) % Count + Min);
    }
    return Result;
}

FICPetIndividual UICPetActivitySubsystem::Generate(const FICPetIndividual& A, const FICPetIndividual& B,
    const FICPetActivityRow& Rule, FName Region) const
{
    auto* D=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult R;
    const auto* MA=D->Find<FICMonsterRow>(A.Monster,R);const auto* MB=D->Find<FICMonsterRow>(B.Monster,R);
    if(!MA||!MB)return {};
    const auto& Body=FMath::RandBool()?A:B;
    FICPetIndividual Child=Body;Child.Name.Reset();Child.Region=Region;Child.bAtlasPermanent=true;Child.bGenetic=true;
    Child.Genes=FIntVector::ZeroValue;Child.BossColor.Reset();Child.InheritedStats.Reset();Child.ExpiresAtMinute=0;
    const auto& Color=FMath::RandBool()?A:B;const auto& Face=FMath::RandBool()?A:B;
    // Tiny dragon UV layouts are shared. Different boss rigs retain the body donor's skin.
    const bool Shared=MA->Kind==EICMonsterKind::Normal&&MB->Kind==EICMonsterKind::Normal;
    Child.ColorSource=Shared?(Color.ColorSource.IsNone()?Color.Monster:Color.ColorSource):Body.Monster;
    Child.FaceSource=Shared?(Face.FaceSource.IsNone()?Face.Monster:Face.FaceSource):Body.Monster;
    FICMonsterRow RA=*MA,RB=*MB;BuildIndividual(A,RA);BuildIndividual(B,RB);
    const double Bonus=GetGameInstance()->GetSubsystem<UICLifeMasterySubsystem>()->GetMastery(TEXT("breed")).RareHatchBonus;
    Child.bRare=FMath::FRand()<FMath::Clamp(Rule.MutationChance+Bonus,0.,1.);
    const auto Amount=[](const FICMonsterRow& Row,EICStat Stat){double V=0;for(const auto& M:Row.PetBuffs)if(M.Stat==Stat)V+=M.Flat;return V;};
    const auto Species=GetGameInstance()->GetSubsystem<UICCodexSubsystem>()->PetSpecies();
    for(EICStat Stat:{EICStat::STR,EICStat::CON,EICStat::INT,EICStat::DEX,EICStat::LUK})
    {
        const bool FromA=Stat==EICStat::STR?&Color==&A:Stat==EICStat::CON?&Body==&A:Stat==EICStat::INT?&Face==&A:FMath::RandBool();
        double Value=Amount(FromA?RA:RB,Stat),Cap=0;
        for(const auto* Row:Species)Cap=FMath::Max(Cap,Amount(*Row,Stat)*1.2);
        if(Child.bRare)Value=FMath::FloorToDouble(Value*1.2);
        Value=FMath::Min(Value,FMath::FloorToDouble(Cap));
        if(Value>0){auto& M=Child.InheritedStats.AddDefaulted_GetRef();M.Stat=Stat;M.Flat=Value;}
    }
    return Child;
}

TArray<int32> UICPetActivitySubsystem::OwnedPets() const
{
    TArray<int32> IDs;GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->GetCodexState().Individuals.GetKeys(IDs);IDs.Sort();return IDs;
}

bool UICPetActivitySubsystem::Synthesize(int32 Species,FText& Reason)
{
    Reason = ICText::Get(TEXT("PetRosterUnavailable"));
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if (Species < 0 || Species >= 1000 || !State->FlushParticipants()) return false;
    const auto* Monster = GetGameInstance()->GetSubsystem<UICCodexSubsystem>()->FindPet(Species);
    auto Next = State->ExportState();
    if (!Monster || Monster->bDeprecated || !Next.bPlayerCreated) return false;
    if (Next.Codex.Individuals.Num() >= OwnedLimit)
    {
        Reason = ICText::Get(TEXT("PetRosterFull"));
        return false;
    }
    if (Next.Codex.PetEssence.FindRef(Species) < UICCodexSubsystem::EssenceRequired)
    {
        Reason = ICText::Get(TEXT("PetRosterEssence"));
        return false;
    }
    if (Next.Codex.NextIndividualID >= MAX_int32) return false;
    Next.Codex.PetEssence.FindChecked(Species) -= UICCodexSubsystem::EssenceRequired;
    StageOwnedPet(*Monster, Next);
    if (!State->CommitGameplayTransaction(Next, FGuid::NewGuid())) return false;
    Reason = ICText::Get(TEXT("PetRosterCreated"));
    return true;
}

void UICPetActivitySubsystem::StageOwnedPet(const FICMonsterRow& Monster, FICWorldState& World) const
{
    auto* Codex = GetGameInstance()->GetSubsystem<UICCodexSubsystem>();
    FICPetIndividual Pet;
    Pet.Name = (Monster.PetName.IsEmpty() ? Codex->DefinitionText(Monster.NameKey, Monster.ID) : Monster.PetName).ToString();
    Pet.Region = Monster.RegionID;
    Pet.Monster = Monster.ID;
    Pet.bAtlasPermanent = true;
    Pet.ColorSource = Pet.FaceSource = Pet.Monster;
    World.Codex.Individuals.Add(World.Codex.NextIndividualID++, MoveTemp(Pet));
    if (Monster.PetCodexIndex >= 0) World.Codex.UnlockedPets.Add(Monster.PetCodexIndex);
}

#if !UE_BUILD_SHIPPING
bool UICPetActivitySubsystem::DebugGrantRanchPets(const TArray<const FICMonsterRow*>& Monsters, FText& Reason)
{
    Reason = ICText::Get(TEXT("PetRosterUnavailable"));
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if (Monsters.IsEmpty() || !State->FlushParticipants()) return false;
    auto Next = State->ExportState();
    if (!Next.bPlayerCreated) return false;
    const int32 Count = Monsters.Num();
    if (Count > OwnedLimit - Next.Codex.Individuals.Num())
    {
        Reason = ICCheatText::Format(TEXT("CheatRanchCapacity"), Count);
        return false;
    }
    if (Count > MAX_int32 - Next.Codex.NextIndividualID) return false;
    for (const auto* Monster : Monsters)
        StageOwnedPet(*Monster, Next);
    return State->CommitGameplayTransaction(Next, FGuid::NewGuid());
}
#endif

bool UICPetActivitySubsystem::ReleasePet(int32 Pet,FText& Reason)
{
    Reason=ICText::Get(TEXT("PetRosterBusy"));
    auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();if(!State->FlushParticipants())return false;
    auto W=State->ExportState();if(!W.Codex.Individuals.Contains(Pet))return false;
    if(W.Codex.Tracking.Pet==Pet||W.Codex.FarmPet==Pet)return false;
    for(const auto& J:W.Codex.Breeding)if(J.Value.ParentA==Pet||J.Value.ParentB==Pet)return false;
    for(auto It=W.Codex.CharacterPets.CreateIterator();It;++It)if(It.Value()==Pet)It.RemoveCurrent();
    for(auto It=W.Codex.FenceCarePets.CreateIterator();It;++It)if(It.Value()==Pet)It.RemoveCurrent();
    W.Codex.PetLastCareDay.Remove(Pet);W.Codex.Individuals.Remove(Pet);
    if(!State->CommitGameplayTransaction(W,FGuid::NewGuid()))return false;
    Reason=ICText::Get(TEXT("PetRosterReleased"));return true;
}

bool UICPetActivitySubsystem::StartBreeding(FGuid Fence,int32 ParentA,int32 ParentB)
{
    LastFailure=ICText::Get(TEXT("PetRosterParents"));
    auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if(ParentA==ParentB||!State->FlushParticipants())return false;
    auto W=State->ExportState();const auto Idle=IdlePets();
    if(!Idle.Contains(ParentA)||!Idle.Contains(ParentB))return false;
    if(!AICPetFence::IsBreedingFence(W.PlayerHouse,Fence)||W.Codex.Breeding.Contains(Fence))return false;
    const auto A=Parent(ParentA,W),B=Parent(ParentB,W);const auto* Rule=Rules(A.Region);if(!Rule)return false;
    auto Child=Generate(A,B,*Rule,A.Region);if(Child.Monster.IsNone())return false;
    Child.ParentA=ParentA;Child.ParentB=ParentB;
    auto& Job=W.Codex.Breeding.Add(Fence);Job.ParentA=ParentA;Job.ParentB=ParentB;
    Job.ReadyAtMinute=GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute+Rule->BreedMinutes;
    Job.Pending=MoveTemp(Child);
    if(!State->CommitGameplayTransaction(W,FGuid::NewGuid()))return false;
    LastFailure=FText::GetEmpty();AnnouncedHatches.Remove(Fence);return true;
}

bool UICPetActivitySubsystem::StartAtlasBreeding(FGuid Fence,int32 Pet)
{
    // Compatibility entry point deliberately rejects the retired essence/crop workflow.
    LastFailure=ICText::Get(TEXT("PetRosterParents"));return false;
}

void UICPetActivitySubsystem::PromoteLegacyRanchJob(FICWorldState& World)
{
    const FGuid Ranch = AICPetFence::StarterRanchID();
    FGuid Next;
    for (auto It = World.PlayerHouse.LegacyRanchFences.CreateIterator(); It; ++It)
    {
        if (!World.Codex.Breeding.Contains(*It)) It.RemoveCurrent();
        else if (!Next.IsValid() || *It < Next) Next = *It;
    }
    if (!Next.IsValid() || World.Codex.Breeding.Contains(Ranch)) return;
    auto Job = World.Codex.Breeding.FindAndRemoveChecked(Next);
    World.Codex.Breeding.Add(Ranch, MoveTemp(Job));
    World.PlayerHouse.LegacyRanchFences.Remove(Next);
}

bool UICPetActivitySubsystem::BreedReady(const FICPetBreedJob& Job) const
{
    if(Job.bAtlasJob)return Job.ReadyAtPlaySecond>0&&GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond>=Job.ReadyAtPlaySecond;
    return Job.ReadyAtMinute > 0 && GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute >= Job.ReadyAtMinute;
}

bool UICPetActivitySubsystem::ClaimHatch(FGuid Fence,const FString& Name)
{
    LastFailure=ICText::Get(TEXT("PetRosterName"));const FString Safe=Name.TrimStartAndEnd();
    if(Safe.IsEmpty()||Safe.Len()>24||Safe.Contains(TEXT("\n"))||Safe.Contains(TEXT("\r")))return false;
    auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();if(!State->FlushParticipants())return false;
    auto W=State->ExportState();const auto* Job=W.Codex.Breeding.Find(Fence);
    LastFailure=ICText::Get(TEXT("PetRosterNotReady"));
    if(!Job||!BreedReady(*Job)||W.Codex.NextIndividualID>=MAX_int32)return false;
    if(W.Codex.Individuals.Num()>=OwnedLimit){LastFailure=ICText::Get(TEXT("PetRosterFull"));return false;}
    auto Child=Job->Pending;Child.Name=Safe;Child.bAtlasPermanent=true;Child.ExpiresAtMinute=0;
    const bool Cross=Job->ParentA>=1000&&Job->ParentB>=1000&&Parent(Job->ParentA,W).Region!=Parent(Job->ParentB,W).Region;
    W.Codex.Individuals.Add(W.Codex.NextIndividualID++,Child);W.Codex.Breeding.Remove(Fence);
    PromoteLegacyRanchJob(W);
    GetGameInstance()->GetSubsystem<UICLifeMasterySubsystem>()->Award(W,TEXT("breed"),40);
    const FGuid Tx=FGuid::NewGuid();auto E=UICAtlasAchievementLibrary::Make(Tx,TEXT("egg_hatched"),Child.Monster,Child.Region,1,0,GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute);
    E.Values.Add(TEXT("variant"),Child.bRare?TEXT("rare"):TEXT("normal"));E.Values.Add(TEXT("crossRegion"),Cross?TEXT("true"):TEXT("false"));
    E.Values.Add(TEXT("generation"),Child.bGenetic?TEXT("genetic"):TEXT("legacy"));UICAtlasAchievementLibrary::Record(W,E);
    if(!State->CommitGameplayTransaction(W,Tx))return false;
    AnnouncedHatches.Remove(Fence);LastFailure=FText::GetEmpty();return true;
}

bool UICPetActivitySubsystem::CancelBreeding(FGuid Fence)
{
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if (!State->FlushParticipants()) return false;
    auto World = State->ExportState();
    const auto* Job = World.Codex.Breeding.Find(Fence);
    if (!Job || BreedReady(*Job)) return false;
    World.Codex.Breeding.Remove(Fence);
    PromoteLegacyRanchJob(World);
    if (!State->CommitGameplayTransaction(World, FGuid::NewGuid())) return false;
    AnnouncedHatches.Remove(Fence);
    return true;
}

bool UICPetActivitySubsystem::IsPetAlive(int32 Index) const
{
    const auto& Codex = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->GetCodexState();
    if (const auto* Individual = Codex.Individuals.Find(Index))
        return Individual->bAtlasPermanent||Individual->ExpiresAtMinute > GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute;
    return false;
}

void UICPetActivitySubsystem::BuildIndividual(const FICPetIndividual& Individual, FICMonsterRow& Out) const
{
    if(Individual.bGenetic)
    {
        Out.PetBuffs=Individual.InheritedStats;Out.PetBuffDescription=FText::GetEmpty();
        auto* D=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult R;
        if(Out.Kind==EICMonsterKind::Normal)
        {
            if(const auto* Color=D->Find<FICMonsterRow>(Individual.ColorSource,R);Color&&Color->MaterialOverrides.Num()>0)
            {if(Out.MaterialOverrides.Num()<2)Out.MaterialOverrides.SetNum(2);Out.MaterialOverrides[0]=Color->MaterialOverrides[0];}
            if(const auto* Face=D->Find<FICMonsterRow>(Individual.FaceSource,R);Face&&Face->MaterialOverrides.Num()>1)
            {if(Out.MaterialOverrides.Num()<2)Out.MaterialOverrides.SetNum(2);Out.MaterialOverrides[1]=Face->MaterialOverrides[1];}
        }
        return;
    }
    if(Individual.bAtlasPermanent&&Individual.Genes.X<=0)
    {
        Out.PetBuffDescription=FText::GetEmpty();
        if(Individual.bRare)for(auto& Modifier:Out.PetBuffs)Modifier.Flat=FMath::FloorToFloat(Modifier.Flat*1.2f);
        return;
    }
    if (Individual.Genes.X <= 0) return;
    const auto* Body = Gene(Individual.Genes.X);
    const auto* Color = Gene(Individual.Genes.Y);
    const auto* Face = Gene(Individual.Genes.Z);
    if (!Body || !Color || !Face) return;
    Out.Mesh = Body->Body;
    Out.PetBuffs.Reset();
    Out.PetBuffDescription = FText::GetEmpty();
    for (const TPair<EICStat, float>& Pair : {TPair<EICStat, float>(EICStat::STR, Color->Strength),
        {EICStat::CON, Body->Constitution}, {EICStat::INT, Face->Intelligence}})
    {
        auto& Stat = Out.PetBuffs.AddDefaulted_GetRef();
        Stat.Stat = Pair.Key;
        Stat.Flat = Pair.Value;
    }
}

void UICPetActivitySubsystem::ApplyAppearance(USkeletalMeshComponent& Visual, int32 Index) const
{
    const auto& Codex = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->GetCodexState();
    if (const auto* Pet = Codex.Individuals.Find(Index)) ApplyAppearance(Visual, *Pet);
}

void UICPetActivitySubsystem::ApplyAppearance(USkeletalMeshComponent& Visual, const FICPetIndividual& Pet) const
{
    if(Pet.bGenetic)return;
    const auto* ColorGene = Gene(Pet.Genes.Y);
    const auto* FaceGene = Gene(Pet.Genes.Z);
    UTexture2D* Color = ColorGene ? ColorGene->Color.LoadSynchronous() : Cast<UTexture2D>(Pet.BossColor.TryLoad());
    UTexture2D* Face = FaceGene ? FaceGene->Face.LoadSynchronous() : nullptr;
    for (int32 Slot = 0; Slot < Visual.GetNumMaterials(); ++Slot)
    {
        const auto* Material = Visual.GetMaterial(Slot);
        if (!Material) continue;
        TArray<FMaterialParameterInfo> Params;
        TArray<FGuid> Ids;
        Material->GetAllTextureParameterInfo(Params, Ids);
        UMaterialInstanceDynamic* Instance = nullptr;
        for (const auto& Param : Params)
        {
            UTexture* Previous = nullptr;
            if (!Material->GetTextureParameterValue(Param, Previous) || !Previous) continue;
            const FString Name = Previous->GetName();
            UTexture2D* Next = nullptr;
            if (Name.StartsWith(TEXT("T_Dino_Face"))) Next = Face;
            if (Name.StartsWith(TEXT("T_Dragon_")) || (!Pet.BossColor.IsNull() &&
                (Name.Contains(TEXT("BCTex")) || Name.EndsWith(TEXT("HPTex"))))) Next = Color;
            if (!Next) continue;
            if (!Instance) Instance = Visual.CreateDynamicMaterialInstance(Slot);
            if (Instance) Instance->SetTextureParameterValueByInfo(Param, Next);
        }
    }
}

void UICPetActivitySubsystem::OnClock() { AnnounceReadiness(); }
void UICPetActivitySubsystem::OnRestore()
{
    AnnouncedHatches.Reset();
    AnnouncedTracking.Invalidate();
    NextCheckAt = 0;
}
void UICPetActivitySubsystem::OnPlay(double Seconds)
{
    const double Now = GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond;
    if (Now >= NextCheckAt)
    {
        NextCheckAt = Now + 1;
        AnnounceReadiness();
        TendFarm();
    }
}

void UICPetActivitySubsystem::AnnounceReadiness()
{
    auto* PC = GetWorld() ? Cast<AICPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
    if (!PC || !PC->bCreated) return;
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    const auto& Codex = State->GetCodexState();
    for (const auto& Pair : Codex.Breeding)
    {
        if (!BreedReady(Pair.Value) || AnnouncedHatches.Contains(Pair.Key)) continue;
        AnnouncedHatches.Add(Pair.Key);
        PC->ShowLocalized(ICLocalization::Localize(NSLOCTEXT("ICPets", "HatchReady", "새끼 펫이 부화했습니다. 울타리에서 이름을 지어 주세요.")));
        return;
    }
    if (TrackingReady(Codex.Tracking) && AnnouncedTracking != Codex.Tracking.ID)
    {
        AnnouncedTracking = Codex.Tracking.ID;
        PC->ShowLocalized(ICLocalization::Localize(NSLOCTEXT("ICPets", "TrackReady", "추적을 마쳤습니다. 편성의 추적 탭에서 보상을 받으세요.")));
    }
    TArray<FName> Expired;
    const double Now = GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute;
    for (const auto& Pair : Codex.CharacterPets)
        if (const auto* Pet = Codex.Individuals.Find(Pair.Value); Pet && !Pet->bAtlasPermanent&&Pet->ExpiresAtMinute <= Now) Expired.Add(Pair.Key);
    if (Expired.IsEmpty()) return;
    auto World = State->ExportState();
    for (FName Member : Expired) World.Codex.CharacterPets.Remove(Member);
    State->CommitGameplayTransaction(World, FGuid::NewGuid());
}
