#include "Life/World/ICPlayerHouse.h"

#include "AI/ICAIController.h"
#include "Animation/AnimMontage.h"
#include "Character/Animation/ICCharacterAnimationProfile.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Life/World/ICPlayerHomeActors.h"
#include "Navigation/PathFollowingComponent.h"
#include "NPC/Character/ICNPCBase.h"
#include "Time/ICTimeSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"

bool AICPlayerHouse::AssignFarm(FGuid ID, FName NPC, AICPlayerController& Controller)
{
    const auto* State = WorldState();
    if (!State || Builder.Get() != &Controller) return false;
    FICHouseBuildState Next = State->GetPlayerHouse();
    const auto* Piece = Next.Find(ID);
    const auto* Member = State->GetStoredCharacter(NPC);
    if (!Piece || Piece->Kind != EICHousePiece::FarmPlot || (!NPC.IsNone() && (!Member || Member->PartySlot < 0)))
        return false;
    if (NPC.IsNone()) Next.FarmWorkers.Remove(ID);
    else Next.FarmWorkers.Add(ID, NPC);
    return Apply(Next, Controller);
}

void AICPlayerHouse::CancelCompanionFarm(AICNPCBase& NPC)
{
    FFarmJob Job;
    if (FarmJobs.RemoveAndCopyValue(NPC.GetCharacterID(), Job) && Job.Montage.IsValid())
        NPC.StopAnimMontage(Job.Montage.Get());
}

bool AICPlayerHouse::TryCompanionFarm(AICNPCBase& NPC, AICAIController& AI, AICPlayerController& Player)
{
    const auto* State = WorldState();
    if (!State) return false;
    const auto& Layout = State->GetPlayerHouse();
    const FName Worker = NPC.GetCharacterID();
    const auto* Member = State->GetStoredCharacter(Worker);
    if (!Member || Member->PartySlot < 0 || Member->IsDowned() || NPC.IsInteracting() ||
        !Layout.FarmWorkers.FindKey(Worker) || !IsInPlot(NPC.GetActorLocation(), 2600))
    {
        CancelCompanionFarm(NPC);
        return false;
    }

    const auto Clock = GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock();
    const double Now = Clock.PlaySecond;
    const bool bPlayerAway = Player.GetPawn() && !IsInPlot(Player.GetPawn()->GetActorLocation(), 2200);
    FFarmJob& Job = FarmJobs.FindOrAdd(Worker);
    const auto IsAt = [&NPC](const FVector& Goal)
    {
        const FVector Difference = NPC.GetActorLocation() - Goal;
        return Difference.SizeSquared2D() <= FMath::Square(95.0) && FMath::Abs(Difference.Z) < 220;
    };

    if (Job.Plot.IsValid())
    {
        auto* Farm = Cast<AICFarmPlot>(Placed.FindRef(Job.Plot).Get());
        if (Farm && Layout.FarmWorkers.FindRef(Job.Plot) == Worker)
        {
            if (Job.bWorking)
            {
                if (Now < Job.FinishAt) return true;
                FText Failure;
                Farm->CompletePlayerAction(&Player, Job.SeedCrop, Failure);
            }
            else if (IsAt(Job.StandAt))
            {
                AI.StopMovement();
                const FRotator Facing(0, (Farm->GetActorLocation() - NPC.GetActorLocation()).Rotation().Yaw, 0);
                NPC.SetActorRotation(Facing);
                AI.SetControlRotation(Facing);
                const auto Activity = Job.SeedCrop.IsNone() ? EICLifeActivity::Harvesting : EICLifeActivity::Planting;
                LeaveHome(NPC);
                if (const auto* Profile = NPC.GetAnimationProfile()) Job.Montage = Profile->LifeActions.FindRef(Activity);
                const float Duration = Job.Montage.IsValid() ? NPC.PlayAnimMontage(Job.Montage.Get()) : 0;
                Job.bWorking = true;
                Job.FinishAt = Now + (Duration > 0 ? Duration : 1.75f);
                return true;
            }
            else if (Now < Job.FinishAt && AI.GetMoveStatus() != EPathFollowingStatus::Idle)
                return true;
        }
        if (Job.Montage.IsValid()) NPC.StopAnimMontage(Job.Montage.Get());
        Job = FFarmJob();
        Job.RetryAt = Now + 3;
    }
    if (Now < Job.RetryAt) return bPlayerAway;
    Job.RetryAt = Now + 2;

    TArray<FName> SeedCrops;
    auto* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    Definitions->GetDefinitionIDs(EICDefinitionType::Crop, SeedCrops);
    for (const bool bHarvest : {true, false})
        for (const auto& Piece : Layout.Pieces)
        {
            if (Layout.FarmWorkers.FindRef(Piece.ID) != Worker) continue;
            auto* Farm = Cast<AICFarmPlot>(Placed.FindRef(Piece.ID).Get());
            if (!Farm) continue;
            const auto* Crop = State->GetCropAt(Farm->PointID);
            if (bHarvest ? (!Crop || !Farm->IsHarvestable()) : Crop != nullptr) continue;

            FName SeedCrop;
            if (!bHarvest)
            {
                FText Failure;
                const FName* Seed = SeedCrops.FindByPredicate([&](FName ID) { return Farm->CanPlantCrop(&Player, ID, Failure); });
                if (!Seed) continue;
                SeedCrop = *Seed;
            }

            const FVector Center = PieceCenter(Piece) - FVector(0, 0, 25);
            const FVector Side = Farm->GetActorRightVector() * (FICHouseBuildState::CellSize * Piece.Span() / 2 - 5);
            const double NearSign = FVector::DotProduct(NPC.GetActorLocation() - Center, Side) > 0 ? 1.0 : -1.0;
            for (const double Sign : {NearSign, -NearSign})
            {
                const FVector Goal = Center + Side * Sign;
                if (!IsAt(Goal) && AI.MoveToLocation(Goal, 65, false, true, true, false, nullptr, false) ==
                    EPathFollowingRequestResult::Failed && !AI.RequestDirectCompanionMove(&NPC, Goal))
                    continue;
                LeaveHome(NPC);
                Job.Plot = Piece.ID;
                Job.SeedCrop = SeedCrop;
                Job.StandAt = Goal;
                Job.FinishAt = Now + 28;
                return true;
            }
        }
    if (bPlayerAway) AI.StopMovement();
    return bPlayerAway;
}
