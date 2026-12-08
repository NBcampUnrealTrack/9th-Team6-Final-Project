#include "Core/Controller/ICPlayerController.h"
#include "Settings/ICGameUserSettings.h"
#include "InputKeyEventArgs.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "InputMappingContext.h"
#include "UI/Gameplay/ICGameplayWidget.h"
#include "UI/Life/ICPlayerHouseWidget.h"
#include "UI/Framework/ICInputPresentation.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "Life/Production/ICGatheringSubsystem.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"

namespace
{
bool FindGamepadCommand(AICPlayerController* PC,FKey Key,FICInputCommandBinding& Out)
{
    // The IMC stores Xbox positions; translate the selected Nintendo layout by button position.
    const FKey FaceKeys[]={EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Top,
        EKeys::Gamepad_FaceButton_Right,EKeys::Gamepad_FaceButton_Bottom};
    for(int32 I=0;I<4;++I)
        if(Key==UICGameUserSettings::GamepadFaceKey(I)){Key=FaceKeys[I];break;}
    if(Key==EKeys::Gamepad_LeftTriggerAxis)Key=EKeys::Gamepad_LeftTrigger;
    if(Key==EKeys::Gamepad_RightTriggerAxis)Key=EKeys::Gamepad_RightTrigger;
    const auto* Context=PC->GamepadMappingContext.Get();
    if(!Context)return false;
    for(const auto& Mapping:Context->GetMappings())
        if(Mapping.Key==Key)
            for(const auto& Binding:PC->CommandActions)
                if(Binding.Action&&Binding.Action==Mapping.Action){Out=Binding;return true;}
    return false;
}
}

bool AICPlayerController::IsUsingGamepad() const
{return GetLocalPlayer()?ICInputPresentation::UsesGamepad(GetLocalPlayer()):UICGameUserSettings::Get()->InputDeviceMode==2;}
bool AICPlayerController::RouteGameplayGamepadKey(FKey Key,bool Pressed)
{
    if(Screen&&Screen->IsControlGuideVisible()&&UICGameUserSettings::IsGamepadAcceptKey(Key))
    {if(Pressed)Screen->AdvanceControlGuide();return true;}
    if(!Key.IsGamepadKey()||!Menu.IsEmpty()||!CanHandleGameplayInput())return false;
    bLastInputGamepad=true;return RouteGamepadButton(Key,Pressed);
}
bool AICPlayerController::InputKey(const FInputKeyEventArgs& Args)
{
    const bool Pressed = Args.Event == IE_Pressed;
    if (bPhotoMode)
    {
        if (Pressed && (Args.Key == EKeys::L || Args.Key == EKeys::Escape)) TogglePhotoMode();
        else if (Pressed && Args.Key == EKeys::Enter) FScreenshotRequest::RequestScreenshot(false);
        else if (Args.Key == EKeys::W || Args.Key == EKeys::A || Args.Key == EKeys::S ||
                 Args.Key == EKeys::D || Args.Key == EKeys::Q || Args.Key == EKeys::E)
        {
            if (Pressed) PhotoHeldKeys.Add(Args.Key);
            else if (Args.Event == IE_Released) PhotoHeldKeys.Remove(Args.Key);
        }
        return true;
    }
    if (CanHandleGameplayInput() && !(Screen && Screen->IsControlGuideVisible()))
    {
        auto* Gathering = GetGameInstance()->GetSubsystem<UICGatheringSubsystem>();
        if (Gathering && Gathering->HandleFishingKey(Args.Key,Pressed)) return true;
        if (Pressed)
        {
            if (Args.Key == EKeys::Z)
            {
                if (auto* Local = GetLocalPlayer())
                    if (auto* UI = Local->GetSubsystem<UICUIManagerSubsystem>()) UI->ToggleHUDVisibility();
                return true;
            }
            if (Args.Key == EKeys::L) return TogglePhotoMode();
            if (Args.Key == EKeys::C) if (auto* House=GetAvailablePlayerHouse()) return OpenPlayerHouse(House);
            if (Args.Key == EKeys::H) { RequestFishingRod(); return true; }
            if (Args.Key == EKeys::J) { RequestFishing(); return true; }
            if (Args.Key == EKeys::Escape) { HandleInputCommand(EICInputCommand::Settings); return true; }
            if (Args.Key == EKeys::U) { HandleInputCommand(EICInputCommand::Party); return true; }
            if (Args.Key == EKeys::I) { HandleInputCommand(EICInputCommand::Inventory); return true; }
            if (Args.Key == EKeys::O) { HandleInputCommand(EICInputCommand::Quest); return true; }
            if (Args.Key == EKeys::P) { HandleInputCommand(EICInputCommand::Codex); return true; }
        }
    }
    if (Menu == TEXT("PlayerHouse") && HouseScreen)
    {
        if (Args.Key.IsGamepadKey() &&
            (Args.Event != IE_Axis || FMath::Abs(Args.AmountDepressed) > .15f || Args.AmountDepressed2D.SizeSquared() > .0225f))
            bLastInputGamepad = true;
        else if (!Args.Key.IsGamepadKey() && (Args.Event == IE_Pressed ||
            (Args.Event == IE_Axis && (FMath::Abs(Args.AmountDepressed) > .001f || !Args.AmountDepressed2D.IsNearlyZero()))))
            bLastInputGamepad = false;
        if (Args.Event == IE_Pressed && HouseScreen->HandleBuildKey(Args.Key))
            return true;
        // Keep both movement axes in Enhanced Input. Bypass gameplay button routing.
        return Super::InputKey(Args);
    }
    if (Args.Key == EKeys::MouseWheelAxis && Args.Event == IE_Axis &&
        !FMath::IsNearlyZero(Args.AmountDepressed) && CanHandleGameplayInput())
    {
        const TArray<AActor*> Choices = GetInteractionChoices();
        if (Choices.Num() > 1)
        {
            int32 Index = Choices.IndexOfByKey(SelectedInteraction.Get());
            if (Index == INDEX_NONE) Index = 0;
            Index = (Index + (Args.AmountDepressed < 0 ? 1 : -1) + Choices.Num()) % Choices.Num();
            SelectedInteraction = Choices[Index];
            bInteractionPinned = true;
            bLastInputGamepad = false;
            return true;
        }
    }
    if(Screen&&Screen->IsControlGuideVisible()&&(Args.Key==EKeys::F||Args.Key==EKeys::G||Args.Key==EKeys::Enter||UICGameUserSettings::IsGamepadAcceptKey(Args.Key)))
    {
        if(Args.Event==IE_Pressed)Screen->AdvanceControlGuide();
        return true;
    }
    if(Args.Key.IsGamepadKey())
    {
        if(Args.Event!=IE_Axis||FMath::Abs(Args.AmountDepressed)>.15f||Args.AmountDepressed2D.SizeSquared()>.0225f)bLastInputGamepad=true;
        if(Args.Event==IE_Pressed||Args.Event==IE_Released||Args.Event==IE_Axis)
        {
            const bool GamepadPressed=Args.Event==IE_Axis?Args.AmountDepressed>.5f:Args.Event==IE_Pressed;
            if(RouteGamepadButton(Args.Key,GamepadPressed))return true;
        }
    }
    else if(Args.Event==IE_Pressed||(Args.Event==IE_Axis&&(FMath::Abs(Args.AmountDepressed)>.001f||!Args.AmountDepressed2D.IsNearlyZero())))bLastInputGamepad=false;
    return Super::InputKey(Args);
}

