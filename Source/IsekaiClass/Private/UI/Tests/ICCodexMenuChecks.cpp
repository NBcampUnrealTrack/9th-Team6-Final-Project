// 도감 메뉴가 프로젝트의 발견·획득 정보를 올바르게 표시하는지 검증합니다.
// 탭이나 검색을 바꿨을 때 표시되는 항목과 그림을 확인합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "UI/Codex/ICCodexMenuWidget.h"
#include "UI/Gameplay/ICGameMenuWidget.h"
#include "UI/Gameplay/ICGameplayWidget.h"
#include "UI/Framework/ICText.h"
#include "Codex/ICCodexSubsystem.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Save/ICSaveGame.h"
#include "Save/ICSaveSubsystem.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "UI/Gameplay/ICPartyMenuWidget.h"
#include "Components/Image.h"
#include "Components/Button.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextureRenderTarget2D.h"
#include "AssetCompilingManager.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "RenderingThread.h"
#include "Slate/WidgetRenderer.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SWindow.h"
#include "UI/Map/ICAtlasMapView.h"
#include "UI/Map/ICAtlasMapMask.h"
#include "World/ICTreasureChest.h"
#include "World/Warp/ICPartyWarpComponent.h"
#include "World/Warp/ICWarpStone.h"

namespace
{
bool SaveCapture(TArray<FColor>& Pixels, FIntPoint Size, const FString& Directory, const TCHAR* Name)
{
    for (auto& Pixel : Pixels) Pixel.A = 255;
    TArray64<uint8> PNG;
    FImageUtils::PNGCompressImageArray(Size.X, Size.Y, Pixels, PNG);
    return FFileHelper::SaveArrayToFile(PNG, *(Directory / FString(Name)));
}

bool CaptureWidget(const TSharedRef<SWidget>& Screen, FVector2D Size, const FString& Directory, const TCHAR* Name)
{
    FAssetCompilingManager::Get().FinishAllCompilation();
    FlushRenderingCommands();
    FWidgetRenderer Renderer(false);
    auto* Target = Renderer.DrawWidget(Screen, Size);
    if (!Target) return false;
    Renderer.DrawWidget(Target, Screen, Size, .1f);
    FlushRenderingCommands();
    TArray<FColor> Pixels;
    return Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels) &&
        SaveCapture(Pixels, FIntPoint(FMath::FloorToInt32(Size.X), FMath::FloorToInt32(Size.Y)), Directory, Name);
}

bool CaptureSlateMap(const TSharedRef<SWidget>& Screen, FVector2D Size, const FString& Directory, const TCHAR* Name)
{
    auto& Slate = FSlateApplication::Get();
    const auto Window = SNew(SWindow).ClientSize(Size).SizingRule(ESizingRule::FixedSize)
        .CreateTitleBar(false).FocusWhenFirstShown(false).AutoCenter(EAutoCenter::None)[Screen];
    Slate.AddWindow(Window);
    TArray<FColor> Pixels;
    FIntVector CaptureSize;
    const bool bCaptured = Slate.TakeScreenshot(Screen, Pixels, CaptureSize);
    Slate.DestroyWindowImmediately(Window);
    return bCaptured && SaveCapture(Pixels, FIntPoint(CaptureSize.X, CaptureSize.Y), Directory, Name);
}

