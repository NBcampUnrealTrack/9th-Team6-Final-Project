// 키보드·마우스·패드 입력을 게임 동작으로 연결합니다.
// 현재 장면에서 입력을 받을 수 있는지 확인한 뒤 이동, 상호작용, 행동 등의 담당 코드에 넘깁니다.

#include "Core/Controller/ICPlayerController.h"
#include "Codex/ICPetFence.h"
#include "Life/Production/ICPlayerLifeComponent.h"
#include "UI/Framework/ICText.h"
#include "UI/Framework/ICInputPresentation.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Combat/GAS/ICGameplayTags.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Text/ICLocalization.h"
#include "Debug/ICLog.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Interaction/ICInteractionActor.h"
#include "Life/Production/ICGatheringSubsystem.h"
#include "Life/World/ICLifeActor.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "NPC/Character/ICNPCBase.h"
#include "UI/Dialogue/ICNPCDialogueWidget.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Inventory/Actors/ICDroppedItem.h"
#include "Save/ICSaveSubsystem.h"
#include "UI/Gameplay/ICGameplayWidget.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/TextRenderComponent.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "AI/ICAIController.h"
#include "Life/World/ICRanchAnimal.h"
#include "Life/Crafting/ICCraftingStation.h"
#include "Components/StaticMeshComponent.h"
#include "Components/MeshComponent.h"
#include "Materials/MaterialInterface.h"

void AICPlayerController::SetupInputComponent()
{
    IC_TRACE_FUNCTION();
    Super::SetupInputComponent();
    auto* Input=Cast<UEnhancedInputComponent>(InputComponent);
    if (!Input) { UE_LOG(LogICInput,Error,TEXT("[Input.Setup.Failed] Controller=%s: EnhancedInputComponent가 필요합니다."),*GetNameSafe(this));return; }
    if(!CameraZoomAction)
    {
        CameraZoomAction=NewObject<UInputAction>(this);
        CameraZoomAction->ValueType=EInputActionValueType::Axis1D;
        CameraMappingContext=NewObject<UInputMappingContext>(this);
        CameraMappingContext->MapKey(CameraZoomAction,EKeys::MouseWheelAxis);
    }
    Input->BindAction(CameraZoomAction,ETriggerEvent::Triggered,this,&ThisClass::ZoomCamera);
    if(IsLocalController()&&!IsMainMenuLevel())
        if(auto* Local=GetLocalPlayer())
            if(auto* Subsystem=Local->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
                Subsystem->AddMappingContext(CameraMappingContext,MappingPriority);
    if (MoveAction && MoveAction->ValueType==EInputActionValueType::Axis2D) Input->BindAction(MoveAction,ETriggerEvent::Triggered,this,&ThisClass::Move);
    else if(MoveAction)UE_LOG(LogICInput,Error,TEXT("[Input.Setup.Failed] MoveAction=%s: Axis2D가 필요합니다."),*GetPathNameSafe(MoveAction));
    if (LookAction && LookAction->ValueType==EInputActionValueType::Axis2D) Input->BindAction(LookAction,ETriggerEvent::Triggered,this,&ThisClass::Look);
    else if(LookAction)UE_LOG(LogICInput,Error,TEXT("[Input.Setup.Failed] LookAction=%s: Axis2D가 필요합니다."),*GetPathNameSafe(LookAction));
    if(!MoveAction||!LookAction)UE_LOG(LogICInput,Warning,TEXT("[Input.Setup.Incomplete] Move=%s Look=%s: 이동/카메라 Input Action을 확인하세요."),*GetPathNameSafe(MoveAction),*GetPathNameSafe(LookAction));
    if(MoveAction)
    {
        Input->BindAction(MoveAction,ETriggerEvent::Completed,this,&ThisClass::StopMove);
        Input->BindAction(MoveAction,ETriggerEvent::Canceled,this,&ThisClass::StopMove);
    }
    TSet<const UInputAction*> BoundActions;
    for (const FICInputCommandBinding& Binding:CommandActions)
    {
        if (!Binding.Action) continue;
        if (Binding.Action==MoveAction || Binding.Action==LookAction || BoundActions.Contains(Binding.Action))
        { UE_LOG(LogICInput,Error,TEXT("[Input.Setup.Failed] Action=%s Command=%d: Input Action 중복 연결"),*Binding.Action->GetPathName(),static_cast<int32>(Binding.Command));continue; }
        BoundActions.Add(Binding.Action);
        Input->BindAction(Binding.Action,ETriggerEvent::Started,this,&ThisClass::HandleInputCommand,Binding.Command,Binding.Slot);
        Input->BindAction(Binding.Action,ETriggerEvent::Completed,this,&ThisClass::ReleaseInputCommand,Binding.Command,Binding.Slot);
        Input->BindAction(Binding.Action,ETriggerEvent::Canceled,this,&ThisClass::CancelInputCommand,Binding.Command,Binding.Slot);
    }
}

bool AICPlayerController::CanHandleGameplayInput() const
{
    return Menu.IsEmpty() && CanMoveAndLook();
}

bool AICPlayerController::CanMoveAndLook() const
{
    const auto* PlayerCharacter = Cast<AICPlayerCharacter>(GetPawn());
    return IsLocalController() && bCreated && !bDead && Menu.IsEmpty() &&
        !IsPaused() && GetPawn() && (!PlayerCharacter || !PlayerCharacter->LifeActions || !PlayerCharacter->LifeActions->IsSleeping());
}

void AICPlayerController::FlushPressedKeys()
{
    IC_TRACE_FUNCTION();
    ResetHeldInput();
    HouseCameraPan = FVector2D::ZeroVector;
    PhotoHeldKeys.Reset();
    Super::FlushPressedKeys();
}

void AICPlayerController::Move(const FInputActionValue& Value)
{
    IC_TRACE_FUNCTION();
    if (IsAimingHouseBuild())
    {
        MoveDuringHouseBuild(Value.Get<FVector2D>());
        return;
    }
    if (!CanMoveAndLook()) return;
    if (auto* TargetCharacter=Cast<AICPlayerCharacter>(GetPawn()))
    {
        const FVector2D Axis=Value.Get<FVector2D>().GetClampedToMaxSize(1.f);
        if (TargetCharacter->LifeActions && TargetCharacter->LifeActions->IsSeated())
        {
            if (Axis.SizeSquared() > .04f) TargetCharacter->LifeActions->RequestStandFromSeat();
            return;
        }
        if(HasTargetSelection()&&bLastInputGamepad)
        {
            if(Axis.Size()<.4f){bTargetStickLatched=false;return;}
            if(!bTargetStickLatched&&Axis.Size()>.6f)
            {
                bTargetStickLatched=true;TArray<FName> Targets{UICWorldStateSubsystem::PlayerId()};
                const auto State=GetWorldState()->ExportState();
                for(int32 Slot=0;Slot<3;++Slot)for(const auto& Pair:State.Characters)if(Pair.Value.Mode==EICCharacterMode::Companion&&Pair.Value.PartySlot==Slot)Targets.Add(Pair.Key);
                int32 Index=Targets.IndexOfByKey(PendingTargetID);const int32 Direction=(FMath::Abs(Axis.X)>FMath::Abs(Axis.Y)?Axis.X:Axis.Y)>0?1:-1;
                for(int32 Attempt=0;Attempt<Targets.Num();++Attempt){Index=(Index+Direction+Targets.Num())%Targets.Num();if(SelectTarget(Targets[Index]))break;}
            }
            return;
        }
        if(!Axis.IsNearlyZero())GetGameInstance()->GetSubsystem<UICGatheringSubsystem>()->CancelGather();
        const FRotator InputYaw(0,GetControlRotation().Yaw,0);
        TargetCharacter->MovementIntent=(InputYaw.Vector()*Axis.Y+FRotationMatrix(InputYaw).GetUnitAxis(EAxis::Y)*Axis.X).GetClampedToMaxSize(1.f);
        if(Axis.IsNearlyZero())return;
        auto* MoveASC=TargetCharacter->GetICAbilitySystem();
        if(!MoveASC||!MoveASC->HandleMovementInput())return;
        const FRotator Yaw(0,GetControlRotation().Yaw,0);
        TargetCharacter->AddMovementInput(Yaw.Vector(),Axis.Y);
        TargetCharacter->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y),Axis.X);
    }
}

