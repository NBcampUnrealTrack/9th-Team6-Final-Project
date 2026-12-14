// 목축장에서 기르는 가축의 상태와 상호작용을 처리합니다.
// 가축 종류와 관리 상태를 바탕으로 돌보기나 생산물 획득을 진행합니다.

#include "Life/World/ICRanchAnimal.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Inventory/Rewards/ICRewardService.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"
#include "Core/Controller/ICPlayerController.h"
#include "Animation/AnimSequence.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Life/Production/ICLifeMasterySubsystem.h"
#include "Life/Production/ICLifeSkillBonuses.h"
#include "Life/Production/ICGatheringSubsystem.h"
#include "Life/Production/ICAtlasAchievementLibrary.h"
#include "UI/Framework/ICText.h"

AICRanchAnimal::AICRanchAnimal()
{
    Tags.Add(TEXT("IC.Enemy"));GetCapsuleComponent()->InitCapsuleSize(24,40);
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetCharacterMovement()->SetMovementMode(MOVE_None);
}
FName AICRanchAnimal::PointKey() const{return PointID.IsNone()?FName(*(TEXT("RanchActor.")+GetFName().ToString())):PointID;}
void AICRanchAnimal::BeginPlay()
{
    Super::BeginPlay();EnableCombat(false,false);
    AbilitySystem->OnStateChanged.AddUniqueDynamic(this,&ThisClass::PersistVitals);
    if(auto* State=WorldState())State->OnWorldRestored.AddUniqueDynamic(this,&ThisClass::RestoreAnimal);
    if(GetGameInstance())GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->OnTimeJumped.AddUniqueDynamic(this,&ThisClass::GameTimeJumped);
    RefreshAnimal();GetWorldTimerManager().SetTimer(RefreshTimer,this,&ThisClass::RefreshAnimal,.5f,true);
}
void AICRanchAnimal::GameTimeJumped(double From,double To){RefreshAnimal();}
void AICRanchAnimal::RefreshAnimal()
{
    if(bRefreshing||bSlaughtering||!WorldState()||!GetGameInstance()||!AbilitySystem)return;
    TGuardValue<bool> Guard(bRefreshing,true);auto* D=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult R;
    const auto* Row=D->Find<FICRanchingRow>(DefinitionID,R);if(!Row)return;
    if(GetMesh()->GetSkeletalMeshAsset()!=Row->Mesh.LoadSynchronous())GetMesh()->SetSkeletalMesh(Row->Mesh.LoadSynchronous());
    GetMesh()->SetRelativeTransform(Row->MeshTransform);
    if(auto* Anim=Row->AnimationClass.LoadSynchronous())if(GetMesh()->GetAnimClass()!=Anim)GetMesh()->SetAnimInstanceClass(Anim);
    if(Row->AnimationClass.IsNull())if(auto* Idle=Row->IdleAnimation.LoadSynchronous())
        if(!GetMesh()->GetSingleNodeInstance()||GetMesh()->GetSingleNodeInstance()->GetCurrentAsset()!=Idle)GetMesh()->PlayAnimation(Idle,true);
    auto Next=WorldState()->ExportState();if(!Next.bPlayerCreated)return;
    const double Now=GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute;
    auto* Saved=Next.RanchAnimals.Find(PointKey());
    if(!Saved||(Saved->bDefeated&&(Row->bIndependentHarvest?Row->ProductionIntervalGameMinutes:Row->RespawnGameMinutes)>0&&Now>=Saved->RespawnAtGameMinute))
    {
        auto& New=Next.RanchAnimals.FindOrAdd(PointKey());New={};New.DefinitionID=DefinitionID;New.IncarnationID=FGuid::NewGuid();New.HP=Row->MaxHP;
        if(!WorldState()->CommitGameplayTransaction(Next,FGuid::NewGuid()))return;Saved=Next.RanchAnimals.Find(PointKey());
    }
    const bool Dead=Saved->bDefeated;
    SetActorHiddenInGame(Dead);SetActorEnableCollision(!Dead);bZeroHPHandled=Dead;
    if(!Dead&&(!AbilitySystem->IsAlive()||!FMath::IsNearlyEqual(AbilitySystem->Capture().HP,Saved->HP)))
    {
        AbilitySystem->SetCombatBase(Row->MaxHP,0,0,0,0,0,1,0,1);
        FICCharacterState Vitals;Vitals.CharacterId=PointKey();Vitals.Kind=EICCharacterKind::Resident;Vitals.HP=FMath::Clamp(Saved->HP,0.f,Row->MaxHP);Vitals.MaxHP=Row->MaxHP;
        Vitals.MP=Vitals.MaxMP=0;Vitals.SP=Vitals.MaxSP=0;AbilitySystem->Restore(Vitals);
        if(Saved->HP<=0)HandleZeroHP();
    }
}
void AICRanchAnimal::PersistVitals()
{
    if(bRefreshing||bZeroHPHandled||!WorldState()||!AbilitySystem)return;
    auto Next=WorldState()->ExportState();auto* Saved=Next.RanchAnimals.Find(PointKey());if(!Saved||Saved->bDefeated)return;
    const float HP=AbilitySystem->Capture().HP;if(FMath::IsNearlyEqual(Saved->HP,HP))return;
    Saved->HP=HP;WorldState()->CommitGameplayTransaction(Next,FGuid::NewGuid());
}
void AICRanchAnimal::HandleZeroHP()
{BeginSlaughter();}
bool AICRanchAnimal::TrySlaughter(AICPlayerController* Player)
{
    return GetGameInstance() && GetGameInstance()->GetSubsystem<UICGatheringSubsystem>()->StartRanchHarvest(this,Player);
}
bool AICRanchAnimal::CompleteHarvest(AICPlayerController* Player)
{
    if(bSlaughtering||!Player||!Player->bCreated||Player->IsDead()||!Player->Menu.IsEmpty()||!Player->GetPawn()||IsHidden()
        ||FVector::DistSquared(Player->GetPawn()->GetActorLocation(),GetActorLocation())>FMath::Square(300.f))return false;
    auto* GI = GetGameInstance();
    auto* Definitions = GI->GetSubsystem<UICDefinitionSubsystem>();
    FICDefinitionResult Result;
    const auto* Row = Definitions->Find<FICRanchingRow>(DefinitionID, Result);
    if (!Row || Row->WeightedProducts.IsEmpty()) return BeginSlaughter();
    auto* State = WorldState();
    if (!State || !State->FlushParticipants()) return false;
    const FName HarvestKey(*(TEXT("Ranch.") + PointKey().ToString()));
    const double Now = GI->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute;
    auto Next = State->ExportState();
    const double ReadyAt = Next.ResourceReadyAtGameMinute.FindRef(HarvestKey);
    if (Now < ReadyAt)
    {
        Player->ShowLocalized(FText::Format(NSLOCTEXT("ICRanch","UntilReady","다음 수확까지 {0} 게임 시간"),
            FText::AsNumber(FMath::CeilToInt((ReadyAt-Now)/60.0))));
        return false;
    }
    auto* Mastery = GI->GetSubsystem<UICLifeMasterySubsystem>();
    const auto Rank = Mastery->Resolve(Next,TEXT("ranch"));
    const auto SkillBonus=FICLifeSkillBonuses::Resolve(Next,Definitions,GI->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond);
    if (Row->bIndependentHarvest)
    {
        auto* Character=Next.Characters.Find(UICWorldStateSubsystem::PlayerId());
        if(!Character||!FMath::IsFinite(Row->SPCost)||Row->SPCost<0.)return false;
        double Cost=Row->SPCost,Duration=0;Mastery->ConsumeActionBonus(Next,TEXT("ranch"),GI->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond,Cost,Duration);
        if(Character->SP<Cost){Player->ShowHungerBubble();Player->ShowLocalized(ICText::Get(TEXT("AtlasLifeNeedSP")));return false;}
        Character->SP-=Cost;
        if (Row->ProductionIntervalGameMinutes <= 0 || Rank.RanchGradeWeights.Num() != 5) return false;
        double TotalGradeWeight = 0;
        for (double Weight : Rank.RanchGradeWeights)
        {
            if (!FMath::IsFinite(Weight) || Weight < 0) return false;
            TotalGradeWeight += Weight;
        }
        if (TotalGradeWeight <= 0) return false;
        auto* Inventory = NewObject<UICInventoryComponent>();
        Inventory->BeginStaging(Definitions,Next.Job);
        if (!Inventory->ApplySnapshot(Next.Inventory)) return false;
        TArray<FICItemAmount> Received;
        const FGuid Receipt = FGuid::NewGuid();
        FRandomStream Random(GetTypeHash(Receipt));
        bool bExtraYieldRolled=false;
        for (const auto& Product : Row->WeightedProducts)
        {
            if (Product.Count <= 0 || !FMath::IsFinite(Product.Weight) || Product.Weight < 0 || Product.Weight > 1)
                return false;
            if (Product.Weight <= 0 || (Product.Weight < 1 && Random.FRand() >= Product.Weight)) continue;
            FPlayerItemInstance Harvest;
            Harvest.ItemID = Product.ItemID;
            double Roll = Random.FRand()*TotalGradeWeight;
            for (int32 Grade = 0; Grade < Rank.RanchGradeWeights.Num(); ++Grade)
            {
                Harvest.Grade = Grade;
                Roll -= Rank.RanchGradeWeights[Grade];
                if (Roll < 0) break;
            }
            Harvest.Grade=SkillBonus.UpgradeGrade(Harvest.Grade,TEXT("ranch"),Random.FRand());
            const int32 Count=Product.Count+(bExtraYieldRolled?0:SkillBonus.BonusYield(TEXT("ranch"),Random.FRand()));
            bExtraYieldRolled=true;
            if (!Inventory->AddGradedMaterial(Harvest.ItemID,Count,static_cast<EPlayerItemGrade>(Harvest.Grade))) return false;
            FICItemAmount& Yield = Received.AddDefaulted_GetRef();
            Yield.ItemID = Harvest.ItemID;
            Yield.Count = Count;
            UICAtlasAchievementLibrary::Record(Next,UICAtlasAchievementLibrary::Make(Receipt,TEXT("ranch_product_acquired"),Product.ItemID,Row->RegionID,Count,Harvest.Grade,Now));
        }
        Next.Inventory = Inventory->GetSnapshot();
        Next.ResourceReadyAtGameMinute.Add(HarvestKey,Now+Row->ProductionIntervalGameMinutes);
        Mastery->Award(Next,TEXT("ranch"),Row->CompletionMasteryXP);
        int32& Harvests=Next.RanchLifetimeHarvests.FindOrAdd(PointKey());Harvests=FMath::Min(Harvests,MAX_int32-1)+1;
        auto Event=UICAtlasAchievementLibrary::Make(Receipt,TEXT("ranch_harvest"),DefinitionID,Row->RegionID,1,0,Now);
        Event.Values.Add(TEXT("actorInstanceId"),PointKey().ToString());Event.Values.Add(TEXT("sameActorLifetimeHarvests"),FString::FromInt(Harvests));
        UICAtlasAchievementLibrary::Record(Next,Event);
        auto& Animal=Next.RanchAnimals.FindOrAdd(PointKey());Animal.DefinitionID=DefinitionID;Animal.HP=0;Animal.bDefeated=true;
        Animal.RespawnAtGameMinute=Now+Row->ProductionIntervalGameMinutes;
        if (!State->CommitGameplayTransaction(Next,Receipt)) return false;
        bZeroHPHandled=false;bHarvestAnimation=true;SetActorHiddenInGame(false);BeginSlaughter();
        if (!Received.IsEmpty()) State->OnItemsReceived.Broadcast(Received);
        return true;
    }
    double Weight = 0;
    for (const auto& Product:Row->WeightedProducts) Weight += FMath::Max(0.0, Product.Weight);
    if (Weight <= 0 || Row->ProductionIntervalGameMinutes <= 0) return false;
    double Roll = FMath::FRand() * Weight;
    for (const auto& Product:Row->WeightedProducts)
    {
        if (Product.Weight <= 0) continue;
        Roll -= Product.Weight;
        if (Roll >= 0) continue;
        auto* Inventory = NewObject<UICInventoryComponent>();
        Inventory->BeginStaging(Definitions,Next.Job);
        if (!Inventory->ApplySnapshot(Next.Inventory)) return false;
        FICItemAmount Yield;
        Yield.ItemID = Product.ItemID;
        Yield.Count = Product.Count;
        if (FMath::FRand() < Rank.ExtraYieldChance) ++Yield.Count;
        Yield.Count+=SkillBonus.BonusYield(TEXT("ranch"),FMath::FRand());
        if (!Inventory->AddItem(Yield.ItemID,Yield.Count,false)) return false;
        Next.Inventory = Inventory->GetSnapshot();
        Next.ResourceReadyAtGameMinute.Add(HarvestKey, Now + Row->ProductionIntervalGameMinutes);
        Mastery->Award(Next,TEXT("ranch"));
        if (!State->CommitGameplayTransaction(Next,FGuid::NewGuid())) return false;
        State->OnItemsReceived.Broadcast({Yield});
        return true;
    }
    return false;
}
bool AICRanchAnimal::BeginSlaughter()
{
    if(bSlaughtering||bZeroHPHandled||!WorldState()||!GetGameInstance())return false;
    FICDefinitionResult R;const auto* Row=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>()->Find<FICRanchingRow>(DefinitionID,R);if(!Row)return false;
    bSlaughtering=true;SetActorEnableCollision(false);GetCharacterMovement()->StopMovementImmediately();
    float Duration=FMath::Max(.1f,Row->SlaughterSeconds);
    if(auto* Death=Row->DeathAnimation.LoadSynchronous()){GetMesh()->PlayAnimation(Death,false);Duration=FMath::Max(Duration,Death->GetPlayLength());}
    GetWorldTimerManager().SetTimer(SlaughterTimer,this,&ThisClass::FinishSlaughter,Duration,false);return true;
}
void AICRanchAnimal::RestoreAnimal()
{GetWorldTimerManager().ClearTimer(SlaughterTimer);bSlaughtering=false;bHarvestAnimation=false;RefreshAnimal();}
void AICRanchAnimal::FinishSlaughter()
{
    bSlaughtering=false;
    if(bHarvestAnimation){bHarvestAnimation=false;RefreshAnimal();OnDefeated();return;}
    if(bZeroHPHandled||!WorldState()||!GetGameInstance())return;
    auto* State=WorldState();if(!State->FlushParticipants())return;
    auto Next=State->ExportState();auto* Saved=Next.RanchAnimals.Find(PointKey());if(!Saved||Saved->bDefeated)return;
    FICDefinitionResult R;auto* D=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();const auto* Row=D->Find<FICRanchingRow>(DefinitionID,R);if(!Row)return;
    auto* Time=GetGameInstance()->GetSubsystem<UICTimeSubsystem>();TArray<FICItemAmount> Received;FString Reason;
    const FGuid Receipt=Saved->IncarnationID;
    if(!Row->DropTableID.IsNone()&&!FICRewardService::PrepareLifeLoot(Next,Row->DropTableID,Receipt,D,GetActorLocation(),Time->GetClock().PlaySecond,Received,Reason))return;
    auto& Defeated=Next.RanchAnimals.FindChecked(PointKey());Defeated.HP=0;Defeated.bDefeated=true;Defeated.RespawnAtGameMinute=Time->GetClock().GameMinute+Row->RespawnGameMinutes;
    Next.CompletedTransactionIDs.Add(Receipt);
    if(State->CommitGameplayTransaction(Next,FGuid::NewGuid()))
    {bZeroHPHandled=true;SetActorHiddenInGame(true);SetActorEnableCollision(false);if(!Received.IsEmpty())State->OnItemsReceived.Broadcast(Received);OnDefeated();}
    else RefreshAnimal();
}
void AICRanchAnimal::EndPlay(const EEndPlayReason::Type Reason)
{
    GetWorldTimerManager().ClearTimer(RefreshTimer);
    GetWorldTimerManager().ClearTimer(SlaughterTimer);
    if(AbilitySystem)AbilitySystem->OnStateChanged.RemoveDynamic(this,&ThisClass::PersistVitals);
    if(auto* State=WorldState())State->OnWorldRestored.RemoveDynamic(this,&ThisClass::RestoreAnimal);
    if(GetGameInstance())GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->OnTimeJumped.RemoveDynamic(this,&ThisClass::GameTimeJumped);
    Super::EndPlay(Reason);
}
