#include "Codex/ICPetActivitySubsystem.h"
#include "Life/Production/ICLifeMasterySubsystem.h"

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
        if (!Busy.Contains(Pet->PetCodexIndex) && Codex->IsPetUnlocked(Pet->PetCodexIndex))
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
    auto* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    FICDefinitionResult Result;
    const auto* MonsterA = Definitions->Find<FICMonsterRow>(A.Monster, Result);
    const auto* MonsterB = Definitions->Find<FICMonsterRow>(B.Monster, Result);
    FICPetIndividual Child;
    if (!MonsterA || !MonsterB) return Child;
    const bool bBossA = MonsterA->Kind != EICMonsterKind::Normal;
    const bool bBossB = MonsterB->Kind != EICMonsterKind::Normal;
    Child.Region = Region;
    if (bBossA != bBossB) return Child;
    if (bBossA)
    {
        const bool bFinalA = MonsterA->Kind == EICMonsterKind::FinalBoss;
        const bool bFinalB = MonsterB->Kind == EICMonsterKind::FinalBoss;
        if (bFinalA && bFinalB) return Child;
        const auto& Body = bFinalA ? B : bFinalB ? A : (FMath::RandBool() ? A : B);
        Child.Monster = Body.Monster;
        if (bFinalA || bFinalB) Child.BossColor = BossColor(Child.Monster, true);
        else Child.BossColor = !Body.BossColor.IsNull() && FMath::RandBool() ? Body.BossColor : BossColor(Child.Monster, false);
        return Child;
    }
    if (!Rule.RegionalBossPool.IsEmpty() && FMath::FRand() < Rule.RegionalBossChance)
    {
        Child.Monster = Rule.RegionalBossPool[FMath::RandRange(0, Rule.RegionalBossPool.Num() - 1)];
        Child.BossColor = BossColor(Child.Monster, false);
        return Child;
    }
    Child.Monster = (FMath::RandBool() ? A : B).Monster;
    Child.Genes = FIntVector(FMath::RandBool() ? A.Genes.X : B.Genes.X,
        FMath::RandBool() ? A.Genes.Y : B.Genes.Y, FMath::RandBool() ? A.Genes.Z : B.Genes.Z);
    const double Bonus = GetGameInstance()->GetSubsystem<UICLifeMasterySubsystem>()->GetMastery(TEXT("breed")).RareHatchBonus;
    if (FMath::FRand() < FMath::Clamp(Rule.MutationChance+Bonus,0.0,1.0))
    {
        TArray<int32> Possible;
        for (int32 Axis = 0; Axis < 3; ++Axis)
            if (Gene(Child.Genes[Axis] + 1)) Possible.Add(Axis);
        if (!Possible.IsEmpty()) ++Child.Genes[Possible[FMath::RandRange(0, Possible.Num() - 1)]];
    }
    return Child;
}

bool UICPetActivitySubsystem::StartBreeding(FGuid Fence, int32 ParentA, int32 ParentB)
{
    if (ParentA == ParentB) return false;
    const auto Idle = IdlePets();
    if (!Idle.Contains(ParentA) || !Idle.Contains(ParentB)) return false;
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if (!State->FlushParticipants()) return false;
    auto World = State->ExportState();
    const auto* Piece = World.PlayerHouse.Find(Fence);
    if (!Piece || Piece->Kind != EICHousePiece::PetFence || World.Codex.Breeding.Contains(Fence)) return false;
    const auto A = Parent(ParentA, World), B = Parent(ParentB, World);
    const auto* RegionA = ICAtlas::Region(A.Region);
    const auto* RegionB = ICAtlas::Region(B.Region);
    if (!RegionA || !RegionB) return false;
    const FName Region = RegionA->Order >= RegionB->Order ? A.Region : B.Region;
    const auto* Rule = Rules(Region);
    if (!Rule || Rule->BreedMinutes <= 0 || Rule->PetLifeMinutes <= 0) return false;
    const double ReadyAt = GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute + Rule->BreedMinutes;
    if ((A.ExpiresAtMinute > 0 && A.ExpiresAtMinute < ReadyAt) || (B.ExpiresAtMinute > 0 && B.ExpiresAtMinute < ReadyAt)) return false;
    auto Child = Generate(A, B, *Rule, Region);
    if (Child.Monster.IsNone()) return false;
    auto& Job = World.Codex.Breeding.Add(Fence);
    Job.ParentA = ParentA;
    Job.ParentB = ParentB;
    Job.ReadyAtMinute = ReadyAt;
    Job.LifeMinutes = Rule->PetLifeMinutes;
    Job.Pending = MoveTemp(Child);
    if (!State->CommitGameplayTransaction(World, FGuid::NewGuid())) return false;
    AnnouncedHatches.Remove(Fence);
    return true;
}