void AICPlayerController::StopMove(const FInputActionValue& Value)
{
    if (IsAimingHouseBuild()) MoveDuringHouseBuild(FVector2D::ZeroVector);
    bTargetStickLatched=false;
    if(auto* MoveCharacter=Cast<AICPlayerCharacter>(GetPawn()))MoveCharacter->MovementIntent=FVector::ZeroVector;
}

void AICPlayerController::Look(const FInputActionValue& Value)
{
    IC_TRACE_FUNCTION();
    if (!CanHandleGameplayInput()) return;
    FVector2D Axis = Value.Get<FVector2D>();
    if (bLastInputGamepad) Axis *= GetWorld()->GetDeltaSeconds() * 90.f;
    else Axis *= .85;
    ApplyLookInput(Axis);
}

void AICPlayerController::ApplyLookInput(const FVector2D& Axis)
{
    if (const auto* TargetCharacter=Cast<AICPlayerCharacter>(GetPawn()))
    {
        if(!Axis.IsNearlyZero())bCameraLockOn=false;
        FRotator Rotation=GetControlRotation();
        const auto* Preferences=UICGameUserSettings::Get();
        Rotation.Yaw+=Axis.X*TargetCharacter->CameraSensitivity*(Preferences->bInvertCameraX?-1.f:1.f);
        Rotation.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch)+Axis.Y*TargetCharacter->CameraSensitivity*(Preferences->bInvertCameraY?-1.f:1.f),-65.f,65.f);
        SetControlRotation(Rotation);
    }
}


void AICPlayerController::ZoomCamera(const FInputActionValue& Value)
{
    if(!CanHandleGameplayInput())return;
    if(auto* CameraCharacter=Cast<AICPlayerCharacter>(GetPawn()))
        CameraCharacter->AdjustCameraDistance(Value.Get<float>());
}

void AICPlayerController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    UpdateHungerBubble();
    if (bPhotoMode)
    {
        UpdatePhotoCamera();
        return;
    }
    if (!IsLocalController() || IsMainMenuLevel()) return;
    TryInitializeGameplay();
    UpdateNPCDialogue(DeltaSeconds);
    SyncSaveSafety();
    if (!CanMoveAndLook()) ResetHeldInput();
    if (bDirty) { bDirty=false; UpdateScreens(); }
    if (IsAimingHouseBuild()) UpdateHouseCamera(DeltaSeconds);
    const bool bCanInteract = CanHandleGameplayInput();
    const double Now = GetWorld()->GetTimeSeconds();
    if (bCanInteract != bInteractionPromptsEnabled || (bCanInteract && Now >= NextInteractionPromptUpdate))
    {
        // Refresh the on-screen preview at 10 Hz. Actual input rechecks range and line of sight.
        bInteractionPromptsEnabled = bCanInteract;
        NextInteractionPromptUpdate = Now + 0.1;
        RefreshInteractionPrompts(bCanInteract);
    }
    auto* C=Cast<AICPlayerCharacter>(GetPawn());
    auto* ASC=C?C->GetICAbilitySystem():nullptr;
    if (!ASC) return;
    const bool CombatNow=ASC->HasRecentCombat();
    if(CombatNow&&!bInCombat&&!CombatTarget.IsValid()&&UICGameUserSettings::Get()->bAutoSelectTarget)SelectCombatTarget(false);
    if(CombatNow)C->bSprintHeld=false;
    if(bInCombat!=CombatNow){SetCombatState(CombatNow);bDirty=true;}
    FICDefinitionResult Result;
    FICCombatSettingsRow Defaults;
    const auto* Settings=ASC->Definitions()?ASC->Definitions()->Find<FICCombatSettingsRow>(TEXT("CFG_COMBAT_001"),Result):nullptr;
    if (!Settings) Settings=&Defaults;
    if (CombatTarget.IsValid())
    {
        auto* Selected=CombatTarget.Get();
        auto* SelectedASC=Selected->GetICAbilitySystem();
        if (!SelectedASC || !SelectedASC->IsAlive() || FVector::DistSquared(C->GetActorLocation(),Selected->GetActorLocation())>FMath::Square(FMath::Max(Settings->LockOnMaintainDistanceCm,ASC->GetNormalAttackRangeCm()+200.)))
        { CombatTarget.Reset(); TargetOccludedAt=-1; }
        else
        {
            FHitResult Hit;
            FCollisionQueryParams Query;
            Query.AddIgnoredActor(C);
            Query.AddIgnoredActor(Selected);
            if (GetWorld()->LineTraceSingleByChannel(Hit,C->GetActorLocation(),Selected->GetActorLocation(),ECC_Visibility,Query))
            {
                if (TargetOccludedAt<0) TargetOccludedAt=ASC->PlaySecond();
                if (ASC->PlaySecond()-TargetOccludedAt>=Settings->LockOnOcclusionPlaySeconds) { CombatTarget.Reset(); TargetOccludedAt=-1; }
            }
            else TargetOccludedAt=-1;
        }
    }
    const bool CombatFacing=CombatNow&&UICGameUserSettings::Get()->bCombatFacing;
    C->GetCharacterMovement()->bOrientRotationToMovement=!CombatFacing&&!ASC->HasMatchingGameplayTag(ICTags::Dodging);
    if(CombatFacing&&CanHandleGameplayInput()&&ASC->CanAcceptMovementInput()&&!C->IsSwitchingWeapon())
    {
        const auto Family=ASC->GetEquippedWeaponFamily();
        const bool Ranged=Family==EICWeaponFamily::Bow||Family==EICWeaponFamily::Staff||Family==EICWeaponFamily::Wand;
        const FVector Facing=CombatTarget.IsValid()&&!Ranged?CombatTarget->GetActorLocation()-C->GetActorLocation():GetControlRotation().Vector();
        if(!Facing.IsNearlyZero())C->SetActorRotation(FMath::RInterpTo(C->GetActorRotation(),FRotator(0,Facing.Rotation().Yaw,0),DeltaSeconds,12.f));
    }
    if(!CombatTarget.IsValid()){bCameraLockOn=false;bExplicitCombatTarget=false;}
    if(CanMoveAndLook())
    {
        C->UpdateCameraDistance(DeltaSeconds);
        if(CanHandleGameplayInput()&&bCameraLockOn&&CombatTarget.IsValid())
        {
            const FVector Direction=CombatTarget->GetActorLocation()-C->Camera->GetComponentLocation();
            if(!Direction.IsNearlyZero())
            {
                FRotator Aim=Direction.Rotation();
                Aim.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Aim.Pitch),-65.f,65.f);
                Aim.Roll=0;
                // 현재 카메라 방향을 한 번에 바꾸지 않고 대상 방향까지 프레임마다 조금씩 돌립니다.
                // 프레임 사이의 시간 차이를 사용하는 보간으로 시점 이동이 갑자기 튀는 느낌을 줄입니다.
                SetControlRotation(FMath::RInterpTo(GetControlRotation(),Aim,DeltaSeconds,5.f));
            }
        }
    }
    const float ExhaustionSlow = ASC->HasMatchingGameplayTag(ICTags::Exhausted) ? ExhaustedMoveSpeedMultiplier : 1.f;
    C->GetCharacterMovement()->MaxWalkSpeed = ASC->Stat(EICStat::MoveSpeed) * ExhaustionSlow *
        (C->IsSprinting() ? C->SprintSpeedMultiplier : 1.f);
    if(!CanMoveAndLook()||!ASC->CanAcceptMovementInput())
    {
        C->ConsumeMovementInputVector();
        C->GetCharacterMovement()->MaxWalkSpeed=0;
        // Preserve vertical velocity so an airborne hit does not suspend gravity.
        auto& Velocity=C->GetCharacterMovement()->Velocity;
        Velocity.X=0;Velocity.Y=0;
        C->StopJumping();
        C->bSprintHeld=false;
    }
}

