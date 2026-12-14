// 입력이나 AI가 요청한 공격·회피·스킬 행동의 실행 순서를 다룹니다.
// 행동이 가능한지 검사한 뒤 애니메이션, 발동 시점, 타격 처리를 연결하고 중단도 정리합니다.

#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Life/Production/ICAtlasAchievementLibrary.h"
#include "Components/SphereComponent.h"
#include "UI/Framework/ICText.h"
#include "Combat/Actors/ICWeaponActor.h"
#include "World/Spawn/ICSpawnSubsystem.h"
#include "NPC/Character/ICNPCBase.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Combat/GAS/Attributes/ICAttributeSets.h"
#include "Combat/GAS/Abilities/ICGameplayAbility.h"
#include "Combat/GAS/ICGameplayTags.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Combat/Actors/ICProjectile.h"
#include "Combat/Actors/ICAttackEffect.h"
#include "Character/Base/ICCharacterBase.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Character/Animation/ICCharacterAnimationProfile.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Controller.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Debug/ICLog.h"
#include "Debug/ICMonsterTestGameMode.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Camera/CameraComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Combat/VFX/ICCombatVFX.h"
#include "Combat/VFX/ICCombatAssetCache.h"
#include "Audio/ICBGMSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace
{
constexpr double DodgeLocomotionBlendSeconds=.16;
// Resolve a fresh camera ray at release time, so moving the mouse during a
// combo still aims at the current screen centre rather than the selected enemy.
void ICPlayerAttackView(const AICPlayerCharacter* Player,FVector& Location,FRotator& Rotation)
{
    if(Player->GetController())Player->GetController()->GetPlayerViewPoint(Location,Rotation);
    else if(Player->Camera){Location=Player->Camera->GetComponentLocation();Rotation=Player->Camera->GetComponentRotation();}
    else {Location=Player->GetActorLocation();Rotation=Player->GetActorRotation();}
}
void ICPlayerScreenCentreShot(AICPlayerCharacter* Player,double Range,FVector& Origin,FVector& Direction)
{
    FVector ViewLocation;FRotator ViewRotation;ICPlayerAttackView(Player,ViewLocation,ViewRotation);
    const FVector Forward=ViewRotation.Vector();
    Origin=Player->GetActorLocation()+FVector(0,0,30)+Forward*35;
    const auto* Weapon = Player->EquippedWeaponActor.Get();
    if (!Weapon || !Weapon->TryGetArrowRest(Origin))
    {
        for (FName Hand : {FName(TEXT("weapon_l")), FName(TEXT("J_Bip_L_Hand")), FName(TEXT("hand_l"))})
        {
            if (!Player->GetMesh()->DoesSocketExist(Hand)) continue;
            Origin = Player->GetMesh()->GetSocketLocation(Hand) + Forward * 8;
            break;
        }
    }
    if(const auto* PC=Cast<AICPlayerController>(Player->GetController()))if(const auto* Locked=PC->GetLockedCombatTarget())
    {Direction=(Locked->GetActorLocation()-Origin).GetSafeNormal();return;}
    const double Near=FMath::Max(0.,FVector::DotProduct(Origin-ViewLocation,Forward));
    const FVector RayStart=ViewLocation+Forward*Near;
    FVector AimPoint=RayStart+Forward*FMath::Max(50.,Range);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ICScreenCentreAim),true);Query.AddIgnoredActor(Player);
    if(Player->EquippedWeaponActor)Query.AddIgnoredActor(Player->EquippedWeaponActor);
    for(TActorIterator<AICCharacterBase> It(Player->GetWorld());It;++It)
        if(!Player->IsHostileTo(*It))Query.AddIgnoredActor(*It);
    for(TActorIterator<AICProjectile> It(Player->GetWorld());It;++It)Query.AddIgnoredActor(*It);
    if(UICGameUserSettings::Get()->bProjectileAimAssist)
    {
        FHitResult Hit,PawnHit;
        bool Blocked=Player->GetWorld()->LineTraceSingleByChannel(Hit,RayStart,AimPoint,ECC_Visibility,Query);
        // Character capsules commonly ignore Visibility. Pick the closest pawn
        // as well, while preserving any nearer wall from the visibility trace.
        const FCollisionObjectQueryParams Pawns(ECC_Pawn);
        if(Player->GetWorld()->LineTraceSingleByObjectType(PawnHit,RayStart,AimPoint,Pawns,Query)&&(!Blocked||PawnHit.Distance<Hit.Distance))
        {Hit=PawnHit;Blocked=true;}
        if(Blocked)AimPoint=Hit.ImpactPoint;
    }
    // Never turn a shot backwards if the hand extends through the camera ray.
    if(FVector::DotProduct(AimPoint-Origin,Forward)<10)AimPoint+=Forward*(10-FVector::DotProduct(AimPoint-Origin,Forward));
    Direction=(AimPoint-Origin).GetSafeNormal();
}
}

double UICAbilitySystemComponent::GetNormalAttackRangeCm() const
{
    auto* D=Definitions();if(!D)return 0;
    FICDefinitionResult Result;TArray<FName> IDs;D->GetDefinitionIDs(EICDefinitionType::Class,IDs);
    for(FName ID:IDs)if(const auto* Class=D->Find<FICClassRow>(ID,Result);Class&&Class->WeaponFamily==GetEquippedWeaponFamily())
    {
        double Range=0;
        for(const auto& Stage:Class->NormalAttackStages)
        {const auto& Hit=Stage.Hit;Range=FMath::Max(Range,Hit.Shape==EICHitShape::Projectile?(Hit.ProjectileMaxDistanceCm>0?Hit.ProjectileMaxDistanceCm:Hit.ProjectileSpeedCmPerSecond*Hit.ProjectileLifetimePlaySeconds):Hit.RadiusCm);}
        return Range;
    }
    return 0;
}

bool UICAbilitySystemComponent::CanAcceptMovementInput() const
{
    return IsAlive() && !HasMatchingGameplayTag(ICTags::Staggered)
        && !HasMatchingGameplayTag(ICTags::Returning)
        && !HasMatchingGameplayTag(ICTags::Dodging)
        && !HasMatchingGameplayTag(ICTags::Attacking)
        && !HasMatchingGameplayTag(ICTags::Casting);
}

bool UICAbilitySystemComponent::HandleMovementInput()
{
    // Only deliberate non-zero movement input may cancel a movement-cancellable cast.
    if(!IsAlive() || HasMatchingGameplayTag(ICTags::Staggered)
        || HasMatchingGameplayTag(ICTags::Returning) || HasMatchingGameplayTag(ICTags::Dodging))return false;
    if(RunningAbility && RequestedAction==TEXT("Skill") && Skill.CancelRules.bCancelOnUserMovement)
        CancelAction();
    return CanAcceptMovementInput();
}

bool UICAbilitySystemComponent::CanAcceptJumpInput() const
{
    return CanAcceptMovementInput() && !CurrentID.IsValid();
}

// 잠시 보관했던 입력과 대상, 만료 시각을 함께 지웁니다.
// 공격이 끊기거나 타깃을 잃었을 때 오래된 입력이 늦게 발동하는 문제를 막는 데 쓰입니다.
void UICAbilitySystemComponent::ClearBufferedInput()
{
    BufferedInputAction=NAME_None;BufferedInputTarget.Reset();BufferedAttackUntil=0;
}
bool UICAbilitySystemComponent::CanAcceptInteractionInput() const
{
    return CanAcceptJumpInput() && (BufferedInputAction.IsNone() || PlaySecond()>BufferedAttackUntil);
}

