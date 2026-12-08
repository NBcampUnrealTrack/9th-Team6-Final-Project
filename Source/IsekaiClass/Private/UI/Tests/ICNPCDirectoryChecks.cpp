#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Codex/ICCodexSubsystem.h"
#include "Core/Controller/ICPlayerController.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "NPC/Character/ICNPCBase.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "UI/Codex/ICNPCDirectorySubsystem.h"
#include "UI/Codex/ICNPCDirectoryWidget.h"
#include "UI/Gameplay/ICGameMenuWidget.h"
#include "World/State/ICWorldStateSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICNPCDirectoryCheck, "IC.UI.NPCDirectory.NavigationAndDiscovery",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FICNPCDirectoryCheck::RunTest(const FString&)
{
    auto* GI = NewObject<UGameInstance>(GEngine);
    GI->InitializeStandalone();
    auto* World = GI->GetWorld();
    auto* Directory = GI->GetSubsystem<UICNPCDirectorySubsystem>();
    auto* State = GI->GetSubsystem<UICWorldStateSubsystem>();
    if (TestNotNull(TEXT("NPC directory subsystem"), Directory) && TestNotNull(TEXT("World state"), State))
    {
        Directory->Activate();
        TestEqual(TEXT("All 17 region options"), Directory->GetRegions().Num(), 17);
        TestTrue(TEXT("Select rural village"), Directory->SelectRegion(TEXT("R01")));
        TestEqual(TEXT("R01 includes its residents"), Directory->GetNPCCount(), 11);
        TestFalse(TEXT("Unknown region rejected"), Directory->SelectRegion(TEXT("R99")));
        const auto Hidden = Directory->GetSelectedEntry();
        TestTrue(TEXT("First resident exists"), Hidden.bExists);
        TestFalse(TEXT("Unmet resident hidden"), Hidden.bDiscovered);
        TestEqual(TEXT("Unknown name is masked"), Hidden.Name.ToString(), FString(TEXT("???")));
        TestNull(TEXT("Unknown portrait stays hidden"), Hidden.Portrait.Get());
        TestTrue(TEXT("Unknown gifts stay hidden"), Hidden.Gifts.IsEmpty());
        TestFalse(TEXT("Undiscovered skill cannot transfer"), Directory->BeginTransfer());
        FText Error;
        TestFalse(TEXT("Confirm without a modal does not equip"), Directory->ConfirmTransfer(Error));

        State->RecordNPCConversation(TEXT("NPC_R01_001"));
        const auto Revealed = Directory->GetSelectedEntry();
        TestTrue(TEXT("Conversation reveals NPC"), Revealed.bDiscovered);
        TestFalse(TEXT("NPC name available"), Revealed.Name.IsEmpty());
        TestFalse(TEXT("NPC job available"), Revealed.Job.IsEmpty());
        TestFalse(TEXT("NPC skill available"), Revealed.SkillName.IsEmpty());
        TestTrue(TEXT("Preferred gifts exist"), !Revealed.Gifts.IsEmpty());
        for (const auto& Gift : Revealed.Gifts)
        {
            TestFalse(TEXT("Ungiven gift is undiscovered"), Gift.bDiscovered);
            TestEqual(TEXT("Ungiven gift label is hidden"), Gift.Name.ToString(), FString(TEXT("??")));
            TestNull(TEXT("Ungiven gift icon stays hidden"), Gift.Icon.Get());
        }
        TestTrue(TEXT("Previous wraps to last resident"), Directory->MoveNPC(-1));
        TestEqual(TEXT("Wrapped resident index"), Directory->GetSelectedIndex(), 10);
        TestTrue(TEXT("Next wraps back to first resident"), Directory->MoveNPC(1));
        TestEqual(TEXT("First resident index"), Directory->GetSelectedIndex(), 0);
        TestTrue(TEXT("Change to castle region"), Directory->SelectRegion(TEXT("R05")));
        TestEqual(TEXT("R05 residents include the story-gated friends"), Directory->GetNPCCount(), 23);
    }
    GI->Shutdown();
    if (World) { GEngine->DestroyWorldContext(World); World->DestroyWorld(false); }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICNPCDirectoryWidgetCheck, "IC.UI.NPCDirectory.MenuAndTransfer",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FICNPCDirectoryWidgetCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto& Context=*GEngine->GetWorldContextFromWorld(World);auto* Viewport=NewObject<UGameViewportClient>(GEngine);
    Context.GameViewport=Viewport;Viewport->Init(Context,GI,false);World->InitializeActorsForPlay(FURL(),false);
    auto* PC=World->SpawnActor<AICPlayerController>();FString Reason;PC->SetPlayer(GI->CreateLocalPlayer(0,Reason,false));
    auto* Player=World->SpawnActor<AICPlayerCharacter>();Player->EnableCombat(true,true);PC->Possess(Player);
    auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();auto* Directory=GI->GetSubsystem<UICNPCDirectorySubsystem>();
    auto* Codex=GI->GetSubsystem<UICCodexSubsystem>();
    FICWorldState Data;Data.bPlayerCreated=true;Data.PlayerName=TEXT("NPC test");Data.FirstSkill=TEXT("SKL_NPC_R01_001");
    FICCharacterState P;P.CharacterId=UICWorldStateSubsystem::PlayerId();P.Kind=EICCharacterKind::Player;
    P.UnlockedSkillIDs.Add(Data.FirstSkill);P.EquippedWeaponSkills.Add(EICWeaponFamily::Staff,NAME_None);Data.Characters.Add(P.CharacterId,P);
    TestTrue(TEXT("Initialize NPC directory test world"),State->RestoreState(Data));
    TestTrue(TEXT("Initialize real player"),Player->InitializeState(P.CharacterId));Player->Inventory->BindWorldState(State);
    PC->bCreated=true;PC->Menu=TEXT("Pause");
    auto* Type=LoadClass<UICGameMenuWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_GameMenu.WBP_IC_GameMenu_C"));
    auto* Menu=Type?CreateWidget<UICGameMenuWidget>(PC,Type):nullptr;
    if(TestNotNull(TEXT("Actual game-menu WBP"),Menu))
    {
        const auto Slate=Menu->TakeWidget();
        auto* Screen=Cast<UICNPCDirectoryWidget>(Menu->GetWidgetFromName(TEXT("NPCContent")));
        if(TestNotNull(TEXT("NPC WBP is embedded as a distinct tab"),Screen))
        {
            TestTrue(TEXT("NPC tab can open"),Menu->SelectTab(TEXT("NPC")));
            TestEqual(TEXT("Starts in rural village"),Directory->GetRegion(),FName(TEXT("R01")));
            auto* Name=CastChecked<UTextBlock>(Screen->GetWidgetFromName(TEXT("TXT_Name")));
            TestEqual(TEXT("Unmet NPC remains hidden"),Name->GetText().ToString(),FString(TEXT("???")));
            State->RecordNPCConversation(TEXT("NPC_R01_001"));Screen->Activate();
            TestFalse(TEXT("Met NPC is visible"),Name->GetText().ToString()==TEXT("???"));
            auto* NPC=World->SpawnActor<AICNPCBase>();NPC->AIControllerClass=nullptr;
            if(TestTrue(TEXT("Initialize actual NPC"),NPC->InitializeNPC(TEXT("NPC_R01_001"))))
            {
                NPC->SetActorLocation(Player->GetActorLocation()+FVector(100,0,0));
                TestTrue(TEXT("Give a real preferred gift"),Player->Inventory->AddItem(TEXT("ITM_NEW_CROP_R01_03"),1,false));
                TestTrue(TEXT("NPC accepts that preferred gift"),NPC->TryGiveGift(PC,TEXT("ITM_NEW_CROP_R01_03")));
                const auto Gifts=Directory->GetSelectedEntry().Gifts;
                TestEqual(TEXT("NPC has two favorite gifts"),Gifts.Num(),2);
                if(Gifts.Num()==2)
                {
                    TestFalse(TEXT("Ungiven favorite stays hidden"),Gifts[0].bDiscovered);
                    TestTrue(TEXT("Given favorite is revealed"),Gifts[1].bDiscovered);
                    TestNotNull(TEXT("Revealed gift uses the real item icon"),Gifts[1].Icon.Get());
                    TestTrue(TEXT("Gift summary refreshes in the WBP"),CastChecked<UTextBlock>(Screen->GetWidgetFromName(TEXT("TXT_Gifts")))->GetText().ToString().Contains(TEXT("??")));
                }
            }
            NPC->EndInteraction();NPC->ReleaseForLoad();
            auto* Skill=CastChecked<UButton>(Screen->GetWidgetFromName(TEXT("BTN_Skill")));
            TestTrue(TEXT("Learned skill can open transfer"),Skill->GetIsEnabled());
            Skill->OnClicked.Broadcast();TestTrue(TEXT("Transfer opens confirmation"),Screen->IsModalOpen());
            auto* TransferIcon=CastChecked<UImage>(Screen->GetWidgetFromName(TEXT("IMG_TransferSkill")));
            TestNotNull(TEXT("Acquired skill has an actual icon"),Directory->GetSelectedEntry().SkillIcon.Get());
            TestEqual(TEXT("Transfer popup displays the selected NPC skill icon"),
                TransferIcon->GetBrush().GetResourceObject(),static_cast<UObject*>(Directory->GetSelectedEntry().SkillIcon.Get()));
            TestTrue(TEXT("Transfer skill icon is visible"),TransferIcon->IsVisible());
            TestEqual(TEXT("Transfer compares all weapon families"),Directory->GetSkillSlots().Num(),4);
            TestFalse(TEXT("Other menu tabs are blocked while confirming"),Menu->SelectTab(TEXT("Party")));
            CastChecked<UButton>(Screen->GetWidgetFromName(TEXT("BTN_Cancel")))->OnClicked.Broadcast();
            TestFalse(TEXT("Cancel closes confirmation"),Screen->IsModalOpen());
            TestTrue(TEXT("Cancel preserves empty staff skill"),Codex->EquippedSkills()[2].IsNone());
            auto* Inventory=Player->Inventory.Get();TestTrue(TEXT("Add actual starting staff"),Inventory->AddItem(TEXT("EQP_NEW_STAFF_01"),1,false));
            const int32 Index=Inventory->GetSnapshot().Bag.Slots.IndexOfByPredicate([](const auto& Item){return Item.ItemID==TEXT("EQP_NEW_STAFF_01");});
            TestTrue(TEXT("Equip actual staff"),Inventory->Equip(Index));
            Skill->OnClicked.Broadcast();TestTrue(TEXT("Reopen transfer"),Screen->IsModalOpen());
            CastChecked<UButton>(Screen->GetWidgetFromName(TEXT("BTN_Confirm")))->OnClicked.Broadcast();
            TestFalse(TEXT("Confirm closes transfer"),Screen->IsModalOpen());
            TestEqual(TEXT("Confirmed skill is stored for staff"),Codex->EquippedSkills()[2],FName(TEXT("SKL_NPC_R01_001")));
            TestTrue(TEXT("Normal tabs remain accessible"),Menu->SelectTab(TEXT("Party")));
        }
    }
    Player->ReleaseForLoad();GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