void AICPlayerController::ResetHeldInput()
{
    bGamepadModifier=bGamepadChordUsed=bGamepadAttackHeld=bTargetStickLatched=false;
    ReleaseInputCommand(EICInputCommand::Jump);
    ReleaseInputCommand(EICInputCommand::Dodge);
    if(auto* InputCharacter=Cast<AICPlayerCharacter>(GetPawn()))
    {
        InputCharacter->ConsumeMovementInputVector();
        InputCharacter->MovementIntent=FVector::ZeroVector;
        if(auto* InputASC=InputCharacter->GetICAbilitySystem())InputASC->ClearBufferedInput();
        auto& Velocity=InputCharacter->GetCharacterMovement()->Velocity;
        Velocity.X=0;Velocity.Y=0;
    }
}

void AICPlayerController::CancelInputCommand(EICInputCommand Command,int32 Slot)
{
    ReleaseInputCommand(Command,Slot);
}

void AICPlayerController::ReleaseInputCommand(EICInputCommand Command,int32 Slot)
{
    if (Command==EICInputCommand::Dodge || Command==EICInputCommand::SprintDodge)
        if (auto* SprintCharacter=Cast<AICPlayerCharacter>(GetPawn())) SprintCharacter->bSprintHeld=false;
    if (Command==EICInputCommand::Jump)
        if (auto* InputCharacter=Cast<ACharacter>(GetPawn())) InputCharacter->StopJumping();
}