// 입력이 들어오면 공격이나 회피를 바로 실행할 수 있는지 먼저 판단합니다.
// 현재 동작이 끝나기 전이면 일부 입력을 짧게 보관하고, 취소 가능한 창이 열렸을 때만 이어서 실행합니다.
FICCombatResult UICAbilitySystemComponent::RequestAction(FName Action,FName SkillID,AICCharacterBase* Target)
{
    IC_TRACE_FUNCTION();FICCombatResult Result;
    if(Action==TEXT("BlockEnd")){SetGuarding(false);Result.bSuccess=true;return Result;}
    if(const auto* Player=Cast<AICPlayerCharacter>(GetAvatarActor());Player&&Player->IsSwitchingWeapon())
    {Result.Reason=ICText::Get(TEXT("Native_fd75bc5b6f2b")).ToString();return Result;}
    const bool bMovementAction=Action==TEXT("Dodge")||Action==TEXT("Dash");
    if(Action!=TEXT("Attack")&&Action!=TEXT("BlockStart")&&!bMovementAction&&Action!=TEXT("Skill")){Result.Reason=ICText::Get(TEXT("Native_ea5b77a89d9b")).ToString();return Result;}
    if(!IsAlive()||HasMatchingGameplayTag(ICTags::Returning)||HasMatchingGameplayTag(ICTags::Staggered)){Result.Reason=ICText::Get(TEXT("Native_1c6d5b86f441")).ToString();return Result;}
    if(!BufferedInputAction.IsNone()&&PlaySecond()>BufferedAttackUntil)ClearBufferedInput();
    if(Action==TEXT("Attack")&&BufferedInputAction==TEXT("Dodge"))
    {Result.Reason=ICText::Get(TEXT("Native_fd75bc5b6f2b")).ToString();return Result;}
    // Reject a cooling-down dash before it can cancel the action already playing.
    if(bMovementAction&&GetMovementCooldownRemaining()>0)
    {Result.Reason=ICText::Get(TEXT("Native_1d8c24e7202d")).ToString();return Result;}
    if(RunningAbility)
    {
        FICDefinitionResult BufferResult;
        const auto* Settings=Definitions()?Definitions()->Find<FICCombatSettingsRow>(TEXT("CFG_COMBAT_001"),BufferResult):nullptr;
        const double Window=FMath::Max(0.,Settings?Settings->InputBufferPlaySeconds:.2);
        const bool QueueAttack=Action==TEXT("Attack")&&(RequestedAction==TEXT("Attack")||RequestedAction==TEXT("Dodge"));
        const bool QueueDodge=Action==TEXT("Dodge")&&RequestedAction==TEXT("Attack")&&!Skill.Montage.IsNull()&&!bCancelWindow;
        if(Window>0&&(QueueAttack||QueueDodge))
        {
            BufferedInputAction=Action;BufferedInputTarget=Target;
            // One extra click queues the next combo stage through the current recovery.
            BufferedAttackUntil=QueueAttack&&RequestedAction==TEXT("Attack")?FMath::Max(PlaySecond()+Window,ActionEndsAt+Window):PlaySecond()+Window;
            Result.bSuccess=true;Result.ActionID=CurrentID;return Result;
        }
    }
    if(RunningAbility)
    {
        if(Action!=TEXT("BlockStart")&&!bMovementAction){Result.Reason=ICText::Get(TEXT("Native_fd75bc5b6f2b")).ToString();return Result;}
        if(RequestedAction==TEXT("Skill")&&((Action==TEXT("BlockStart")&&!Skill.CancelRules.bCancelOnGuard)||(bMovementAction&&!Skill.CancelRules.bCancelOnDodge)))
        {Result.Reason=ICText::Get(TEXT("Native_1a1e17fc67c9")).ToString();return Result;}
        if(RequestedAction==TEXT("Attack")&&!Skill.Montage.IsNull()&&!bCancelWindow){Result.Reason=ICText::Get(TEXT("Native_b9ea9c49d323")).ToString();return Result;}
        CancelAction();
    }
    ClearBufferedInput();
    bCommitted=false;RequestedAction=Action;RequestedSkill=SkillID;TargetActor=Target;Skill=FICSkillRow();FICDefinitionResult R;
    if(Action==TEXT("Skill"))
    {
        const auto* Row=Definitions()?Definitions()->Find<FICSkillRow>(SkillID,R):nullptr;
        if(!Row){Result.Reason=R.Reason;return Result;}
        Skill=*Row;
        if(Skill.TargetRules.Target==EICCombatTarget::Self)TargetActor=Cast<AICCharacterBase>(GetAvatarActor());
        if (!Target && Skill.IsPartySupport() && Skill.Purpose != EICSkillPurpose::Revive)
            TargetActor = Cast<AICCharacterBase>(GetAvatarActor());
        if (!Target && Skill.IsPartySupport() && Skill.Purpose == EICSkillPurpose::Revive)
        {
            const auto* State = GetWorld()->GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
            auto* Spawn = GetWorld()->GetSubsystem<UICSpawnSubsystem>();
            if (State && Spawn)
                for (const auto& Pair : State->ExportState().Characters)
                    if (Pair.Value.Mode == EICCharacterMode::Companion && Pair.Value.PartySlot >= 0 && Pair.Value.IsDowned())
                        if (auto* Member = Spawn->ReserveReviveTarget(Pair.Key, this, Result.Reason))
                        { TargetActor = Member; break; }
        }
    }
    if(!ValidateAction(Result))return Result;
    if(Action==TEXT("BlockStart")){SetGuarding(true);Result.bSuccess=true;return Result;}
    SetGuarding(false);
    const FGameplayAbilitySpecHandle RequestedHandle = Action==TEXT("Skill") ? GetOrGrantSkillAbility(Skill) : AbilityHandle;
    if(!RequestedHandle.IsValid()||!TryActivateAbility(RequestedHandle)){Result.Reason=ICText::Get(TEXT("Native_7c1aea592b68")).ToString();return Result;}
    Result.bSuccess=CurrentID.IsValid();Result.ActionID=CurrentID;if(!Result.bSuccess)Result.Reason=ICText::Get(TEXT("Native_4ff6bb504671")).ToString();return Result;
}
bool UICAbilitySystemComponent::ValidateAction(FICCombatResult& Result) const
{
    FString& Reason = Result.Reason;
    IC_TRACE_FUNCTION();Reason.Empty();if(!IsAlive()||!GetAvatarActor()){Reason=ICText::Get(TEXT("Native_bbbc8695b0b0")).ToString();return false;}
    if((RequestedAction==TEXT("Dodge")||RequestedAction==TEXT("Dash"))&&GetMovementCooldownRemaining()>0){Reason=ICText::Get(TEXT("Native_1d8c24e7202d")).ToString();return false;}
    if(RequestedAction==TEXT("BlockStart")||RequestedAction==TEXT("Dodge")||RequestedAction==TEXT("Dash"))return true;
    auto* D=Definitions();if(!D){Reason=ICText::Get(TEXT("Native_28179a32287e")).ToString();return false;}FICDefinitionResult R;
    if(RequestedAction==TEXT("Skill"))
    {
        if(!bCommitted&&GetSkillCooldownRemaining(Skill.ID)>0){Reason=ICText::Get(TEXT("Native_78609e893b98")).ToString();return false;}
        if(Primary&&!Runtime.UnlockedSkillIDs.Contains(Skill.ID)){Reason=ICText::Get(TEXT("Native_ed78ea1ac895")).ToString();return false;}
        if(!Combat||Combat->GetMana()<Skill.MPCost){Reason=ICText::Get(TEXT("Native_6d37f45c924e")).ToString();return false;}
        auto* Target=TargetActor.Get();auto* ASC=Target?Target->GetICAbilitySystem():nullptr;
        if(Skill.TargetRules.bRequiresTarget&&!ASC){Reason=ICText::Get(TEXT("Native_d595b8878bc4")).ToString();return false;}
        const bool bGroupSupport = Skill.IsPartySupport() && Skill.TargetRules.Target==EICCombatTarget::LivingParty &&
            (Runtime.Kind == EICCharacterKind::Player || (Runtime.Mode == EICCharacterMode::Companion && Runtime.PartySlot >= 0));
        if(ASC && !bGroupSupport)
        {
            const bool Down=ASC->Runtime.IsDowned();
            if((Down&&Skill.TargetRules.TargetState==EICCombatTargetState::Living)||(!Down&&Skill.TargetRules.TargetState==EICCombatTargetState::Downed)||(!Down&&!ASC->IsAlive()))
            {Reason=ICText::Get(TEXT("Native_fe562caadd04")).ToString();return false;}
            auto* C=Cast<AICCharacterBase>(GetAvatarActor());const bool Hostile=C->IsHostileTo(Target);
            if((Skill.TargetRules.Target==EICCombatTarget::Enemy&&!Hostile)||(Skill.TargetRules.Target==EICCombatTarget::Self&&Target!=C)
                ||((Skill.TargetRules.Target==EICCombatTarget::PartyMember||Skill.TargetRules.Target==EICCombatTarget::LivingParty||Skill.TargetRules.Target==EICCombatTarget::DownedCompanion)&&Hostile))
            {Reason=ICText::Get(TEXT("Native_a77196a43765")).ToString();return false;}
            if(Target==C&&!Skill.TargetRules.bAllowCaster&&Skill.TargetRules.Target!=EICCombatTarget::Self){Reason=ICText::Get(TEXT("Native_141912278b59")).ToString();return false;}
            if((Skill.TargetRules.Target==EICCombatTarget::PartyMember||Skill.TargetRules.Target==EICCombatTarget::LivingParty||Skill.TargetRules.Target==EICCombatTarget::DownedCompanion)
                && ASC->Runtime.Kind!=EICCharacterKind::Player&&(ASC->Runtime.Kind!=EICCharacterKind::Recruitable||ASC->Runtime.PartySlot<0||ASC->Runtime.Mode!=EICCharacterMode::Companion))
            {Reason=ICText::Get(TEXT("Native_536f39393391")).ToString();return false;}
            const double Distance=FVector::Distance(GetAvatarActor()->GetActorLocation(),Target->GetActorLocation());
            if(!(Down&&Skill.TargetRules.bIgnoreRangeForDowned)&&(Distance<Skill.TargetRules.MinimumRangeCm||(Skill.TargetRules.MaximumRangeCm>0&&Distance>Skill.TargetRules.MaximumRangeCm)))
            {Reason=ICText::Get(TEXT("Native_fdecf1c7f0ff")).ToString();return false;}
            if(Skill.TargetRules.bRequireLineOfSight&&Target!=C)
            {FHitResult Hit;FCollisionQueryParams Params;Params.AddIgnoredActor(C);Params.AddIgnoredActor(Target);if(GetWorld()->LineTraceSingleByChannel(Hit,C->GetActorLocation(),Target->GetActorLocation(),ECC_Visibility,Params)){Reason=ICText::Get(TEXT("Native_336d15e2d574")).ToString();return false;}}
        }
        if(!Conditions(Skill.TargetRules.Conditions,ASC)){Reason=ICText::Get(TEXT("Native_56480f38e7e7")).ToString();return false;}
        for(const auto& H:Skill.Hits)
        {
            const auto* E=D->Find<FICSkillEffectRow>(H.EffectID,R);
            if(!E||E->Kind==EICSkillEffectKind::Custom){Reason=E?ICText::Get(TEXT("Native_282bfa765020")).ToString():R.Reason;return false;}
            for(FName Status:E->AppliedStatusEffectIDs)if(!D->Find<FICStatusEffectRow>(Status,R)){Reason=R.Reason;return false;}
            if(H.Shape==EICHitShape::Projectile&&!H.ProjectileClass.IsNull()) {auto* Type=H.ProjectileClass.LoadSynchronous();if(!Type||!Type->IsChildOf(AICProjectile::StaticClass())){Reason=ICText::Get(TEXT("Native_bd9159f1ca4b")).ToString();return false;}}
        }
        if(Skill.Hits.IsEmpty()){Reason=ICText::Get(TEXT("Native_ade04c617ea6")).ToString();return false;}
        if(Skill.MPCost<0||!FMath::IsFinite(Skill.CastPlaySeconds)||Skill.CastPlaySeconds<0||!FMath::IsFinite(Skill.RecoveryPlaySeconds)||Skill.RecoveryPlaySeconds<0||!FMath::IsFinite(Skill.CooldownPlaySeconds)||Skill.CooldownPlaySeconds<0){Reason=ICText::Get(TEXT("Native_4b52c71497ad")).ToString();return false;}
        for(const auto& H:Skill.Hits){const auto* E=D->Find<FICSkillEffectRow>(H.EffectID,R);if(H.RepeatCount<1||H.MaximumTargets<1||!FMath::IsFinite(H.StartOffsetPlaySeconds)||H.StartOffsetPlaySeconds<0||!FMath::IsFinite(H.RepeatIntervalPlaySeconds)||H.RepeatIntervalPlaySeconds<0||(H.RepeatCount>1&&H.RepeatIntervalPlaySeconds<=0)){Reason=ICText::Get(TEXT("Native_683aeec3e9c4")).ToString();return false;}if(E&&E->Kind==EICSkillEffectKind::Revive){if(!GetWorld()->GetSubsystem<UICSpawnSubsystem>()->CanReviveAtCurrentPlacement(TargetActor.Get())){Reason=ICText::Get(TEXT("Native_06b639551f1b")).ToString();return false;}}}
    }
    const bool NeedWeapon=RequestedAction==TEXT("Attack")||(RequestedAction==TEXT("Skill")&&Skill.bRequiresEquippedWeapon);
    if(NeedWeapon&&Primary)
    {
        if (GetEquippedWeaponFamily() != EICWeaponFamily::None)
        {
            const auto* Inventory = Runtime.Kind == EICCharacterKind::Player
                ? GetOwner()->FindComponentByClass<UICInventoryComponent>() : nullptr;
            const auto Items = Inventory ? Inventory->GetSnapshot().Equipment : Runtime.Equipment;
            for (const auto& Item : Items)
            {
                const auto* Definition = D->Find<FICItemRow>(Item.ItemID, R);
                const auto* Equipment = Definition ? D->Find<FICEquipmentRow>(Definition->EquipmentID, R) : nullptr;
                if (Equipment && Equipment->Slot == EPlayerEquipSlot::Weapon
                    && (RequestedAction != TEXT("Skill") || Skill.RequiredWeaponFamily == EICWeaponFamily::None
                        || Equipment->WeaponFamily == Skill.RequiredWeaponFamily)) return true;
            }
        }
        Reason = ICText::Get(TEXT("Native_ea2dc7f92393")).ToString();
        Result.bSuppressFailureNotice = true;
        return false;
    }
    return true;
}
bool UICAbilitySystemComponent::BeginRequestedAction(UICGameplayAbility* Ability)
{
    IC_TRACE_FUNCTION();FICCombatResult Validation;if(!ValidateAction(Validation))return false;FICDefinitionResult R;
    if (RequestedAction==TEXT("Skill"))
    {
        const auto* SkillAbility = Cast<UICSkillGameplayAbility>(Ability);
        if (!SkillAbility || (!SkillAbility->SkillID.IsNone() && SkillAbility->SkillID != Skill.ID)) return false;
    }
    auto* D=Definitions();auto* Character=Cast<AICCharacterBase>(GetAvatarActor());if(!Character)return false;
    if(RequestedAction==TEXT("Attack")&&Primary)
    {
        const FICClassRow* Class=nullptr;TArray<FName> Classes;if(D)D->GetDefinitionIDs(EICDefinitionType::Class,Classes);
        for(FName ID:Classes)if(const auto* C=D->Find<FICClassRow>(ID,R))
        {
            if(Runtime.Kind==EICCharacterKind::Player)
             {if(C->WeaponFamily==GetEquippedWeaponFamily())Class=C;}
            else if(const auto* NPC=D->Find<FICNPCRow>(Runtime.CharacterId,R))if(C->ID==NPC->ClassID)Class=C;
        }
        if(!Class||Class->NormalAttackStages.Num()!=3){UE_LOG(LogICData, Warning, TEXT("[Combat.MissingClass] ID=%s"),*Runtime.CharacterId.ToString());return false;}
        const auto Family=GetEquippedWeaponFamily();
        if(PlaySecond()>ComboReadyUntil||ComboWeaponFamily!=Family)ComboIndex=0;
        ComboWeaponFamily=Family;const auto& Stage=Class->NormalAttackStages[ComboIndex];
        Skill.Hits={Stage.Hit};Skill.Montage=Stage.Montage;Skill.CastSection=Stage.MontageSection;Skill.Presentation.Visuals=Stage.Visuals;
        const TCHAR* AttackAudio=Family==EICWeaponFamily::Bow?TEXT("S_IC_Arrow"):Family==EICWeaponFamily::Staff?TEXT("S_IC_Magic"):Family==EICWeaponFamily::Wand?TEXT("S_IC_Healing"):TEXT("S_IC_Slash");
        Skill.Presentation.CastSound=Stage.AttackSound.IsNull()?TSoftObjectPtr<USoundBase>(FSoftObjectPath(FString::Printf(TEXT("/Game/IsekaiClass/Audio/Combat/%s.%s"),AttackAudio,AttackAudio))):Stage.AttackSound;
        Skill.Presentation.ImpactSound=Stage.ImpactSound.IsNull()?TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/IsekaiClass/Audio/Combat/S_IC_Impact.S_IC_Impact"))):Stage.ImpactSound;
        const auto* Profile=Character->GetAnimationProfile();
        const auto* Set=Profile?Profile->FindSet(Family):nullptr;
        if(Set&&Set->AttackCombo.IsValidIndex(ComboIndex)&&Set->AttackCombo[ComboIndex])
        {Skill.Montage=Set->AttackCombo[ComboIndex];Skill.CastSection=NAME_None;}
        AttackCancelStart=Stage.GuardDodgeCancelStartPlaySeconds;
        AttackCancelEnd=Stage.GuardDodgeCancelEndPlaySeconds;
        const double LastSwing = Stage.Hit.StartOffsetPlaySeconds + (Stage.Hit.RepeatCount - 1) * Stage.Hit.RepeatIntervalPlaySeconds;
        Skill.RecoveryPlaySeconds=FMath::Max(.3,LastSwing+Stage.Hit.TraceDurationPlaySeconds+.2);Skill.FirstEffectOffsetPlaySeconds=Stage.Hit.StartOffsetPlaySeconds;
        FVector Facing=TargetActor.IsValid()?TargetActor->GetActorLocation()-Character->GetActorLocation():Character->GetActorForwardVector();
        if(const auto* Player=Cast<AICPlayerCharacter>(Character))
        {
            Facing = Player->GetActorForwardVector();
            if (Family == EICWeaponFamily::Bow)
            {
                const auto* Controller = Cast<AICPlayerController>(Player->GetController());
                if (const auto* Locked = Controller ? Controller->GetLockedCombatTarget() : nullptr)
                    Facing = (Locked->GetActorLocation() - Player->GetActorLocation()).GetSafeNormal2D();
            }
            else
            {
                FVector ViewLocation;
                FRotator ViewRotation;
                ICPlayerAttackView(Player, ViewLocation, ViewRotation);
                Facing = ViewRotation.Vector();
            }
        }
        if(!Facing.IsNearlyZero())Character->SetActorRotation(FRotator(0,Facing.Rotation().Yaw,0));
        Character->GetCharacterMovement()->StopMovementImmediately();
    }
    if(RequestedAction==TEXT("Attack")&&!Primary){FICSkillHitDefinition Hit;Hit.Shape=EICHitShape::Direct;Hit.StartOffsetPlaySeconds=.2;Skill.Hits={Hit};Skill.CastPlaySeconds=.2;Skill.RecoveryPlaySeconds=.6;}
    // A recruited NPC's skill may also be cast by the player on a different skeleton.
    if (RequestedAction==TEXT("Skill")&&!Skill.Montage.IsNull())
    {
        const auto* Montage=Skill.Montage.LoadSynchronous();
        const auto* Mesh=Character->GetMesh()->GetSkeletalMeshAsset();
        if(!Montage||!Mesh||Montage->GetSkeleton()!=Mesh->GetSkeleton())
        {
            Skill.Montage.Reset();
            if(Mesh)for(const auto& Variant:Skill.AlternateMontages)
                if(auto* Loaded=Variant.LoadSynchronous();Loaded&&Loaded->GetSkeleton()==Mesh->GetSkeleton())
                {Skill.Montage=Variant;break;}
        }
    }
    // Authored skill/stage montages take priority; character profiles supply the fallback.
    if (Skill.Montage.IsNull())
        if (auto* Montage = Character->ResolveActionMontage(RequestedAction)) { Skill.Montage = Montage; Skill.CastSection = NAME_None; }
    if(RequestedAction==TEXT("Attack"))if(const auto* Montage=Skill.Montage.LoadSynchronous())
    {
        // Recovery lasts for the chosen animation instead of cutting every attack off at .5s.
        const int32 Section=Montage->GetSectionIndex(Skill.CastSection);
        const double Length=Section!=INDEX_NONE?Montage->GetSectionLength(Section):Montage->GetPlayLength();
        Skill.CastPlaySeconds=0;Skill.RecoveryPlaySeconds=FMath::Max(Length,Skill.FirstEffectOffsetPlaySeconds+.05);
    }
    if(auto* Enemy=Cast<AICEnemyBase>(Character))UICAtlasAchievementLibrary::BeginEncounter(this,Enemy->GetSpawnKey());
    if(RequestedAction==TEXT("Dodge")&&Runtime.Kind==EICCharacterKind::Player)UICAtlasAchievementLibrary::CombatMetric(this,TEXT("manualDodges"));
    RunningAbility=Ability;CurrentID=FGuid::NewGuid();StartedAt=PlaySecond();StartLocation=Character->GetActorLocation();bCommitted=false;bCancelWindow=false;ActiveMontageInstanceID=INDEX_NONE;EmittedHits.Reset();HitReceipts.Reset();OpenTraceHits.Reset();LastTraceStart.Reset();LastTraceEnd.Reset();TraceEndsAt.Reset();
    FICCombatSettingsRow Defaults;const auto* Moves=D?D->Find<FICCombatSettingsRow>(TEXT("CFG_COMBAT_001"),R):nullptr;if(!Moves)Moves=&Defaults;
    if(RequestedAction==TEXT("Dodge")||RequestedAction==TEXT("Dash"))
    {
        const bool bDodge=RequestedAction==TEXT("Dodge");
        const double DistanceScale=bDodge&&Cast<AICPlayerCharacter>(Character)?FMath::Max(.1,Moves->PlayerDodgeDistanceScale):1.;
        MovementCooldownDuration=FMath::Max(0.,Moves->DodgeCooldownPlaySeconds);
        DodgeReadyAt=StartedAt+MovementCooldownDuration;
        MovementDuration=FMath::Max(.01,bDodge?Moves->DodgeTravelPlaySeconds:Moves->DashDurationPlaySeconds);
        MovementDistance=FMath::Max(0.,bDodge?Moves->DodgeDistanceCm*DistanceScale:Moves->DashDistanceCm);
        MovementAlpha=0;
        DodgeMovementCurve.Reset();
        ActionEndsAt=StartedAt+(bDodge?FMath::Max3(MovementDuration,Moves->DodgeDurationPlaySeconds,Moves->DodgeInvulnerabilityPlaySeconds):MovementDuration);
        DodgeInvulnerableUntil=bDodge?StartedAt+FMath::Max(0.,Moves->DodgeInvulnerabilityPlaySeconds):0;
        DodgeDirection=Character->GetLastMovementInputVector().GetSafeNormal2D();
        bool bDirectionalDodge=false;
        if(auto* Player=Cast<AICPlayerCharacter>(Character);Player&&bDodge)
        {
            DodgeDirection=Player->MovementIntent.GetSafeNormal2D();
            if(DodgeDirection.IsNearlyZero())DodgeDirection=-Character->GetActorForwardVector();
            const FVector Local=Character->GetActorRotation().UnrotateVector(DodgeDirection);
            const int32 Index=(FMath::RoundToInt(FMath::Atan2(Local.Y,Local.X)/(PI/4.f))+8)%8;
            const auto* Profile=Character->GetAnimationProfile();
            const auto* Set=Profile?Profile->FindSet(GetEquippedWeaponFamily()):nullptr;
            if(Set&&Set->DirectionalDodges.IsValidIndex(Index)&&Set->DirectionalDodges[Index])
            {Skill.Montage=Set->DirectionalDodges[Index];bDirectionalDodge=true;}
        }
        if(DodgeDirection.IsNearlyZero())DodgeDirection=Character->GetActorForwardVector();
        Character->GetCharacterMovement()->StopMovementImmediately();
        Character->ConsumeMovementInputVector();
        SetLooseGameplayTagCount(ICTags::Dodging,1);
        SetLooseGameplayTagCount(ICTags::Invulnerable,bDodge&&DodgeInvulnerableUntil>StartedAt?1:0);
        if(auto* Montage=Skill.Montage.LoadSynchronous())
        {
            // Keep the capsule on the authored push/landing timing. Sampling raw
            // root translation does not enable engine root motion or bypass sweeps.
            if(bDodge&&!Montage->SlotAnimTracks.IsEmpty()&&Montage->SlotAnimTracks[0].AnimTrack.AnimSegments.Num()==1)
            {
                const auto& Segment=Montage->SlotAnimTracks[0].AnimTrack.AnimSegments[0];
                if(const auto* Sequence=Cast<UAnimSequence>(Segment.GetAnimReference()))
                {
                    const FVector End=Sequence->ExtractRootMotionFromRange(Segment.AnimStartTime,Segment.AnimEndTime,FAnimExtractContext()).GetTranslation().GetSafeNormal2D();
                    const double Distance=FVector::DotProduct(Sequence->ExtractRootMotionFromRange(Segment.AnimStartTime,Segment.AnimEndTime,FAnimExtractContext()).GetTranslation(),End);
                    if(Distance>1.)
                    {
                        // Keep the authored push/recovery timing; apply the
                        // player's adjustable travel scale to distance only.
                        MovementDistance=Distance*DistanceScale;
                        MovementDuration=Montage->GetPlayLength()/(FMath::Max(FMath::Abs(Montage->RateScale),UE_SMALL_NUMBER)*FMath::Max(.01,Moves->DodgeAnimationPlayRate));
                        ActionEndsAt=StartedAt+MovementDuration;
                        constexpr int32 Samples=64;
                        for(int32 Index=0;Index<=Samples;++Index)
                        {
                            const double At=FMath::Lerp(double(Segment.AnimStartTime),double(Segment.AnimEndTime),double(Index)/Samples);
                            const FVector Root=Sequence->ExtractRootMotionFromRange(Segment.AnimStartTime,At,FAnimExtractContext()).GetTranslation();
                            const double Value=FMath::Clamp(FVector::DotProduct(Root,End)/Distance,0.,1.);
                            DodgeMovementCurve.Add(FMath::Max(Value,DodgeMovementCurve.IsEmpty()?0.:DodgeMovementCurve.Last()));
                        }
                        DodgeMovementCurve.Last()=1.;
                        // Keep the evasive movement protected, then expose the
                        // planted recovery rather than cutting immunity mid-leap.
                        for(int32 Index=0;Index<DodgeMovementCurve.Num();++Index)
                            if(DodgeMovementCurve[Index]>=.9)
                            {
                                DodgeInvulnerableUntil=StartedAt+FMath::Min(MovementDuration,FMath::Max(Moves->DodgeInvulnerabilityPlaySeconds,MovementDuration*Index/Samples));
                                break;
                            }
                    }
                }
            }
            if(auto* Anim=Character->GetMesh()->GetAnimInstance())
            {
                // Preserve the full dodge and recovery instead of squeezing the
                // clip into its much shorter invulnerability window.
                if(!bDirectionalDodge)Character->SetActorRotation(DodgeDirection.Rotation());
                const float Duration=FMath::Max(.01f,float(ActionEndsAt-StartedAt));
                Anim->Montage_Play(Montage,Montage->GetPlayLength()/(Duration*FMath::Max(FMath::Abs(Montage->RateScale),UE_SMALL_NUMBER)));
                if(auto* Instance=Anim->GetActiveInstanceForMontage(Montage))
                    ActiveMontageInstanceID=Instance->GetInstanceID();
            }
        }
    }
    else
    {
        const double Rate=RequestedAction==TEXT("Attack")?FMath::Max(.01,Stat(EICStat::AttackSpeed)):1;
        double Release=Skill.CastPlaySeconds;
        if(RequestedAction==TEXT("Skill")&&Skill.bUseDataTableTiming)
        {
            Release=FMath::Max(Release,Skill.FirstEffectOffsetPlaySeconds);
            for(const auto& Hit:Skill.Hits)Release=FMath::Max(Release,Hit.StartOffsetPlaySeconds+FMath::Max(0,Hit.RepeatCount-1)*Hit.RepeatIntervalPlaySeconds);
        }
        ActionEndsAt=StartedAt+FMath::Max(.01,Release+Skill.RecoveryPlaySeconds)/Rate;
        SetLooseGameplayTagCount(RequestedAction==TEXT("Attack")?ICTags::Attacking:ICTags::Casting,1);
        // 애니메이션 시작 때 상대에게 맞을 효과까지 미리 요청합니다.
        UICCombatAssetCache::Prepare(Character->GetWorld(), Skill.Presentation, Skill.Montage.Get());
        // AnimBP 없이 단일 노드로 재생하는 몬스터는 몽타주를 틀지 않는다. 시퀀스는 AICEnemyBase 가 직접 보여 주며,
        // 여기서 몽타주를 틀면 그 시퀀스 재생에 끊겨(Interrupted) 기술이 판정 전에 취소된다.
        if(auto* Montage=Skill.Montage.LoadSynchronous())if(auto* Anim=Character->GetMesh()->GetAnimationMode()==EAnimationMode::AnimationSingleNode?nullptr:Character->GetMesh()->GetAnimInstance())
        {
            const float MontageRate=RequestedAction==TEXT("Attack")?Stat(EICStat::AttackSpeed):Skill.bUseDataTableTiming?Montage->GetPlayLength()/FMath::Max(.01,ActionEndsAt-StartedAt):1.;
            Anim->Montage_Play(Montage,MontageRate);FOnMontageEnded Ended;const FGuid ActionGUID=CurrentID;
            Ended.BindWeakLambda(this,[this,ActionGUID](UAnimMontage*,bool Interrupted)
            {if(CurrentID==ActionGUID&&RunningAbility&&(Interrupted||!Skill.bUseDataTableTiming||PlaySecond()+.01>=ActionEndsAt))RunningAbility->Finish(Interrupted);});
            Anim->Montage_SetEndDelegate(Ended,Montage);if(auto* Instance=Anim->GetActiveInstanceForMontage(Montage))ActiveMontageInstanceID=Instance->GetInstanceID();
            // AM_Guard처럼 별도 시작 구간이 없으면 처음부터 그대로 재생합니다.
            if(!Skill.CastSection.IsNone() && Montage->IsValidSectionName(Skill.CastSection))Anim->Montage_JumpToSection(Skill.CastSection,Montage);
        }
    }
    if(RequestedAction==TEXT("Skill"))
    {
        const auto* Visuals=ICCombatVFX::Resolve(Skill.Presentation);
        auto* Recipient=Visuals&&Visuals->bCastAtTarget&&TargetActor.IsValid()?TargetActor.Get():Character;
        PlayCombatCue(false,Skill.Presentation,Recipient,Recipient->GetActorLocation());
    }
    // Normal attacks already spawn their stage visuals at the hit window.
    // Play only the swing/release audio here, including attacks that miss.
    if(RequestedAction==TEXT("Attack")&&Primary&&UICBGMSubsystem::CanPlayEffects(Character->GetWorld()))
        if(auto* Sound=Skill.Presentation.CastSound.LoadSynchronous())UGameplayStatics::PlaySoundAtLocation(Character,Sound,Character->GetActorLocation());
    UE_LOG(LogICCore, Log, TEXT("[Combat.Start] Entity=%s Action=%s Skill=%s ID=%s"),*Runtime.CharacterId.ToString(),*RequestedAction.ToString(),*RequestedSkill.ToString(),*CurrentID.ToString());
    OnStateChanged.Broadcast();return true;
}
bool UICAbilitySystemComponent::CommitFirstEffect()
{
    IC_TRACE_FUNCTION();if(bCommitted)return true;
    if(RequestedAction==TEXT("Skill")&&Skill.bUseDataTableTiming&&PlaySecond()+UE_SMALL_NUMBER<StartedAt+Skill.FirstEffectOffsetPlaySeconds)return false;
    FICCombatResult Validation;if(!ValidateAction(Validation))return false;
    if(RequestedAction==TEXT("Skill"))
    {if(Skill.MPCost>0&&!ChangeResource(TEXT("MP"),-Skill.MPCost))return false;ApplySkillCooldown(Skill,Skill.CooldownPlaySeconds);}
    if(auto* C=Cast<AICCharacterBase>(GetAvatarActor());C&&TargetActor.IsValid()&&C->IsHostileTo(TargetActor.Get()))
        if(auto* TargetASC=TargetActor->GetICAbilitySystem();TargetASC&&TargetASC->IsAlive())
        {MarkCombat();TargetASC->MarkCombat();}
    bCommitted=true;UE_LOG(LogICCore, Verbose,TEXT("[Combat.Commit] ID=%s MP=%d CD=%.2f"),*CurrentID.ToString(),Skill.MPCost,Skill.CooldownPlaySeconds);return true;
}
FGuid UICAbilitySystemComponent::GetActionID() const { IC_TRACE_FUNCTION();return CurrentID; }
UAnimSequence* UICAbilitySystemComponent::GetR17SkillAnimation(float& OutRate) const
{
    OutRate=1.f;
    // AnimBP가 없는 몬스터(단일 노드 애니메이션)는 몽타주를 직접 못 보여 준다.
    // 스킬에 단일 세그먼트 몽타주가 지정돼 있으면 그 시퀀스를 스킬 길이에 맞춰 재생한다(R17, 세미보스 공통).
    if (!CurrentID.IsValid() || RequestedAction!=TEXT("Skill")) return nullptr;
    const UAnimMontage* Montage=Skill.Montage.LoadSynchronous();
    if (!Montage || Montage->SlotAnimTracks.IsEmpty() || Montage->SlotAnimTracks[0].AnimTrack.AnimSegments.Num()!=1) return nullptr;
    UAnimSequence* Sequence=Cast<UAnimSequence>(Montage->SlotAnimTracks[0].AnimTrack.AnimSegments[0].GetAnimReference());
    if (Sequence) OutRate=Sequence->GetPlayLength()/FMath::Max(.01,ActionEndsAt-StartedAt);
    return Sequence;
}
AICCharacterBase* UICAbilitySystemComponent::GetActionTarget() const
{
    return CurrentID.IsValid() ? TargetActor.Get() : nullptr;
}
void UICAbilitySystemComponent::SetGuarding(bool Guarding)
{ IC_TRACE_FUNCTION();bGuarding=Guarding;SetLooseGameplayTagCount(ICTags::Guarding,Guarding?1:0);if(Guarding)ComboIndex=0;OnStateChanged.Broadcast(); }
void UICAbilitySystemComponent::ClearActionTags()
{ IC_TRACE_FUNCTION();SetLooseGameplayTagCount(ICTags::Attacking,0);SetLooseGameplayTagCount(ICTags::Casting,0);SetLooseGameplayTagCount(ICTags::Dodging,0);SetLooseGameplayTagCount(ICTags::Invulnerable,0); }
void UICAbilitySystemComponent::CancelAction()
{ IC_TRACE_FUNCTION();SkillMovementDuration=0;ClearBufferedInput();if(RunningAbility)RunningAbility->Finish(true);else ClearActionTags(); }
void UICAbilitySystemComponent::EndCurrentAction(bool Cancelled)
{
    IC_TRACE_FUNCTION();if(bEnding||!CurrentID.IsValid())return;TGuardValue<bool> Guard(bEnding,true);
    if(Cancelled){SkillMovementDuration=0;ClearBufferedInput();}
    if(Cancelled&&RequestedAction==TEXT("Skill")&&!bCommitted)
        ApplySkillCooldown(Skill,FMath::Max(GetSkillCooldownRemaining(Skill.ID),Skill.BeforeFirstEffectRetryPlaySeconds));
    if(RequestedAction==TEXT("Attack")){FICDefinitionResult R;const auto* Settings=Definitions()?Definitions()->Find<FICCombatSettingsRow>(TEXT("CFG_COMBAT_001"),R):nullptr;ComboIndex=Cancelled?0:(ComboIndex+1)%3;ComboReadyUntil=PlaySecond()+(Settings?Settings->ComboWindowPlaySeconds:.8);}
    // Successful dodges finish with their authored blend-out; stopping them here
    // would replace that recovery with a sudden .05-second blend.
    if(Cancelled)if(auto* C=Cast<AICCharacterBase>(GetAvatarActor()))if(auto* Anim=C->GetMesh()->GetAnimInstance())if(auto* Montage=Skill.Montage.Get())Anim->Montage_Stop(RequestedAction==TEXT("Dodge")?.12f:.05f,Montage);
    ClearActionTags();OpenTraceHits.Reset();ActiveMontageInstanceID=INDEX_NONE;CurrentID.Invalidate();RunningAbility=nullptr;OnStateChanged.Broadcast();
}
void UICAbilitySystemComponent::AdvanceSkillMovement(double Now)
{
    if(SkillMovementDuration<=0)return;
    auto* Actor=GetAvatarActor();
    if(!Actor||!IsAlive()||HasMatchingGameplayTag(ICTags::Staggered)||HasMatchingGameplayTag(ICTags::Returning))
    {SkillMovementDuration=0;return;}
    const double Progress=FMath::Clamp((Now-SkillMovementStarted)/SkillMovementDuration,0.,1.);
    const double Alpha=Progress*Progress*(3.-2.*Progress);
    FHitResult Hit;
    const FVector Step=SkillMovementDirection*SkillMovementDistance*(Alpha-SkillMovementAlpha);
    auto* Character=Cast<ACharacter>(Actor);
    auto* Movement=Character?Character->GetCharacterMovement():nullptr;
    if(Movement&&Movement->IsMovingOnGround())
    {
        // 지면 돌진은 경사를 따라가게 한다. 수평으로만 밀면 내리막에서 공중에 떴다가 떨어지고,
        // 오르막에서는 경사면에 막혀 멈춘다. 살짝 올린 뒤 밀고, 바닥으로 다시 붙인다.
        const auto* Capsule=Character->GetCapsuleComponent();
        const double HalfHeight=Capsule?Capsule->GetScaledCapsuleHalfHeight():88.;
        const double StepUp=FMath::Max<double>(Movement->MaxStepHeight,Step.Size2D()*.6);
        const double MaxSnapDown=StepUp+Step.Size2D()*1.2+50.;
        FHitResult Lift;
        Actor->AddActorWorldOffset(FVector(0,0,StepUp),true,&Lift);
        const double Lifted=Actor->GetActorLocation().Z;
        Actor->AddActorWorldOffset(Step,true,&Hit);
        const FVector At=Actor->GetActorLocation();
        FHitResult Floor;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(ICSkillMovementFloor),false,Actor);
        FCollisionObjectQueryParams Objects;Objects.AddObjectTypesToQuery(ECC_WorldStatic);Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
        if(GetWorld()->LineTraceSingleByObjectType(Floor,At,At-FVector(0,0,HalfHeight+MaxSnapDown),Objects,Query)
            &&Floor.bBlockingHit&&Floor.ImpactNormal.Z>=Movement->GetWalkableFloorZ())
            Actor->SetActorLocation(FVector(At.X,At.Y,Floor.ImpactPoint.Z+HalfHeight+2.),false);
        else Actor->AddActorWorldOffset(FVector(0,0,-(Lifted-At.Z+StepUp)),true);
        // 오르막 경사에 닿은 건 막힌 것으로 보지 않는다.
        if(Hit.bBlockingHit&&Hit.ImpactNormal.Z>=Movement->GetWalkableFloorZ())Hit.Reset();
    }
    else Actor->AddActorWorldOffset(Step,true,&Hit);
    SkillMovementAlpha=Alpha;
    if(Hit.bBlockingHit||Progress>=1.)SkillMovementDuration=0;
}
void UICAbilitySystemComponent::AdvanceAction(double Now)
{
    IC_TRACE_FUNCTION();
    bool ActiveHitWindow=false;
    for(int32 Index:OpenTraceHits)if(Now<TraceEndsAt.FindRef(Index)){ActiveHitWindow=true;break;}
    // 남아 있는 공격 또는 회피 입력이 지금 실행될 수 있는지 다시 확인합니다.
    // 시간이 지났거나 캐릭터가 경직되면 버리고, 유효하면 기존 행동과 겹치지 않게 넘깁니다.
    if(!BufferedInputAction.IsNone())
    {
        if(Now>BufferedAttackUntil||!IsAlive()||HasMatchingGameplayTag(ICTags::Staggered)||HasMatchingGameplayTag(ICTags::Returning))ClearBufferedInput();
        else if(!CurrentID.IsValid()||(BufferedInputAction==TEXT("Dodge")&&RequestedAction==TEXT("Attack")&&bCancelWindow)
            ||(BufferedInputAction==TEXT("Attack")&&RequestedAction==TEXT("Attack")&&bCancelWindow&&!EmittedHits.IsEmpty()&&!ActiveHitWindow))
        {
            const FName Pending=BufferedInputAction;
            auto* PendingTarget=BufferedInputTarget.Get();
            const bool InvalidTarget=BufferedInputTarget.IsStale()||(PendingTarget&&(!PendingTarget->GetICAbilitySystem()||!PendingTarget->GetICAbilitySystem()->IsAlive()));
            ClearBufferedInput();
            if(!InvalidTarget)
            {
                // Blend into the next strike after release, before returning to idle.
                if(Pending==TEXT("Attack")&&RequestedAction==TEXT("Attack")&&RunningAbility)RunningAbility->Finish(false);
                RequestAction(Pending,NAME_None,PendingTarget);
            }
            return;
        }
    }
    if(!CurrentID.IsValid())return;auto* C=Cast<AICCharacterBase>(GetAvatarActor());if(!C){CancelAction();return;}
    // R17 tracks the player during the early wind-up, then commits its heading
    // shortly before the flame cone lands so moving aside remains meaningful.
    if (RequestedAction==TEXT("Skill") && Skill.ID==TEXT("SKL_MON_R17_BREATH") &&
        Now<StartedAt+FMath::Max(0.,Skill.FirstEffectOffsetPlaySeconds-.35))
        if (const auto* Target=TargetActor.Get())
        {
            const FVector Delta=Target->GetActorLocation()-C->GetActorLocation();
            if (!Delta.IsNearlyZero())
            {
                const FRotator Desired(0,Delta.Rotation().Yaw,0);
                const FRotator Turned=FMath::RInterpConstantTo(C->GetActorRotation(),Desired,FMath::Max(0.,Now-LastTickAt),540.f);
                C->SetActorRotation(Turned);
                if (auto* Controller=C->GetController()) Controller->SetControlRotation(Turned);
            }
        }
    if(RequestedAction==TEXT("Dodge")||RequestedAction==TEXT("Dash"))
    {
        if(RequestedAction==TEXT("Dodge")&&Now>=DodgeInvulnerableUntil)SetLooseGameplayTagCount(ICTags::Invulnerable,0);
        const double Progress=FMath::Clamp((Now-StartedAt)/MovementDuration,0.,1.);
        // Ease into the push and settle before recovery; retain the dash's linear travel.
        double Alpha=RequestedAction==TEXT("Dodge")?Progress*Progress*(3.-2.*Progress):Progress;
        if(RequestedAction==TEXT("Dodge")&&DodgeMovementCurve.Num()>1)
        {
            const double Frame=FMath::Clamp((Now-StartedAt)/(ActionEndsAt-StartedAt),0.,1.)*(DodgeMovementCurve.Num()-1);
            const int32 Before=FMath::FloorToInt(Frame),After=FMath::Min(Before+1,DodgeMovementCurve.Num()-1);
            Alpha=FMath::Lerp(DodgeMovementCurve[Before],DodgeMovementCurve[After],Frame-Before);
        }
        // Apply only this frame's movement: collision and gravity must not be undone
        // by repeatedly steering toward an absolute position captured at input time.
        C->AddActorWorldOffset(DodgeDirection*MovementDistance*(Alpha-MovementAlpha),true);
        MovementAlpha=Alpha;
        if(RequestedAction==TEXT("Dodge")&&Cast<AICPlayerCharacter>(C)&&DodgeMovementCurve.Num()>1
            &&HasMatchingGameplayTag(ICTags::Dodging)&&Alpha>=.995&&Now>=DodgeInvulnerableUntil
            &&Now>=ActionEndsAt-DodgeLocomotionBlendSeconds)
        {
            // The authored push is over. Blend the planted tail into locomotion
            // while its remaining root samples and action/cooldown finish normally.
            SetLooseGameplayTagCount(ICTags::Dodging,0);
            if(auto* Anim=C->GetMesh()->GetAnimInstance())if(auto* Montage=Skill.Montage.Get())
                Anim->Montage_Stop(float(FMath::Max(.025,ActionEndsAt-Now)),Montage);
        }
    }
    else
    {
        if(RequestedAction==TEXT("Attack")&&Primary&&AttackCancelEnd>AttackCancelStart)
        {const double Elapsed=(Now-StartedAt)*FMath::Max(.01,Stat(EICStat::AttackSpeed));bCancelWindow=Elapsed>=AttackCancelStart&&Elapsed<=AttackCancelEnd;}
        if(RequestedAction==TEXT("Skill")&&!bCommitted){FICCombatResult Validation;if(!ValidateAction(Validation)){CancelAction();return;}}
        if(RequestedAction==TEXT("Skill")&&!bCommitted&&Skill.CancelRules.bCancelOnUserMovement&&FVector::DistSquared(StartLocation,C->GetActorLocation())>25){CancelAction();return;}
        if(RequestedAction==TEXT("Skill")&&!bCommitted&&Now>=StartedAt+Skill.FirstEffectOffsetPlaySeconds&&Skill.FirstEffectEvent==EICFirstEffectEvent::EffectCommit)
            if(!CommitFirstEffect()){CancelAction();return;}
        double HitClock = Now - StartedAt;
        if (RequestedAction == TEXT("Attack"))
        {
            HitClock *= FMath::Max(.01, Stat(EICStat::AttackSpeed));
            if (ComboWeaponFamily == EICWeaponFamily::Sword && ActiveMontageInstanceID != INDEX_NONE)
            {
                auto* Anim = C->GetMesh()->GetAnimInstance();
                auto* Montage = Skill.Montage.Get();
                if (Anim && Montage && Anim->Montage_IsPlaying(Montage))
                    HitClock = Anim->Montage_GetPosition(Montage);
            }
        }
        int32 Index = 0;
        for (const auto& Hit : Skill.Hits)
            for (int32 Repeat = 0; Repeat < Hit.RepeatCount; ++Repeat, ++Index)
                if (HitClock >= Hit.StartOffsetPlaySeconds + Repeat * Hit.RepeatIntervalPlaySeconds && !EmittedHits.Contains(Index))
                    EmitHit(Index);
    }
    TArray<int32> Traces=OpenTraceHits.Array();for(int32 Index:Traces){if(Now>=TraceEndsAt.FindRef(Index))OpenTraceHits.Remove(Index);else EmitHit(Index,true);}
    if(Now>=ActionEndsAt&&RunningAbility)
    {
        RunningAbility->Finish(false);
    }
}
bool UICAbilitySystemComponent::NotifyCombatEvent(FGuid ID,FName Event,int32 HitIndex)
{
    IC_TRACE_FUNCTION();if(!CurrentID.IsValid()||ID!=CurrentID)return false;
    if(Event==TEXT("AN_EffectCommit")||Event==TEXT("EffectCommit"))return CommitFirstEffect();
    if(Event==TEXT("AN_IFrameEnd")||Event==TEXT("IFrameEnd")){SetLooseGameplayTagCount(ICTags::Invulnerable,0);return true;}
    if(Event==TEXT("AN_IFrameStart")||Event==TEXT("IFrameStart")){if(RequestedAction!=TEXT("Dodge"))return false;return true;}
    if(Event==TEXT("AN_HitStart")||Event==TEXT("HitStart")||Event==TEXT("AN_ProjectileFire")||Event==TEXT("ProjectileFire"))return EmitHit(HitIndex);
    if(Event==TEXT("MontageInterrupted")){CancelAction();return true;}
    if(Event==TEXT("AN_HitEnd")||Event==TEXT("HitEnd")){OpenTraceHits.Remove(HitIndex);return true;}
    if(Event==TEXT("AN_CancelWindowStart")){bCancelWindow=true;return true;}if(Event==TEXT("AN_CancelWindowEnd")){bCancelWindow=false;return true;}return false;
}
bool UICAbilitySystemComponent::EmitHit(int32 Index,bool ContinueTrace)
{
    IC_TRACE_FUNCTION();if(Index<0||(!ContinueTrace&&EmittedHits.Contains(Index))||!CurrentID.IsValid())return false;
    const FICSkillHitDefinition* Hit=nullptr;int32 Cursor=0;
    for(const auto& H:Skill.Hits){if(Index>=Cursor&&Index<Cursor+H.RepeatCount){Hit=&H;break;}Cursor+=H.RepeatCount;}
    if(!Hit)return false;
    if(RequestedAction==TEXT("Skill")&&Skill.bUseDataTableTiming&&PlaySecond()+UE_SMALL_NUMBER<StartedAt+Hit->StartOffsetPlaySeconds+(Index-Cursor)*Hit->RepeatIntervalPlaySeconds)return false;
    EmittedHits.Add(Index);FICDefinitionResult R;FICSkillEffectRow Normal;const FICSkillEffectRow* Effect=nullptr;
    if(RequestedAction==TEXT("Attack")&&!Primary){Normal.Magnitude.Coefficient=1;Normal.Magnitude.SourceStat=EICStat::PhysicalAttack;Normal.Magnitude.bApplyPersonalCHA=false;Effect=&Normal;}
    else if(RequestedAction==TEXT("Attack"))
    {
        TArray<FName> Classes;Definitions()->GetDefinitionIDs(EICDefinitionType::Class,Classes);
        for(FName ID:Classes)if(const auto* Class=Definitions()->Find<FICClassRow>(ID,R))
        {
            bool Match=false;
            if(Runtime.Kind==EICCharacterKind::Player)Match=Class->WeaponFamily==GetEquippedWeaponFamily();
            else if(const auto* NPC=Definitions()->Find<FICNPCRow>(Runtime.CharacterId,R))Match=NPC->ClassID==ID;
            if(Match&&Class->NormalAttackStages.IsValidIndex(ComboIndex)){const auto& S=Class->NormalAttackStages[ComboIndex];Normal.DamageType=Class->NormalAttackDamageType;Normal.Magnitude.SourceStat=Normal.DamageType==EICDamageType::Magical?EICStat::MagicAttack:EICStat::PhysicalAttack;Normal.Magnitude.Coefficient=S.DamageCoefficient;Normal.Magnitude.FlatAmount=S.FixedDamage;Normal.Magnitude.bApplyPersonalCHA=false;Effect=&Normal;break;}
        }
    }
    else Effect=Definitions()?Definitions()->Find<FICSkillEffectRow>(Hit->EffectID,R):nullptr;
    if(!Effect)return false;
    auto* C=Cast<AICCharacterBase>(GetAvatarActor());if(!C)return false;
    if (!ContinueTrace && RequestedAction==TEXT("Skill"))
    {
        const auto* VFX=ICCombatVFX::Resolve(Skill.Presentation);
        if (VFX)
        {
            if (!VFX->ReleaseSound.IsNull() && UICBGMSubsystem::CanPlayEffects(C->GetWorld()))
                if (auto* Sound=VFX->ReleaseSound.LoadSynchronous())
                    UGameplayStatics::PlaySoundAtLocation(C,Sound,C->GetActorLocation(),.66f);
            if (Hit->Shape!=EICHitShape::Projectile && VFX->Slash.bEnabled && !VFX->Slash.System.IsNull())
                AICAttackEffect::SpawnSlash(C,Hit->RadiusCm,Hit->ConeAngleDegrees,Index,Skill.Presentation);
            if (Hit->Shape!=EICHitShape::Projectile && VFX->Range.bEnabled && !VFX->Range.System.IsNull())
            {
                const auto Origin=C->EquippedWeaponActor?C->EquippedWeaponActor->GetMuzzleLocation():C->GetActorLocation();
                ICCombatVFX::Spawn(C->GetWorld(),FTransform(C->GetActorRotation(),Origin),VFX->Range,.38f);
            }
        }
    }
    if (!ContinueTrace && RequestedAction == TEXT("Attack") && GetWorld()->GetAuthGameMode<AICMonsterTestGameMode>())
    {
        for (TActorIterator<AICEnemyBase> It(GetWorld()); It; ++It)
        {
            const FVector Delta = It->GetActorLocation() - C->GetActorLocation();
            const double Reach = C->EquippedWeaponActor ? C->EquippedWeaponActor->GetMeleeReachCm() : Hit->RadiusCm;
            UE_LOG(LogICCore, Log, TEXT("[MonsterTest.Attack] Shape=%d Target=%s Distance=%.1f DeltaZ=%.1f Reach=%.1f Facing=%.3f Angle=%.1f Hostile=%d Alive=%d"),
                static_cast<int32>(Hit->Shape), *GetNameSafe(*It), Delta.Size(), Delta.Z, Reach,
                FVector::DotProduct(Delta.GetSafeNormal(), C->GetActorForwardVector()), Hit->ConeAngleDegrees,
                C->IsHostileTo(*It), It->GetICAbilitySystem() && It->GetICAbilitySystem()->IsAlive());
        }
    }
    if(Hit->Shape==EICHitShape::Projectile)
    {
        if(!CommitFirstEffect())return false;UClass* Type=Hit->ProjectileClass.IsNull()?AICProjectile::StaticClass():Hit->ProjectileClass.LoadSynchronous();if(!Type||!Type->IsChildOf(AICProjectile::StaticClass()))return false;
        if(GetEquippedWeaponFamily()==EICWeaponFamily::Bow && C->EquippedWeaponActor)C->EquippedWeaponActor->ReleaseBowString();
        FVector Origin=C->EquippedWeaponActor?C->EquippedWeaponActor->GetMuzzleLocation():C->GetMesh()->DoesSocketExist(TEXT("muzzle"))?C->GetMesh()->GetSocketLocation(TEXT("muzzle")):C->GetActorLocation()+C->GetActorForwardVector()*50;
        FVector Direction=C->GetActorForwardVector();
        if(auto* Player=Cast<AICPlayerCharacter>(C))
        {
            const double Range=Hit->ProjectileMaxDistanceCm>0?Hit->ProjectileMaxDistanceCm:Hit->ProjectileSpeedCmPerSecond*Hit->ProjectileLifetimePlaySeconds;
            if (RequestedAction == TEXT("Attack") && GetEquippedWeaponFamily() == EICWeaponFamily::Bow)
            {
                Direction = Player->GetActorForwardVector().GetSafeNormal2D();
                const auto* Bow = Player->EquippedWeaponActor.Get();
                if (!Bow || !Bow->TryGetArrowRest(Origin))
                {
                    const auto* Mesh = Player->GetMesh();
                    Origin = Mesh->DoesSocketExist(TEXT("weapon_l")) ? Mesh->GetSocketLocation(TEXT("weapon_l"))
                        : Player->GetActorLocation() + FVector::UpVector * 30.;
                    Origin += Direction * 8.;
                }
                // The last combo recoils sideways. Use the character heading for free fire,
                // and sample the live lock at release after resolving the arrow origin.
                const auto* Controller = Cast<AICPlayerController>(Player->GetController());
                if (const auto* Locked = Controller ? Controller->GetLockedCombatTarget() : nullptr)
                    Direction = (Locked->GetActorLocation() - Origin).GetSafeNormal(UE_SMALL_NUMBER, Direction);
            }
            else
            {
                ICPlayerScreenCentreShot(Player,Range,Origin,Direction);
            }
        }
        else if(TargetActor.IsValid()&&TargetActor->GetICAbilitySystem()&&TargetActor->GetICAbilitySystem()->IsAlive())
        {
            const FVector Aim=TargetActor->GetActorLocation()-Origin;
            if(FVector::DotProduct(Aim.GetSafeNormal2D(),Direction)>0)Direction=FVector(Direction.X,Direction.Y,Aim.Z/FMath::Max(1.,Aim.Size2D())).GetSafeNormal();
        }
        FHitResult Wall;FCollisionQueryParams Q;Q.AddIgnoredActor(C);if(C->EquippedWeaponActor)Q.AddIgnoredActor(C->EquippedWeaponActor);if(GetWorld()->LineTraceSingleByChannel(Wall,C->GetActorLocation(),Origin,ECC_Visibility,Q))return true;
        auto* P=GetWorld()->SpawnActorDeferred<AICProjectile>(Type,FTransform(Direction.Rotation(),Origin),C,C,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if(!P)return false;P->InitializeShot(this,*Effect,*Hit,CaptureAttack(Effect->Magnitude,Effect->DamageType,RequestedAction!=TEXT("Attack")),Direction,Skill.Presentation);
        if (RequestedAction == TEXT("Attack") && GetEquippedWeaponFamily() == EICWeaponFamily::Bow && Cast<AICPlayerCharacter>(C))
        {
            // Render the same swept sphere that decides arrow hits.
            if (USphereComponent* HitSphere = Cast<USphereComponent>(P->GetRootComponent()))
            {
                HitSphere->ShapeColor = AICAttackEffect::FamilyColor(EICWeaponFamily::Bow).ToFColor(true);
                HitSphere->SetLineThickness(1.5f);
                HitSphere->bDrawOnlyIfSelected = false;
                HitSphere->SetHiddenInGame(false);
            }
        }
        P->FinishSpawning(FTransform(Direction.Rotation(),Origin));return true;
    }
    if(!ContinueTrace&&RequestedAction==TEXT("Attack")&&Primary&&Hit->Shape==EICHitShape::Cone)
    {
        const double Reach=GetEquippedWeaponFamily()==EICWeaponFamily::Sword&&C->EquippedWeaponActor?FMath::Max(50.f,C->EquippedWeaponActor->GetMeleeReachCm()):Hit->RadiusCm;
        AICAttackEffect::SpawnSlash(C,Reach,Hit->ConeAngleDegrees,ComboIndex,Skill.Presentation);
        // A cone is active for the authored hit window, just like a blade trace.
        // Sampling only the release frame lost hits during the finisher swing.
        if(GetEquippedWeaponFamily()==EICWeaponFamily::Sword&&Hit->TraceDurationPlaySeconds>0)
        {
            OpenTraceHits.Add(Index);
            TraceEndsAt.Add(Index,PlaySecond()+Hit->TraceDurationPlaySeconds/FMath::Max(.01,Stat(EICStat::AttackSpeed)));
        }
    }
    TArray<AICCharacterBase*> Targets;
    const bool bGroupSupport = RequestedAction == TEXT("Skill") && Skill.IsPartySupport() &&
        (Runtime.Kind == EICCharacterKind::Player || (Runtime.Mode == EICCharacterMode::Companion && Runtime.PartySlot >= 0)) &&
        Effect->Kind != EICSkillEffectKind::Damage && Effect->Kind != EICSkillEffectKind::Movement &&
        Skill.TargetRules.Target==EICCombatTarget::LivingParty;
    const int32 MaximumTargets = Hit->MaximumTargets;
    if (bGroupSupport)
    {
        const bool bRevive = Effect->Kind == EICSkillEffectKind::Revive;
        if (bRevive)
        {
            const auto* State = GetWorld()->GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
            auto* Spawn = GetWorld()->GetSubsystem<UICSpawnSubsystem>();
            if (State && Spawn)
                for (const auto& Pair : State->ExportState().Characters)
                    if (Pair.Value.Mode == EICCharacterMode::Companion && Pair.Value.PartySlot >= 0 && Pair.Value.IsDowned())
                    {
                        FString Reason;
                        if (auto* Member = Spawn->ReserveReviveTarget(Pair.Key, this, Reason)) Targets.AddUnique(Member);
                    }
        }
        else
            for (TActorIterator<AICCharacterBase> It(GetWorld()); It; ++It)
                if (auto* Member = It->GetICAbilitySystem(); Member && Member->IsAlive() && !C->IsHostileTo(*It) &&
                    (Hit->RadiusCm<=0||FVector::DistSquared(C->GetActorLocation(),It->GetActorLocation())<=FMath::Square(Hit->RadiusCm)) &&
                    (Member->Runtime.Kind == EICCharacterKind::Player ||
                        (Member->Runtime.Mode == EICCharacterMode::Companion && Member->Runtime.PartySlot >= 0)))
                    Targets.Add(*It);
        Targets.Sort([&](const AICCharacterBase& A,const AICCharacterBase& B){return FVector::DistSquared(C->GetActorLocation(),A.GetActorLocation())<FVector::DistSquared(C->GetActorLocation(),B.GetActorLocation());});
    }
    else if(Hit->Shape==EICHitShape::Direct){if(TargetActor.IsValid())Targets.Add(TargetActor.Get());else if(Skill.TargetRules.Target==EICCombatTarget::Self)Targets.Add(C);}
    else if(Hit->Shape==EICHitShape::WeaponTrace)
    {
        USceneComponent* Start=nullptr;USceneComponent* End=nullptr;TArray<USceneComponent*> Components;C->GetComponents<USceneComponent>(Components);
        for(auto* Component:Components){if(Component->DoesSocketExist(Hit->TraceStartSocket))Start=Component;if(Component->DoesSocketExist(Hit->TraceEndSocket))End=Component;}
        FVector A,B;
        if(C->EquippedWeaponActor)C->EquippedWeaponActor->GetBladeTrace(A,B);
        else if(Start&&End){A=Start->GetSocketLocation(Hit->TraceStartSocket);B=End->GetSocketLocation(Hit->TraceEndSocket);}
        else {UE_LOG(LogICCore,Warning,TEXT("[Combat.WeaponSocketsMissing] %s"),*C->GetName());return false;}
        FCollisionQueryParams Q;Q.AddIgnoredActor(C);if(C->EquippedWeaponActor)Q.AddIgnoredActor(C->EquippedWeaponActor);FCollisionObjectQueryParams Objects;Objects.AddObjectTypesToQuery(ECC_Pawn);Objects.AddObjectTypesToQuery(ECC_WorldStatic);Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
        auto Sweep=[&](FVector From,FVector To){TArray<FHitResult> Results;GetWorld()->SweepMultiByObjectType(Results,From,To,FQuat::Identity,Objects,FCollisionShape::MakeSphere(FMath::Max(1.,Hit->TraceRadiusCm)),Q);Results.Sort([](const FHitResult& X,const FHitResult& Y){return X.Time<Y.Time;});for(const auto& H:Results){auto* Target=Cast<AICCharacterBase>(H.GetActor());if(Target&&C->IsHostileTo(Target))Targets.AddUnique(Target);else if(!Target&&H.bBlockingHit&&Hit->bStopAtWorldCollision)break;}};
        Sweep(A,B);if(LastTraceStart.Contains(Index)){Sweep(LastTraceStart[Index],A);Sweep(LastTraceEnd[Index],B);}LastTraceStart.Add(Index,A);LastTraceEnd.Add(Index,B);
        if(!ContinueTrace){OpenTraceHits.Add(Index);TraceEndsAt.Add(Index,PlaySecond()+Hit->TraceDurationPlaySeconds);}
    }
    else for(TActorIterator<AICCharacterBase> It(GetWorld());It;++It)
    {
        AICCharacterBase* T=*It;auto* ASC=T->GetICAbilitySystem();if(!ASC)continue;
        // 자기 대상 스킬(돌진 등)에 들어 있는 피해 판정은 아군이 아니라 적을 맞힌다.
        FICDefinitionResult HitLookup;const auto* HitEffect=Definitions()?Definitions()->Find<FICSkillEffectRow>(Hit->EffectID,HitLookup):nullptr;
        const bool bDamageHit=HitEffect&&HitEffect->Kind==EICSkillEffectKind::Damage;
        const bool FriendlyArea=RequestedAction==TEXT("Skill")&&!bDamageHit&&(Skill.TargetRules.Target==EICCombatTarget::LivingParty||Skill.TargetRules.Target==EICCombatTarget::PartyMember||Skill.TargetRules.Target==EICCombatTarget::Self);
        if(FriendlyArea)
        {if(C->IsHostileTo(T)||!ASC->IsAlive()||(T==C&&!Skill.TargetRules.bAllowCaster&&Skill.TargetRules.Target!=EICCombatTarget::Self)
            ||(ASC->Runtime.Kind!=EICCharacterKind::Player&&ASC->Runtime.PartySlot<0))continue;}
        else if(T==C||!C->IsHostileTo(T))continue;
        const FVector Center=Hit->Shape==EICHitShape::GroundArea&&TargetActor.IsValid()?TargetActor->GetActorLocation():C->GetActorLocation();
        const FVector Delta=T->GetActorLocation()-Center;
        const double Radius=RequestedAction==TEXT("Attack")&&GetEquippedWeaponFamily()==EICWeaponFamily::Sword&&C->EquippedWeaponActor
            ?FMath::Max(50.f,C->EquippedWeaponActor->GetMeleeReachCm()):Hit->RadiusCm>0?Hit->RadiusCm:150;
        bool Inside=Delta.SizeSquared()<=FMath::Square(Radius);
        if(Hit->Shape==EICHitShape::Cone)Inside&=FVector::DotProduct(Delta.GetSafeNormal(),C->GetActorForwardVector())>=FMath::Cos(FMath::DegreesToRadians(Hit->ConeAngleDegrees*.5));
        if(Hit->Shape==EICHitShape::Box){const FVector Local=C->GetActorTransform().InverseTransformPosition(T->GetActorLocation());Inside=FMath::Abs(Local.X-Hit->BoxCenterForwardCm)<=Hit->BoxHalfExtentCm.X&&FMath::Abs(Local.Y)<=Hit->BoxHalfExtentCm.Y&&FMath::Abs(Local.Z)<=Hit->BoxHalfExtentCm.Z;}
        if(Inside)Targets.Add(T);
    }
    int32 Applied=0;const FString Prefix=FString::Printf(TEXT("%d:"),Index);int32 Previous=0;for(const auto& Receipt:HitReceipts)if(Receipt.StartsWith(Prefix))++Previous;
    for(auto* Target:Targets)
    {
        if(!Target||!Target->GetICAbilitySystem()||Previous+Applied>=MaximumTargets)continue;
        // A bite is validated again when it lands: leaving its reach must evade it.
        if(RequestedAction==TEXT("Attack"))if(const auto* Enemy=Cast<AICEnemyBase>(C))
            if(!C->IsHostileTo(Target)||FVector::DistSquared(C->GetActorLocation(),Target->GetActorLocation())>FMath::Square(Enemy->GetAttackRangeCm()))continue;
        const FString Receipt=FString::Printf(TEXT("%d:%u"),Index,Target->GetUniqueID());if(HitReceipts.Contains(Receipt))continue;
        FHitResult Wall;FCollisionQueryParams Q;Q.AddIgnoredActor(C);Q.AddIgnoredActor(Target);
        if(!bGroupSupport&&Hit->bStopAtWorldCollision&&GetWorld()->LineTraceSingleByChannel(Wall,C->GetActorLocation(),Target->GetActorLocation(),ECC_Visibility,Q))continue;
        if(!CommitFirstEffect())return false;HitReceipts.Add(Receipt);
        const bool bEffectApplied = ExecuteEffect(*Effect,Target->GetICAbilitySystem());
        if (GetWorld()->GetAuthGameMode<AICMonsterTestGameMode>())
            UE_LOG(LogICCore, Log, TEXT("[MonsterTest.Effect] Attacker=%s Target=%s Applied=%d"), *GetNameSafe(C), *GetNameSafe(Target), bEffectApplied);
        if (bEffectApplied)
        {
            FICCombatPresentation Presentation = Skill.Presentation;
            if(!Effect->Presentation.Visuals.IsNull())Presentation.Visuals=Effect->Presentation.Visuals;
            if (!Effect->Presentation.ImpactVFX.IsNull()) Presentation.ImpactVFX = Effect->Presentation.ImpactVFX;
            if (!Effect->Presentation.ImpactSound.IsNull()) Presentation.ImpactSound = Effect->Presentation.ImpactSound;
            PlayCombatCue(true,Presentation,Target,Target->GetActorLocation());
        }
        if(++Applied>=MaximumTargets)break;
    }
    return Applied>0;
}

bool UICAbilitySystemComponent::NotifyFromMontage(int32 InstanceID,FName Event,int32 HitIndex)
{
    IC_TRACE_FUNCTION();
    if (InstanceID==INDEX_NONE || InstanceID!=ActiveMontageInstanceID || !RunningAbility) return false;
    FGameplayTag Tag;
    if (Event==TEXT("AN_EffectCommit")) Tag=ICTags::EffectCommitEvent;
    else if (Event==TEXT("AN_HitStart")) Tag=ICTags::HitStartEvent;
    else if (Event==TEXT("AN_HitEnd")) Tag=ICTags::HitEndEvent;
    else if (Event==TEXT("AN_ProjectileFire")) Tag=ICTags::ProjectileFireEvent;
    else if (Event==TEXT("AN_CancelWindowStart")) Tag=ICTags::CancelWindowStartEvent;
    else if (Event==TEXT("AN_CancelWindowEnd")) Tag=ICTags::CancelWindowEndEvent;
    else if (Event==TEXT("AN_IFrameStart")) Tag=ICTags::IFrameStartEvent;
    else if (Event==TEXT("AN_IFrameEnd")) Tag=ICTags::IFrameEndEvent;
    if (!Tag.IsValid()) return false;
    FGameplayEventData Payload;Payload.EventTag=Tag;Payload.Instigator=GetAvatarActor();Payload.EventMagnitude=HitIndex;
    UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(GetAvatarActor(),Tag,Payload);
    return true;
}

FICCombatResult UICAbilitySystemComponent::RequestSkillByID(FName SkillID,FName TargetID)
{
    IC_TRACE_FUNCTION();FICCombatResult Result;auto* Spawn=GetWorld()?GetWorld()->GetSubsystem<UICSpawnSubsystem>():nullptr;if(!Spawn){Result.Reason=ICText::Get(TEXT("Native_391090f00937")).ToString();return Result;}
    auto* Target=Spawn->FindCharacter(TargetID);
    if(!Target)for(TActorIterator<AICCharacterBase> It(GetWorld());It;++It)if(It->GetCharacterID()==TargetID){Target=*It;break;}
    FICDefinitionResult R;const auto* Row=Definitions()?Definitions()->Find<FICSkillRow>(SkillID,R):nullptr;if(!Row){Result.Reason=R.Reason;return Result;}
    if(!Target&&Row->TargetRules.TargetState==EICCombatTargetState::Downed)Target=Spawn->ReserveReviveTarget(TargetID,this,Result.Reason);
    if(!Target){if(Result.Reason.IsEmpty())Result.Reason=ICText::Get(TEXT("Native_4dd30328fa39")).ToString();return Result;}
    return RequestAction(TEXT("Skill"),SkillID,Target);
}

void UICAbilitySystemComponent::NotifyEquipmentChanged()
{ IC_TRACE_FUNCTION();if(CurrentID.IsValid()&&(RequestedAction==TEXT("Attack")||Skill.CancelRules.bCancelOnSuccessfulEquipmentChange))CancelAction(); }

