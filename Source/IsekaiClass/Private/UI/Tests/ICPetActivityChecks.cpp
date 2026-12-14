// 사육·펫 활동 화면과 실제 활동이 맞게 연결되는지 확인합니다.
// 슬롯을 선택하거나 결과를 받는 동안 상태가 기대대로 갱신되는지 검사합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Codex/ICCodexSubsystem.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Codex/ICPetActivityRows.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Widgets/SOverlay.h"
#include "Time/ICTimeSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Life/Crafting/ICPetEssenceCombiner.h"
#include "Life/World/ICHouseStyleRow.h"
#include "UI/Codex/ICPetActivitiesWidget.h"
#include "UI/Codex/ICCodexMenuWidget.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Save/ICSaveGame.h"
#include "Save/Compatibility/ICPetRosterMigration.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Components/Image.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Codex/ICPetFence.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Slate/WidgetRenderer.h"
#include "AssetCompilingManager.h"
#include "RenderingThread.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace ICPetChecks
{
bool Capture(UUserWidget* Widget,const TCHAR* File)
{
    FString Directory;if(!FParse::Value(FCommandLine::Get(),TEXT("ICPetCaptureDir="),Directory))return true;
    FAssetCompilingManager::Get().FinishAllCompilation();FlushRenderingCommands();
    FWidgetRenderer Renderer(false);auto Screen=Widget->TakeWidget();auto* Target=Renderer.DrawWidget(Screen,{1100,850});if(!Target)return false;
    Renderer.DrawWidget(Target,Screen,{1100,850},.1f);FlushRenderingCommands();TArray<FColor> Pixels;
    if(!Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels))return false;
    for(auto& Pixel:Pixels)Pixel.A=255;TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(1100,850,Pixels,PNG);
    return FFileHelper::SaveArrayToFile(PNG,*(Directory/FString(File)));
}
struct FSession
{
    UGameInstance* GI=NewObject<UGameInstance>(GEngine);
    UWorld* World=nullptr;UICWorldStateSubsystem* State=nullptr;UICCodexSubsystem* Codex=nullptr;
    UICPetActivitySubsystem* Pets=nullptr;UICTimeSubsystem* Time=nullptr;const FGuid Fence=AICPetFence::StarterRanchID();
    FSession()
    {
        GI->InitializeStandalone();World=GI->GetWorld();State=GI->GetSubsystem<UICWorldStateSubsystem>();
        Codex=GI->GetSubsystem<UICCodexSubsystem>();Pets=GI->GetSubsystem<UICPetActivitySubsystem>();Time=GI->GetSubsystem<UICTimeSubsystem>();
        FICWorldState W;W.bPlayerCreated=true;W.PlayerName=TEXT("Pet test");W.FirstSkill=TEXT("SKL_NPC_R01_002");
        FICCharacterState P;P.CharacterId=UICWorldStateSubsystem::PlayerId();P.Kind=EICCharacterKind::Player;W.Characters.Add(P.CharacterId,P);
        W.Codex.PetEssence.Add(0,2000);W.Codex.PetEssence.Add(1,100);W.Codex.PetEssence.Add(2,99);
        W.PlayerHouse.SetStarterLayout();
        State->RestoreState(W);
    }
    ~FSession(){GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPetRosterLifecycle,"IC.Pets.RosterLifecycle",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICPetRosterLifecycle::RunTest(const FString&)
{
    ICPetChecks::FSession F;FText Why;
    TestFalse(TEXT("Essence alone does not reveal species"),F.Codex->IsPetUnlocked(0));
    TestFalse(TEXT("Species cannot be equipped"),F.Codex->EquipPet(0,UICWorldStateSubsystem::PlayerId()));
    TestFalse(TEXT("99 essence cannot synthesize"),F.Pets->Synthesize(2,Why));
    TestEqual(TEXT("Failed synthesis keeps essence"),F.Codex->GetPetEssence(2),99);
    TestTrue(TEXT("100 essence creates an owned pet"),F.Pets->Synthesize(0,Why));
    TestEqual(TEXT("Only 100 consumed"),F.Codex->GetPetEssence(0),1900);
    TestTrue(TEXT("First synthesis reveals codex"),F.Codex->IsPetUnlocked(0));
    TestTrue(TEXT("Other parent synthesis"),F.Pets->Synthesize(1,Why));
    TestEqual(TEXT("Both parents count toward capacity"),F.Pets->OwnedPets().Num(),2);
    const auto Journal=F.Codex->GetPetIDs();
    TestFalse(TEXT("Same individual cannot be both parents"),F.Pets->StartBreeding(F.Fence,1000,1000));
    TestFalse(TEXT("Retired crop workflow blocked"),F.Pets->StartAtlasBreeding(F.Fence,0));
    if(!TestTrue(TEXT("Two owned parents start breeding"),F.Pets->StartBreeding(F.Fence,1000,1001)))return false;
    const auto Job=F.State->GetCodexState().Breeding.FindChecked(F.Fence);
    TestEqual(TEXT("Seven game days, not play seconds"),Job.ReadyAtMinute-F.Time->GetClock().GameMinute,10080.);
    TestFalse(TEXT("Breeding parent cannot be released"),F.Pets->ReleasePet(1000,Why));
    TestFalse(TEXT("Breeding parent cannot be equipped"),F.Codex->EquipPet(1000,UICWorldStateSubsystem::PlayerId()));
    TestFalse(TEXT("Cannot claim early"),F.Pets->ClaimHatch(F.Fence,TEXT("별빛")));
    auto* Save=NewObject<UICSaveGame>();Save->WorldState=F.State->ExportState();Save->Clock=F.Time->GetClock();TArray<uint8> Bytes;
    TestTrue(TEXT("Production save envelope serializes pending genetics"),UICSaveGame::EncodeForFile(Save,Bytes));
    auto* Loaded=UICSaveGame::DecodeFile(Bytes);if(!TestNotNull(TEXT("Production save reload succeeds"),Loaded))return false;
    TestTrue(TEXT("Restore without reroll"),F.State->RestoreState(Loaded->WorldState));
    const auto Reloaded=F.State->GetCodexState().Breeding.FindChecked(F.Fence);
    TestEqual(TEXT("Body inheritance persists"),Reloaded.Pending.Monster,Job.Pending.Monster);
    TestEqual(TEXT("Color inheritance persists"),Reloaded.Pending.ColorSource,Job.Pending.ColorSource);
    TestEqual(TEXT("Face inheritance persists"),Reloaded.Pending.FaceSource,Job.Pending.FaceSource);
    TestEqual(TEXT("Rare roll persists"),Reloaded.Pending.bRare,Job.Pending.bRare);
    TestEqual(TEXT("Inherited stat array survives save"),Reloaded.Pending.InheritedStats.Num(),Job.Pending.InheritedStats.Num());
    for(int32 I=0;I<Job.Pending.InheritedStats.Num();++I)
    {TestEqual(TEXT("Inherited stat kind persists"),Reloaded.Pending.InheritedStats[I].Stat,Job.Pending.InheritedStats[I].Stat);TestEqual(TEXT("Inherited value persists"),Reloaded.Pending.InheritedStats[I].Flat,Job.Pending.InheritedStats[I].Flat);}
    for(int32 I=0;I<8;++I)TestTrue(TEXT("Same species synthesis makes distinct pets"),F.Pets->Synthesize(0,Why));
    TestEqual(TEXT("Capacity includes parents"),F.Pets->OwnedPets().Num(),10);
    const int32 Essence=F.Codex->GetPetEssence(0);
    TestFalse(TEXT("Eleventh synthesis blocked"),F.Pets->Synthesize(0,Why));TestFalse(TEXT("Capacity warning exists"),Why.IsEmpty());
    TestEqual(TEXT("Full roster consumes no essence"),F.Codex->GetPetEssence(0),Essence);
    auto Clock=F.Time->GetClock();Clock.GameMinute=Job.ReadyAtMinute;TestTrue(TEXT("Seven days elapsed"),F.Time->RestoreClock(Clock));
    TestFalse(TEXT("Full roster blocks offspring receipt"),F.Pets->ClaimHatch(F.Fence,TEXT("별빛")));
    TestTrue(TEXT("Ready child preserved when full"),F.State->GetCodexState().Breeding.Contains(F.Fence));
    Save->WorldState=F.State->ExportState();Save->Clock=F.Time->GetClock();
    TestTrue(TEXT("Full roster and ready child save"),UICSaveGame::EncodeForFile(Save,Bytes));
    Loaded=UICSaveGame::DecodeFile(Bytes);if(!TestNotNull(TEXT("Full roster reload"),Loaded))return false;
    TestTrue(TEXT("Full roster restores"),F.State->RestoreState(Loaded->WorldState));
    TestTrue(TEXT("Release non-parent"),F.Pets->ReleasePet(1002,Why));
    TestTrue(TEXT("Release does not revoke discovery"),F.Codex->IsPetUnlocked(0));
    TestFalse(TEXT("Empty name rejected"),F.Pets->ClaimHatch(F.Fence,TEXT("  ")));
    TestFalse(TEXT("Multiline name rejected"),F.Pets->ClaimHatch(F.Fence,TEXT("bad\nname")));
    TestTrue(TEXT("Claim child after freeing slot"),F.Pets->ClaimHatch(F.Fence,TEXT("별빛")));
    TestEqual(TEXT("Owned count capped"),F.Pets->OwnedPets().Num(),10);
    TestEqual(TEXT("Offspring absent from codex list"),F.Codex->GetPetIDs().Num(),Journal.Num());
    TestEqual(TEXT("Only synthesized species discovered"),F.State->GetCodexState().UnlockedPets.Num(),2);
    TestTrue(TEXT("Parents stay owned"),F.State->GetCodexState().Individuals.Contains(1000)&&F.State->GetCodexState().Individuals.Contains(1001));
    TestFalse(TEXT("Cannot collect twice"),F.Pets->ClaimHatch(F.Fence,TEXT("또")));
    TestEqual(TEXT("Name saved"),F.Codex->PetName(1010).ToString(),FString(TEXT("별빛")));
    TestTrue(TEXT("Child equips"),F.Codex->EquipPet(1010,UICWorldStateSubsystem::PlayerId()));
    TestTrue(TEXT("Deleting equipped child unequips it"),F.Pets->ReleasePet(1010,Why));
    TestEqual(TEXT("No dangling equipment"),F.Codex->GetEquippedPet(UICWorldStateSubsystem::PlayerId()),INDEX_NONE);
    TestTrue(TEXT("Parents breed again"),F.Pets->StartBreeding(F.Fence,1000,1001));
    TestTrue(TEXT("Cancel releases parents"),F.Pets->CancelBreeding(F.Fence));
    TestTrue(TEXT("Parent available after cancel"),F.Pets->IdlePets().Contains(1000));
    auto CompanionWorld=F.State->ExportState();FICCharacterState Companion;Companion.CharacterId=TEXT("NPC_R01_002");Companion.Kind=EICCharacterKind::Recruitable;
    Companion.Mode=EICCharacterMode::Companion;Companion.PartySlot=0;Companion.Affinity=300;CompanionWorld.Characters.Add(Companion.CharacterId,Companion);
    TestTrue(TEXT("Restore active companion fixture"),F.State->RestoreState(CompanionWorld));
    TestEqual(TEXT("Player and active companion available"),F.Codex->GetPartyMembers().Num(),2);
    TestTrue(TEXT("Owned pet can equip to active companion"),F.Codex->EquipPet(1000,Companion.CharacterId));
    TestFalse(TEXT("Same individual cannot equip to two characters"),F.Codex->EquipPet(1000,UICWorldStateSubsystem::PlayerId()));
    TestTrue(TEXT("Releasing companion pet is supported"),F.Pets->ReleasePet(1000,Why));
    TestEqual(TEXT("Companion equipment clears on release"),F.Codex->GetEquippedPet(Companion.CharacterId),INDEX_NONE);
    TestTrue(TEXT("Final state validates"),UICWorldStateSubsystem::ValidateState(F.State->ExportState()));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPetGeneticsCheck,"IC.Pets.ParentInheritance",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICPetGeneticsCheck::RunTest(const FString&)
{
    ICPetChecks::FSession F;
    FICPetIndividual A,B;A.Monster=TEXT("MON_R01_001");B.Monster=TEXT("MON_R01_002");A.Region=B.Region=TEXT("R01");
    A.ColorSource=A.FaceSource=A.Monster;B.ColorSource=B.FaceSource=B.Monster;A.bGenetic=B.bGenetic=true;
    for(EICStat Stat:{EICStat::STR,EICStat::CON,EICStat::INT})
    {FICStatModifier M;M.Stat=Stat;M.Flat=3;A.InheritedStats.Add(M);M.Flat=7;B.InheritedStats.Add(M);}
    FICPetActivityRow Rule=*F.Pets->Rules(TEXT("R01"));Rule.MutationChance=-1;
    TSet<FName> Bodies,Colors,Faces;bool Mixed=false;
    for(int32 I=0;I<128;++I)
    {
        const auto C=F.Pets->Generate(A,B,Rule,TEXT("R01"));Bodies.Add(C.Monster);Colors.Add(C.ColorSource);Faces.Add(C.FaceSource);
        Mixed|=C.Monster!=C.ColorSource||C.Monster!=C.FaceSource;
        TestTrue(TEXT("Body inherited from an actual parent"),C.Monster==A.Monster||C.Monster==B.Monster);
        TestFalse(TEXT("No mutation in controlled normal fixture"),C.bRare);
        for(const auto& M:C.InheritedStats)
        {
            const FName Source=M.Stat==EICStat::STR?C.ColorSource:M.Stat==EICStat::CON?C.Monster:C.FaceSource;
            TestEqual(TEXT("Stat follows corresponding trait donor"),M.Flat,Source==A.Monster?3.:7.);
        }
        FICDefinitionResult R;FICMonsterRow Appearance=*F.GI->GetSubsystem<UICDefinitionSubsystem>()->Find<FICMonsterRow>(C.Monster,R);
        F.Pets->BuildIndividual(C,Appearance);
        const auto* Color=F.GI->GetSubsystem<UICDefinitionSubsystem>()->Find<FICMonsterRow>(C.ColorSource,R);
        const auto* Face=F.GI->GetSubsystem<UICDefinitionSubsystem>()->Find<FICMonsterRow>(C.FaceSource,R);
        TestEqual(TEXT("Body material comes from color donor"),Appearance.MaterialOverrides[0].ToSoftObjectPath(),Color->MaterialOverrides[0].ToSoftObjectPath());
        TestEqual(TEXT("Face material comes from face donor"),Appearance.MaterialOverrides[1].ToSoftObjectPath(),Face->MaterialOverrides[1].ToSoftObjectPath());
    }
    TestEqual(TEXT("Both bodies attainable"),Bodies.Num(),2);TestEqual(TEXT("Both colors attainable"),Colors.Num(),2);TestEqual(TEXT("Both faces attainable"),Faces.Num(),2);
    TestTrue(TEXT("Independent mixed phenotype attainable"),Mixed);
    Rule.MutationChance=1;auto C=F.Pets->Generate(A,B,Rule,TEXT("R01"));TestTrue(TEXT("Forced rare variant"),C.bRare);
    for(const auto& M:C.InheritedStats)TestTrue(TEXT("Rare bonus rounded and applied once"),M.Flat==3.||M.Flat==8.);
    B.Monster=TEXT("MON_R01_BOSS_001");C=F.Pets->Generate(A,B,Rule,TEXT("R01"));
    TestEqual(TEXT("Incompatible rigs retain body donor color"),C.ColorSource,C.Monster);
    TestEqual(TEXT("Incompatible rigs retain body donor face"),C.FaceSource,C.Monster);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPetRosterMigrationCheck,"IC.Pets.LegacyMigration",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICPetRosterMigrationCheck::RunTest(const FString&)
{
    ICPetChecks::FSession F;auto W=F.State->ExportState();W.Codex.PetRosterVersion=0;
    W.Codex.CharacterPets.Add(UICWorldStateSubsystem::PlayerId(),0);W.Codex.UnlockedPets.Add(0);
    W.AchievementProgressJSON.Add(TEXT("ACH_V3_BREED_35"),TEXT("{\"count\":2,\"completed\":false}"));
    W.PlayerHouse.LayoutVersion = 7;
    W.PlayerHouse.PlotTier = 2;
    FICHousePiece OldFence;
    OldFence.ID = FGuid::NewGuid();
    OldFence.Kind = EICHousePiece::PetFence;
    OldFence.Cell = {20,-2};
    OldFence.SetPlacementSize();
    W.PlayerHouse.Pieces.Add(OldFence);
    auto& J=W.Codex.Breeding.Add(OldFence.ID);J.bAtlasJob=true;J.ParentA=1;J.ReadyAtPlaySecond=21600;J.Pending.Monster=TEXT("MON_R01_002");J.Pending.Region=TEXT("R01");J.Pending.bAtlasPermanent=true;
    ICPetRosterMigration::Normalize(W,100);
    TestTrue(TEXT("A legacy fence layout converts to the fixed ranch"), W.PlayerHouse.UpgradeLegacyCells());
    UICPetActivitySubsystem::PromoteLegacyRanchJob(W);
    TestFalse(TEXT("The previous pen is removed"), W.Codex.Breeding.Contains(OldFence.ID));
    TestEqual(TEXT("Equipped species converted to actual pet"),W.Codex.Individuals.Num(),1);
    TestEqual(TEXT("Existing essence not charged"),W.Codex.PetEssence.FindRef(0),2000);
    const auto* Job = W.Codex.Breeding.Find(F.Fence);
    if (TestNotNull(TEXT("The pending hatch is available at the fixed ranch"), Job))
    {
        TestTrue(TEXT("Paid egg preserved ready"),Job->bLegacyHatch);
        TestFalse(TEXT("Old crop job removed"),Job->bAtlasJob);
    }
    TestFalse(TEXT("Retired partial refund achievement cleared"),W.AchievementProgressJSON.Contains(TEXT("ACH_V3_BREED_35")));
    ICPetRosterMigration::Normalize(W,500);TestEqual(TEXT("Migration idempotent"),W.Codex.Individuals.Num(),1);
    TestTrue(TEXT("Migrated state validates"),UICWorldStateSubsystem::ValidateState(W));

    auto& Codex = W.Codex;
    Codex.PetRosterVersion = 2;
    Codex.PetEssence.Add(25, 47);
    Codex.UnlockedPets.Add(25);
    FICPetIndividual Owned;
    Owned.Monster = Owned.ColorSource = Owned.FaceSource = TEXT("MON_R04_001");
    Owned.Name = TEXT("농사마을 펫");
    Owned.Region = TEXT("R04");
    Owned.bAtlasPermanent = true;
    Codex.Individuals.Add(Codex.NextIndividualID++, Owned);
    ICPetRosterMigration::Normalize(W, 500);
    TestTrue(TEXT("A saved R04 individual restores discovery under its distinct species index"), Codex.UnlockedPets.Contains(29));
    TestTrue(TEXT("The prior shared discovery remains under the original index"), Codex.UnlockedPets.Contains(25));
    TestEqual(TEXT("Previous pooled essence remains available"), Codex.PetEssence.FindRef(25), 47);
    TestFalse(TEXT("Migration never duplicates pooled essence"), Codex.PetEssence.Contains(29));
    TestTrue(TEXT("Separated species still validate in an existing save"), UICWorldStateSubsystem::ValidateState(W));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPetRosterAssetsCheck,"IC.Pets.AssetsAndInteraction",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICPetRosterAssetsCheck::RunTest(const FString&)
{
    ICPetChecks::FSession F;
    auto* Type=LoadClass<AICPetEssenceCombiner>(nullptr,TEXT("/Game/IsekaiClass/Life/Crafting/BP_IC_PetEssenceCombiner.BP_IC_PetEssenceCombiner_C"));
    if(!TestNotNull(TEXT("Saved combiner blueprint"),Type))return false;
    TestNotNull(TEXT("Saved synthesis WBP"),LoadClass<UICPetActivitiesWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_PetSynthesizer.WBP_IC_PetSynthesizer_C")));
    auto* D=F.GI->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult R;
    const auto* Recipe=D->Find<FICRecipeRow>(TEXT("RCP_ATLAS_H_ATLAS_PET_COMBINER"),R);
    TestTrue(TEXT("Discoverable recipe makes installable housing part"),
        Recipe&&Recipe->bRequiresRecipeDiscovery&&Recipe->HousingVariant==TEXT("ATLAS_PET_COMBINER")&&Recipe->HousingCount==1);
    auto* Styles=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Life/DT_IC_HouseStyle.DT_IC_HouseStyle"));
    const auto* Style=Styles?Styles->FindRow<FICHouseStyleRow>(TEXT("ATLAS_PET_COMBINER"),TEXT("Pet tests")):nullptr;
    TestTrue(TEXT("Construction functional class"),Style&&Style->PlacementClass.LoadSynchronous()==Type);
    auto& Context=*GEngine->GetWorldContextFromWorld(F.World);auto* View=NewObject<UGameViewportClient>(GEngine);Context.GameViewport=View;
    View->Init(Context,F.GI,false);F.World->InitializeActorsForPlay(FURL(),false);
    PRAGMA_DISABLE_DEPRECATION_WARNINGS
    View->SetViewportOverlayWidget(nullptr,SNew(SOverlay));
    PRAGMA_ENABLE_DEPRECATION_WARNINGS
    auto* PC=F.World->SpawnActor<AICPlayerController>();FString Error;PC->SetPlayer(F.GI->CreateLocalPlayer(0,Error,false));
    auto* Pawn=F.World->SpawnActor<AICPlayerCharacter>();PC->Possess(Pawn);PC->bCreated=true;PC->Menu.Reset();
    auto* Machine=F.World->SpawnActor<AICPetEssenceCombiner>(Type,FVector(100,0,0),FRotator::ZeroRotator);
    TestTrue(TEXT("Nearby machine access"),Machine->CanAccess(PC));
    TestTrue(TEXT("Actor interaction opens synthesis UI"),Machine->TryInteract_Implementation(PC));
    TArray<UUserWidget*> Screens;UWidgetBlueprintLibrary::GetAllWidgetsOfClass(F.World,Screens,UICPetActivitiesWidget::StaticClass(),false);
    auto* Screen=Screens.IsEmpty()?nullptr:Cast<UICPetActivitiesWidget>(Screens.Last());
    if(!TestNotNull(TEXT("Synthesis screen is attached"),Screen))return false;
    TestTrue(TEXT("Capture real synthesis WBP"),ICPetChecks::Capture(Screen,TEXT("01-synthesizer.png")));
    auto* Button=Cast<UButton>(Screen->GetWidgetFromName(TEXT("PetPrimary")));
    if(!TestNotNull(TEXT("Synthesis action button"),Button))return false;
    Button->OnClicked.Broadcast();TestEqual(TEXT("UI button consumes exactly 100"),F.Codex->GetPetEssence(0),1900);
    TestEqual(TEXT("UI button creates owned pet"),F.Pets->OwnedPets().Num(),1);
    auto* JournalType=LoadClass<UICCodexMenuWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_CodexMenu.WBP_IC_CodexMenu_C"));
    if(!TestNotNull(TEXT("Actual species codex WBP"),JournalType))return false;
    auto* Journal=CreateWidget<UICCodexMenuWidget>(PC,JournalType);Journal->TakeWidget();Journal->SelectCategory(1);
    TestTrue(TEXT("First synthesis opens species journal detail"),Journal->OpenCell(0));
    auto* Detail=Journal->GetWidgetFromName(TEXT("DetailPopup"));
    TestEqual(TEXT("Journal has no direct equip button"),CastChecked<UUserWidget>(Detail)->GetWidgetFromName(TEXT("BTN_Primary"))->GetVisibility(),ESlateVisibility::Collapsed);
    TestEqual(TEXT("Journal lists species only"),Journal->Cells.Num(),F.Codex->PetSpecies().Num());Journal->ClosePopup();
    FText Why;while(F.Pets->OwnedPets().Num()<10)if(!F.Pets->Synthesize(0,Why))break;
    Button->OnClicked.Broadcast();
    TestEqual(TEXT("Full roster warning dialog visible"),Screen->GetWidgetFromName(TEXT("PetNotice"))->GetVisibility(),ESlateVisibility::Visible);
    TestTrue(TEXT("Capture full capacity warning"),ICPetChecks::Capture(Screen,TEXT("02-capacity-warning.png")));
    auto* UI=PC->GetLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>();UI->CloseScreen(Screen);PC->Menu.Reset();
    auto* Manager=UICPetActivitiesWidget::Create(PC,EICPetPanel::Equipment);Manager->SetCompanion(UICWorldStateSubsystem::PlayerId());Manager->RefreshChoices();
    TestTrue(TEXT("Capture pet management WBP"),ICPetChecks::Capture(Manager,TEXT("03-pet-management.png")));
    CastChecked<UButton>(Manager->GetWidgetFromName(TEXT("PetRelease")))->OnClicked.Broadcast();
    TestEqual(TEXT("Release asks confirmation first"),F.Pets->OwnedPets().Num(),10);
    CastChecked<UButton>(Manager->GetWidgetFromName(TEXT("PetConfirmRelease")))->OnClicked.Broadcast();
    TestEqual(TEXT("Release confirmation removes exactly one"),F.Pets->OwnedPets().Num(),9);
    auto WithCompanion=F.State->ExportState();
    FICCharacterState Companion;
    Companion.CharacterId=TEXT("NPC_R01_002");Companion.Kind=EICCharacterKind::Recruitable;
    Companion.Mode=EICCharacterMode::Companion;Companion.PartySlot=0;Companion.Affinity=300;
    WithCompanion.Characters.Add(Companion.CharacterId,Companion);
    TestTrue(TEXT("Restore the ranch selector's active companion"),F.State->RestoreState(WithCompanion));
    auto* Fence=F.World->SpawnActor<AICPetFence>(FVector(150,0,0),FRotator::ZeroRotator);
    const auto RanchID = AICPetFence::StarterRanchID();
    Fence->SetStarterRanchMesh(F.Pets->Rules(TEXT("R01"))->FenceMesh.LoadSynchronous());
    TestEqual(TEXT("Fixed ranch can be used without a built house piece"), Fence->PieceID, RanchID);
    TestTrue(TEXT("Ranch interaction opens the owned-pets screen"), Fence->TryInteract_Implementation(PC));
    Screens.Reset(); UWidgetBlueprintLibrary::GetAllWidgetsOfClass(F.World,Screens,UICPetActivitiesWidget::StaticClass(),false);
    auto* Breeding = Screens.IsEmpty() ? nullptr : Cast<UICPetActivitiesWidget>(Screens.Last());
    if (!TestNotNull(TEXT("Ranch screen is attached"), Breeding)) return false;
    const auto RanchSurface=Breeding->TakeWidget();
    const auto Caption = [Breeding](const TCHAR* Name){ return CastChecked<UTextBlock>(Breeding->GetWidgetFromName(Name))->GetText().ToString(); };
    const auto Click = [Breeding](const TCHAR* Name){ CastChecked<UButton>(Breeding->GetWidgetFromName(Name))->OnClicked.Broadcast(); };
    TestTrue(TEXT("The compact first page uses only the ranch title"),Caption(TEXT("RanchTitle"))==TEXT("사육장")&&
        !Breeding->GetWidgetFromName(TEXT("PetHeading"))->IsVisible());
    const auto& BreedStyle=CastChecked<UButton>(Breeding->GetWidgetFromName(TEXT("PetCare")))->GetStyle();
    const auto& ScoutStyle=CastChecked<UButton>(Breeding->GetWidgetFromName(TEXT("PetFarm")))->GetStyle();
    TestTrue(TEXT("The two watercolor actions use distinct ribbons"),BreedStyle.Normal.GetResourceObject()&&
        ScoutStyle.Normal.GetResourceObject()&&BreedStyle.Normal.GetResourceObject()!=ScoutStyle.Normal.GetResourceObject());
    for (const auto* ActionStyle : {&BreedStyle,&ScoutStyle})
        TestTrue(TEXT("The ribbon darkens on hover"),ActionStyle->Hovered.GetResourceObject()==ActionStyle->Normal.GetResourceObject()&&
            ActionStyle->Hovered.TintColor.GetSpecifiedColor().GetLuminance()<ActionStyle->Normal.TintColor.GetSpecifiedColor().GetLuminance());
    TestEqual(TEXT("The gift-style selector starts on the player"),Caption(TEXT("RanchMemberName")),F.Codex->CharacterName(UICWorldStateSubsystem::PlayerId()).ToString());
    Click(TEXT("RanchNextMember"));
    TestEqual(TEXT("The next arrow selects the player's companion"),Caption(TEXT("RanchMemberName")),F.Codex->CharacterName(Companion.CharacterId).ToString());
    Click(TEXT("RanchEquip"));
    TestTrue(TEXT("The selector equips the chosen pet to the selected companion"),F.Codex->GetEquippedPet(Companion.CharacterId)>=1000);
    Click(TEXT("RanchUnequip"));
    TestEqual(TEXT("Unequip clears the selected companion"),F.Codex->GetEquippedPet(Companion.CharacterId),INDEX_NONE);
    Click(TEXT("RanchPreviousMember"));
    TestEqual(TEXT("The previous arrow returns to the player"),Caption(TEXT("RanchMemberName")),F.Codex->CharacterName(UICWorldStateSubsystem::PlayerId()).ToString());
    Click(TEXT("PetFarm"));
    TestEqual(TEXT("Scout action opens the tracking page"), Caption(TEXT("RanchTitle")), FString(TEXT("정찰하기")));
    TestTrue(TEXT("The scout card and results sit side by side"),Breeding->GetWidgetFromName(TEXT("RanchScoutSelector"))->IsVisible()&&
        Breeding->GetWidgetFromName(TEXT("RanchActivityResult"))->IsVisible());
    Click(TEXT("PetClose"));
    Click(TEXT("PetCare"));
    const auto* FirstParent=CastChecked<UComboBoxString>(Breeding->GetWidgetFromName(TEXT("PetFirst")));
    const auto* SecondParent=CastChecked<UComboBoxString>(Breeding->GetWidgetFromName(TEXT("PetSecond")));
    TestTrue(TEXT("Parent selection uses the gift arrows"),Breeding->GetWidgetFromName(TEXT("RanchParentANext"))->IsVisible()&&
        SecondParent->GetVisibility()==ESlateVisibility::Collapsed);
    const FString OldParent=FirstParent->GetSelectedOption();
    const FString OtherParent=SecondParent->GetSelectedOption();
    Click(TEXT("RanchParentANext"));
    TestTrue(TEXT("Next parent arrow skips the dragon in the other card"),FirstParent->GetSelectedOption()!=OldParent&&
        FirstParent->GetSelectedOption()!=OtherParent&&SecondParent->GetSelectedOption()==OtherParent);
    for(int32 Index=0;Index<2;++Index)
    {
        auto* ParentImage=Cast<UImage>(Breeding->GetWidgetFromName(FName(*FString::Printf(TEXT("BreedParentImage%d"),Index))));
        auto* ParentName=Cast<UTextBlock>(Breeding->GetWidgetFromName(FName(*FString::Printf(TEXT("BreedParentName%d"),Index))));
        TestTrue(TEXT("Both parents show a portrait and name"),ParentImage&&ParentImage->GetBrush().GetResourceObject()&&ParentName&&!ParentName->GetText().IsEmpty());
    }
    TestTrue(TEXT("Capture parent selection"),ICPetChecks::Capture(Breeding,TEXT("04-parent-selection.png")));
    CastChecked<UButton>(Breeding->GetWidgetFromName(TEXT("PetPrimary")))->OnClicked.Broadcast();
    TestTrue(TEXT("UI starts two-parent job in the ranch"),F.State->GetCodexState().Breeding.Contains(RanchID));
    if(F.State->GetCodexState().Breeding.Contains(RanchID))
    {
        auto Clock=F.Time->GetClock();Clock.GameMinute=F.State->GetCodexState().Breeding[RanchID].ReadyAtMinute;F.Time->RestoreClock(Clock);Breeding->RefreshChoices();
        CastChecked<UEditableTextBox>(Breeding->GetWidgetFromName(TEXT("PetName")))->SetText(FText::FromString(TEXT("달빛")));
        TestTrue(TEXT("Capture ready naming UI"),ICPetChecks::Capture(Breeding,TEXT("05-name-offspring.png")));
        CastChecked<UButton>(Breeding->GetWidgetFromName(TEXT("PetPrimary")))->OnClicked.Broadcast();
        TestEqual(TEXT("UI claims named child"),F.Pets->OwnedPets().Num(),10);
        TestEqual(TEXT("UI name is stored"),F.Codex->PetName(1010).ToString(),FString(TEXT("달빛")));
        TestEqual(TEXT("The result panel displays the claimed hatchling"),Caption(TEXT("RanchResultName")),FString(TEXT("달빛")));
        TestTrue(TEXT("Capture the hatchling result"),ICPetChecks::Capture(Breeding,TEXT("06-hatch-result.png")));
    }
    UI->CloseScreen(Breeding);
    if (!Fence->HasActorBegunPlay()) Fence->DispatchBeginPlay();
    TInlineComponentArray<USkeletalMeshComponent*> Models;
    Fence->GetComponents(Models);
    TestEqual(TEXT("All ten owned pets have live ranch meshes"), Models.Num(), 10);
    TArray<FVector> Before;
    for (const auto* Model : Models) Before.Add(Model->GetRelativeLocation());
    for (int32 Frame = 0; Frame < 120; ++Frame) Fence->Tick(1.f / 60.f);
    bool bMoved = false;
    for (int32 Index = 0; Index < Models.Num(); ++Index)
    {
        const FVector Position = Models[Index]->GetRelativeLocation();
        bMoved |= FVector::DistSquared2D(Before[Index], Position) > 25.;
        TestTrue(TEXT("Pet remains within enclosure"), Position.X > 0 && Position.X < 1200 && FMath::Abs(Position.Y) < 400);
    }
    TestTrue(TEXT("Ranch pets roam while the world runs"), bMoved);
    auto ScoutState = F.State->ExportState();
    ScoutState.UnlockedWarps.Add(TEXT("WRP_ATLAS_R01"));
    TestTrue(TEXT("R01 is unlocked for scouting"), F.State->RestoreState(ScoutState));
    TestTrue(TEXT("Ranch can be reopened for scouting"), Fence->TryInteract_Implementation(PC));
    Screens.Reset(); UWidgetBlueprintLibrary::GetAllWidgetsOfClass(F.World,Screens,UICPetActivitiesWidget::StaticClass(),false);
    auto* Scout = Screens.IsEmpty() ? nullptr : Cast<UICPetActivitiesWidget>(Screens.Last());
    if (!TestNotNull(TEXT("Scout starts from an attached ranch screen"), Scout)) return false;
    const auto ScoutSurface=Scout->TakeWidget();
    CastChecked<UButton>(Scout->GetWidgetFromName(TEXT("PetFarm")))->OnClicked.Broadcast();
    CastChecked<UButton>(Scout->GetWidgetFromName(TEXT("RanchScoutNext")))->OnClicked.Broadcast();
    TestTrue(TEXT("Capture the scout selection"),ICPetChecks::Capture(Scout,TEXT("07-scout-selection.png")));
    CastChecked<UButton>(Scout->GetWidgetFromName(TEXT("RanchScoutDispatch")))->OnClicked.Broadcast();
    TestTrue(TEXT("Ranch scout button starts a saved R01 tracking job"), F.State->GetCodexState().Tracking.ID.IsValid());
    TestEqual(TEXT("Scout uses the selected real region"), F.State->GetCodexState().Tracking.Region, FName(TEXT("R01")));
    if (const auto Job=F.State->GetCodexState().Tracking; Job.ID.IsValid())
    {
        auto Clock=F.Time->GetClock();Clock.PlaySecond=Job.ReadyAtSecond;F.Time->RestoreClock(Clock);Scout->RefreshChoices();
        TestTrue(TEXT("Scout reports the actual returned item and amount"),CastChecked<UTextBlock>(Scout->GetWidgetFromName(TEXT("RanchResultName")))
            ->GetText().ToString().Contains(F.Codex->ItemName(Job.Item).ToString()));
        TestTrue(TEXT("Capture the scout reward"),ICPetChecks::Capture(Scout,TEXT("08-scout-result.png")));
        CastChecked<UButton>(Scout->GetWidgetFromName(TEXT("PetPrimary")))->OnClicked.Broadcast();
        TestFalse(TEXT("The report's claim button collects the saved job"),F.State->GetCodexState().Tracking.ID.IsValid());
    }
    UI->CloseScreen(Scout);
    Machine->SetActorLocation(FVector(10000,0,0));TestFalse(TEXT("Remote access blocked"),Machine->CanAccess(PC));
    TestTrue(TEXT("Imported seven-day rule"),F.Pets->Rules(TEXT("R01"))->BreedMinutes==10080);
    return !HasAnyErrors();
}
#endif