void AICPlayerController::HandleInputCommand(EICInputCommand Command,int32 Slot)
{
    if(const auto* C=Cast<AICPlayerCharacter>(GetPawn());C&&C->LifeActions&&C->LifeActions->IsSleeping())return;
    if (!IsLocalController() || Slot<0 || Slot>3) return;
    if (const auto* SeatedPlayer = Cast<AICPlayerCharacter>(GetPawn());
        SeatedPlayer && SeatedPlayer->LifeActions && SeatedPlayer->LifeActions->IsSeated())
    {
        if (Menu.IsEmpty() && Command == EICInputCommand::Interact)
            SeatedPlayer->LifeActions->RequestStandFromSeat();
        return;
    }
    if (Menu == TEXT("PlayerHouse"))
    {
        if (Command == EICInputCommand::Menu) SetMenu(TEXT(""));
        return;
    }
    if (Command==EICInputCommand::CompanionSkill && Slot>=3) return;
    if (Command==EICInputCommand::Skill && Slot!=0) return;
    if (Command==EICInputCommand::Block || Command==EICInputCommand::Fishing) return;
    if (Command==EICInputCommand::SprintDodge) Command=EICInputCommand::Dodge;
    if (Command==EICInputCommand::TargetToggle) Command=EICInputCommand::NextTarget;
    if(IsMainMenuLevel()||Menu==TEXT("Create")||Menu==TEXT("Loading")||Menu==TEXT("Prologue"))return;
    if(auto* Gathering=GetGameInstance()->GetSubsystem<UICGatheringSubsystem>();Gathering&&Gathering->IsGathering()
        &&Command!=EICInputCommand::Roll&&Command!=EICInputCommand::QuestFollow)
    {
        Gathering->CancelGather();
        if(Command==EICInputCommand::Interact||Command==EICInputCommand::Menu)return;
    }
    if(auto* P=Cast<AICPlayerCharacter>(GetPawn());P && P->LifeActions && P->LifeActions->IsFishingRodEquipped()
        && Command!=EICInputCommand::Interact && Command!=EICInputCommand::QuestFollow)
        P->LifeActions->EndWork();
    if (Menu==TEXT("Confirm"))
    { if(Command==EICInputCommand::Confirm)ConfirmModal(true); else if(Command==EICInputCommand::Menu)ConfirmModal(false); return; }
    if (Menu==TEXT("Quit")) { if(Command==EICInputCommand::Menu)CloseSessionMenu(); return; }
    if (Menu == TEXT("Settings"))
    {
        if (Command == EICInputCommand::Menu || Command == EICInputCommand::Settings) CloseSessionMenu();
        return;
    }
    if (Menu==TEXT("Save") || Menu==TEXT("Load"))
    {
        if(Command==EICInputCommand::QuickSlot)SelectSessionSlot(Slot+1);
        else if(Command==EICInputCommand::Confirm) { if(Menu==TEXT("Save"))RequestManualSave(); else RequestLoadPlayer(); }
        else if(Command==EICInputCommand::Menu)CloseSessionMenu();
        return;
    }
    if(bDead)return;
    if (Command==EICInputCommand::Load) { OpenLoadMenu(); return; }
    if (Command==EICInputCommand::Menu)
    {
        if (HasTargetSelection()) CancelTarget();
        else if (!Menu.IsEmpty()) CloseSessionMenu();
        else if (bCreated&&!bDead) SetMenu(TEXT("Pause"));
        return;
    }
    if (Command==EICInputCommand::Save) { OpenSaveMenu(); return; }
    if(IsLiveNPCDialogue()) {if(Command==EICInputCommand::Interact)SetMenu(TEXT(""));return;}
    if (!bCreated || bDead) return;
    if (HasTargetSelection())
    {
        if (Command==EICInputCommand::CompanionSkill)
        {
            if (PendingPartyKey==Slot) SelectTarget(UICWorldStateSubsystem::PlayerId());
            else
            {
                PendingPartyKey=Slot;
                const auto State=GetWorldState()?GetWorldState()->ExportState():FICWorldState();
                bool Found=false;
                for (const auto& Pair:State.Characters)
                    if(Pair.Value.Mode==EICCharacterMode::Companion && Pair.Value.PartySlot==Slot)
                    { Found=SelectTarget(Pair.Key); break; }
                if(!Found)ShowLocalized(ICText::Get(TEXT("Native_daafd25225b3")));
            }
        }
        else if (Command==EICInputCommand::Confirm || (Command==EICInputCommand::Skill&&!PendingSkill.IsNone())) ConfirmSelectedTarget();
        else if (Command==EICInputCommand::QuickSlot && !PendingItem.IsNone())
        {
            if(Slot==PendingQuick)ConfirmSelectedTarget();
            else if(GetInventory())BeginItem(GetInventory()->GetSnapshot().QuickSlots[Slot],Slot);
        }
        return;
    }
    const TCHAR* TargetMenu=nullptr;
    switch(Command)
    {
        case EICInputCommand::Inventory:TargetMenu=TEXT("Inventory");break;
        case EICInputCommand::Equipment:TargetMenu=TEXT("Equipment");break;
        case EICInputCommand::Stats:TargetMenu=TEXT("Stats");break;
        case EICInputCommand::Skills:TargetMenu=TEXT("Skills");break;
        case EICInputCommand::Codex:TargetMenu=TEXT("Codex");break;
        case EICInputCommand::Quest:TargetMenu=TEXT("Quest");break;
        case EICInputCommand::Map:TargetMenu=TEXT("Map");break;
        case EICInputCommand::Party:TargetMenu=TEXT("Party");break;
        case EICInputCommand::Settings:TargetMenu=TEXT("Settings");break;
        default:break;
    }
    if(TargetMenu) { SetMenu(Menu==TargetMenu?TEXT(""):TargetMenu); return; }
    if(!CanHandleGameplayInput())return;
    if(Command==EICInputCommand::Dodge)
    {
        if(auto* SprintCharacter=Cast<AICPlayerCharacter>(GetPawn()))
        {
            auto* SprintASC=SprintCharacter->GetICAbilitySystem();
            if(SprintASC&&SprintASC->HasRecentCombat())
            {SprintCharacter->bSprintHeld=false;ExecuteCombatInput(TEXT("Dodge"),Slot);OnCombatRequest.Broadcast(TEXT("Dodge"),Slot);}
            else SprintCharacter->bSprintHeld=true;
        }
        return;
    }
    // Reserved input commands; rolling and quest auto-follow will be implemented later.
    if(Command==EICInputCommand::Roll || Command==EICInputCommand::QuestFollow)return;
    if(Command==EICInputCommand::QuickSlot) { if(GetInventory())BeginItem(GetInventory()->GetSnapshot().QuickSlots[Slot],Slot); return; }
    if(Command==EICInputCommand::Jump)
    {
        if(auto* InputCharacter=Cast<AICPlayerCharacter>(GetPawn()))
            if(auto* JumpASC=InputCharacter->GetICAbilitySystem();JumpASC&&JumpASC->CanAcceptJumpInput()&&!InputCharacter->IsSwitchingWeapon())
                InputCharacter->Jump();
        return;
    }
    if(Command==EICInputCommand::Interact)
    {
        auto* InteractionCharacter=Cast<AICPlayerCharacter>(GetPawn());
        auto* InteractionASC=InteractionCharacter?InteractionCharacter->GetICAbilitySystem():nullptr;
        if(!InteractionASC||!InteractionASC->CanAcceptInteractionInput()||InteractionCharacter->IsSwitchingWeapon())return;
        Interact();
        return;
    }
    if(Command==EICInputCommand::SwitchWeapon)
    { if(auto* PlayerPawn=Cast<AICPlayerCharacter>(GetPawn());PlayerPawn&&PlayerPawn->RequestCycleWeapon()) { FlushWorldState(); bDirty=true; OnCombatRequest.Broadcast(TEXT("SwitchWeapon"),0); } return; }
    FName Action=NAME_None;
    switch(Command)
    {
        case EICInputCommand::Attack:Action=TEXT("Attack");break;
        case EICInputCommand::NextTarget:Action=TEXT("NextTarget");break;
        case EICInputCommand::ClearTarget:Action=TEXT("ClearTarget");break;
        case EICInputCommand::Skill:Action=TEXT("Skill");break;
        case EICInputCommand::CompanionSkill:Action=TEXT("CompanionSkill");break;
        default:break;
    }
    if(!Action.IsNone()) { ExecuteCombatInput(Action,Slot); OnCombatRequest.Broadcast(Action,Slot); }
}

void AICPlayerController::UpdateInteractionGlow(AActor* Target)
{
    if (!Cast<AICInteractionActor>(Target) && !Cast<AICDroppedItem>(Target)) Target = nullptr;
    if (GlowTarget.Get() == Target && (Target || GlowMeshes.IsEmpty())) return;

    for (const auto& Previous : GlowMeshes)
        if (auto* Mesh = Previous.Get(); Mesh && Mesh->GetOverlayMaterial() == InteractionGlowMaterial)
            Mesh->SetOverlayMaterial(nullptr);
    GlowMeshes.Reset();
    GlowTarget = Target;
    if (!Target) return;

    if (!bTriedInteractionGlowMaterial)
    {
        bTriedInteractionGlowMaterial = true;
        InteractionGlowMaterial = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/IsekaiClass/UI/Materials/M_ICInteractionRim.M_ICInteractionRim"));
    }
    if (!InteractionGlowMaterial) return;

    TInlineComponentArray<UMeshComponent*> Meshes(Target);
    for (auto* Mesh : Meshes)
    {
        if (!Mesh->IsRegistered() || !Mesh->IsVisible() || Mesh->bHiddenInGame || Mesh->GetOverlayMaterial()) continue;
        Mesh->SetOverlayMaterial(InteractionGlowMaterial);
        GlowMeshes.Add(Mesh);
    }
}

