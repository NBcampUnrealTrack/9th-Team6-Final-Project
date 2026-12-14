// 플레이어의 입력과 캐릭터·UI·게임 상태를 잇는 중심 컨트롤러입니다.
// 대화, 저장, 이동 같은 세부 동작은 같은 클래스의 역할별 파일로 나뉘어 있습니다.

#pragma once
#include "CoreMinimal.h"
#include "Debug/ICLog.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/Types/ICPlayerItemTypes.h"
#include "Life/Survival/ICPlayerSurvival.h"
#include "World/State/ICStateParticipant.h"
#include "Input/ICInputTypes.h"
#include "Interaction/ICInteractionPrompt.h"
#include "Data/Rows/NPC/ICDialoguePresentationRow.h"
#include "ICPlayerController.generated.h"

class AICInteractionActor;
class AICPlayerHouse;
class AICNPCBase;
class AICDroppedItem;
class ACameraActor;
class AICRanchAnimal;
class UICChestPresentationComponent;
class UICCraftingComponent;
class UICInventoryComponent;
class UICGameplayWidget;
class UICDeathWidget;
class UICQuestTrackerWidget;
class UICNPCDialogueWidget;
class UICMainMenuWidget;
class UICCharacterCreateWidget;
class UICSaveLoadWidget;
class UICSettingsWidget;
class UICLoadingWidget;
class UICMapWidget;
class UICPlayerHouseWidget;
class UICWorldStateSubsystem;
class UICTimeSubsystem;
class UICSaveSubsystem;
class UInputMappingContext;
class UMeshComponent;
class UMaterialInterface;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPlayerCombatRequest,FName,Action,int32,Slot);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPlayerInitialized,FName,JobID,FName,FirstSkillID);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FPlayerStatElixirApplied,FName,TargetID,EPlayerMainStat,Stat,int32,Amount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPlayerExhaustionChanged,bool,bExhausted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPlayerSleepRequested,int32,GameMinutes);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPlayerEquipmentStatsChanged,FPlayerEquipmentStats,Stats);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FICMenuChanged,const FString&,Menu);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FICNoticeChanged,const FString&,Notice);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FICSaveSessionChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FICFishingInputRequested);