bool CaptureAtlasCategory(UICCodexMenuWidget& Codex, bool bMap, const FString& Directory, const TCHAR* Name)
{
    const auto Screen = SNew(SBorder).Padding(18)
        .BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
        .BorderBackgroundColor(FLinearColor(.028f, .042f, .067f))[Codex.TakeWidget()];
    return bMap ? CaptureSlateMap(Screen, {1140, 620}, Directory, Name)
                : CaptureWidget(Screen, {1140, 620}, Directory, Name);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCodexMenuCheck,"IC.UI.CodexMenu",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICCodexMenuCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto& Context=*GEngine->GetWorldContextFromWorld(World);auto* Viewport=NewObject<UGameViewportClient>(GEngine);Context.GameViewport=Viewport;Viewport->Init(Context,GI,false);World->InitializeActorsForPlay(FURL(),false);
    auto* PC=World->SpawnActor<AICPlayerController>();FString Error;PC->SetPlayer(GI->CreateLocalPlayer(0,Error,false));auto* Player=World->SpawnActor<AICPlayerCharacter>();Player->EnableCombat(true,true);PC->Possess(Player);
    auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();auto* C=GI->GetSubsystem<UICCodexSubsystem>();
    FICWorldState Data;Data.bPlayerCreated=true;Data.PlayerName=TEXT("도감검증");Data.FirstSkill=TEXT("SKL_NPC_R01_005");FICCharacterState P;P.CharacterId=UICWorldStateSubsystem::PlayerId();P.Kind=EICCharacterKind::Player;P.UnlockedSkillIDs.Add(Data.FirstSkill);P.EquippedWeaponSkills.Add(EICWeaponFamily::Sword,NAME_None);Data.Characters.Add(P.CharacterId,P);
    TestTrue(TEXT("Initialize world"),State->RestoreState(Data));Player->InitializeState(P.CharacterId);Player->Inventory->BindWorldState(State);PC->bCreated=true;PC->Menu=TEXT("Pause");
    auto* Class=LoadClass<UICGameplayWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_GameHUD.WBP_GameHUD_C"));auto* HUD=Class?CreateWidget<UICGameplayWidget>(PC,Class):nullptr;auto* Menu=HUD?Cast<UICGameMenuWidget>(HUD->GetWidgetFromName(TEXT("GameMenu"))):nullptr;
    auto* UI=Menu?Cast<UICCodexMenuWidget>(Menu->GetWidgetFromName(TEXT("CodexContent"))):nullptr;
    if(TestNotNull(TEXT("Separate codex WBP embedded in menu"),UI))
    {
        const auto Slate=HUD->TakeWidget();Menu->SelectTab(TEXT("Codex"));
        auto* Detail=CastChecked<UICCodexPopupWidget>(UI->GetWidgetFromName(TEXT("DetailPopup")));auto* Notice=CastChecked<UICCodexPopupWidget>(UI->GetWidgetFromName(TEXT("NoticePopup")));auto* Confirm=CastChecked<UICCodexPopupWidget>(UI->GetWidgetFromName(TEXT("ConfirmPopup")));auto* Targets=CastChecked<UICCodexTargetsWidget>(UI->GetWidgetFromName(TEXT("TargetPopup")));
        auto Press=[&](FKey K){Menu->HandleMenuKey(K);};auto Primary=[&](){CastChecked<UButton>(Detail->GetWidgetFromName(TEXT("BTN_Primary")))->OnClicked.Broadcast();};
        Press(EKeys::Enter);TestEqual(TEXT("Keyboard opens skills category"),UI->Category,0);TestEqual(TEXT("Skill cells match actual definitions"),UI->Cells.Num(),C->SkillCells().Num());
        const auto Skills=C->SkillCells();FICDefinitionResult R;for(FName ID:Skills){const auto* S=D->Find<FICSkillRow>(ID,R);TestTrue(TEXT("Every cell resolves a real player-acquirable skill"),S&&S->OwnerType!=EICSkillOwner::Monster);}
        TestTrue(TEXT("Actual NPC skills appear in the codex"),Skills.Contains(TEXT("SKL_NPC_R01_005")));
        const int32 SwordIndex=Skills.IndexOfByKey(TEXT("SKL_NPC_R01_005"));TestTrue(TEXT("Existing player skill has a cell"),SwordIndex>=0);
        UI->OpenCell(SwordIndex);Primary();TestTrue(TEXT("Missing weapon creates nested notice"),UI->bNoticeOpen);TestTrue(TEXT("Notice uses requested weapon message"),CastChecked<UTextBlock>(Notice->GetWidgetFromName(TEXT("TXT_Description")))->GetText().ToString().Contains(TEXT("해당 무기가 장착 안되어있습니다.")));
        TestFalse(TEXT("Modal blocks changing parent tab"),Menu->SelectTab(TEXT("Party")));Press(EKeys::Enter);TestFalse(TEXT("Confirm dismisses only notice"),UI->bNoticeOpen);TestEqual(TEXT("Skill detail remains open"),UI->Popup,1);Press(EKeys::Escape);
        auto* Inv=Player->Inventory.Get();Inv->AddItem(TEXT("EQP_WPN_SWORD_001"),1,false);const int32 WeaponIndex=Inv->GetSnapshot().Bag.Slots.IndexOfByPredicate([](const auto& Item){return Item.ItemID==TEXT("EQP_WPN_SWORD_001");});TestTrue(TEXT("Equip actual sword"),Inv->Equip(WeaponIndex));
        FText SkillError;TestTrue(TEXT("Actual skill can be assigned with its weapon"),C->SetPlayerSkill(TEXT("SKL_NPC_R01_005"),SkillError));
        TestEqual(TEXT("Selected skill is saved per weapon"),C->EquippedSkills()[0],FName(TEXT("SKL_NPC_R01_005")));
        auto Acquired=State->GetSnapshot(P.CharacterId);Acquired.Equipment.Reset();Acquired.UnlockedSkillIDs.Add(TEXT("SKL_NPC_R01_006"));TestTrue(TEXT("Player acquires another NPC's actual skill"),State->SetCharacterState(Acquired));
        TestTrue(TEXT("Acquired NPC unique skill can be equipped from codex"),C->SetPlayerSkill(TEXT("SKL_NPC_R01_006"),SkillError));
        TestTrue(TEXT("Original acquired skill remains selectable"),C->SetPlayerSkill(TEXT("SKL_NPC_R01_005"),SkillError));
        UI->OpenCell(1000);TestEqual(TEXT("Equipped skill offers removal"),CastChecked<UTextBlock>(Detail->GetWidgetFromName(TEXT("BTN_Primary_Text")))->GetText().ToString(),FString(TEXT("스킬 해제하기")));
        Primary();TestTrue(TEXT("Removal keeps a detail notice"),UI->bNoticeOpen);TestTrue(TEXT("Unequipped skill remains acquired"),C->IsSkillUnlocked(Data.FirstSkill));TestTrue(TEXT("Explicit empty assignment prevents fallback skill re-equipping"),C->EquippedSkills()[0].IsNone());Press(EKeys::Enter);UI->ClosePopup();
        // R01 004 is a non-recruitable resident; the current bow skill belongs to R01 007.
        // Invalid or missing data should fail this test, not terminate the editor with CastChecked.
        const FName LockedBowSkill(TEXT("SKL_NPC_R01_007"));
        const int32 BowIndex=UI->Cells.IndexOfByKey(LockedBowSkill);
        auto* SkillGrid=Cast<UUniformGridPanel>(UI->GetWidgetFromName(TEXT("CellsGrid")));
        if(TestNotNull(TEXT("Skill grid exists"),SkillGrid) && TestTrue(TEXT("Current R01 bow skill has a cell"),BowIndex!=INDEX_NONE))
        {
            auto* BowCell=Cast<UICCodexCellWidget>(SkillGrid->GetChildAt(BowIndex));
            if(TestNotNull(TEXT("Bow skill cell exists"),BowCell))
                TestTrue(TEXT("Unacquired bow skill is a question mark"),BowCell->bUnknown);
            TestFalse(TEXT("Unacquired skill opens no details"),UI->OpenCell(BowIndex));
        }
        UI->SelectCategory(1);auto* Grid=CastChecked<UUniformGridPanel>(UI->GetWidgetFromName(TEXT("CellsGrid")));TestEqual(TEXT("Pet codex uses the actual monster definitions"),Grid->GetChildrenCount(),C->GetPetIDs().Num());
        TestTrue(TEXT("Locked pet is unknown"),CastChecked<UICCodexCellWidget>(Grid->GetChildAt(0))->bUnknown);TestFalse(TEXT("Locked pet opens no detail"),UI->OpenCell(0));
        TestFalse(TEXT("Nonexistent individual rejects essence"),C->AddPetEssence(1000,100));TestFalse(TEXT("Negative essence rejected"),C->AddPetEssence(0,-1));TestTrue(TEXT("Three essence recorded"),C->AddPetEssence(0,3));UI->RefreshCodex();
        TestFalse(TEXT("Essence progress alone does not unlock"),C->IsPetUnlocked(0));
        C->AddPetEssence(0,97);C->AddPetEssence(1,101);FText PetReason;
        auto* Pets=GI->GetSubsystem<UICPetActivitySubsystem>();
        TestTrue(TEXT("Synthesis creates first owned pet"),Pets->Synthesize(0,PetReason));
        TestTrue(TEXT("Synthesis creates second owned pet"),Pets->Synthesize(1,PetReason));
        UI->RefreshCodex();TestTrue(TEXT("Synthesized pet opens codex detail"),UI->OpenCell(0));
        TestTrue(TEXT("Codex is history; direct equip action absent"),Detail->GetWidgetFromName(TEXT("BTN_Primary"))->GetVisibility()==ESlateVisibility::Collapsed);
        UI->ClosePopup();
        {
            const FName ExpectedSpecies(TEXT("MON_R01_002"));
            const auto* Monster=D->Find<FICMonsterRow>(ExpectedSpecies,R);
            const auto Owned=Pets->OwnedPets();
            if(TestNotNull(TEXT("The R01 species exists"),Monster) && TestEqual(TEXT("Two owned pets were synthesized"),Owned.Num(),2))
            {
                const auto* Pet=State->GetCodexState().Individuals.Find(Owned[1]);
                TestTrue(TEXT("The synthesized pet retains the expected species ID"),Pet&&Pet->Monster==ExpectedSpecies);
                auto* ASC=Player->GetICAbilitySystem();
                ASC->RebuildDerivedStats();
                const double Before=ASC->Stat(EICStat::INT);
                TestTrue(TEXT("Owned pet equips from management"),C->EquipPet(Owned[1],P.CharacterId));
                const auto* Bonus=Monster->PetBuffs.FindByPredicate([](const auto& Modifier){return Modifier.Stat==EICStat::INT;});
                if(TestTrue(TEXT("Species has an authored flat INT bonus"),Bonus&&Bonus->Flat>0.&&Bonus->Percent==0.))
                {
                    ASC->RebuildDerivedStats();
                    TestEqual(TEXT("Configured pet buff affects actual GAS stats"),ASC->Stat(EICStat::INT),Before+Bonus->Flat);
                }
                auto* Portrait=Monster->Portrait.LoadSynchronous();
                TestNotNull(TEXT("The species has a real portrait"),Portrait);
                TestEqual(TEXT("Equipped pet portrait resolves from mapped monster DT"),C->GetEquippedPetPortrait(P.CharacterId),Portrait);
                Menu->SelectTab(TEXT("Party"));
                auto* Party=CastChecked<UICPartyMenuWidget>(Menu->GetWidgetFromName(TEXT("PartyContent")));
                Party->RefreshParty();
                TestEqual(TEXT("Party panel displays the assigned monster portrait"),CastChecked<UImage>(Party->GetWidgetFromName(TEXT("IMG_Pet")))->GetBrush().GetResourceObject(),static_cast<UObject*>(Portrait));
                Menu->SelectTab(TEXT("Codex"));UI->SelectCategory(1);
            }
        }
        Player->GetICAbilitySystem()->RebuildDerivedStats();
        const FName NPC=TEXT("NPC_R01_002");State->EnsureCharacter(NPC,EICCharacterKind::Recruitable);State->SetAffinity(NPC,300);State->SetPartySlot(NPC,0);TestEqual(TEXT("Actual companion joins selector"),C->GetPartyMembers().Num(),2);TestTrue(TEXT("Actual companion can equip pet"),C->EquipPet(1000,NPC));State->SetPartySlot(NPC,INDEX_NONE);TestEqual(TEXT("Dismissed companion leaves selector"),C->GetPartyMembers().Num(),1);TestFalse(TEXT("Dismissed companion cannot be assigned a pet"),C->EquipPet(1001,NPC));
        FICDefinitionResult Result;auto* Product=const_cast<FICItemRow*>(D->Find<FICItemRow>(TEXT("ITM_R01_CROP_01"),Result));TGuardValue<EICCodexProductCategory> ProductType(Product->CodexProductCategory,EICCodexProductCategory::Ranching);
        UI->SelectCategory(2);UI->SelectSubTab(4);const int32 ProductIndex=UI->Cells.IndexOfByKey(Product->ID);TestTrue(TEXT("DT supports explicit ranching category"),ProductIndex>=0);TestFalse(TEXT("Unseen product cannot open"),UI->OpenCell(ProductIndex));
        Inv->AddItem(Product->ID,3,false);TestTrue(TEXT("Acquisition records permanent discovery"),C->HasAcquiredItem(Product->ID));const int32 BagIndex=Inv->GetSnapshot().Bag.Slots.IndexOfByPredicate([&](const auto& Item){return Item.ItemID==Product->ID;});Inv->TrashItem(BagIndex);TestTrue(TEXT("Discovery survives disposing the last stack"),C->HasAcquiredItem(Product->ID));UI->RefreshCodex();TestTrue(TEXT("Discovered product opens detail"),UI->OpenCell(ProductIndex));UI->ClosePopup();
        const FName Timber(TEXT("ITM_NEW_TREE_R16"));
        UI->SelectSubTab(5);
        TestTrue(TEXT("The woodcutting tab shows the real R16 timber"), UI->Cells.Contains(Timber));
        UI->SelectSubTab(0);
        TestFalse(TEXT("Gathering does not duplicate the R16 timber"), UI->Cells.Contains(Timber));
        const FName Fish(TEXT("ITM_FSH_NEW_R01_01"));
        UI->SelectSubTab(2);
        TestTrue(TEXT("The actual R01 fish is listed"), UI->Cells.Contains(Fish));
        const FString Waters=C->FishingProductDescription(Fish).ToString();
        const auto* Pond=D->Find<FICFishingPointRow>(TEXT("FPT_WATER_R01_A"),Result);
        const auto* Lake=D->Find<FICFishingPointRow>(TEXT("FPT_WATER_R01_B"),Result);
        if(TestNotNull(TEXT("The R01 pond is configured"),Pond)&&TestNotNull(TEXT("The R01 lake is configured"),Lake))
            TestTrue(TEXT("Fish details use the authored water names and active catch windows"),
                Waters.Contains(C->DefinitionText(Pond->NameKey,Pond->ID).ToString()) &&
                Waters.Contains(C->DefinitionText(Lake->NameKey,Lake->ID).ToString()) &&
                Waters.Contains(ICText::Get(TEXT("AtlasCodexAllDay")).ToString()) && Waters.Contains(TEXT("06:00–18:00")));
        const FName CookRecipe(TEXT("PLAN_REGION_DISH_004"));
        const FName CraftRecipe(TEXT("PLAN_MIX_CRAFT_007"));
        const FName RecipeChestID(TEXT("CH_R01_003"));
        UI->SelectCategory(3);
        TestTrue(TEXT("Crafting has its own recipe list"), UI->Cells.Contains(CraftRecipe) && !UI->Cells.Contains(CookRecipe));
        const int32 CraftIndex=UI->Cells.IndexOfByKey(CraftRecipe);
        if(TestTrue(TEXT("Unknown craft recipe opens acquisition guidance"),UI->OpenCell(CraftIndex)))
        {
            TestFalse(TEXT("The craft recipe starts locked"),C->IsRecipeKnown(CraftRecipe));
            const auto GetDescription=[Detail](){return CastChecked<UTextBlock>(Detail->GetWidgetFromName(TEXT("TXT_Description")))->GetText().ToString();};
            TestFalse(TEXT("Unknown recipe does not reveal ingredients"),GetDescription().Contains(TEXT("재료")));
            UI->ClosePopup();
            auto Next=State->ExportState();Next.UnlockedRecipeIDs.Add(CraftRecipe);
            TestTrue(TEXT("Unlock actual recipe"),State->CommitGameplayTransaction(Next,FGuid::NewGuid()));
            UI->RefreshCodex();
            TestTrue(TEXT("Learned recipe opens its popup"),UI->OpenCell(UI->Cells.IndexOfByKey(CraftRecipe)));
            TestTrue(TEXT("Recipe popup includes actual ingredient section"),GetDescription().Contains(TEXT("재료")));
            UI->ClosePopup();
        }
        UI->SelectCategory(5);
        TestTrue(TEXT("Cooking has a dedicated category"), UI->Cells.Contains(CookRecipe) && !UI->Cells.Contains(CraftRecipe));
        if(TestTrue(TEXT("An unlearned cooking recipe opens its acquisition route"), UI->OpenCell(UI->Cells.IndexOfByKey(CookRecipe))))
        {
            const auto* Region=ICAtlas::Region(TEXT("R01"));
            if(TestNotNull(TEXT("The source region is configured"),Region))
                TestEqual(TEXT("The cooking recipe points to its R01 treasure source"),
                    CastChecked<UTextBlock>(Detail->GetWidgetFromName(TEXT("TXT_Description")))->GetText().ToString(),
                    ICText::FormatText(TEXT("TreasureRecipeSource"),Region->GetDisplayName()).ToString());
            UI->ClosePopup();
        }
        UI->SelectCategory(6);
        TestEqual(TEXT("Treasure codex lists 17 regions"), UI->Cells.Num(), 17);
        for (FName Region : UI->Cells) TestEqual(*Region.ToString(), ICAtlas::ChestIDs(Region).Num(), 20);
        if (UI->Cells.Num() == 17)
        {
            const auto* Cell = CastChecked<UICCodexCellWidget>(Grid->GetChildAt(1));
            TestEqual(TEXT("An unvisited region shows the planned treasure total"), CastChecked<UTextBlock>(Cell->GetWidgetFromName(TEXT("TXT_Progress")))->GetText().ToString(), FString(TEXT("0/20")));
        }
        TSet<UStaticMesh*> ChestMeshes;
        for (const TCHAR* Letter : {TEXT("Recipe"), TEXT("Items"), TEXT("Growth")})
        {
            const FString Path = FString::Printf(TEXT("/Game/IsekaiClass/World/Blueprints/Treasure/BP_IC_Treasure_%s.BP_IC_Treasure_%s_C"), Letter, Letter);
            if (auto* ChestClass = LoadClass<AICTreasureChest>(nullptr, *Path))
                ChestMeshes.Add(ChestClass->GetDefaultObject<AICTreasureChest>()->Shape->GetStaticMesh());
        }
        TestEqual(TEXT("Three treasure types have distinct real meshes"), ChestMeshes.Num(), 3);
        if (auto* RecipeChestClass = LoadClass<AICTreasureChest>(nullptr, TEXT("/Game/IsekaiClass/World/Blueprints/Treasure/BP_IC_Treasure_Recipe.BP_IC_Treasure_Recipe_C")))
        {
            const FTransform Placement(FVector(0, 600, 100));
            auto* Chest = World->SpawnActorDeferred<AICTreasureChest>(RecipeChestClass, Placement);
            if (TestNotNull(TEXT("The B blueprint is spawnable"), Chest))
            {
                const auto* Entry=ICAtlas::Chest(RecipeChestID);
                const auto* Reward=Entry?ICAtlas::ChestReward(Entry->RewardID):nullptr;
                TestTrue(TEXT("The actual R01 recipe chest awards the cooking recipe"),Reward&&Reward->UnlockRecipeIDs.Contains(CookRecipe));
                Chest->ChestID=RecipeChestID;
                UGameplayStatics::FinishSpawningActor(Chest, Placement);
                PC->Menu.Empty();Player->SetActorLocation(Chest->GetActorLocation()+FVector(150,0,0));
                GI->GetSubsystem<UICSaveSubsystem>()->SetAutoSaveSuspended(true);
                if (!Chest->HasActorBegunPlay()) Chest->DispatchBeginPlay();
                const auto BeforeOpening = State->ExportState();
                TestTrue(TEXT("Chest interaction begins opening"), Chest->TryInteract(PC));
                Chest->Tick(FMath::Max(.1f, Chest->OpeningSeconds) + .01f);
                Chest->Tick(Chest->RevealSeconds + .01f);
                TestTrue(TEXT("Learned recipe and first-time opening persist"), C->IsRecipeKnown(CookRecipe) && Chest->IsOpened());
                TestTrue(TEXT("A collected chest is hidden"), Chest->IsHidden());
                TestFalse(TEXT("A collected chest has no collision"), Chest->GetActorEnableCollision());
                TestTrue(TEXT("A collected chest has no prompt"), Chest->GetInteractionText().IsEmpty());
                TestFalse(TEXT("A collected chest cannot be opened again"), Chest->TryInteract(PC));
                TestEqual(TEXT("The reward is counted once"), State->ExportState().Codex.OpenedTreasureIDs.Num(), 1);
                const auto AfterOpening = State->ExportState();
                TestTrue(TEXT("Restore the state before looting"), State->RestoreState(BeforeOpening));
                TestFalse(TEXT("The unopened chest is visible again"), Chest->IsHidden());
                TestTrue(TEXT("The unopened chest has collision again"), Chest->GetActorEnableCollision());
                TestTrue(TEXT("Restore the state after looting"), State->RestoreState(AfterOpening));
                TestTrue(TEXT("The looted chest stays hidden after restore"), Chest->IsHidden());
                PC->Menu=TEXT("Pause");
            }
        }
        UI->SelectCategory(7);
        auto* AtlasHost = Cast<USizeBox>(UI->GetWidgetFromName(TEXT("AtlasHost")));
        TestTrue(TEXT("V3 atlas mounts inside the codex WBP"), AtlasHost && Cast<UICAtlasMapView>(AtlasHost->GetContent()) && AtlasHost->IsVisible());
        TestNotNull(TEXT("V3 map art asset is imported"), LoadObject<UTexture2D>(nullptr, TEXT("/Game/IsekaiClass/UI/Map/T_IC_AtlasV3.T_IC_AtlasV3")));
        if (auto* Atlas = AtlasHost ? Cast<UICAtlasMapView>(AtlasHost->GetContent()) : nullptr)
        {
            TestTrue(TEXT("Cycle discovered regions"), Atlas->HandleNavigation(EKeys::Right));
            TestTrue(TEXT("Zoom into a discovered region"), Atlas->HandleNavigation(EKeys::Enter));
            const FName SelectedRegion = Atlas->SelectedRegion();
            auto* TreasureLink = Cast<UButton>(UI->GetWidgetFromName(TEXT("BTN_AtlasTreasure")));
            if (TestTrue(TEXT("The selected region exposes a treasure link"), TreasureLink && TreasureLink->IsVisible() && !SelectedRegion.IsNone()))
            {
                TreasureLink->OnClicked.Broadcast();
                TestEqual(TEXT("Map link opens the treasure category"), UI->Category, 6);
                TestTrue(TEXT("Map link opens the same region's record"), UI->Cells.IsValidIndex(UI->SelectedCell)
                    && UI->Cells[UI->SelectedCell] == SelectedRegion && UI->Popup == 1);
                UI->ClosePopup();
                UI->SelectCategory(7);
            }
            TestTrue(TEXT("Return from a region to the full atlas"), Atlas->HandleNavigation(EKeys::Escape));

            TArray<FICAtlasRegionRow> Regions;
            const auto IDs = ICAtlas::RegionIDs();
            for (FName ID : IDs) if (const auto* Row = ICAtlas::Region(ID)) Regions.Add(*Row);
            TestEqual(TEXT("All authored regions are available"), Regions.Num(), 17);
            if (const auto* OuterFarm = ICAtlas::Region(TEXT("R03")))
            {
                const auto Sample = [](const TArray<uint8>& Alpha, FVector2D UV)
                {
                    const int32 X = FMath::RoundToInt32(UV.X * (ICAtlasMapMask::Width - 1));
                    const int32 Y = FMath::RoundToInt32(UV.Y * (ICAtlasMapMask::Height - 1));
                    return Alpha.IsValidIndex(Y * ICAtlasMapMask::Width + X) ? Alpha[Y * ICAtlasMapMask::Width + X] : 255;
                };
                TestTrue(TEXT("R2 and R3 have an authored fog boundary"), OuterFarm->FogSeparations.Contains(TEXT("R02")));
                const TArray<uint8> Locked = ICAtlasMapMask::Fog(Regions, {TEXT("R01"), TEXT("R02")});
                const TArray<uint8> Open = ICAtlasMapMask::Fog(Regions, {TEXT("R01"), TEXT("R02"), TEXT("R03")});
                TestTrue(TEXT("R3 stays under fog when only neighboring R2 opens"), Sample(Locked, OuterFarm->FeatureUV) > 245);
                TestTrue(TEXT("R3 clears when it opens"), Sample(Open, OuterFarm->FeatureUV) < 10);
                TestTrue(TEXT("All regions visible clears the full overlay"), ICAtlasMapMask::Fog(Regions, TSet<FName>(IDs)).IsEmpty());
            }
        }

        auto* Floor = World->SpawnActor<AStaticMeshActor>(FVector(500, 0, -10), FRotator::ZeroRotator);
        if (Floor)
        {
            Floor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
            Floor->SetActorScale3D(FVector(25, 12, .2));
        }
        auto* PortalClass = LoadClass<AICWarpStone>(nullptr, TEXT("/Game/IsekaiClass/World/Blueprints/BP_IC_AtlasPortal.BP_IC_AtlasPortal_C"));
        if (TestNotNull(TEXT("Atlas portal placement blueprint exists"), PortalClass))
        {
            auto* Source = World->SpawnActor<AICWarpStone>(PortalClass, FVector(0, 0, 3), FRotator::ZeroRotator);
            auto* Destination = World->SpawnActor<AICWarpStone>(PortalClass, FVector(1000, 0, 3), FRotator::ZeroRotator);
            if (Source && Destination)
            {
                Source->AtlasRegionID = TEXT("R01");
                Destination->AtlasRegionID = TEXT("R02");
                const FName SourceID = Source->GetEffectiveWarpID(), DestinationID = Destination->GetEffectiveWarpID();
                TestEqual(TEXT("The selected atlas region derives a stable map ID"), DestinationID, FName(TEXT("WRP_ATLAS_R02")));
                Player->SetActorLocation(FVector(140, 0, 100));
                TestTrue(TEXT("Source portal activates through its interaction"), Source->TryInteract(PC));
                TestTrue(TEXT("Source portal is unlocked"), Player->PartyWarp->IsWarpUnlocked(SourceID));
                TestFalse(TEXT("A placed unopened destination remains locked"), Player->PartyWarp->CanWarp(DestinationID, 0, Error));
                Player->SetActorLocation(FVector(1140, 0, 100));
                TestTrue(TEXT("Opening the destination records it"), Destination->TryInteract(PC) && Player->PartyWarp->IsWarpUnlocked(DestinationID));
                Player->SetActorLocation(FVector(140, 0, 100));
                TestTrue(TEXT("Travel lands beside the placed destination"), Player->PartyWarp->WarpParty(DestinationID, 0, Error));
                TestTrue(TEXT("The built-in arrival point is used"), FMath::Abs(Player->GetActorLocation().X - 1250) < 30);
            }
        }
        auto* Save=NewObject<UICSaveGame>();Save->WorldState=State->ExportState();TArray<uint8> Bytes;TestTrue(TEXT("Codex serializes in actual save"),UGameplayStatics::SaveGameToMemory(Save,Bytes));auto* Loaded=Cast<UICSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
        if(TestNotNull(TEXT("Saved codex reloads"),Loaded)){TestTrue(TEXT("Item discovery retained"),Loaded->WorldState.Codex.AcquiredItemIDs.Contains(Product->ID));TestTrue(TEXT("Opened chest ID retained"),Loaded->WorldState.Codex.OpenedTreasureIDs.Contains(RecipeChestID));TestEqual(TEXT("Essence retained"),Loaded->WorldState.Codex.PetEssence.FindRef(0),0);TestEqual(TEXT("Character pet retained"),Loaded->WorldState.Codex.CharacterPets.FindRef(P.CharacterId),1001);TestTrue(TEXT("Saved codex validates on restore"),State->RestoreState(Loaded->WorldState));}
        FString CaptureDirectory;
        if (FParse::Value(FCommandLine::Get(), TEXT("ICAtlasCaptureDir="), CaptureDirectory))
        {
            IFileManager::Get().MakeDirectory(*CaptureDirectory, true);
            const int32 Categories[] = {5, 3, 6, 7};
            const TCHAR* Names[] = {TEXT("01-cooking.png"), TEXT("02-crafting.png"), TEXT("03-treasure.png"), TEXT("04-atlas.png")};
            for (int32 Index = 0; Index < UE_ARRAY_COUNT(Categories); ++Index)
            {
                UI->SelectCategory(Categories[Index]);
                TestTrue(TEXT("Render an actual codex page"), CaptureAtlasCategory(*UI, Categories[Index] == 7, CaptureDirectory, Names[Index]));
            }
            if (auto* Atlas = AtlasHost ? Cast<UICAtlasMapView>(AtlasHost->GetContent()) : nullptr)
            {
                const FICWorldState Original = State->ExportState();
                FICWorldState Preview = Original;
                Preview.DiscoveredRegionIDs.Reset();
                Preview.UnlockedWarps = {TEXT("WRP_ATLAS_R01"), TEXT("WRP_ATLAS_R02")};
                TestTrue(TEXT("Prepare matching R1 and R2 state"), State->RestoreState(Preview));
                const auto Capture = [&](const TCHAR* Name)
                {
                    TestTrue(Name, CaptureSlateMap(Atlas->TakeWidget(), {960, 640}, CaptureDirectory, Name));
                };
                Atlas->Configure();
                Capture(TEXT("05-map-r01-r02.png"));
                Atlas->Configure(TEXT("WRP_ATLAS_R01"), {TEXT("WRP_ATLAS_R01"), TEXT("WRP_ATLAS_R02")});
                Capture(TEXT("06-portal-r01-r02.png"));
                Atlas->HandleNavigation(EKeys::Right);
                Atlas->HandleNavigation(EKeys::Right);
                Atlas->HandleNavigation(EKeys::Enter);
                Capture(TEXT("07-portal-r02-zoom.png"));
                for (FName ID : ICAtlas::RegionIDs()) Preview.UnlockedWarps.Add(ICAtlas::Region(ID)->WarpID);
                TestTrue(TEXT("Prepare all seventeen portals open"), State->RestoreState(Preview));
                Atlas->Configure();
                Capture(TEXT("08-map-all-open.png"));
                State->RestoreState(Original);
                UI->SelectCategory(6);
                UI->OpenCell(UI->Cells.IndexOfByKey(FName(TEXT("R01"))));
                TestTrue(TEXT("Render the region treasure record and its learned recipe"),
                    CaptureAtlasCategory(*UI, false, CaptureDirectory, TEXT("09-r01-treasure-record.png")));
                UI->ClosePopup();
            }
        }
        HUD->ReleaseSlateResources(true);
    }
    Player->ReleaseForLoad();GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);return !HasAnyErrors();
}
#endif