void AICPlayerController::RefreshInteractionPrompts(bool bCanInteract)
{
    const TArray<AActor*> Choices = bCanInteract ? GetInteractionChoices() : TArray<AActor*>();
    if (!bInteractionPinned || !Choices.Contains(SelectedInteraction.Get()))
    {
        SelectedInteraction = Choices.IsEmpty() ? nullptr : Choices[0];
        bInteractionPinned = false;
    }
    UpdateInteractionGlow(SelectedInteraction.Get());
    InteractionPrompts.Reset();
    InteractionPromptKey = ICInputPresentation::CommandLabel(this, EICInputCommand::Interact);
    InteractionPromptSwitchHint = Choices.Num() > 1 ? ICText::Get(TEXT("Prompt_Switch")) : FText::GetEmpty();
    FString Hint;
    for (AActor* Choice : Choices)
    {
        auto Prompt = ICInteractionPrompt::Describe(*Choice, *this);
        if (Prompt.Label.IsEmpty()) continue;
        Prompt.bSelected = Choice == SelectedInteraction.Get();
        if (!Hint.IsEmpty()) Hint += TEXT("\n");
        if (Prompt.bSelected && Choices.Num() > 1) Hint += TEXT("▶ ");
        if (!Prompt.KeyOverride.IsEmpty())
            Hint += FString::Printf(TEXT("[%s] "), *Prompt.KeyOverride.ToString());
        else if (Prompt.bSelected && Prompt.bAllowsInput)
            Hint += FString::Printf(TEXT("[%s] "), *InteractionPromptKey.ToString());
        Hint += Prompt.Label.ToString();
        InteractionPrompts.Add(MoveTemp(Prompt));
    }
    if (!InteractionPromptSwitchHint.IsEmpty()) Hint += TEXT("\n") + InteractionPromptSwitchHint.ToString();
    if (const auto* P=Cast<AICPlayerCharacter>(GetPawn()); bCanInteract && P && P->LifeActions &&
        P->LifeActions->IsFishingRodEquipped() && !P->LifeActions->IsWorking() && !IsUsingGamepad())
    {
        const FText Stow = ICText::Get(TEXT("FishingStowPrompt"));
        if (!Hint.IsEmpty()) Hint += TEXT("\n");
        Hint += TEXT("[H] ") + Stow.ToString();
        InteractionPrompts.Add({Stow, false, false, INVTEXT("H"), true});
    }
    if (Hint!=InteractionHint) { InteractionHint=Hint; bDirty=true; }
}

AICInteractionActor* AICPlayerController::FindInteractionTarget(TArray<AActor*>* Candidates) const
{
    IC_TRACE_FUNCTION();
    const auto* PlayerPawn=Cast<AICPlayerCharacter>(GetPawn());if(!PlayerPawn||!GetWorld())return nullptr;
    const FVector Origin=PlayerPawn->GetActorLocation();
    const FVector Forward=FRotator(0,GetControlRotation().Yaw,0).Vector();
    FCollisionQueryParams Params(SCENE_QUERY_STAT(PlayerInteraction),false);Params.AddIgnoredActor(PlayerPawn);
    auto InteractionPoint=[&](const AICInteractionActor* Object)
    {
        if (const auto* Ranch = Cast<AICPetFence>(Object)) return Ranch->GetInteractionPoint(Origin);
        FVector Point=Object->GetActorLocation();
        if(!Object->IsA<AICCraftingStation>())return Point;
        // Assembled furniture can extend several metres away from its corner pivot.
        // Use the nearest visible part for reach, facing, and line-of-sight checks.
        double Nearest=MAX_dbl;TInlineComponentArray<UStaticMeshComponent*> Meshes;Object->GetComponents(Meshes);
        for(const auto* Mesh:Meshes)
        {
            if(!Mesh->GetStaticMesh()||!Mesh->IsVisible())continue;
            const FVector Candidate=Mesh->CalcBounds(Mesh->GetComponentTransform()).GetBox().GetClosestPointTo(Origin);
            const double Distance=FVector::DistSquared(Origin,Candidate);
            if(Distance<Nearest){Nearest=Distance;Point=Candidate;}
        }
        return Point;
    };
    auto Eligible=[&](AICInteractionActor* Object, float& Score)
    {
        IC_TRACE_FUNCTION();
        if(!IsValid(Object)||Object->IsHidden()||!Object->GetActorEnableCollision())return false;
        if(const auto* Life=Cast<AICLifeActor>(Object);Life&&Life->LifeType==EICDefinitionType::FishingPoint)return false;
        const FVector Point=InteractionPoint(Object),Offset=Point-Origin;
        const double DistanceSq=Offset.SizeSquared();
        if(DistanceSq>FMath::Square(250.f))return false;
        const bool AtStation=Object->IsA<AICCraftingStation>()&&Offset.SizeSquared2D()<FMath::Square(25.f);
        const double Facing=FVector::DotProduct(Forward,Offset.GetSafeNormal2D());
        // 먼 대상은 안내 문구 생성과 가림 검사를 건너뜁니다.
        if((!AtStation&&Facing<0.35f)||Object->GetInteractionText().IsEmpty())return false;
        FHitResult Occlusion;
        GetWorld()->LineTraceSingleByChannel(Occlusion,PlayerPawn->GetPawnViewLocation(),Point,ECC_Visibility,Params);
        Score=static_cast<float>(FMath::Sqrt(DistanceSq)-100.f*Facing);
        return !Occlusion.bBlockingHit||Occlusion.GetActor()==Object;
    };
    FHitResult Hit;
    const FVector Camera=PlayerPawn->Camera->GetComponentLocation();
    GetWorld()->LineTraceSingleByChannel(Hit,Camera,Camera+PlayerPawn->Camera->GetForwardVector()*1000.f,ECC_Visibility,Params);
    auto* Exact = Cast<AICInteractionActor>(Hit.GetActor());
    float ExactScore=0.f;
    if (!Eligible(Exact,ExactScore)) Exact = nullptr;
    if (Exact && !Candidates) return Exact;
    AICInteractionActor* Best=nullptr;float BestScore=MAX_flt;
    for(TActorIterator<AICInteractionActor> It(GetWorld());It;++It)
    {
        auto* Object=*It;
        float Score=0.f;
        if(Object==Exact)Score=ExactScore;
        else if(!Eligible(Object,Score))continue;
        if (Candidates) Candidates->Add(Object);
        if(Score<BestScore){Best=Object;BestScore=Score;}
    }
    return Exact ? Exact : Best;
}
AICNPCBase* AICPlayerController::FindNPCInteractionTarget(TArray<AActor*>* Candidates) const
{
    const AICPlayerCharacter* PlayerPawn = Cast<AICPlayerCharacter>(GetPawn());
    if (!PlayerPawn || !GetWorld()) return nullptr;
    const FVector Origin = PlayerPawn->GetActorLocation();
    const FVector Forward = FRotator(0, GetControlRotation().Yaw, 0).Vector();
    FCollisionQueryParams Params(SCENE_QUERY_STAT(PlayerNPCInteraction), false);
    Params.AddIgnoredActor(PlayerPawn);
    AICNPCBase* Closest = nullptr;
    float ClosestDistance = 250.f;
    for (TActorIterator<AICNPCBase> It(GetWorld()); It; ++It)
    {
        AICNPCBase* Candidate = *It;
        if (!Candidate || !Candidate->IsActorInitialized()) continue;
        const FVector Offset = Candidate->GetActorLocation() - Origin;
        const float Distance = Offset.Size();
        if (Distance > 250.f || FVector::DotProduct(Forward, Offset.GetSafeNormal2D()) < 0.35f) continue;
        FHitResult Hit;
        FCollisionQueryParams NPCQuery=Params;
        for(TActorIterator<AICLifeObjectActor> Bed(GetWorld());Bed;++Bed)
            if(Bed->ObjectType==EICLifeObjectType::Bed&&Bed->OwnerNPCID==Candidate->GetNPCDefinition().ID)NPCQuery.AddIgnoredActor(*Bed);
        GetWorld()->LineTraceSingleByChannel(Hit, PlayerPawn->GetPawnViewLocation(),
            Candidate->GetActorLocation(), ECC_Visibility, NPCQuery);
        if (Hit.bBlockingHit && Hit.GetActor() != Candidate) continue;
        if (Candidates) Candidates->Add(Candidate);
        if (Distance > ClosestDistance) continue;
        Closest = Candidate;
        ClosestDistance = Distance;
    }
    return Closest;
}