UCLASS(Blueprintable)
class ISEKAICLASS_API AICPlayerController : public APlayerController, public IICStateParticipant
{
    GENERATED_BODY()
public:
    friend class UICPlayerLifeComponent;
    TWeakObjectPtr<UICChestPresentationComponent> ActiveChestPresentation;
    void CloseChestPresentation();
    friend class FICNPCInteractionCameraCheck;
    AICPlayerController();
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|UI") TSubclassOf<UICSaveLoadWidget> SaveLoadWidgetClass;
    UPROPERTY(BlueprintAssignable,Category="IC|Session") FICSaveSessionChanged OnSaveSessionChanged;
    UFUNCTION(BlueprintCallable,Category="IC|Session") void SelectSessionSlot(int32 Slot);
    UFUNCTION(BlueprintCallable,Category="IC|Session") void RequestLoadPlayer();
    UFUNCTION(BlueprintPure,Category="IC|Session") FString GetSessionMenu() const;
    UFUNCTION(BlueprintPure,Category="IC|Session") int32 GetSelectedSessionSlot() const;
    int32 GetPendingSessionSlot() const { IC_TRACE_FUNCTION();return ModalSlot; }
    void SetSessionGameplayMap(TSoftObjectPtr<UWorld> Map) { IC_TRACE_FUNCTION();SessionGameplayMap=Map; }
    bool HandleSessionKey(const FKey& Key,bool bRepeat=false);
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="IC|Main Menu")
    TSubclassOf<UICMainMenuWidget> MainMenuWidgetClass;
    UFUNCTION(BlueprintPure, Category="IC|Main Menu")
    bool IsMainMenuLevel() const;
    UFUNCTION(BlueprintCallable, Category="IC|Main Menu")
    bool ContinueLatestSave();
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|New Game") FName NewGameDefinitionID=TEXT("CFG_NEWGAME_001");
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="UI")
    TSubclassOf<UICCharacterCreateWidget> CharacterCreateWidgetClass;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|UI") TSubclassOf<UICGameplayWidget> GameplayWidgetClass;
    UPROPERTY(EditDefaultsOnly, Category="IC|UI") TSoftClassPtr<UICQuestTrackerWidget> QuestTrackerWidgetClass;
    UPROPERTY(EditDefaultsOnly, Category="IC|UI") TSubclassOf<UICNPCDialogueWidget> DialogueWidgetClass;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|Input") TObjectPtr<UInputMappingContext> DefaultMappingContext;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|Input") TSoftObjectPtr<UInputMappingContext> GamepadMappingContext = TSoftObjectPtr<UInputMappingContext>(FSoftObjectPath(TEXT("/Game/IsekaiClass/Input/Contexts/IMC_Gamepad.IMC_Gamepad")));
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|Input") int32 MappingPriority=0;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|Input") TObjectPtr<UInputAction> MoveAction;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|Input") TObjectPtr<UInputAction> LookAction;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|Input") TArray<FICInputCommandBinding> CommandActions;
    UPROPERTY(BlueprintAssignable, Category="IC|Fishing") FICFishingInputRequested OnFishingRequested;
    UFUNCTION(BlueprintCallable, Category="IC|Fishing") void RequestFishing();
    UFUNCTION(BlueprintCallable, Category="IC|Fishing") void RequestFishingRod();
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|Dialogue") TSoftObjectPtr<UDataTable> DialoguePresentationTable;
    UFUNCTION(BlueprintPure,Category="IC|Dialogue") FICDialoguePresentationRow GetDialoguePresentation() const;
    UFUNCTION(BlueprintPure,Category="IC|Dialogue") bool IsLiveNPCDialogue() const;
    void FocusDialogueCameraOnPlayer(bool bFocusPlayer);
    void SetDialogueCinematicActive(bool bActive);
    bool ForwardDialogueMovementKey(FKey Key,bool Pressed);
    UFUNCTION(BlueprintPure, Category="IC|Input") bool HasTargetSelection() const { return !PendingItem.IsNone() || !PendingSkill.IsNone(); }
    UFUNCTION(BlueprintCallable, Category="IC|Input") bool SelectTarget(FName CharacterID);
    UFUNCTION(BlueprintCallable, Category="IC|Input") void ConfirmSelectedTarget();
    UFUNCTION(BlueprintPure, Category="IC|Weapons") FName GetCurrentWeaponSkill() const;
    UFUNCTION(BlueprintPure, Category="IC|Weapons") double GetCurrentWeaponSkillCooldown() const;
    UFUNCTION(BlueprintCallable, Category="IC|Weapons") bool EquipWeaponSkill(EICWeaponFamily Family, FName SkillID);
    UPROPERTY(BlueprintAssignable,Category="IC|UI") FICMenuChanged OnMenuChanged;
    UPROPERTY(BlueprintAssignable,Category="IC|UI") FICNoticeChanged OnNoticeChanged;
    virtual void BeginPlay() override;
    virtual void SetViewTarget(AActor* NewViewTarget, FViewTargetTransitionParams TransitionParams = FViewTargetTransitionParams()) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void SetupInputComponent() override;
    virtual bool InputKey(const FInputKeyEventArgs& Args) override;
    bool TogglePhotoMode();
    bool bPhotoMode = false;
    UFUNCTION(BlueprintPure,Category="IC|Input") bool IsUsingGamepad() const;
    bool RouteGameplayGamepadKey(FKey Key,bool Pressed);
    virtual void FlushPressedKeys() override;
    void RefreshUserInputMapping();
    const UInputMappingContext* GetKeyboardInputMapping() const;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual void UpdateHiddenComponents(const FVector& ViewLocation, TSet<FPrimitiveComponentId>& HiddenComponents) override;
    virtual void OnPossess(APawn* InPawn) override;
    virtual void OnUnPossess() override;
    virtual void ReceivedPlayer() override;
    UPROPERTY(BlueprintAssignable) FPlayerCombatRequest OnCombatRequest;
    UPROPERTY(BlueprintAssignable) FPlayerInitialized OnPlayerInitialized;
    UPROPERTY(BlueprintAssignable) FPlayerStatElixirApplied OnStatElixirApplied;
    UPROPERTY(BlueprintAssignable) FPlayerExhaustionChanged OnExhaustionChanged;
    UPROPERTY(BlueprintAssignable) FPlayerSleepRequested OnSleepRequested;
    UPROPERTY(BlueprintAssignable) FPlayerEquipmentStatsChanged OnEquipmentStatsChanged;

    UPROPERTY(BlueprintReadOnly) FString PlayerName;
    UPROPERTY(BlueprintReadOnly) int32 Preset=0;
    UPROPERTY(BlueprintReadOnly) int32 Job=0;
    UPROPERTY(BlueprintReadOnly) FName FirstSkill;
    UPROPERTY(BlueprintReadOnly) bool bCreated=false;
    UPROPERTY(BlueprintReadOnly) bool bInCombat=false;
    UPROPERTY(BlueprintReadWrite) bool bInDialogue=false;
    UPROPERTY(BlueprintReadWrite) bool bInEvent=false;
    UPROPERTY(BlueprintReadOnly) FPlayerSurvivalState Survival;
    UFUNCTION(BlueprintPure, Category="IC|Survival") int32 GetDisplayedSP() const { IC_TRACE_FUNCTION(); return FMath::FloorToInt(FMath::Max(0.f,Survival.SP)); }
    UFUNCTION(BlueprintPure, Category="IC|Survival") int32 GetDisplayedMaxSP() const { IC_TRACE_FUNCTION(); return FMath::FloorToInt(FMath::Max(0.f,Survival.MaxSP)); }
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Survival") float SleepSPRecoveryPerGameMinute=1.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Survival") float ExhaustedMoveSpeedMultiplier=0.65f;
    UPROPERTY(BlueprintReadOnly) FPlayerMainStats MainStats;
    UPROPERTY(BlueprintReadOnly) int32 Gold=200;
    UPROPERTY(BlueprintReadOnly) int32 SelectedSaveSlot=1;
    UPROPERTY(BlueprintReadOnly) int32 SelectedLoadSlot=0;
    UPROPERTY(BlueprintReadOnly) TArray<FICSaveSlotInfo> SaveSlots;
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") FString ModalText;
    UPROPERTY(Transient,BlueprintReadOnly,Category="IC|UI") FText ModalDisplayText;
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") FString InteractionHint;
    TArray<FICInteractionPrompt> InteractionPrompts;
    FText InteractionPromptKey;
    FText InteractionPromptSwitchHint;
    UFUNCTION(BlueprintPure,Category="IC|Input") FString MenuCancelLabel() const;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="IC|Items") TSubclassOf<AICDroppedItem> DroppedItemClass;
    bool IsQuitAfterSave() const { IC_TRACE_FUNCTION(); return bExitAfterSave; }
    UFUNCTION(BlueprintCallable,Category="IC|Session") void OpenSaveMenu(bool bQuitAfter=false);
    UFUNCTION(BlueprintCallable,Category="IC|Session") void OpenLoadMenu();
    UFUNCTION(BlueprintCallable,Category="IC|Session") void CloseSessionMenu();
    UFUNCTION(BlueprintCallable,Category="IC|Session") void RequestManualSave();
    UFUNCTION(BlueprintCallable,Category="IC|Session") void RequestCreatePlayer();
    UFUNCTION(BlueprintCallable,Category="IC|Session") void RequestQuit();
    UFUNCTION(BlueprintCallable,Category="IC|Session") void RequestDelete(bool bLegacy=false);
    UFUNCTION(BlueprintCallable,Category="IC|Session") void ConfirmModal(bool bAccept);
    UFUNCTION(BlueprintCallable,Category="IC|Session") void QuitWithoutSave();
    void FinishSessionSave(int32 Slot,bool bSuccess);
    AICInteractionActor* FindInteractionTarget(TArray<AActor*>* Candidates = nullptr) const;
    AICNPCBase* FindNPCInteractionTarget(TArray<AActor*>* Candidates = nullptr) const;
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") FString Menu=TEXT("Create");
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") FString Notice;
    UPROPERTY(Transient,BlueprintReadOnly,Category="IC|UI") FText NoticeDisplayText;
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") FName OpenStorage;
    UPROPERTY(Transient,BlueprintReadOnly,Category="IC|UI") TObjectPtr<class UICStorageWidget> StorageScreen;
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") FName ActiveStation;
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") FName ActiveWorkAnchor;
    UFUNCTION() void ProductionChanged(FGuid JobID,const FString& Message);
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") FName PendingItem;
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") FName PendingSkill;
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") FName PendingTargetID;
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") int32 PendingQuick=INDEX_NONE;
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") int32 SelectedBag=INDEX_NONE;
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") int32 SelectedStorage=INDEX_NONE;
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") int32 MoveFrom=INDEX_NONE;
    UPROPERTY(BlueprintReadOnly,Category="IC|UI") int32 PendingPartyKey=INDEX_NONE;
    bool bDirty=true;
    UPROPERTY(Transient,BlueprintReadOnly,Category="IC|UI") TObjectPtr<UICGameplayWidget> Screen;
    UPROPERTY(Transient,BlueprintReadOnly,Category="IC|UI") TObjectPtr<UICDeathWidget> DeathScreen;
    UPROPERTY(Transient) TObjectPtr<UICQuestTrackerWidget> QuestTrackerScreen;
    UPROPERTY(Transient) TObjectPtr<UICNPCDialogueWidget> DialogueScreen;
    UPROPERTY(Transient) TObjectPtr<UICSettingsWidget> SettingsScreen;
    UPROPERTY(Transient,BlueprintReadOnly,Category="IC|UI") TObjectPtr<UICCharacterCreateWidget> CharacterCreateScreen;
    UFUNCTION(BlueprintPure,Category="IC|Systems") UICInventoryComponent* GetInventory() const;
    UFUNCTION(BlueprintPure,Category="IC|Systems") UICCraftingComponent* GetCrafting() const;
    UFUNCTION(BlueprintPure,Category="IC|Systems") UICWorldStateSubsystem* GetWorldState() const;
    UFUNCTION(BlueprintPure,Category="IC|Systems") UICTimeSubsystem* GetTime() const;
    UFUNCTION(BlueprintPure,Category="IC|Systems") UICSaveSubsystem* GetSaves() const;
    UFUNCTION(BlueprintPure) FICCharacterState GetPlayerSnapshot() const;
    UFUNCTION(BlueprintPure,Category="IC|Creation") bool CanEditCreation() const { IC_TRACE_FUNCTION(); return !bCreated && !bInitialSavePending; }
    UFUNCTION(BlueprintPure,Category="IC|Creation") bool CanSubmitCreation() const;

    bool DebugCreatePlayer();
    UFUNCTION(BlueprintCallable,Category="IC|Creation") void RetryNewGame();
    bool ValidateCreationRequest(FString& OutReason) const;
    void ReportCreationFailure(const FString& Reason);
    UFUNCTION(BlueprintCallable) void SetCombatState(bool Active);
    UFUNCTION(BlueprintCallable) void SetFinalMoveSpeed(float Speed);
    UFUNCTION(BlueprintCallable,Category="IC|Player") bool SetGold(int32 Amount);
    UFUNCTION(BlueprintPure,Category="IC|Player") bool IsDead() const { IC_TRACE_FUNCTION(); return bDead; }
    UFUNCTION(BlueprintCallable) void PlayerDied();
    UFUNCTION(BlueprintCallable) float ConsumeProductionSP(float Amount);
    UFUNCTION() void HandlePlaySecondsAdvanced(double Seconds);
    UFUNCTION(BlueprintCallable) bool Sleep();
    bool SleepForGameMinutes(int32 Minutes);
    UFUNCTION(BlueprintCallable) bool CraftRecipe(FName RecipeID);
    UFUNCTION(BlueprintCallable) void OpenContainer(FName ContainerID,bool bPlayerHome,bool bAccessGranted);
    UFUNCTION(BlueprintCallable,Category="IC|Input") void HandleInputCommand(EICInputCommand Command,int32 Slot=0);
    UFUNCTION(BlueprintPure,Category="IC|Combat") class AICCharacterBase* GetLockedCombatTarget() const;
    UFUNCTION(BlueprintPure,Category="IC|Combat") class AICCharacterBase* GetHUDCombatTarget() const;
    UFUNCTION(BlueprintPure,Category="IC|Combat") class AICEnemyBase* GetHUDBossTarget() const;
    void NotifyPlayerHitEnemy(class AICCharacterBase* Target);
    UFUNCTION(BlueprintCallable,Category="IC|Input") void ReleaseInputCommand(EICInputCommand Command,int32 Slot=0);
    UFUNCTION(BlueprintCallable,Category="IC|UI") void ExecuteUI(const FString& Command,int32 Index=0);
    UFUNCTION(BlueprintCallable,Category="IC|UI") void SetMenu(const FString& NewMenu);
    void OpenPortalMap(FName WarpID, bool bRevealDiscovery=false);
    UFUNCTION(BlueprintCallable, Category="IC|House") bool OpenPlayerHouse(AICPlayerHouse* House);
    bool IsAimingHouseBuild() const;
    void RotateHouseCamera(const FVector2D& MouseDelta);
    void MoveDuringHouseBuild(const FVector2D& Axis);
    void ZoomHouseCamera(float WheelDelta);
    UFUNCTION(BlueprintCallable,Category="IC|UI") void Show(const FString& Text);
    void ShowLocalized(const FText& Text);
    void ShowHungerBubble();
    UFUNCTION(BlueprintCallable,Category="IC|Session") bool SavePlayer();
    bool AutoSavePlayer();
    UFUNCTION(BlueprintCallable,Category="IC|Session") bool LoadPlayer();
    UFUNCTION(BlueprintCallable,Category="IC|Items") void BeginItem(FName ID,int32 Quick=-1);
    UFUNCTION(BlueprintCallable,Category="IC|Items") void ConfirmTarget(FName TargetID);
    /** Atomic item use shared by quick slots and the inventory's party picker. */
    UFUNCTION(BlueprintCallable,Category="IC|Items") bool UseInventoryItem(FName ItemID,FName TargetID,FText& Reason);
    UFUNCTION(BlueprintPure,Category="IC|Items") double GetItemCooldown(FName ItemID) const;
    UFUNCTION(BlueprintCallable,Category="IC|Items") void ConfirmPartyTarget(int32 Slot);
    void SyncSaveSafety();
    void RefreshSaveSlots();
    UFUNCTION() void InventoryChanged();
    UFUNCTION() void InventoryMessage(const FText& Message);
    UFUNCTION() void InventoryLootResult(FName ItemID,int32 Accepted,int32 Overflow);
    UFUNCTION() void SynchronizeDrops();
    UFUNCTION() void CharacterChanged(FName ID);
    UFUNCTION() void ClockChanged();
    UFUNCTION() void SaveStarted(int32 Slot);
    UFUNCTION() void SaveFinished(int32 Slot,bool bSuccess,const FString& Message);
    virtual bool ReadLiveState_Implementation(FName CharacterId,FICCharacterState& Snapshot) const override;
    virtual bool FlushToWorldState_Implementation(UICWorldStateSubsystem* WorldState) override;
    virtual bool CanRestoreWorldState_Implementation(const FICWorldState& Candidate) const override;
    virtual void RestoreFromWorldState_Implementation(const FICWorldState& Candidate) override;
