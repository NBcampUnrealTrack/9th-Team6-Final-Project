// NPC 목록이 현재 진행과 호감도 상태를 올바르게 표시하는지 검사합니다.
// 등록된 주민 정보와 화면 항목을 비교합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/HorizontalBox.h"
#include "Codex/ICCodexSubsystem.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Core/Controller/ICPlayerController.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "NPC/Character/ICNPCBase.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "UI/Codex/ICNPCDirectorySubsystem.h"
#include "UI/Codex/ICNPCDirectoryWidget.h"
#include "UI/Codex/ICCodexMenuWidget.h"
#include "UI/Gameplay/ICGameMenuWidget.h"
#include "UI/Framework/ICUITheme.h"
#include "UI/Quest/ICQuestMenuWidget.h"
#include "UI/Settings/ICSettingsWidget.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Engine/TextureRenderTarget2D.h"
#include "AssetCompilingManager.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "RenderingThread.h"
#include "Slate/WidgetRenderer.h"

namespace
{
bool SaveJournalCapture(UUserWidget& Menu,const FString& Folder,const TCHAR* Name)
{
    constexpr int32 Width=1600, Height=900;
    const FVector2D Size(Width,Height);
    const auto Screen=Menu.TakeWidget();
    FAssetCompilingManager::Get().FinishAllCompilation();
    FlushRenderingCommands();
    FWidgetRenderer Renderer(false);
    auto* Target=Renderer.DrawWidget(Screen,Size);
    if(!Target)return false;
    Renderer.DrawWidget(Target,Screen,Size,.1f);
    FlushRenderingCommands();
    TArray<FColor> Pixels;
    if(!Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels))return false;
    // The render target returns linear bytes, while the preview PNG uses sRGB.
    for(auto& Pixel:Pixels)
    {
        Pixel=Pixel.ReinterpretAsLinear().ToFColorSRGB();
        Pixel.A=255;
    }
    TArray64<uint8> PNG;
    FImageUtils::PNGCompressImageArray(Width,Height,Pixels,PNG);
    return FFileHelper::SaveArrayToFile(PNG,*(Folder/Name));
}
}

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
            FString CaptureDir;
            const bool bCapture=FParse::Value(FCommandLine::Get(),TEXT("ICJournalCaptureDir="),CaptureDir);
            if(bCapture)IFileManager::Get().MakeDirectory(*CaptureDir,true);
            const auto* Paper=CastChecked<UBorder>(Menu->GetWidgetFromName(TEXT("MenuCard")));
            const auto* Body=CastChecked<UBorder>(Menu->GetWidgetFromName(TEXT("MenuContent")));
            const FSlateBrush SharedPaper = ICUITheme::MenuPaperBrush();
            for(const FName Tab:UICGameMenuWidget::Tabs())
            {
                TestTrue(TEXT("Each game menu tab opens in the shared menu"),Menu->SelectTab(Tab));
                TestTrue(TEXT("All game menu tabs keep the identical paper and transparent body"),
                    Paper->Background.GetResourceObject()==SharedPaper.GetResourceObject()&&Body->GetBrushColor()==FLinearColor::Transparent);
                TestEqual(TEXT("The paper image is displayed in its original color"), Paper->GetBrushColor(), FLinearColor::White);
            }
            TestTrue(TEXT("NPC tab can open"),Menu->SelectTab(TEXT("NPC")));
            TestEqual(TEXT("Starts in rural village"),Directory->GetRegion(),FName(TEXT("R01")));
            auto* ArrowArt = LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/GiftPicker/T_IC_Gift_Arrow.T_IC_Gift_Arrow"));
            TestNotNull(TEXT("Gift arrow texture is available"),ArrowArt);
            const auto Arrow = [Screen](const TCHAR* Name){ return CastChecked<UButton>(Screen->GetWidgetFromName(Name)); };
            for (const TCHAR* ButtonName : {TEXT("BTN_RegionPrev"),TEXT("BTN_RegionNext"),TEXT("BTN_NPCPrev"),TEXT("BTN_NPCNext")})
            {
                const auto& Brush = Arrow(ButtonName)->GetStyle().Normal;
                TestEqual(TEXT("Skill paging buttons use the existing arrow artwork"),Brush.GetResourceObject(),static_cast<UObject*>(ArrowArt));
                TestEqual(TEXT("Skill arrows keep the original texture color"),Brush.TintColor.GetSpecifiedColor(),FLinearColor::White);
            }
            Arrow(TEXT("BTN_RegionNext"))->OnClicked.Broadcast();
            TestTrue(TEXT("Region next button selects another region"),Directory->GetRegion()!=TEXT("R01"));
            Arrow(TEXT("BTN_RegionPrev"))->OnClicked.Broadcast();
            TestEqual(TEXT("Region previous button returns to the starting region"),Directory->GetRegion(),FName(TEXT("R01")));
            const int32 StartingNPC = Directory->GetSelectedIndex();
            Arrow(TEXT("BTN_NPCNext"))->OnClicked.Broadcast();
            TestTrue(TEXT("NPC next button selects another NPC"),Directory->GetSelectedIndex()!=StartingNPC);
            Arrow(TEXT("BTN_NPCPrev"))->OnClicked.Broadcast();
            TestEqual(TEXT("NPC previous button returns to the initial NPC"),Directory->GetSelectedIndex(),StartingNPC);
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
                    const auto* GiftList=CastChecked<UHorizontalBox>(Screen->GetWidgetFromName(TEXT("GiftList")));
                    TestEqual(TEXT("The open and undiscovered gifts both have their own card"),GiftList->GetChildrenCount(),2);
                }
            }
            NPC->EndInteraction();NPC->ReleaseForLoad();
            auto* Skill=CastChecked<UButton>(Screen->GetWidgetFromName(TEXT("BTN_Skill")));
            TestTrue(TEXT("Learned skill can open transfer"),Skill->GetIsEnabled());
            if(bCapture)
            {
                State->SetAffinity(TEXT("NPC_R01_001"),220);
                Screen->Refresh();
                TestTrue(TEXT("Capture the live skills tab"),SaveJournalCapture(*Menu,CaptureDir,TEXT("02_Skills.png")));
            }
            Skill->OnClicked.Broadcast();TestTrue(TEXT("Transfer opens confirmation"),Screen->IsModalOpen());
            TestTrue(TEXT("The NPC portrait stays visible while comparing skills"),Screen->GetWidgetFromName(TEXT("IMG_Portrait"))->IsVisible());
            TestTrue(TEXT("The NPC gifts stay visible while comparing skills"),Screen->GetWidgetFromName(TEXT("GiftsPanel"))->IsVisible());
            TestEqual(TEXT("The comparison displays the current staff slot"),CastChecked<UTextBlock>(Screen->GetWidgetFromName(TEXT("TXT_CurrentSkill")))->GetText().ToString(),
                Directory->GetSkillSlots()[2].CurrentSkill.ToString());
            auto* TransferIcon=CastChecked<UImage>(Screen->GetWidgetFromName(TEXT("IMG_TransferSkill")));
            TestNotNull(TEXT("Acquired skill has an actual icon"),Directory->GetSelectedEntry().SkillIcon.Get());
            TestEqual(TEXT("Transfer popup displays the selected NPC skill icon"),
                TransferIcon->GetBrush().GetResourceObject(),static_cast<UObject*>(Directory->GetSelectedEntry().SkillIcon.Get()));
            TestTrue(TEXT("Transfer skill icon is visible"),TransferIcon->IsVisible());
            TestEqual(TEXT("Transfer compares all weapon families"),Directory->GetSkillSlots().Num(),4);
            if(bCapture)
            {
                const auto Original=State->ExportState().Characters.FindChecked(P.CharacterId);
                auto Preview=Original;
                const FName StaffSkill(TEXT("SKL_NPC_R03_202"));
                Preview.UnlockedSkillIDs.Add(StaffSkill);
                Preview.EquippedWeaponSkills.Add(EICWeaponFamily::Staff,StaffSkill);
                TestTrue(TEXT("Preview a comparison with an occupied staff slot"),State->SetCharacterState(Preview));
                Screen->Refresh();
                TestTrue(TEXT("Capture the live skill comparison"),SaveJournalCapture(*Menu,CaptureDir,TEXT("03_SkillSwap.png")));
                TestTrue(TEXT("Restore the empty staff slot test fixture"),State->SetCharacterState(Original));
            }
            TestFalse(TEXT("Other menu tabs are blocked while confirming"),Menu->SelectTab(TEXT("Party")));
            CastChecked<UButton>(Screen->GetWidgetFromName(TEXT("BTN_Cancel")))->OnClicked.Broadcast();
            TestFalse(TEXT("Cancel closes confirmation"),Screen->IsModalOpen());
            TestTrue(TEXT("Cancel preserves empty staff skill"),Codex->EquippedSkills()[2].IsNone());
            auto* Inventory=Player->Inventory.Get();TestTrue(TEXT("Add actual starting staff"),Inventory->AddItem(TEXT("EQP_WPN_STAFF_001"),1,false));
            const int32 Index=Inventory->GetSnapshot().Bag.Slots.IndexOfByPredicate([](const auto& Item){return Item.ItemID==TEXT("EQP_WPN_STAFF_001");});
            TestTrue(TEXT("Equip actual staff"),Inventory->Equip(Index));
            Skill->OnClicked.Broadcast();TestTrue(TEXT("Reopen transfer"),Screen->IsModalOpen());
            CastChecked<UButton>(Screen->GetWidgetFromName(TEXT("BTN_Confirm")))->OnClicked.Broadcast();
            TestFalse(TEXT("Confirm closes transfer"),Screen->IsModalOpen());
            TestEqual(TEXT("Confirmed skill is stored for staff"),Codex->EquippedSkills()[2],FName(TEXT("SKL_NPC_R01_001")));
            TestTrue(TEXT("Normal tabs remain accessible"),Menu->SelectTab(TEXT("Party")));
            if(bCapture)
            {
                auto Sample=State->ExportState();
                for(const FName ID:{FName(TEXT("QST_MAIN_001")),FName(TEXT("QST_MAIN_006")),FName(TEXT("QST_MAIN_007"))})
                    Sample.Quests.FindOrAdd(ID).bAccepted=true;
                Sample.Quests.FindChecked(TEXT("QST_MAIN_001")).bStarted=true;
                TestTrue(TEXT("Show real quest data in the preview journal"),State->ApplyWorldProgress(Sample)&&Menu->SelectTab(TEXT("Quest")));
                TestTrue(TEXT("Capture the journal with its selected quest"),SaveJournalCapture(*Menu,CaptureDir,TEXT("01_Quest.png")));
                Codex->AddPetEssence(0,100);Codex->AddPetEssence(1,100);
                auto* Pets=GI->GetSubsystem<UICPetActivitySubsystem>();
                FText Result;
                Pets->Synthesize(0,Result);Pets->Synthesize(1,Result);
                TestTrue(TEXT("Open the live codex"),Menu->SelectTab(TEXT("Codex")));
                auto* CodexPage=CastChecked<UICCodexMenuWidget>(Menu->GetWidgetFromName(TEXT("CodexContent")));
                CodexPage->SelectCategory(1);
                TestTrue(TEXT("Capture the actual codex categories and cards"),SaveJournalCapture(*Menu,CaptureDir,TEXT("04_Codex.png")));
                const TPair<FName,const TCHAR*> OtherPages[]={
                    {TEXT("Party"),TEXT("05_Party.png")},{TEXT("Inventory"),TEXT("06_Inventory.png")},
                    {TEXT("Mastery"),TEXT("07_Mastery.png")},{TEXT("Settings"),TEXT("08_Settings.png")}
                };
                for(const auto& Page:OtherPages)
                    TestTrue(TEXT("Capture other tabs using the shared background"),Menu->SelectTab(Page.Key)&&SaveJournalCapture(*Menu,CaptureDir,Page.Value));
                auto* SettingsType=LoadClass<UICSettingsWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_Settings.WBP_IC_Settings_C"));
                if(auto* Settings=SettingsType?CreateWidget<UICSettingsWidget>(PC,SettingsType):nullptr)
                {
                    Settings->TakeWidget();
                    const auto* SettingsPaper=CastChecked<UBorder>(Settings->GetWidgetFromName(TEXT("WatercolorSettingsFrame")));
                    TestEqual(TEXT("In-game options use the same paper as the parent menu"),
                        SettingsPaper->Background.GetResourceObject(),Paper->Background.GetResourceObject());
                    TestTrue(TEXT("Capture the in-game options screen"),SaveJournalCapture(*Settings,CaptureDir,TEXT("09_GameSettings.png")));
                }
            }
        }
    }
    Player->ReleaseForLoad();GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