void AICPlayerController::OpenNPCDialogue(AICNPCBase* NPC)
{
    if (!NPC || !DialogueWidgetClass || !GetLocalPlayer())
    {
        if (NPC) NPC->EndInteraction();
        return;
    }
    UICNPCDialogueWidget* Dialogue = CreateWidget<UICNPCDialogueWidget>(this, DialogueWidgetClass);
    UICUIManagerSubsystem* UI = GetLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>();
    if (!Dialogue || !UI || !UI->OpenScreen(Dialogue, false, 100))
    {
        NPC->EndInteraction();
        return;
    }
    DialogueScreen = Dialogue;
    bInDialogue = true;
    SetMenu(TEXT("Dialogue"));
    BeginNPCDialogueCamera(NPC);
    Dialogue->OpenForNPC(NPC);
}

void AICPlayerController::HandleNPCInteractionStarted(AICNPCBase* NPC, AICPlayerController* Requester, FName)
{
    if (Requester == this)
    {
        OpenNPCDialogue(NPC);
    }
}

TArray<AActor*> AICPlayerController::GetInteractionChoices() const
{
    TArray<AActor*> Choices;
    const auto* PlayerCharacter = Cast<AICPlayerCharacter>(GetPawn());
    if (!PlayerCharacter || !GetWorld()) return Choices;
    if (PlayerCharacter->LifeActions && PlayerCharacter->LifeActions->IsSeated())
    {
        if (auto* Seat = PlayerCharacter->LifeActions->GetActiveSeat()) Choices.Add(Seat);
        return Choices;
    }

    FCollisionQueryParams Query;
    Query.AddIgnoredActor(PlayerCharacter);
    const FVector Origin = PlayerCharacter->GetActorLocation();
    const FVector Camera = PlayerCharacter->Camera->GetComponentLocation();
    FHitResult Hit;
    GetWorld()->LineTraceSingleByChannel(Hit, Camera, Camera + PlayerCharacter->Camera->GetForwardVector() * 1000.f, ECC_Visibility, Query);
    if (auto* Drop = Cast<AICDroppedItem>(Hit.GetActor()); Drop && FVector::Dist(Origin, Drop->GetActorLocation()) <= 250.f)
        Choices.Add(Drop);

    // Keep the original preferred target first within each interaction category.
    auto AppendGroup = [&](TArray<AActor*>& Group, AActor* Preferred)
    {
        if (Preferred) Choices.AddUnique(Preferred);
        for (AActor* Actor : Group) if (Actor != Preferred) Choices.AddUnique(Actor);
        Group.Reset();
    };
    TArray<AActor*> Group;
    AppendGroup(Group, FindNPCInteractionTarget(&Group));
    AppendGroup(Group, FindRanchInteractionTarget(&Group));
    AppendGroup(Group, FindInteractionTarget(&Group));
    // A second visible drop can be selected even when the camera ray hits the first.
    const FVector Forward = FRotator(0, GetControlRotation().Yaw, 0).Vector();
    for (TActorIterator<AICDroppedItem> It(GetWorld()); It; ++It)
    {
        auto* Drop = *It;
        const FVector Offset = Drop->GetActorLocation() - Origin;
        if (Choices.Contains(Drop) || Drop->IsHidden() || !Drop->GetActorEnableCollision()
            || Offset.SizeSquared() > FMath::Square(250.f)
            || FVector::DotProduct(Forward, Offset.GetSafeNormal2D()) < .35f) continue;
        FHitResult Obstacle;
        GetWorld()->LineTraceSingleByChannel(Obstacle, PlayerCharacter->GetPawnViewLocation(), Drop->GetActorLocation(), ECC_Visibility, Query);
        if (!Obstacle.bBlockingHit || Obstacle.GetActor() == Drop) Choices.Add(Drop);
    }
    FVector Landing;
    if (!HasTargetSelection() && PlayerCharacter->LifeActions)
        if (auto* Zone = PlayerCharacter->LifeActions->ResolveFishingCast(Landing)) Choices.Add(Zone);
    return Choices;
}

void AICPlayerController::Interact()
{
    IC_TRACE_FUNCTION();
    const TArray<AActor*> Choices = GetInteractionChoices();
    NextInteractionPromptUpdate = 0.0;
    AActor* Target = SelectedInteraction.Get();
    // 화면에서 고른 대상이 최신 후보에 여전히 들어 있는지 확인합니다.
    // 대상이 움직이거나 사라진 뒤 이전 선택으로 상호작용이 실행되는 것을 막습니다.
    if (!SelectedInteraction.IsExplicitlyNull() && !Choices.Contains(Target)) return;
    if (!Target && !Choices.IsEmpty()) Target = Choices[0];
    if (auto* Zone = Cast<AICLifeActor>(Target); Zone && Zone->LifeType == EICDefinitionType::FishingPoint)
    {
        auto* P=Cast<AICPlayerCharacter>(GetPawn());
        if(IsUsingGamepad())
        {
            if(P && P->LifeActions && P->LifeActions->IsFishingRodEquipped())RequestFishing();
            else RequestFishingRod();
        }
        else ShowLocalized(ICText::Get(TEXT("FishingControlsKeys")));
        return;
    }
    if (auto* Drop = Cast<AICDroppedItem>(Target))
    {
        Drop->TryPickup(this);
        return;
    }
    if (auto* NPC = Cast<AICNPCBase>(Target))
    {
        if(NPC->IsSleepingForInteraction()){ShowLocalized(NPC->GetInteractionText());return;}
        NPC->OnInteractionStarted.AddUniqueDynamic(this, &ThisClass::HandleNPCInteractionStarted);
        NPC->TryInteract(this);
        NPC->OnInteractionStarted.RemoveDynamic(this, &ThisClass::HandleNPCInteractionStarted);
        return;
    }
    if(auto* Animal=Cast<AICRanchAnimal>(Target)){Animal->TrySlaughter(this);return;}
    auto* Object=Cast<AICInteractionActor>(Target);
    if(!Object)
    {
        bool bAny=false,bNear=false,bFront=false;
        if(GetPawn())for(TActorIterator<AICInteractionActor> It(GetWorld());It;++It)
        {
            bAny=true;const FVector Offset=It->GetActorLocation()-GetPawn()->GetActorLocation();
            if(Offset.Size()<=250.f){bNear=true;bFront|=FVector::DotProduct(FRotator(0,GetControlRotation().Yaw,0).Vector(),Offset.GetSafeNormal2D())>=0.35f;}
        }
        if (!bAny || bNear)
            ShowLocalized(ICText::Get(!bAny?TEXT("Interaction_NoBox"):!bFront?TEXT("Interaction_BoxBehind"):TEXT("Interaction_BoxOccluded")));
        return;
    }
    UE_LOG(LogICInteraction, Verbose, TEXT("[Interaction.Request] Object=%s"),*GetPathNameSafe(Object));
    if (!Object->TryInteract(this))
        UE_LOG(LogICInteraction, Verbose, TEXT("[Interaction.Rejected] Object=%s"), *GetPathNameSafe(Object));
}