bool AICPlayerController::TogglePhotoMode()
{
    if (bPhotoMode)
    {
        if (!SetPause(false)) return true;
        bPhotoMode = false;
        bShouldPerformFullTickWhenPaused = bPhotoPreviousPausedTick;
        PhotoHeldKeys.Reset();
        if (AActor* Previous = PhotoPreviousView.IsValid() ? PhotoPreviousView.Get() : GetPawn())
            SetViewTarget(Previous);
        PhotoPreviousView.Reset();
        if (IsValid(PhotoCamera)) PhotoCamera->Destroy();
        PhotoCamera = nullptr;
        ResetHeldInput();
        if (Screen) Screen->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        return true;
    }
    if (bInCombat || bInDialogue || bInEvent || IsDead() || !Menu.IsEmpty()) return false;
    auto* Gathering = GetGameInstance()->GetSubsystem<UICGatheringSubsystem>();
    if ((Gathering && Gathering->IsGathering()) || IsPaused() || !PlayerCameraManager || !PlayerState) return false;
    FActorSpawnParameters Spawn;
    Spawn.Owner = this;
    Spawn.ObjectFlags = RF_Transient;
    Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    PhotoCamera = GetWorld()->SpawnActor<ACameraActor>(PlayerCameraManager->GetCameraLocation(),
        PlayerCameraManager->GetCameraRotation(), Spawn);
    if (!PhotoCamera) return false;
    if (!SetPause(true))
    {
        PhotoCamera->Destroy();
        PhotoCamera = nullptr;
        return false;
    }
    PhotoCamera->GetCameraComponent()->SetFieldOfView(PlayerCameraManager->GetFOVAngle());
    PhotoPreviousView = GetViewTarget();
    bPhotoPreviousPausedTick = bShouldPerformFullTickWhenPaused;
    bShouldPerformFullTickWhenPaused = true;
    PhotoLastUpdate = FPlatformTime::Seconds();
    PhotoHeldKeys.Reset();
    SetViewTarget(PhotoCamera);
    PlayerCameraManager->UpdateCamera(0.f);
    bPhotoMode = true;
    if (Screen) Screen->SetVisibility(ESlateVisibility::Collapsed);
    return true;
}

