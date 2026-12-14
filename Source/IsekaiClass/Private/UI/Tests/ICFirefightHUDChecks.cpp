// 전투 HUD가 실제 전투 상태에 맞는 정보를 표시하는지 확인합니다.
// 체력과 대상 상태 같은 입력을 바꿔 필요한 표시가 나오는지 검사합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Time/ICTimeSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "UI/Gameplay/ICCharacterStatusWidget.h"
#include "UI/Gameplay/ICGameplayWidget.h"
#include "UI/Map/ICMapWidget.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "World/ICTreasureChest.h"
#include "NPC/Character/ICNPCBase.h"
#include "GameFramework/Actor.h"
#include "Components/TextBlock.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Components/ProgressBar.h"
#include "Components/HorizontalBox.h"
#include "Components/Border.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/WidgetComponent.h"
#include "Blueprint/WidgetTree.h"
#include "WidgetBlueprint.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICItemHUDCooldownCheck,"IC.UI.Firefight.ItemCooldownTransaction",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICItemHUDCooldownCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();World->InitializeActorsForPlay(FURL(),false);
    auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();auto* Time=GI->GetSubsystem<UICTimeSubsystem>();
    FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("HUD cooldown");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");
    FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;Player.HP=20;Initial.Characters.Add(Player.CharacterId,Player);
    TestTrue(TEXT("Restore isolated state"),State->RestoreState(Initial));
    auto* PC=World->SpawnActor<AICPlayerController>();auto* Pawn=World->SpawnActor<AICPlayerCharacter>();PC->Possess(Pawn);PC->bCreated=true;
    auto* Bag=Pawn->Inventory.Get();Bag->BindWorldState(State);const FName Potion=TEXT("ITM_CONS_001");Bag->AddItem(Potion,4,false);
    const int32 Slot=Bag->GetSnapshot().Bag.Slots.IndexOfByPredicate([&](const auto& I){return I.ItemID==Potion;});
    Bag->BindQuickSlot(0,Slot);Bag->BindQuickSlot(1,Slot);FText Reason;
    // An ineffective use must neither consume nor start a cooldown.
    State->SetVitals(Player.CharacterId,100,100,100);
    TestFalse(TEXT("Full HP rejects use"),PC->UseInventoryItem(Potion,Player.CharacterId,Reason));
    TestEqual(TEXT("Failure starts no cooldown"),PC->GetItemCooldown(Potion),0.);
    State->SetVitals(Player.CharacterId,20,100,100);
    TestTrue(TEXT("First potion succeeds"),PC->UseInventoryItem(Potion,Player.CharacterId,Reason));
    const double Remaining=PC->GetItemCooldown(Potion);TestTrue(TEXT("DT starts five seconds"),FMath::IsNearlyEqual(Remaining,5.));
    const auto After=State->ExportState();const auto Clock=Time->GetClock();
    TestFalse(TEXT("Repeated inventory use cannot bypass quick slot cooldown"),PC->UseInventoryItem(Potion,Player.CharacterId,Reason));
    TestEqual(TEXT("Rejected repeat consumes nothing"),Bag->CountItem(Potion),3);
    TestEqual(TEXT("Both slots share one item ID"),After.Inventory.QuickSlots[0],After.Inventory.QuickSlots[1]);
    Time->SetRunning(true);Time->SetMenuPaused(true);Time->AdvanceClock(2,false);
    TestEqual(TEXT("Menu pause preserves remaining cooldown"),PC->GetItemCooldown(Potion),Remaining);
    Time->SetMenuPaused(false);Time->AdvanceClock(5.1,false);
    TestEqual(TEXT("Play time expires cooldown"),PC->GetItemCooldown(Potion),0.);
    TestTrue(TEXT("Potion succeeds again after expiry"),PC->UseInventoryItem(Potion,Player.CharacterId,Reason));
    // Serialized world state is the same path used by saves; loading cannot reset the timer.
    TArray<uint8> Bytes;FMemoryWriter Writer(Bytes);FObjectAndNameAsStringProxyArchive Save(Writer,false);Save.ArIsSaveGame=true;
    auto Stored=After;FICWorldState::StaticStruct()->SerializeItem(Save,&Stored,nullptr);
    FICWorldState Reloaded;FMemoryReader Reader(Bytes);FObjectAndNameAsStringProxyArchive Load(Reader,true);Load.ArIsSaveGame=true;
    FICWorldState::StaticStruct()->SerializeItem(Load,&Reloaded,nullptr);
    Time->RestoreClock(Clock);TestTrue(TEXT("Restore serialized state"),State->RestoreState(Reloaded));
    TestTrue(TEXT("Reload keeps cooldown"),FMath::IsNearlyEqual(PC->GetItemCooldown(Potion),Remaining));
    TestFalse(TEXT("Reload cannot consume another potion immediately"),PC->UseInventoryItem(Potion,Player.CharacterId,Reason));
    GI->Shutdown();World->DestroyWorld(false);return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICFirefightPresentationCheck,"IC.UI.Firefight.ResourceSegmentsAndEffects",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICFirefightPresentationCheck::RunTest(const FString&)
{
    auto* Class=LoadClass<UICCharacterStatusWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_PlayerStatus.WBP_IC_PlayerStatus_C"));
    if(!TestNotNull(TEXT("Live status blueprint exists"),Class))return false;
    auto* Card=NewObject<UICCharacterStatusWidget>(GetTransientPackage(),Class);Card->Initialize();Card->TakeWidget();
    FICCharacterState State;State.HP=70;State.MaxHP=100;State.MP=50;State.MaxMP=100;State.SP=20;State.MaxSP=100;Card->UpdateVitals(State);
    TestEqual(TEXT("First MP segment is full at half MP"),CastChecked<UProgressBar>(Card->GetWidgetFromName(TEXT("BAR_MP1")))->GetPercent(),1.f);
    TestEqual(TEXT("Second MP segment is half at half MP"),CastChecked<UProgressBar>(Card->GetWidgetFromName(TEXT("BAR_MP2")))->GetPercent(),.5f);
    TestEqual(TEXT("Last MP segment is empty at half MP"),CastChecked<UProgressBar>(Card->GetWidgetFromName(TEXT("BAR_MP3")))->GetPercent(),0.f);
    Card->UpdateSkillCooldown(true,0,5);
    TestEqual(TEXT("Portrait cooldown remains visible"),Card->GetWidgetFromName(TEXT("TXT_SkillCooldown"))->GetVisibility(),ESlateVisibility::HitTestInvisible);
    TestEqual(TEXT("Portrait visibly dims at cooldown start"),Card->GetWidgetFromName(TEXT("IMG_Portrait"))->GetRenderOpacity(),.3f);
    Card->UpdateSkillCooldown(true,1,0);
    TestEqual(TEXT("Portrait returns to full brightness when ready"),Card->GetWidgetFromName(TEXT("IMG_Portrait"))->GetRenderOpacity(),1.f);
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();
    TArray<FName> IDs;D->GetDefinitionIDs(EICDefinitionType::StatusEffect,IDs);
    if(TestTrue(TEXT("Existing effect definitions available"),IDs.Num()>=2))
    {
        for(int32 I=0;I<2;++I){auto& Effect=State.Combat.Effects.AddDefaulted_GetRef();Effect.InstanceID=FGuid::NewGuid();Effect.EffectID=IDs[I];Effect.ExpiresAtPlaySecond=I+2.;}
        FICWorldState World;Card->UpdateStatusEffects(State,World,D,0.);
        auto* Row=CastChecked<UPanelWidget>(Card->GetWidgetFromName(TEXT("StatusEffects")));
        auto VisibleChildren=[Row](){int32 Count=0;for(auto* Child:Row->GetAllChildren())if(Child->GetVisibility()!=ESlateVisibility::Collapsed)++Count;return Count;};
        TestEqual(TEXT("Each active effect has its own badge"),VisibleChildren(),2);
        Card->UpdateStatusEffects(State,World,D,2.5);TestEqual(TEXT("Only expired effect disappears"),VisibleChildren(),1);
        Card->UpdateStatusEffects(State,World,D,4.);TestEqual(TEXT("Last expired effect disappears"),VisibleChildren(),0);
        State.Combat.Effects.Reset();
        for(int32 I=0;I<6;++I){auto& Effect=State.Combat.Effects.AddDefaulted_GetRef();Effect.InstanceID=FGuid::NewGuid();Effect.EffectID=IDs[I%IDs.Num()];Effect.ExpiresAtPlaySecond=20.;Effect.bHarmful=I==5;}
        Card->UpdateStatusEffects(State,World,D,0.);
        TestEqual(TEXT("Player card has room for six status effects"),VisibleChildren(),6);
        Card->StatusIconCapacity=4;
        Card->UpdateStatusEffects(State,World,D,0.);
        TestEqual(TEXT("Player card follows its edited four-cell capacity"),VisibleChildren(),4);
        auto* Overflow=CastChecked<UBorder>(Card->GetWidgetFromName(TEXT("StatusOverflow")));
        TestEqual(TEXT("Overflow badge is visible"),Overflow->GetVisibility(),ESlateVisibility::HitTestInvisible);
        TestEqual(TEXT("Overflow badge summarizes hidden effects"),CastChecked<UTextBlock>(Card->GetWidgetFromName(TEXT("TXT_StatusOverflow")))->GetText().ToString(),FString(TEXT("+3")));
        Card->UpdateStatusEffects(State,World,D,21.);
        TestEqual(TEXT("Expired overflow effects clear the whole rail"),VisibleChildren(),0);
        TestEqual(TEXT("Overflow badge collapses when empty"),Overflow->GetVisibility(),ESlateVisibility::Collapsed);
    }
    TestEqual(TEXT("Map centre stays opaque"),UICMapWidget::MinimapOpacity({.5,.5}),1.f);
    TestEqual(TEXT("Map edge becomes fully transparent"),UICMapWidget::MinimapOpacity({0,.5}),0.f);
    TestTrue(TEXT("Map fades toward edge"),UICMapWidget::MinimapOpacity({.25,.5})>UICMapWidget::MinimapOpacity({.1,.5}));
    TestTrue(TEXT("Minimap keeps the player at its centre"),UICMapWidget::MinimapDisplayUV({.7,.3},{.7,.3},3.f).Equals(FVector2D(.5,.5)));
    TestTrue(TEXT("Minimap zoom maps nearby positions into view"),UICMapWidget::MinimapDisplayUV({.6,.5},{.5,.5},3.f).Equals(FVector2D(.8,.5)));
    TestTrue(TEXT("Minimap hides positions outside its zoom window"),UICMapWidget::MinimapDisplayUV({.9,.5},{.5,.5},3.f).Equals(FVector2D(1.7,.5)));
    auto* World=GI->GetWorld();GI->Shutdown();World->DestroyWorld(false);return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICMinimapWorldMarkerCheck,"IC.UI.Firefight.MinimapWorldMarkers",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICMinimapWorldMarkerCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();World->InitializeActorsForPlay(FURL(),false);
    auto* Monster=World->SpawnActorDeferred<AICEnemyBase>(AICEnemyBase::StaticClass(),FTransform::Identity);Monster->bInitializeWhenPlaced=false;Monster->FinishSpawning(FTransform::Identity);
    auto* Map=NewObject<UICMapWidget>(GI);Map->bMinimap=true;Map->RefreshMap();
    TestEqual(TEXT("Monster actors are tracked automatically"),Map->GetTrackedMonsterCount(),1);
    TestTrue(TEXT("Spawned monster is the tracked monster"),Map->Monsters.Contains(Monster));
    auto* Chest=World->SpawnActor<AICTreasureChest>();Chest->ChestID=TEXT("CH_R01_001");
    Map->RefreshMinimapMonsters();
    TestTrue(TEXT("A user-placed chest ID is automatically tracked"),Map->TreasureChests.Contains(Chest));
    Chest->Destroy();Map->RefreshMinimapMonsters();
    TestEqual(TEXT("Removed or unloaded chests stop being tracked"),Map->TreasureChests.Num(),0);
    GI->Shutdown();World->DestroyWorld(false);return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICFirefightTargetCheck,"IC.UI.Firefight.MonsterTargetLifecycle",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICFirefightTargetCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto& Context=*GEngine->GetWorldContextFromWorld(World);auto* Viewport=NewObject<UGameViewportClient>(GEngine);Context.GameViewport=Viewport;Viewport->Init(Context,GI,false);
    World->InitializeActorsForPlay(FURL(),false);
    auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();auto* Time=GI->GetSubsystem<UICTimeSubsystem>();
    FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("Target HUD");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");
    FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;Initial.Characters.Add(Player.CharacterId,Player);State->RestoreState(Initial);
    auto* PC=World->SpawnActor<AICPlayerController>();FString Error;PC->SetPlayer(GI->CreateLocalPlayer(0,Error,false));auto* Pawn=World->SpawnActor<AICPlayerCharacter>();PC->Possess(Pawn);PC->bCreated=true;PC->Menu.Empty();
    Pawn->EnableCombat(true,true);Pawn->InitializeState(Player.CharacterId);Pawn->SetActorLocation({0,0,100});PC->SetControlRotation(FRotator::ZeroRotator);
    auto* HUDClass=LoadClass<UICGameplayWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_GameHUD.WBP_GameHUD_C"));
    auto* HUD=CreateWidget<UICGameplayWidget>(PC,HUDClass);auto* Panel=HUD->GetWidgetFromName(TEXT("HUD_TargetInfo"));HUD->RefreshTargetInfo();
    TestEqual(TEXT("No target hides monster panel"),Panel->GetVisibility(),ESlateVisibility::Collapsed);
    FICDefinitionResult Lookup;
    const FName MonsterID(TEXT("MON_R01_001"));
    const auto* Monster=D->Find<FICMonsterRow>(MonsterID,Lookup);
    TArray<AICEnemyBase*> Enemies;
    if(TestNotNull(TEXT("Real ordinary monster definition is available"),Monster))
    {
        for(int32 I=0;I<2;++I)
        {
            FICSpawnSlotDefinition Slot;
            Slot.MonsterID=MonsterID;
            Slot.SpawnSlotIndex=I;
            const FTransform Origin(FRotator::ZeroRotator,FVector(400,I*180,100));
            auto* Enemy=World->SpawnActor<AICEnemyBase>(Monster->PawnClass.LoadSynchronous(),Origin);Enemies.Add(Enemy);
            TestTrue(TEXT("Enemy initializes real monster data"),Enemy->InitializeEnemy(TEXT("FIREFIGHT_HUD_TEST"),Slot,Origin));
        }
        FICAttackCapture Attack;Attack.Magnitude=10;
        auto* EnemyASC=Enemies[0]->GetICAbilitySystem();
        TestTrue(TEXT("Player hit applies actual damage"),EnemyASC->ApplyDamage(Attack,Pawn->GetICAbilitySystem(),false,false,false,false));
        TestEqual(TEXT("Player hit chooses monster HUD"),PC->GetHUDCombatTarget(),static_cast<AICCharacterBase*>(Enemies[0]));HUD->RefreshTargetInfo();
        TestEqual(TEXT("Ordinary enemies use the overhead display"),Panel->GetVisibility(),ESlateVisibility::Collapsed);
        const auto Snapshot=EnemyASC->Capture();
        Enemies[0]->Tick(0);
        auto* Overhead = Enemies[0]->HealthBar->GetUserWidgetObject();
        if (TestNotNull(TEXT("Overhead WBP is created"), Overhead))
        {
            const auto* Health = Cast<UProgressBar>(Overhead->GetWidgetFromName(TEXT("BAR_MonsterHP")));
            const auto* Name = Cast<UTextBlock>(Overhead->GetWidgetFromName(TEXT("TXT_MonsterName")));
            if (TestNotNull(TEXT("Overhead WBP has a health bar"), Health))
                TestEqual(TEXT("Target bar follows actual HP"), Health->GetPercent(), Snapshot.HP/Snapshot.MaxHP);
            TestTrue(TEXT("Overhead name resolves monster DT"), Name && !Name->GetText().IsEmpty());
        }
        Time->SetRunning(true);Time->SetMenuPaused(false);Time->AdvanceClock(8.1,false);
        TestNull(TEXT("Unselected hit target hides after delay"),PC->GetHUDCombatTarget());
        PC->HandleInputCommand(EICInputCommand::NextTarget);
        auto* First=PC->GetHUDCombatTarget();TestNotNull(TEXT("Tab selects an actual monster"),First);
        if (auto* Selected = Cast<AICEnemyBase>(First))
            TestTrue(TEXT("Selecting with Tab reveals the overhead bar"), Selected->ShouldShowHealthBar());
        PC->HandleInputCommand(EICInputCommand::NextTarget);
        TestTrue(TEXT("Tab switches monster data"),PC->GetHUDCombatTarget()!=First&&PC->GetHUDCombatTarget()!=nullptr);
        PC->HandleInputCommand(EICInputCommand::NextTarget);
        TestNull(TEXT("Full Tab cycle clears target"),PC->GetHUDCombatTarget());
        PC->NotifyPlayerHitEnemy(Enemies[0]);EnemyASC->SetVitals(0,0,0);HUD->RefreshTargetInfo();
        TestEqual(TEXT("Dead target hides panel"),Panel->GetVisibility(),ESlateVisibility::Collapsed);
    }
    for(auto* Enemy:Enemies)Enemy->Destroy();Pawn->ReleaseForLoad();GI->Shutdown();World->DestroyWorld(false);return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCompactHUDPlacementCheck,"IC.UI.HUD.CompactPlacement",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICCompactHUDPlacementCheck::RunTest(const FString&)
{
    auto* HUD=LoadObject<UWidgetBlueprint>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_GameHUD.WBP_GameHUD"));
    auto* Quick=LoadObject<UWidgetBlueprint>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_QuickSlots.WBP_IC_QuickSlots"));
    if(!TestNotNull(TEXT("HUD blueprint"),HUD)||!TestNotNull(TEXT("Quick-slot blueprint"),Quick))return false;
    auto* Menu=HUD->WidgetTree->FindWidget(TEXT("HUD_MenuHint"));
    auto* Quest=HUD->WidgetTree->FindWidget(TEXT("HUD_QuestTracker"));
    auto* Slots=HUD->WidgetTree->FindWidget(TEXT("HUD_QuickSlots"));
    auto* MenuSlot=Menu?Cast<UCanvasPanelSlot>(Menu->Slot):nullptr;
    const auto* MenuPaint = Cast<UBorder>(Menu);
    TestEqual(TEXT("ESC uses the watercolor wash and key glyph"),
        MenuPaint ? GetNameSafe(MenuPaint->Background.GetResourceObject()) : FString(),
        FString(TEXT("T_IC_HUD_MenuHintWatercolor")));
    auto* QuestSlot=Quest?Cast<UCanvasPanelSlot>(Quest->Slot):nullptr;
    auto* SlotsSlot=Slots?Cast<UCanvasPanelSlot>(Slots->Slot):nullptr;
    if(!TestNotNull(TEXT("Menu hint canvas slot"),MenuSlot)||!TestNotNull(TEXT("Quest canvas slot"),QuestSlot)||
       !TestNotNull(TEXT("Quick-slot canvas slot"),SlotsSlot))return false;
    for(auto* Slot:{MenuSlot,QuestSlot,SlotsSlot})
        TestTrue(TEXT("Right-side widget is anchored to the upper-right"),Slot->GetAnchors().Minimum.Equals(FVector2D(1,0)));
    TestTrue(TEXT("Quest is below menu"),QuestSlot->GetPosition().Y>=MenuSlot->GetPosition().Y+MenuSlot->GetSize().Y);
    TestTrue(TEXT("The initial quick-slot position clears the quest tracker"),
        SlotsSlot->GetPosition().Y >= QuestSlot->GetPosition().Y + QuestSlot->GetSize().Y);
    const auto* QuestBlueprint = Cast<UWidgetBlueprint>(Quest->GetClass()->ClassGeneratedBy);
    if (TestNotNull(TEXT("Quest tracker blueprint"), QuestBlueprint))
    {
        const auto* Title = Cast<UBorder>(QuestBlueprint->WidgetTree->FindWidget(TEXT("QuestTitlePlate")));
        const auto* TitleBox = Title ? Cast<USizeBox>(Title->GetContent()) : nullptr;
        if (TestNotNull(TEXT("Quest title size box"), TitleBox))
        {
            const FMargin Padding = Title->GetPadding();
            const float TitleHeight = TitleBox->GetHeightOverride() + Padding.Top + Padding.Bottom;
            TestEqual(TEXT("Title keeps the original height"), TitleHeight, 132.f);
            TestTrue(TEXT("Quick slots start below the title"),
                SlotsSlot->GetPosition().Y >= QuestSlot->GetPosition().Y + TitleHeight);
        }
        for (const FName Name : {FName(TEXT("QuestText")), FName(TEXT("QuestAdditionalText"))})
        {
            const auto* Objective = Cast<UTextBlock>(QuestBlueprint->WidgetTree->FindWidget(Name));
            if (TestNotNull(TEXT("Quest objective text"), Objective))
            {
                TestEqual(TEXT("Objectives use the rounded font"),
                    GetNameSafe(Objective->GetFont().FontObject.Get()), FString(TEXT("FONT_IC_QuestObjectiveJua")));
            }
        }
    }
    for(int32 Index=0;Index<4;++Index)
    {
        auto* Cell=Quick->WidgetTree->FindWidget(FName(*FString::Printf(TEXT("QuickSlot%d"),Index+1)));
        auto* Slot=Cell?Cast<UCanvasPanelSlot>(Cell->Slot):nullptr;
        if(TestNotNull(TEXT("Quick slot cell"),Slot))
        {
            TestEqual(TEXT("Cells share one column"),Slot->GetPosition().X,0.);
            TestEqual(TEXT("Cells are ordered vertically with comfortable spacing"),Slot->GetPosition().Y,Index*65.);
        }
    }
    TestNotNull(TEXT("Minimap retained"),HUD->WidgetTree->FindWidget(TEXT("HUD_Minimap")));
    TestNotNull(TEXT("Player status retained"),HUD->WidgetTree->FindWidget(TEXT("HUD_PlayerStatus")));
    auto* Group=HUD->WidgetTree->FindWidget(TEXT("HUD_Companions"));
    if(!TestNotNull(TEXT("Companion group retained"),Group))return false;
    auto* GroupBlueprint=Cast<UWidgetBlueprint>(Group->GetClass()->ClassGeneratedBy);
    auto* Stack=GroupBlueprint?Cast<UPanelWidget>(GroupBlueprint->WidgetTree->RootWidget):nullptr;
    auto* SharedCard=LoadClass<UICCharacterStatusWidget>(nullptr,
        TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_CompanionStatus.WBP_IC_CompanionStatus_C"));
    if(!TestNotNull(TEXT("Companion stack"),Stack)||!TestNotNull(TEXT("Shared companion card"),SharedCard))return false;
    TestEqual(TEXT("Companion stack has three slots"),Stack->GetChildrenCount(),3);
    for(int32 Index=0;Index<3;++Index)
    {
        const FName Name(*FString::Printf(TEXT("Companion%d"),3-Index));
        auto* Card=GroupBlueprint->WidgetTree->FindWidget(Name);
        if(TestNotNull(TEXT("Companion card"),Card))
        {
            TestEqual(TEXT("Slots use the same card class"),Card->GetClass(),SharedCard);
            TestEqual(TEXT("Slots build up from the player"),Stack->GetChildIndex(Card->GetParent()),Index);
        }
    }
    return !HasAnyErrors();
}
#endif