AICRanchAnimal* AICPlayerController::FindRanchInteractionTarget(TArray<AActor*>* Candidates) const
{
    if(!GetWorld()||!GetPawn())return nullptr;
    AICRanchAnimal* Best=nullptr;float Distance=250.f;const FVector Forward=FRotator(0,GetControlRotation().Yaw,0).Vector();
    for(TActorIterator<AICRanchAnimal> It(GetWorld());It;++It)
    {
        if(It->IsHidden()||!It->GetActorEnableCollision()||It->IsSlaughtering())continue;
        const FVector Delta=It->GetActorLocation()-GetPawn()->GetActorLocation();const float Length=Delta.Size();
        if(Length>250.f||FVector::DotProduct(Forward,Delta.GetSafeNormal2D())<.35f)continue;
        FHitResult Hit;FCollisionQueryParams Query;Query.AddIgnoredActor(GetPawn());
        GetWorld()->LineTraceSingleByChannel(Hit,GetPawn()->GetPawnViewLocation(),It->GetActorLocation(),ECC_Visibility,Query);
        if(Hit.bBlockingHit&&Hit.GetActor()!=*It)continue;
        if (Candidates) Candidates->Add(*It);
        if (Length <= Distance) { Best=*It; Distance=Length; }
    }
    return Best;
}
// 정렬 중 두 값씩 허용 오차로 비교하면 A=B, B=C인데 A와 C는 다른 순서가 될 수 있다.
// 유한한 각도와 거리를 순서대로 비교하고, 완전히 같을 때만 같은 실행 내의 객체 ID를 쓴다.
namespace ICLockOrder
{
    struct FKey
    {
        double Angle;
        double DistanceSquared;
        uint32 ActorID;

        bool operator<(const FKey& Other) const
        {
            if (Angle != Other.Angle) return Angle < Other.Angle;
            if (DistanceSquared != Other.DistanceSquared) return DistanceSquared < Other.DistanceSquared;
            return ActorID < Other.ActorID;
        }
    };
}

// 카메라 앞에서 화면에 보이는 전투 대상을 골라 조준에 연결합니다.
// 다음 대상 요청이면 현재 대상을 기준으로 후보를 바꿉니다.
void AICPlayerController::SelectCombatTarget(bool Next)
{
    auto* PlayerCharacter=Cast<AICPlayerCharacter>(GetPawn());
    auto* ASC=PlayerCharacter?PlayerCharacter->GetICAbilitySystem():nullptr;
    if(!ASC||!GetWorld())return;
    FVector CameraLocation;
    FRotator CameraRotation;
    GetPlayerViewPoint(CameraLocation,CameraRotation);
    FICDefinitionResult Result;
    FICCombatSettingsRow Defaults;
    const auto* Settings=ASC->Definitions()?ASC->Definitions()->Find<FICCombatSettingsRow>(TEXT("CFG_COMBAT_001"),Result):nullptr;
    if(!Settings)Settings=&Defaults;
    struct FCandidate { AICCharacterBase* Actor; ICLockOrder::FKey Key; };
    TArray<FCandidate> Targets;
    for(TActorIterator<AICCharacterBase> It(GetWorld());It;++It)
    {
        auto* Target=*It;
        auto* TargetASC=Target->GetICAbilitySystem();
        const double Distance=FVector::DistSquared(PlayerCharacter->GetActorLocation(),Target->GetActorLocation());
        if(!PlayerCharacter->IsHostileTo(Target)||!TargetASC||!TargetASC->IsAlive()||Distance>FMath::Square(FMath::Max(Settings->LockOnDistanceCm,ASC->GetNormalAttackRangeCm())))continue;
        const double Facing=FVector::DotProduct(CameraRotation.Vector(),(Target->GetActorLocation()-CameraLocation).GetSafeNormal());
        if(!FMath::IsFinite(Facing)||!FMath::IsFinite(Distance)||Facing<=0)continue;
        FHitResult Hit;
        FCollisionQueryParams Query;
        Query.AddIgnoredActor(PlayerCharacter);
        Query.AddIgnoredActor(Target);
        if(GetWorld()->LineTraceSingleByChannel(Hit,CameraLocation,Target->GetActorLocation(),ECC_Visibility,Query))continue;
        Targets.Add({Target,{1.-Facing,Distance,Target->GetUniqueID()}});
    }
    Targets.Sort([](const FCandidate& A,const FCandidate& B)
    {
        return A.Key < B.Key;
    });
    const int32 Current=Targets.IndexOfByPredicate([&](const FCandidate& C){return C.Actor==CombatTarget.Get();});
    // A full Tab cycle includes an explicit unlocked step, even with one enemy.
    CombatTarget=Targets.IsEmpty()||(Next&&Current==Targets.Num()-1)?nullptr:Targets[Next&&Current!=INDEX_NONE?Current+1:0].Actor;
    TargetOccludedAt=-1;
    bDirty=true;
}

AICCharacterBase* AICPlayerController::GetLockedCombatTarget() const
{
    auto* Target=CombatTarget.Get();
    return !bDead&&bCameraLockOn&&Target&&Target->GetICAbilitySystem()&&Target->GetICAbilitySystem()->IsAlive()?Target:nullptr;
}

