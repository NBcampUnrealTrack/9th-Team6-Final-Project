// 플레이어와 NPC가 공통으로 사용하는 캐릭터 기반입니다.
// 전투 상태를 복원하고, 장비 슬롯의 무기를 손 위치에 붙이며, 수면·생활 행동 중 보이는 외형을 관리합니다.

#include "Character/Base/ICCharacterBase.h"
#include "Character/Animation/ICCharacterAnimInstance.h"
#include "Character/Animation/ICFacialAnimationComponent.h"
#include "Life/Production/ICPlayerLifeComponent.h"
#include "NPC/LifeObject/ICLifeObjectUserComponent.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Combat/GAS/ICGameplayTags.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Engine/GameInstance.h"
#include "Debug/ICLog.h"
#include "Character/Animation/ICCharacterAnimationProfile.h"
#include "Components/SkeletalMeshComponent.h"
#include "Combat/Actors/ICWeaponActor.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Character/Animation/ICHandGrip.h"
#include "Animation/AnimMontage.h"
#include "Combat/Party/ICPartyStatus.h"
void AICCharacterBase::UpdatePresentationTransform(float GroundOffsetCm, const FTransform* BedAnchor)
{
    auto* CharacterMesh=GetMesh();auto* Profile=GetAnimationProfile();
    if(!CharacterMesh||!Profile||!CharacterMesh->GetSkeletalMeshAsset())return;
    if(PresentationMesh.Get()!=CharacterMesh->GetSkeletalMeshAsset())
    {PresentationMesh=CharacterMesh->GetSkeletalMeshAsset();StandingMeshTransform=CharacterMesh->GetRelativeTransform();bSleepPresentation=false;}
    const bool Sleeping=BedAnchor!=nullptr;
    // SkeletalMesh MoveComponent resets animation dynamics for every teleport,
    // even when the requested transform is unchanged. Routine presentation
    // updates must preserve spring state; the transition below resets it once.
    if(Sleeping)CharacterMesh->SetWorldTransform(Profile->SleepMeshTransform * *BedAnchor, false, nullptr, ETeleportType::None);
    else
    {
        auto Transform=StandingMeshTransform;Transform.AddToTranslation(FVector(0,0,GroundOffsetCm));
        CharacterMesh->SetRelativeTransform(Transform,false,nullptr,ETeleportType::None);
    }
    if(Sleeping!=bSleepPresentation)
    {
        // A large bed/standing pose change must not leave spring bones carrying the previous pose's inertia.
        CharacterMesh->ResetAnimInstanceDynamics(ETeleportType::ResetPhysics);
        if(EquippedWeaponActor)EquippedWeaponActor->SetActorHiddenInGame(Sleeping||bWeaponSheathed);
        bSleepPresentation=Sleeping;
    }
    const auto* Life=FindComponentByClass<UICPlayerLifeComponent>();
    const auto* ResidentLife=FindComponentByClass<UICLifeObjectUserComponent>();
    const bool HideWeapon=Sleeping||bWeaponSheathed||(Life&&(Life->IsWorking()||Life->IsSeated()))
        ||(ResidentLife&&ResidentLife->IsUsing());
    if(EquippedWeaponActor&&EquippedWeaponActor->IsHidden()!=HideWeapon)EquippedWeaponActor->SetActorHiddenInGame(HideWeapon);
}
AICCharacterBase::AICCharacterBase()
{
    IC_TRACE_FUNCTION(); PrimaryActorTick.bCanEverTick = true;
}
void AICCharacterBase::RefreshFacialAnimation()
{
    if (!FacialAnimation)
    {
        FacialAnimation = NewObject<UICFacialAnimationComponent>(this, TEXT("FacialAnimation"));
        AddInstanceComponent(FacialAnimation);
        FacialAnimation->RegisterComponent();
    }
    FacialAnimation->InitializeFace(GetMesh());
}
// 장비 목록의 첫 번째 무기와 이미 화면에 붙어 있는 무기를 비교합니다.
// 무기가 달라진 경우에만 이전 모델을 치우고 새 모델을 만들며, 플레이어와 NPC가 쓰는 손 기준점을 선택합니다.
void AICCharacterBase::RefreshWeaponAppearance()
{
    if (!AbilitySystem || !GetGameInstance() || !GetMesh()->GetSkeletalMeshAsset()) return;
    auto* D = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    const auto State = AbilitySystem->Capture();
    const auto* Inventory = FindComponentByClass<UICInventoryComponent>();
    const auto InventoryState = Inventory ? Inventory->GetSnapshot() : FICInventoryState();
    bWeaponSheathed = Inventory && InventoryState.bWeaponSheathed;
    const auto* Working=FindComponentByClass<UICPlayerLifeComponent>();
    const auto* ResidentLife=FindComponentByClass<UICLifeObjectUserComponent>();
    const bool HideForLife=(Working&&(Working->IsWorking()||Working->IsSleeping()))
        ||(ResidentLife&&ResidentLife->IsUsing());
    const auto Items = Inventory ? InventoryState.Equipment : State.Equipment;
    const FName ItemID = Items.IsValidIndex(0) ? Items[0].ItemID : NAME_None;
    if (ItemID == VisualEquipmentID)
    {
        if (EquippedWeaponActor) EquippedWeaponActor->SetActorHiddenInGame(bSleepPresentation||bWeaponSheathed||HideForLife);
        return;
    }
    VisualEquipmentID = ItemID;
    FICDefinitionResult Result;
    const auto* Item = D ? D->Find<FICItemRow>(ItemID, Result) : nullptr;
    const auto* Gear = Item ? D->Find<FICEquipmentRow>(Item->EquipmentID, Result) : nullptr;
    if (EquippedWeaponActor) { EquippedWeaponActor->Destroy(); EquippedWeaponActor = nullptr; }
    if (Gear)
    {
        UClass* Type = Gear->WeaponActorClass.IsNull() ? AICWeaponActor::StaticClass() : Gear->WeaponActorClass.LoadSynchronous();
        if (!Type) return;
        FActorSpawnParameters Params; Params.Owner = this; Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        EquippedWeaponActor = GetWorld()->SpawnActor<AICWeaponActor>(Type, GetActorTransform(), Params);
        if (!EquippedWeaponActor) return;
        FName Socket=Gear->AttachSocket;
        const bool bPlayer=IsA<AICPlayerCharacter>();
        // The legacy staff and wand sockets carry offsets for specific old models.
        // Current weapons locate each handle in its mesh transform and share the calibrated right palm.
        const bool bSharesRightPalm=bPlayer && (Gear->WeaponFamily==EICWeaponFamily::Staff || Gear->WeaponFamily==EICWeaponFamily::Wand);
        const FName Reviewed=ICHandGrip::Socket(bSharesRightPalm ? EICWeaponFamily::Sword : Gear->WeaponFamily);
        const bool bReviewedGrip=(bPlayer||Gear->WeaponFamily==EICWeaponFamily::Sword)
            &&(Socket==TEXT("weapon_r")||Socket==TEXT("weapon_l"))&&!Reviewed.IsNone()&&GetMesh()->DoesSocketExist(Reviewed);
        if (bReviewedGrip) Socket=Reviewed;
        EquippedWeaponActor->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
        EquippedWeaponActor->SetActorRelativeTransform(Gear->AttachmentTransform);
        // Keep the arming sword's authored hilt pivot when an NPC opts into the calibrated grip.
        const bool bUseAuthoredSword=bReviewedGrip&&!bPlayer&&Gear->ID==TEXT("EQU_WPN_SWORD_001");
        EquippedWeaponActor->Configure(*Gear,bUseAuthoredSword);
        EquippedWeaponActor->SetActorHiddenInGame(bSleepPresentation||bWeaponSheathed||HideForLife);
    }
}
UICCharacterAnimationProfile* AICCharacterBase::GetAnimationProfile()
{
    if(!LoadedAnimationProfile || LoadedAnimationProfile->GetPathName()!=AnimationProfile.ToSoftObjectPath().ToString())
        LoadedAnimationProfile=AnimationProfile.LoadSynchronous();
    return LoadedAnimationProfile;
}
UAnimMontage* AICCharacterBase::ResolveActionMontage(FName Action)
{
    const auto* Profile = GetAnimationProfile();
    const auto* Set = Profile ? Profile->FindSet(AbilitySystem ? AbilitySystem->GetEquippedWeaponFamily() : Profile->DefaultFamily) : nullptr;
    if (!Set) return nullptr;
    if (Action == TEXT("Attack")) return Set->Attack;
    if (Action == TEXT("Skill")) return Set->Skill;
    if (Action == TEXT("Dodge")) return Set->Dodge;
    return nullptr;
}
UICWorldStateSubsystem* AICCharacterBase::WorldState() const { IC_TRACE_FUNCTION(); return GetGameInstance() ? GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>() : nullptr; }
UAbilitySystemComponent* AICCharacterBase::GetAbilitySystemComponent() const { IC_TRACE_FUNCTION(); return AbilitySystem; }
UICAbilitySystemComponent* AICCharacterBase::GetICAbilitySystem() const { IC_TRACE_FUNCTION(); return AbilitySystem; }
FName AICCharacterBase::GetCharacterID() const { IC_TRACE_FUNCTION(); return CharacterID; }
void AICCharacterBase::EnableCombat(bool PrimaryStats, bool PlayerSP)
{
    IC_TRACE_FUNCTION();
    bUsePrimaryStats = PrimaryStats; bUsePlayerSP = PlayerSP;
    if (!AbilitySystem)
    { AbilitySystem = NewObject<UICAbilitySystemComponent>(this, TEXT("ICAbilitySystem")); AddInstanceComponent(AbilitySystem); AbilitySystem->RegisterComponent(); }
    AbilitySystem->InitializeForCharacter(this, PrimaryStats, PlayerSP);
}
void AICCharacterBase::BeginPlay()
{
    IC_TRACE_FUNCTION(); Super::BeginPlay();
    if (AbilitySystem) AbilitySystem->InitializeForCharacter(this, bUsePrimaryStats, bUsePlayerSP);
}
// 캐릭터 ID로 기존 상태를 찾아 전투와 장비를 준비하는 단계입니다.
// 플레이어와 NPC는 저장 시스템에 등록되는 방식이 다르므로 각각의 상태 복원 경로를 사용합니다.
bool AICCharacterBase::InitializeState(FName ID)
{
    IC_TRACE_FUNCTION(); auto* State = WorldState();
    if (!State || !State->GetStoredCharacter(ID) || (bRegisteredState && CharacterID != ID)) return false;
    const FICCharacterState Snapshot = State->GetStoredCharacter(ID)->Kind == EICCharacterKind::Player
        ? *State->GetStoredCharacter(ID) : State->GetSnapshot(ID);
    FString Reason;
    if (AbilitySystem && !AbilitySystem->CanRestore(Snapshot, Reason)) return false;

    if (Snapshot.Kind != EICCharacterKind::Player && !State->RegisterStateParticipant(ID, this)) return false;
    CharacterID = ID; bRegisteredState = Snapshot.Kind != EICCharacterKind::Player;
    State->OnCharacterChanged.AddUniqueDynamic(this, &ThisClass::StoredCharacterChanged);
    State->OnInventoryChanged.AddUniqueDynamic(this,&ThisClass::PartyBuffsChanged);
    if (AbilitySystem) AbilitySystem->Restore(Snapshot);
    RefreshWeaponAppearance();
    bZeroHPHandled = Snapshot.IsDowned();
    UE_LOG(LogICCore, Log, TEXT("[Character.Ready] Actor=%s ID=%s GAS=%d"), *GetName(), *ID.ToString(), AbilitySystem != nullptr);
    return true;
}
bool AICCharacterBase::ReadLiveState_Implementation(FName ID, FICCharacterState& Snapshot) const
{
    IC_TRACE_FUNCTION(); if (ID != CharacterID || !WorldState() || !WorldState()->GetStoredCharacter(ID)) return false;
    Snapshot = AbilitySystem ? AbilitySystem->Capture() : *WorldState()->GetStoredCharacter(ID);
    Snapshot.Position = GetActorLocation(); Snapshot.Rotation = GetActorRotation(); return true;
}
bool AICCharacterBase::FlushToWorldState_Implementation(UICWorldStateSubsystem* State)
{
    IC_TRACE_FUNCTION(); if (bSuppressPersistence || !bRegisteredState || !State || !State->GetStoredCharacter(CharacterID)) return true;
    FICCharacterState Snapshot; if (!ReadLiveState_Implementation(CharacterID, Snapshot)) return false;
    return State->SetCharacterState(Snapshot);
}
bool AICCharacterBase::CanRestoreWorldState_Implementation(const FICWorldState& Candidate) const
{
    IC_TRACE_FUNCTION(); const auto* Snapshot = Candidate.Characters.Find(CharacterID);
    FString Reason; return !Snapshot || !AbilitySystem || AbilitySystem->CanRestore(*Snapshot, Reason);
}
void AICCharacterBase::RestoreFromWorldState_Implementation(const FICWorldState& Candidate)
{
    if(FacialAnimation)FacialAnimation->ResetFace();
    if(auto* Anim=Cast<UICCharacterAnimInstance>(GetMesh()->GetAnimInstance()))Anim->ResetForLoad();
    IC_TRACE_FUNCTION(); if (const auto* Snapshot = Candidate.Characters.Find(CharacterID))
    { if (AbilitySystem) { AbilitySystem->ResetExecutionForLoad(); AbilitySystem->Restore(*Snapshot); } bZeroHPHandled = Snapshot->IsDowned(); }
}
void AICCharacterBase::StoredCharacterChanged(FName ID)
{
    IC_TRACE_FUNCTION(); if (!AbilitySystem || !WorldState()) return;
    if(ID!=CharacterID){PartyBuffsChanged();return;}
    if (const auto* State = WorldState()->GetStoredCharacter(ID)) {AbilitySystem->Restore(*State);bZeroHPHandled=State->IsDowned();RefreshWeaponAppearance();}
}
void AICCharacterBase::PartyBuffsChanged()
{
    if(!WorldState()||!AbilitySystem)return;
    const uint32 Key=ICPartyStatus::CompositionKey(WorldState()->GetStateView());
    if(Key!=LastPartyBuffKey){LastPartyBuffKey=Key;AbilitySystem->RebuildDerivedStats();}
}
void AICCharacterBase::HandleZeroHP()
{
    IC_TRACE_FUNCTION(); if (bZeroHPHandled) return; bZeroHPHandled = true;
    if(FacialAnimation)FacialAnimation->ResetFace();
    FlushToWorldState_Implementation(WorldState()); OnDefeated();
}
void AICCharacterBase::OnDefeated_Implementation() { IC_TRACE_FUNCTION(); }
bool AICCharacterBase::IsHostileTo(const AICCharacterBase* Other) const { IC_TRACE_FUNCTION(); return Other && Other != this && GetClass()->IsChildOf(AICCharacterBase::StaticClass()) && (ActorHasTag(TEXT("IC.Enemy")) != Other->ActorHasTag(TEXT("IC.Enemy"))); }
void AICCharacterBase::EndPlay(const EEndPlayReason::Type Reason)
{
    if (EquippedWeaponActor) EquippedWeaponActor->Destroy();
    IC_TRACE_FUNCTION();
    if (bRegisteredState && WorldState())
    { FlushToWorldState_Implementation(WorldState()); WorldState()->UnregisterStateParticipant(CharacterID, this); WorldState()->OnCharacterChanged.RemoveDynamic(this, &ThisClass::StoredCharacterChanged); }
    if(WorldState()){WorldState()->OnCharacterChanged.RemoveDynamic(this,&ThisClass::StoredCharacterChanged);WorldState()->OnInventoryChanged.RemoveDynamic(this,&ThisClass::PartyBuffsChanged);}
    if (AbilitySystem) AbilitySystem->Shutdown();
    Super::EndPlay(Reason);
}
// 맵을 바꾸거나 저장을 다시 읽기 전에 이 캐릭터의 연결을 정리합니다.
// 예전 캐릭터가 늦게 자신의 상태를 저장해 새로 불러온 상태를 덮는 일도 막습니다.
void AICCharacterBase::ReleaseForLoad()
{
    IC_TRACE_FUNCTION();bSuppressPersistence=true;
    if(FacialAnimation)FacialAnimation->ResetFace();
    if(WorldState()){WorldState()->UnregisterStateParticipant(CharacterID,this);WorldState()->OnCharacterChanged.RemoveDynamic(this,&ThisClass::StoredCharacterChanged);WorldState()->OnInventoryChanged.RemoveDynamic(this,&ThisClass::PartyBuffsChanged);}bRegisteredState=false;
    if(AbilitySystem)AbilitySystem->Shutdown();
}
