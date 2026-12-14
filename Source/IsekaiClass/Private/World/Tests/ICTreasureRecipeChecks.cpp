// 보물상자에서 배우는 레시피와 실제 제작 정의가 맞는지 확인합니다.
// 출처와 결과가 연결되지 않거나 옛 레시피를 가리키는 경우를 찾습니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Inventory/Rewards/ICRewardService.h"
#include "Life/Production/ICProductionSubsystem.h"
#include "World/ICAtlasCatalog.h"
#include "World/ICTreasureChest.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "UI/Gameplay/ICCombatFeedbackWidget.h"
#include "UI/Map/ICMapWidget.h"
#include "UI/Map/ICMapTextureImage.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Save/ICSaveSubsystem.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Widgets/SOverlay.h"
#include "Engine/StaticMesh.h"
#include "NiagaraComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICTreasureAssetsCheck,"IC.Treasure.PublishedChestAssets",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICTreasureAssetsCheck::RunTest(const FString&)
{
    TSet<UStaticMesh*> Bodies,Lids;
    for(const TCHAR* Name:{TEXT("Recipe"),TEXT("Items"),TEXT("Growth")})
    {
        const FString Path=FString::Printf(TEXT("/Game/IsekaiClass/World/Blueprints/Treasure/BP_IC_Treasure_%s.BP_IC_Treasure_%s_C"),Name,Name);
        auto* Class=LoadClass<AICTreasureChest>(nullptr,*Path);
        if(!TestNotNull(*Path,Class))continue;
        const auto* C=Class->GetDefaultObject<AICTreasureChest>();
        UStaticMesh* Body=C->Shape->GetStaticMesh();UStaticMesh* Lid=C->Lid->GetStaticMesh();
        if(TestNotNull(TEXT("Body mesh is published"),Body))
        {
            Bodies.Add(Body);const auto Size=Body->GetBoundingBox().GetSize();
            TestTrue(TEXT("All three chests are about one metre wide"),FMath::IsNearlyEqual(FMath::Max(Size.X,Size.Y),100.f,5.f));
            for(const auto& M:Body->GetStaticMaterials())TestNotNull(TEXT("Every body material slot is assigned"),M.MaterialInterface.Get());
        }
        if(TestNotNull(TEXT("Separate hinged lid is published"),Lid))
        {
            Lids.Add(Lid);TestTrue(TEXT("Lid and body are separate geometry"),Lid!=Body);
            for(const auto& M:Lid->GetStaticMaterials())TestNotNull(TEXT("Every lid material slot is assigned"),M.MaterialInterface.Get());
        }
        TestNotNull(TEXT("Opening sound is assigned"),C->OpeningSound.Get());
        TestNotNull(TEXT("Interior sparkle system is assigned"),C->InteriorSparkles->GetAsset());
        TestFalse(TEXT("Sparkles are not active on unopened chests"),C->InteriorSparkles->bAutoActivate);
        TestEqual(TEXT("Unopened chest casts no reward light"),C->InteriorLight->Intensity,0.f);
        TestTrue(TEXT("Reusable BP waits for the user's ID selection"),C->ChestID.IsNone()&&C->bRestrictChestType);
        TestTrue(TEXT("The lid has a real rear hinge and opening arc"),C->HingeOffset.Z>20&&C->OpenRotation.GetManhattanDistance(FRotator::ZeroRotator)>90);
    }
    TestEqual(TEXT("Three distinct body models"),Bodies.Num(),3);TestEqual(TEXT("Three distinct lid models"),Lids.Num(),3);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICTreasureRecipesCheck,"IC.Treasure.PublishedRewardsAndDiscovery",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICTreasureRecipesCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto& Context=*GEngine->GetWorldContextFromWorld(World);
    auto* Viewport=NewObject<UGameViewportClient>(GEngine);
    Context.GameViewport=Viewport;
    Viewport->Init(Context,GI,false);
    PRAGMA_DISABLE_DEPRECATION_WARNINGS
    Viewport->SetViewportOverlayWidget(nullptr,SNew(SOverlay));
    PRAGMA_ENABLE_DEPRECATION_WARNINGS
    World->InitializeActorsForPlay(FURL(),false);
    auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();
    D->ConfigureCatalog(LoadObject<UICDefinitionCatalog>(nullptr,TEXT("/Game/IsekaiClass/Data/DataAsset/DA_IC_DefinitionCatalog.DA_IC_DefinitionCatalog")));
    auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();
    auto* Bag=NewObject<UICInventoryComponent>(GI);Bag->BeginStaging(D,0);
    FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("Treasure");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");Initial.Inventory=Bag->GetSnapshot();
    FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;
    Initial.Characters.Add(Player.CharacterId,Player);
    TSet<FName> Covered;int32 ChestCount=0;FICDefinitionResult Result;
    for(FName RegionID:ICAtlas::RegionIDs())
    {
        auto IDs=ICAtlas::ChestIDs(RegionID);TestEqual(TEXT("Twenty chests per region"),IDs.Num(),20);
        int32 Recipes=0,Items=0,Books=0;
        for(FName ID:IDs)
        {
            const auto* Row=ICAtlas::Chest(ID);const auto* Reward=Row?ICAtlas::ChestReward(Row->RewardID):nullptr;
            if(!TestNotNull(*ID.ToString(),Reward))continue;
            auto Candidate=Initial;TestTrue(TEXT("Actual reward can be awarded atomically"),FICRewardService::ApplyFixedReward(Candidate,*Reward,D));
            if(Row->Type==EICTreasureType::B)
            {
                ++Recipes;TestFalse(TEXT("Recipe chest is never empty"),Reward->UnlockRecipeIDs.IsEmpty());
                TestTrue(TEXT("Recipe chest grants recipes only"),Reward->Items.IsEmpty()&&Reward->Gold==0);
                for(FName Recipe:Reward->UnlockRecipeIDs){TestFalse(TEXT("One canonical chest source per recipe"),Covered.Contains(Recipe));Covered.Add(Recipe);TestTrue(TEXT("Reward permanently learns recipe"),Candidate.UnlockedRecipeIDs.Contains(Recipe));}
            }
            else if(Row->Type==EICTreasureType::A)
            {
                ++Items;TestTrue(TEXT("Item cache contains one small stack or only gold"),
                    (Reward->Items.Num()==1&&Reward->Items[0].Count>=1&&Reward->Items[0].Count<=2&&Reward->Gold==0)
                    ||(Reward->Items.IsEmpty()&&Reward->Gold>0));
            }
            else if(Row->Type==EICTreasureType::D)
            {
                ++Books;for(auto Entry:Reward->Items)
                {const auto* Item=D->Find<FICItemRow>(Entry.ItemID,Result);TestTrue(TEXT("Actual growth books, multiple copies"),Item&&Item->GrowthAmount>0&&Entry.Count>=2);}
            }
            else AddError(TEXT("Retired fourth chest category is still active"));
            ++ChestCount;
        }
        TestEqual(TEXT("Recipe chests"),Recipes,10);TestEqual(TEXT("Item chests"),Items,5);TestEqual(TEXT("Growth chests"),Books,5);
    }
    TArray<FName> RecipeIDs;D->GetDefinitionIDs(EICDefinitionType::Recipe,RecipeIDs);
    for(FName ID:RecipeIDs)
    {
        const auto* R=D->Find<FICRecipeRow>(ID,Result);if(!R||R->bDeprecated||R->bTestOnly)continue;
        TestTrue(TEXT("Every active recipe has a chest source"),Covered.Contains(ID));
        TestTrue(TEXT("Manual experiments cannot bypass discovery"),!R->bUnlockedByDefault&&R->bRequiresRecipeDiscovery);
    }
    TestEqual(TEXT("Published chest total"),ChestCount,340);TestEqual(TEXT("Recipe coverage after retiring structural extras"),Covered.Num(),1013);
    // Real production entry point must reject an unknown recipe and accept it after the fixed reward.
    const FName Tea(TEXT("PLAN_PROLOGUE_APPLE_TEA_01"));const auto* Recipe=D->Find<FICRecipeRow>(Tea,Result);
    const auto* Production=Recipe?D->Find<FICProductionRow>(Recipe->ProductionID,Result):nullptr;
    if(TestTrue(TEXT("Prologue recipe and station exist"),Recipe&&Production&&!Production->WorkAnchorIDs.IsEmpty()))
    {
        for(auto Ingredient:Recipe->Ingredients)TestTrue(TEXT("Provide real ingredients"),Bag->AddItem(Ingredient.ItemID,Ingredient.Count,false));
        Initial.Inventory=Bag->GetSnapshot();TestTrue(TEXT("New-game state"),State->RestoreState(Initial));Bag->BindWorldState(State);
        auto* Jobs=GI->GetSubsystem<UICProductionSubsystem>();Jobs->ConfigureServices(D,State,GI->GetSubsystem<UICTimeSubsystem>());
        FGuid Job;FString Reason;
        TestFalse(TEXT("Unknown recipe cannot start"),Jobs->StartRecipe(Tea,Production->WorkAnchorIDs[0],Bag,Job,Reason));
        auto Learned=State->ExportState();FICRewardRow Gift;Gift.UnlockRecipeIDs.Add(Tea);
        TestTrue(TEXT("Quest-style fixed reward learns recipe"),FICRewardService::ApplyFixedReward(Learned,Gift,D));
        TestTrue(TEXT("Restore learned state"),State->RestoreState(Learned));
        TestTrue(TEXT("Known recipe can really start production"),Jobs->StartRecipe(Tea,Production->WorkAnchorIDs[0],Bag,Job,Reason));
        if(!Job.IsValid())AddInfo(Reason);
        Bag->BindWorldState(nullptr);
    }
    // Old opened IDs receive only newly authored recipe unlocks, never item/gold duplication.
    auto Old=Initial;Old.Codex.OpenedTreasureIDs.Add(TEXT("CH_R01_001"));Old.Gold=123;
    TestTrue(TEXT("Legacy save still restores"),State->RestoreState(Old));
    const auto* Migrated=ICAtlas::ChestReward(ICAtlas::Chest(TEXT("CH_R01_001"))->RewardID);
    for(FName ID:Migrated->UnlockRecipeIDs)TestTrue(TEXT("Opened legacy chest cannot strand recipes"),State->ExportState().UnlockedRecipeIDs.Contains(ID));
    TestEqual(TEXT("Migration never pays gold twice"),State->ExportState().Gold,123);
    auto* Chest=World->SpawnActor<AICTreasureChest>();Chest->ChestID=TEXT("CH_R01_001");
    TestTrue(TEXT("Placed actor reads persistent opened state"),Chest->IsOpened());
    TestTrue(TEXT("Opened actor has no interaction prompt"),Chest->GetInteractionText().IsEmpty());
    TestEqual(TEXT("ID alone resolves category"),Chest->GetTreasureType(),EICTreasureType::B);
    TestEqual(TEXT("Editor ID dropdown exposes all entries"),Chest->GetChestIDOptions().Num(),340);
    Chest->bRestrictChestType=true;
    for(auto Type:{EICTreasureType::B,EICTreasureType::A,EICTreasureType::D})
    {
        Chest->ChestType=Type;const auto Options=Chest->GetChestIDOptions();
        TestEqual(TEXT("Typed BP offers only matching IDs"),Options.Num(),Type==EICTreasureType::B?170:85);
        for(const FString& Option:Options)TestEqual(TEXT("Every selectable ID matches the BP category"),ICAtlas::Chest(FName(*Option))->Type,Type);
    }
    // Exercise the real delayed interaction without writing the user's save slots.
    GI->GetSubsystem<UICSaveSubsystem>()->SetAutoSaveSuspended(true);
    GI->GetSubsystem<UICSaveSubsystem>()->AutoSaveHealthThreshold=1.f;
    TestTrue(TEXT("Isolated test save namespace"),GI->GetSubsystem<UICSaveSubsystem>()->ConfigureServices(State,GI->GetSubsystem<UICTimeSubsystem>(),TEXT("IC_Test_Treasure_")+FGuid::NewGuid().ToString(EGuidFormats::Digits)));
    TestTrue(TEXT("Fresh interaction state"),State->RestoreState(Initial));
    auto* PC=World->SpawnActor<AICPlayerController>();auto* Pawn=World->SpawnActor<AICPlayerCharacter>();
    FString LocalPlayerError;
    PC->SetPlayer(GI->CreateLocalPlayer(0,LocalPlayerError,false));
    PC->Possess(Pawn);Pawn->Inventory->BindWorldState(State);PC->bCreated=true;PC->Menu.Empty();
    auto* FeedbackClass=LoadClass<UICCombatFeedbackWidget>(nullptr,
        TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_CombatFeedback.WBP_IC_CombatFeedback_C"));
    auto* Feedback=FeedbackClass?CreateWidget<UICCombatFeedbackWidget>(PC,FeedbackClass):nullptr;
    if (!TestNotNull(TEXT("Chest uses the live reward HUD"),Feedback))
    {
        GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);return false;
    }
    const auto FeedbackSlate=Feedback->TakeWidget();
    const auto* RewardCanvas=CastChecked<UCanvasPanel>(Feedback->GetWidgetFromName(TEXT("FeedbackCanvas")));
    const auto NoticeCount=[&]()
    {
        return RewardCanvas->GetAllChildren().FilterByPredicate([](const auto* Child)
        {
            return Child->IsA<UICRewardNoticeWidget>();
        }).Num();
    };
    const auto CheckLastReward=[&](const TCHAR* IconName,int32 Count)
    {
        const auto* Notice=Cast<UICRewardNoticeWidget>(RewardCanvas->GetChildAt(RewardCanvas->GetChildrenCount()-1));
        const auto* Rows=Notice?Cast<UVerticalBox>(Notice->GetWidgetFromName(TEXT("RewardRows"))):nullptr;
        const auto* Entry=Rows?Cast<UUserWidget>(Rows->GetChildAt(0)):nullptr;
        const auto* Icon=Entry?Cast<UImage>(Entry->GetWidgetFromName(TEXT("IMG_RewardIcon"))):nullptr;
        const auto* Amount=Entry?Cast<UTextBlock>(Entry->GetWidgetFromName(TEXT("TXT_RewardCount"))):nullptr;
        const auto* Texture=Icon?Icon->GetBrush().GetResourceObject():nullptr;
        TestTrue(TEXT("The chest shows one reward row with the correct icon and count"),
            Rows&&Rows->GetChildrenCount()==1&&Texture&&Texture->GetName()==IconName&&Amount&&
            Amount->GetText().ToString()==FString::Printf(TEXT("+%d"),Count));
    };
    auto* Animated=World->SpawnActor<AICTreasureChest>();Animated->ChestID=TEXT("CH_R01_001");
    auto* Duplicate=World->SpawnActor<AICTreasureChest>();Duplicate->ChestID=Animated->ChestID;
    if(!Duplicate->HasActorBegunPlay())Duplicate->DispatchBeginPlay();
    TestTrue(TEXT("Duplicate participates in world-state notifications"),Duplicate->HasActorBegunPlay());
    Pawn->SetActorLocation(Animated->GetActorLocation()+FVector(180,0,0));
    TestTrue(TEXT("Interaction starts actual lid animation"),Animated->TryInteract(PC));
    TestFalse(TEXT("No reward at the start"),Animated->IsOpened());
    TestEqual(TEXT("No reward icon until the chest is opened"),NoticeCount(),0);
    TestFalse(TEXT("Repeated interaction cannot start twice"),Animated->TryInteract(PC));
    Animated->Tick(.3f);
    TestTrue(TEXT("Lid actually rotates during opening"),!Animated->LidHinge->GetRelativeRotation().IsNearlyZero());
    TestFalse(TEXT("No reward during the opening"),Animated->IsOpened());
    Animated->Tick(.4f);TestFalse(TEXT("Interior reveal precedes the reward"),Animated->IsOpened());
    Animated->Tick(1.1f);TestTrue(TEXT("Reward is committed after opening and reveal"),Animated->IsOpened());
    TestTrue(TEXT("Collected actor disappears and no longer blocks"),Animated->IsHidden()&&!Animated->GetActorEnableCollision());
    TestTrue(TEXT("A duplicate ID also disappears after the single award"),Duplicate->IsHidden()&&!Duplicate->GetActorEnableCollision());
    const auto Awarded=State->ExportState();
    const auto* RecipeReward=ICAtlas::ChestReward(ICAtlas::Chest(Animated->ChestID)->RewardID);
    int32 LearnedCount=0;
    for (FName ID : RecipeReward->UnlockRecipeIDs)
    {
        const auto* ChestRecipe=D->Find<FICRecipeRow>(ID,Result);
        if (ChestRecipe&&!ChestRecipe->bUnlockedByDefault&&!FICHouseBuildState::IsRetiredConstructionRecipe(*ChestRecipe)
            && Awarded.UnlockedRecipeIDs.Contains(ID)&&!Initial.UnlockedRecipeIDs.Contains(ID)) ++LearnedCount;
    }
    TestEqual(TEXT("All learned recipes appear in one notice"),NoticeCount(),1);
    CheckLastReward(TEXT("T_IC_RewardRecipe"),LearnedCount);
    TestFalse(TEXT("Cannot collect the same ID twice"),Animated->TryInteract(PC));
    TestEqual(TEXT("Reopening pays no second recipe notice"),NoticeCount(),1);
    TestEqual(TEXT("No second transaction"),State->ExportState().CompletedTransactionIDs.Num(),Awarded.CompletedTransactionIDs.Num());
    auto* Cancel=World->SpawnActor<AICTreasureChest>();Cancel->ChestID=TEXT("CH_R01_002");
    TestTrue(TEXT("Second chest can begin"),Cancel->TryInteract(PC));Cancel->Tick(.2f);
    Pawn->SetActorLocation(FVector(2000,0,0));Cancel->Tick(.1f);
    TestFalse(TEXT("Walking away does not consume the chest"),Cancel->IsOpened());TestEqual(TEXT("Cancelled lid returns closed"),Cancel->GetOpenAmount(),0.f);
    // The bag can become full while the opening animation is already running.
    auto* ItemChest=World->SpawnActor<AICTreasureChest>();ItemChest->ChestID=TEXT("CH_R01_011");
    Pawn->SetActorLocation(ItemChest->GetActorLocation()+FVector(180,0,0));
    TestTrue(TEXT("Item chest starts with available bag space"),ItemChest->TryInteract(PC));ItemChest->Tick(.7f);
    auto* FullBag=NewObject<UICInventoryComponent>(GI);FullBag->BeginStaging(D,0);
    const auto* ItemReward=ICAtlas::ChestReward(ICAtlas::Chest(ItemChest->ChestID)->RewardID);
    if(TestTrue(TEXT("Item reward has a real material"),ItemReward&&!ItemReward->Items.IsEmpty()))
    {
        const FName Filler=ItemReward->Items[0].ItemID;const auto* Definition=D->Find<FICItemRow>(Filler,Result);
        if(TestNotNull(TEXT("Fill material exists"),Definition))
        {
            TestTrue(TEXT("Fill every bag slot to its stack limit"),FullBag->AddItem(Filler,FullBag->GetSnapshot().Bag.Slots.Num()*Definition->StackLimit,false));
            TestTrue(TEXT("Bag changes during the reveal without cancelling it"),Pawn->Inventory->ApplySnapshot(FullBag->GetSnapshot()));
            const auto BeforeFull=State->ExportState();ItemChest->Tick(1.1f);
            TestFalse(TEXT("Full bag never consumes the chest"),ItemChest->IsOpened());
            TestEqual(TEXT("Failed collection adds no item notice"),NoticeCount(),1);
            TestEqual(TEXT("Full bag pays no partial gold"),State->ExportState().Gold,BeforeFull.Gold);
            TestEqual(TEXT("Full bag does not commit a reward transaction"),State->ExportState().CompletedTransactionIDs.Num(),BeforeFull.CompletedTransactionIDs.Num());
            TestEqual(TEXT("Full bag closes the lid for a later retry"),ItemChest->GetOpenAmount(),0.f);
            TestTrue(TEXT("Free bag space"),Pawn->Inventory->ApplySnapshot(Initial.Inventory));
            TestTrue(TEXT("The same chest can be retried"),ItemChest->TryInteract(PC));ItemChest->Tick(.7f);ItemChest->Tick(1.1f);
            TestTrue(TEXT("Retry grants the reward normally"),ItemChest->IsOpened());
            if (auto* Texture=Definition->Icon.LoadSynchronous())
                CheckLastReward(*Texture->GetName(),ItemReward->Items[0].Count);
        }
    }
    auto* GoldChest=World->SpawnActor<AICTreasureChest>();GoldChest->ChestID=TEXT("CH_R01_014");
    Pawn->SetActorLocation(GoldChest->GetActorLocation()+FVector(180,0,0));
    const int32 BeforeGold=State->ExportState().Gold;
    TestTrue(TEXT("Gold chest opens"),GoldChest->TryInteract(PC));
    GoldChest->Tick(.7f);GoldChest->Tick(1.1f);
    TestEqual(TEXT("Gold appears only once"),NoticeCount(),3);
    CheckLastReward(TEXT("T_IC_RewardGold"),State->ExportState().Gold-BeforeGold);
    auto* BookChest=World->SpawnActor<AICTreasureChest>();BookChest->ChestID=TEXT("CH_R01_016");
    Pawn->SetActorLocation(BookChest->GetActorLocation()+FVector(180,0,0));
    TestTrue(TEXT("Growth book chest opens"),BookChest->TryInteract(PC));
    BookChest->Tick(.7f);BookChest->Tick(1.1f);
    TestEqual(TEXT("Growth book appears only once"),NoticeCount(),4);
    CheckLastReward(TEXT("T_IC_RewardGrowthBook"),ICAtlas::ChestReward(ICAtlas::Chest(BookChest->ChestID)->RewardID)->Items[0].Count);
    GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);return !HasAnyErrors();
}
#endif