private:
    UPROPERTY(Transient) TObjectPtr<class UICHungerBubble> HungerBubble;
    TWeakObjectPtr<APawn> HungerBubblePawn;
    double HungerBubbleExpiresAt = 0.0;
    void UpdateHungerBubble();
    friend class UICGatheringSubsystem;
    friend class UICGameplayWidget;
    TSoftObjectPtr<UWorld> SessionGameplayMap;
    UPROPERTY(Transient) TObjectPtr<UICSaveLoadWidget> SessionSaveLoadScreen;
    bool LoadSelectedSessionSlot(bool bContinue = false);
    void ExecuteCombatInput(FName Action,int32 Slot);
    void SelectCombatTarget(bool Next);
    void BeginSkillTarget(class AICCharacterBase* Caster, FName SkillID);
    TWeakObjectPtr<class AICCharacterBase> PendingSkillCaster;
    FString LastEquipmentKey;
    TWeakObjectPtr<class AICCharacterBase> CombatTarget;
    TWeakObjectPtr<class AICCharacterBase> LastAttackedHUDTarget;
    double AttackedHUDTargetUntil = 0;
    /** 보스전 중 HP 바를 계속 띄울 보스. 죽거나 귀환하거나 멀어질 때까지 유지한다. */
    mutable TWeakObjectPtr<class AICEnemyBase> StickyHUDBoss;
    mutable double NextHUDBossScanAt = 0.;
    double TargetOccludedAt=-1;
    UFUNCTION() void CombatCacheChanged();
    void InitializeMainMenu();
    UPROPERTY(Transient)
    TObjectPtr<UICMainMenuWidget> MainMenuWidget;
    UPROPERTY(Transient) TObjectPtr<UICLoadingWidget> LoadingScreen;
    UPROPERTY(Transient) TObjectPtr<UICMapWidget> MapScreen;
    FName PortalMapSource;
    bool bRevealPortalDiscovery=false;
    FString SaveReturnMenu;
    FString SettingsReturnMenu;
    FString LoadReturnMenu=TEXT("Create");
    FString QuitReturnMenu;
    FString ModalReturnMenu;
    FString ModalAction;
    int32 ModalSlot=INDEX_NONE;
    bool bExitAfterSave=false;
    bool bQuitAfterWrite=false;
    bool bSessionClosing=false;
    void ShowModal(const FString& Action,const FString& Text,int32 Slot=INDEX_NONE);
    void ShowModal(const FString& Action,const FText& Text,int32 Slot=INDEX_NONE);
    void CompleteQuit();
    bool bItemTransactionInProgress=false;
    bool bDead=false;
    bool bInitialSavePending=false;
    bool bLastExhausted=false;
    void CreatePlayer();
    void FlushWorldState();
    UPROPERTY() TObjectPtr<UICPlayerHouseWidget> HouseScreen;
    UPROPERTY() TObjectPtr<AICPlayerHouse> ActiveHouse;
    UPROPERTY(Transient) TObjectPtr<ACameraActor> HouseCamera;
    TWeakObjectPtr<ACharacter> HouseCameraPawn;
    FVector HouseCameraFocus = FVector::ZeroVector;
    FRotator HouseCameraRotation = FRotator::ZeroRotator;
    FVector2D HouseCameraPan = FVector2D::ZeroVector;
    float HouseCameraDistance = 0;
    float HouseCameraZoomTarget = 0;
    uint8 HousePreviousMovement = 0;
    uint8 HousePreviousCustomMovement = 0;
    bool BeginHouseCamera();
    void UpdatePhotoCamera();
    UPROPERTY(Transient) TObjectPtr<ACameraActor> PhotoCamera;
    TWeakObjectPtr<AActor> PhotoPreviousView;
    TSet<FKey> PhotoHeldKeys;
    double PhotoLastUpdate = 0.0;
    bool bPhotoPreviousPausedTick = false;
    void UpdateHouseCamera(float DeltaSeconds);
    void EndHouseCamera();
    void CancelTarget();
    void Interact();
    void RefreshInteractionPrompts(bool bCanInteract);
    TArray<AActor*> GetInteractionChoices() const;
    double NextInteractionPromptUpdate = 0.0;
    bool bInteractionPromptsEnabled = false;
    TWeakObjectPtr<AActor> SelectedInteraction;
    void UpdateInteractionGlow(AActor* Target);
    TWeakObjectPtr<AActor> GlowTarget;
    TArray<TWeakObjectPtr<UMeshComponent>> GlowMeshes;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> InteractionGlowMaterial;
    bool bTriedInteractionGlowMaterial = false;
    bool bInteractionPinned = false;
    AICRanchAnimal* FindRanchInteractionTarget(TArray<AActor*>* Candidates = nullptr) const;
    void OpenNPCDialogue(AICNPCBase* NPC);
    void BeginNPCDialogueCamera(AICNPCBase* NPC);
    void UpdateNPCDialogue(float DeltaSeconds);
    void EndNPCDialogueCamera();
    void SetDialogueHiddenActor(AActor* ActorToHide);
    TWeakObjectPtr<AICNPCBase> DialogueNPC;
    bool bDialogueCameraOnPlayer = false;
    bool bDialogueCinematicActive = false;
    UPROPERTY(Transient) TObjectPtr<ACameraActor> NPCDialogueCamera;
    UPROPERTY(Transient) TArray<TObjectPtr<AActor>> DialogueHiddenActors;
    TWeakObjectPtr<AActor> DialoguePreviousViewTarget;

    UFUNCTION()
    void HandleNPCInteractionStarted(AICNPCBase* NPC, AICPlayerController* Requester, FName ServiceID);
    TMap<FGuid,TWeakObjectPtr<AICDroppedItem>> DropActors;
    void UpdateGamePhase();
    void TryInitializeGameplay();
    void BindPawnSystems();
    void UnbindPawnSystems();
    void UpdateScreens();
    void ApplyInputMapping();
    void RemoveInputMapping();
    void Move(const FInputActionValue& Value);
    void StopMove(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void ZoomCamera(const FInputActionValue& Value);
    UPROPERTY(Transient) TObjectPtr<UInputAction> CameraZoomAction;
    UPROPERTY(Transient) TObjectPtr<UInputMappingContext> CameraMappingContext;
    bool bCameraLockOn=false;
    bool bExplicitCombatTarget=false;
    bool bLastInputGamepad=false,bGamepadModifier=false,bGamepadChordUsed=false,bGamepadAttackHeld=false,bTargetStickLatched=false;
    bool RouteGamepadButton(FKey Key,bool Pressed);
    void CancelInputCommand(EICInputCommand Command,int32 Slot);
    void ResetHeldInput();
    bool CanHandleGameplayInput() const;
    bool CanMoveAndLook() const;
    void ApplyLookInput(const FVector2D& Axis);
    bool bGameplayInitialized=false;
    UPROPERTY(Transient) TObjectPtr<UICInventoryComponent> BoundInventory;
    UPROPERTY(Transient) TObjectPtr<UInputMappingContext> AppliedMappingContext;
    UPROPERTY(Transient) TObjectPtr<UInputMappingContext> UserMappingContext;
};