void AICPlayerController::UpdatePhotoCamera()
{
    if (!IsValid(PhotoCamera) || !PlayerCameraManager) return;
    const double Now = FPlatformTime::Seconds();
    const double Seconds = FMath::Clamp(Now - PhotoLastUpdate, 0.0, 0.05);
    PhotoLastUpdate = Now;
    if (PhotoHeldKeys.IsEmpty()) return;

    const int32 Vertical = int32(PhotoHeldKeys.Contains(EKeys::W)) - int32(PhotoHeldKeys.Contains(EKeys::S));
    const int32 Sideways = int32(PhotoHeldKeys.Contains(EKeys::D)) - int32(PhotoHeldKeys.Contains(EKeys::A));
    const int32 Rotation = int32(PhotoHeldKeys.Contains(EKeys::E)) - int32(PhotoHeldKeys.Contains(EKeys::Q));
    FRotator Angle = PhotoCamera->GetActorRotation();
    Angle.Yaw = FRotator::NormalizeAxis(Angle.Yaw + Rotation * 70.0 * Seconds);
    const FVector Right = FRotator(0, Angle.Yaw, 0).RotateVector(FVector::RightVector);
    const FVector Direction = (FVector::UpVector * Vertical + Right * Sideways).GetClampedToMaxSize(1.0);
    PhotoCamera->SetActorLocationAndRotation(PhotoCamera->GetActorLocation() + Direction * (450.0 * Seconds), Angle);
    PlayerCameraManager->UpdateCamera(0.f);
}
bool AICPlayerController::RouteGamepadButton(FKey Key,bool Pressed)
{
    auto* PlayerPawn=Cast<AICPlayerCharacter>(GetPawn());
    FICInputCommandBinding Binding;
    const bool Mapped=FindGamepadCommand(this,Key,Binding);
    const bool Modifier=Mapped&&Binding.Command==EICInputCommand::Dodge;
    if(Modifier)
    {
        if(Pressed==bGamepadModifier)return true;
        if(Pressed)
        {
            bGamepadModifier=true;bGamepadChordUsed=false;
            if(PlayerPawn&&CanHandleGameplayInput()&&!HasTargetSelection()&&PlayerPawn->GetICAbilitySystem()&&!PlayerPawn->GetICAbilitySystem()->HasRecentCombat())PlayerPawn->bSprintHeld=true;
        }
        else
        {
            const bool Dodge=bGamepadModifier&&!bGamepadChordUsed&&PlayerPawn&&PlayerPawn->GetICAbilitySystem()&&PlayerPawn->GetICAbilitySystem()->HasRecentCombat();
            bGamepadModifier=false;if(PlayerPawn)PlayerPawn->bSprintHeld=false;
            if(Dodge&&CanHandleGameplayInput())HandleInputCommand(EICInputCommand::Dodge,0);
            bGamepadChordUsed=false;
        }
        return true;
    }
    const bool Attack=Mapped&&Binding.Command==EICInputCommand::Attack;
    if(Attack)
    {
        if(Pressed&&!bGamepadAttackHeld&&CanHandleGameplayInput()&&!HasTargetSelection())HandleInputCommand(EICInputCommand::Attack,0);
        bGamepadAttackHeld=Pressed;return true;
    }
    if(!Pressed){if(Mapped)ReleaseInputCommand(Binding.Command,Binding.Slot);return Mapped;}
    const auto* Settings=UICGameUserSettings::Get();int32 Face=INDEX_NONE;
    for(int32 I=0;I<4;++I)if(Key==Settings->GamepadFaceKey(I)){Face=I;break;}
    if(HasTargetSelection())
    {
        if(Face==3){HandleInputCommand(EICInputCommand::Confirm,0);return true;}
        if(Face==2){HandleInputCommand(EICInputCommand::Menu,0);return true;}
    }
    if(Face!=INDEX_NONE&&bGamepadModifier&&CanHandleGameplayInput())
    {
        bGamepadChordUsed=true;if(PlayerPawn)PlayerPawn->bSprintHeld=false;
        HandleInputCommand(Face==0?EICInputCommand::Skill:EICInputCommand::CompanionSkill,Face==0?0:Face-1);return true;
    }
    if(Mapped&&Binding.Command==EICInputCommand::Menu){HandleInputCommand(Binding.Command,Binding.Slot);return true;}
    if(!CanHandleGameplayInput())return false;
    // dev has no separate ClearTarget Input Action; preserve this contextual shortcut.
    if(Key==EKeys::Gamepad_RightThumbstick){HandleInputCommand(EICInputCommand::ClearTarget,0);return true;}
    if(Mapped){HandleInputCommand(Binding.Command,Binding.Slot);return true;}
    return false;
}