void AICPlayerController::ExecuteCombatInput(FName Action,int32 Slot)
{
    auto* PlayerCharacter=Cast<AICPlayerCharacter>(GetPawn());
    auto* Caster=static_cast<AICCharacterBase*>(PlayerCharacter);
    auto* ASC=Caster?Caster->GetICAbilitySystem():nullptr;
    if(!ASC)return;
    if(Action==TEXT("Dash") || Action==TEXT("Dodge"))
    {
        const auto Result=ASC->RequestAction(Action,NAME_None,nullptr);
        if(Result.ShouldShowFailureNotice())Show(Result.Reason);
        return;
    }
    if(Action==TEXT("ClearTarget")) { CombatTarget.Reset(); TargetOccludedAt=-1; bCameraLockOn=false;bExplicitCombatTarget=false;return; }
    if(Action==TEXT("NextTarget")) { SelectCombatTarget(true); bCameraLockOn=CombatTarget.IsValid();bExplicitCombatTarget=CombatTarget.IsValid();return; }
    FName SkillID;
    if(Action==TEXT("CompanionSkill"))
    {
        if(Slot<0||Slot>=3)return;
        Caster=nullptr;
        for(TActorIterator<AICCharacterBase> It(GetWorld());It;++It)
        {
            const auto State=GetWorldState()->GetSnapshot(It->GetCharacterID());
            if(State.Mode==EICCharacterMode::Companion&&State.PartySlot==Slot&&!State.IsDowned()) { Caster=*It; break; }
        }
        ASC=Caster?Caster->GetICAbilitySystem():nullptr;
        if(!ASC) { ShowLocalized(ICText::Get(TEXT("Native_921b4891409d"))); return; }
        FICDefinitionResult Result;
        const auto* NPC=ASC->Definitions()?ASC->Definitions()->Find<FICNPCRow>(Caster->GetCharacterID(),Result):nullptr;
        const auto* Base=NPC?ASC->Definitions()->Find<FICRecruitCombatRow>(NPC->RecruitCombatID,Result):nullptr;
        if(!Base) { Show(Result.Reason); return; }
        SkillID=Base->UniqueSkillID;
        Action=TEXT("Skill");
    }
    else if(Action==TEXT("Skill"))
    {
        SkillID=ASC->GetCurrentWeaponSkill();
        if(SkillID.IsNone()) { ShowLocalized(ICText::Get(TEXT("Native_3d573f64fc4c"))); return; }
    }
    if(Action==TEXT("Skill"))
    {
        FICDefinitionResult Result;
        const auto* Skill=ASC->Definitions()?ASC->Definitions()->Find<FICSkillRow>(SkillID,Result):nullptr;
        if(!Skill) { Show(Result.Reason); return; }
        if(Skill->IsPartySupport() || (Skill->TargetRules.Target==EICCombatTarget::LivingParty&&!Skill->TargetRules.bRequiresTarget))
        { const auto Cast=ASC->RequestAction(Action,SkillID,nullptr); if(Cast.ShouldShowFailureNotice())Show(Cast.Reason); return; }
        if(Skill->Purpose!=EICSkillPurpose::Attack&&Skill->Purpose!=EICSkillPurpose::Utility)
        { BeginSkillTarget(Caster,SkillID); return; }
        if(Skill->TargetRules.Target==EICCombatTarget::Self)
        { const auto Cast=ASC->RequestAction(Action,SkillID,Caster); if(Cast.ShouldShowFailureNotice())Show(Cast.Reason); return; }
    }
    if(!CombatTarget.IsValid()&&(Action!=TEXT("Attack")||UICGameUserSettings::Get()->bAutoSelectTarget))SelectCombatTarget(false);
    if(Action==TEXT("Attack")&&bExplicitCombatTarget&&CombatTarget.IsValid())
        for(TActorIterator<AICNPCBase> It(GetWorld());It;++It)if(auto* AI=Cast<AICAIController>(It->GetController()))AI->OrderAttack(CombatTarget.Get());
    const auto Result=ASC->RequestAction(Action,SkillID,CombatTarget.Get());
    if(Result.ShouldShowFailureNotice())Show(Result.Reason);
}

FName AICPlayerController::GetCurrentWeaponSkill() const
{
    const auto* PlayerCharacter=Cast<AICPlayerCharacter>(GetPawn());
    const auto* ASC=PlayerCharacter?PlayerCharacter->GetICAbilitySystem():nullptr;
    return ASC?ASC->GetCurrentWeaponSkill():NAME_None;
}

double AICPlayerController::GetCurrentWeaponSkillCooldown() const
{
    const auto* PlayerCharacter=Cast<AICPlayerCharacter>(GetPawn());
    const auto* ASC=PlayerCharacter?PlayerCharacter->GetICAbilitySystem():nullptr;
    return ASC?ASC->GetSkillCooldownRemaining(ASC->GetCurrentWeaponSkill()):0.;
}

bool AICPlayerController::EquipWeaponSkill(EICWeaponFamily Family,FName SkillID)
{
    auto* PlayerCharacter=Cast<AICPlayerCharacter>(GetPawn());
    auto* ASC=PlayerCharacter?PlayerCharacter->GetICAbilitySystem():nullptr;
    if(!bCreated||bDead||!ASC||!ASC->EquipWeaponSkill(Family,SkillID))return false;
    CancelTarget();
    FlushWorldState();
    bDirty=true;
    return true;
}

void AICPlayerController::RequestFishingRod()
{
    if(!CanHandleGameplayInput() || HasTargetSelection())return;
    auto* P=Cast<AICPlayerCharacter>(GetPawn());
    if(!P || !P->LifeActions)return;
    auto* Gathering=GetGameInstance()->GetSubsystem<UICGatheringSubsystem>();
    if(Gathering->IsGathering())
    {
        if (!P->LifeActions->IsFishingRodEquipped()) return;
        Gathering->CancelGather();
    }
    P->LifeActions->ToggleFishingRod();
}
void AICPlayerController::RequestFishing()
{
    if(!CanHandleGameplayInput()||HasTargetSelection())return;
    auto* Gathering=GetGameInstance()->GetSubsystem<UICGatheringSubsystem>();
    auto* FishingCharacter=Cast<AICPlayerCharacter>(GetPawn());if(!FishingCharacter||!FishingCharacter->LifeActions)return;
    if(Gathering->IsGathering())return;
    if(!FishingCharacter->LifeActions->IsFishingRodEquipped())
    {ShowLocalized(ICText::Get(TEXT("FishingEquipFirst")));return;}
    if(!FishingCharacter->LifeActions->IsFishingRodReady())
    {ShowLocalized(ICText::Get(TEXT("FishingRodPreparing")));return;}
    FVector Landing;auto* Zone=FishingCharacter->LifeActions->ResolveFishingCast(Landing);
    if(!Zone){ShowLocalized(ICText::Get(TEXT("FishingAimWater")));return;}
    if(!Gathering->StartFishing(Zone,this,Landing))
    {ShowLocalized(NSLOCTEXT("ICFishing","BlockedCast","낚시를 시작할 수 없습니다. 전투·행동 상태, 장애물과 낚시 구역을 확인하세요."));return;}
    OnFishingRequested.Broadcast();
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICLockOrderCheck, "IC.Interview.LockOrder",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICLockOrderCheck::RunTest(const FString&)
{
    using FKey = ICLockOrder::FKey;
    // 두 이웃만 허용 오차 안에 드는 세 후보를 모든 순서로 넣는다.
    const FKey Keys[] = {{.25,300.,1}, {.25+7.e-9,200.,2}, {.25+14.e-9,100.,3}};
    for (int32 A=0; A<3; ++A)
        for (int32 B=0; B<3; ++B)
        {
            if (A==B) continue;
            TArray<FKey> Order = {Keys[A],Keys[B],Keys[3-A-B]};
            Order.Sort();
            for (int32 N=0; N<3; ++N) TestEqual(TEXT("Angle order"), Order[N].ActorID, uint32(N+1));
        }
    TestTrue(TEXT("Distance tie break"), FKey{.5,10.,8} < FKey{.5,20.,1});
    TestTrue(TEXT("ID tie break"), FKey{.5,10.,1} < FKey{.5,10.,2});
    TestFalse(TEXT("Irreflexive"), Keys[0] < Keys[0]);
    return true;
}
#endif