bool UICPetActivitySubsystem::BreedReady(const FICPetBreedJob& Job) const
{
    return Job.ReadyAtMinute > 0 && GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute >= Job.ReadyAtMinute;
}

bool UICPetActivitySubsystem::ClaimHatch(FGuid Fence, const FString& Name)
{
    auto SafeName = Name.TrimStartAndEnd();
    if (SafeName.IsEmpty() || SafeName.Len() > 24 || SafeName.Contains(TEXT("\n")) || SafeName.Contains(TEXT("\r"))) return false;
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if (!State->FlushParticipants()) return false;
    auto World = State->ExportState();
    const auto* Job = World.Codex.Breeding.Find(Fence);
    if (!Job || !BreedReady(*Job) || World.Codex.NextIndividualID >= MAX_int32) return false;
    auto Baby = Job->Pending;
    Baby.Name = MoveTemp(SafeName);
    Baby.ExpiresAtMinute = GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute + Job->LifeMinutes;
    World.Codex.Individuals.Add(World.Codex.NextIndividualID++, MoveTemp(Baby));
    World.Codex.Breeding.Remove(Fence);
    GetGameInstance()->GetSubsystem<UICLifeMasterySubsystem>()->Award(World, TEXT("breed"));
    auto* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    const FName HatchMaterials(TEXT("DRP_LIFE_HATCH_MATERIAL"));
    FICDefinitionResult Result;
    TArray<FICItemAmount> Received;
    if (Definitions->Find<FICDropTableRow>(HatchMaterials, Result))
    {
        const auto* Player = World.Characters.Find(UICWorldStateSubsystem::PlayerId());
        const double PlaySecond = GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond;
        FString Reason;
        if (!Player || !FICRewardService::PrepareLifeLoot(World, HatchMaterials, FGuid::NewGuid(), Definitions,
                Player->Position, PlaySecond, Received, Reason)) return false;
    }
    if (!State->CommitGameplayTransaction(World, FGuid::NewGuid())) return false;
    if (!Received.IsEmpty()) State->OnItemsReceived.Broadcast(Received);
    AnnouncedHatches.Remove(Fence);
    return true;
}

bool UICPetActivitySubsystem::CancelBreeding(FGuid Fence)
{
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    if (!State->FlushParticipants()) return false;
    auto World = State->ExportState();
    const auto* Job = World.Codex.Breeding.Find(Fence);
    if (!Job || BreedReady(*Job)) return false;
    World.Codex.Breeding.Remove(Fence);
    if (!State->CommitGameplayTransaction(World, FGuid::NewGuid())) return false;
    AnnouncedHatches.Remove(Fence);
    return true;
}

bool UICPetActivitySubsystem::IsPetAlive(int32 Index) const
{
    const auto& Codex = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->GetCodexState();
    if (const auto* Individual = Codex.Individuals.Find(Index))
        return Individual->ExpiresAtMinute > GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute;
    return false;
}

void UICPetActivitySubsystem::BuildIndividual(const FICPetIndividual& Individual, FICMonsterRow& Out) const
{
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
        if (const auto* Pet = Codex.Individuals.Find(Pair.Value); Pet && Pet->ExpiresAtMinute <= Now) Expired.Add(Pair.Key);
    if (Expired.IsEmpty()) return;
    auto World = State->ExportState();
    for (FName Member : Expired) World.Codex.CharacterPets.Remove(Member);
    State->CommitGameplayTransaction(World, FGuid::NewGuid());
}
