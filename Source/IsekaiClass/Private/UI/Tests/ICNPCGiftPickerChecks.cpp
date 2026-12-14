// NPC에게 줄 선물을 고르는 화면과 실제 지급 동작을 검사합니다.
// 선택, 취소, 사용 제한이 가방과 호감도에 일관되게 반영되는지 확인합니다.

#if WITH_DEV_AUTOMATION_TESTS
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "UObject/UObjectIterator.h"
#include "RenderingThread.h"
#include "Slate/WidgetRenderer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBorder.h"
#include "Components/GridPanel.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "NPC/Character/ICNPCBase.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Text/ICTextLibrary.h"
#include "Internationalization/StringTable.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "UI/Dialogue/ICNPCGiftWidget.h"
#include "UI/Dialogue/ICNPCDialogueWidget.h"
#include "Components/VerticalBoxSlot.h"
#include "UI/Dialogue/ICDialogueEntryWidget.h"
#include "UI/Dialogue/ICNPCVillagePaymentWidget.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICText.h"
#include "UI/Gameplay/ICInventoryMenuWidget.h"
#include "UI/Life/ICLifeWidgets.h"

namespace
{
bool CaptureModal(UWidget* Widget, const FString& File, bool bRequirePaper = true)
{
#if WITH_EDITOR
    FAssetCompilingManager::Get().FinishAllCompilation();
#endif
    const FVector2D Size(1600, 900);
    const TSharedRef<SWidget> Surface = SNew(SBorder)
        .Padding(0)
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.43f, .47f, .63f))
        [Widget->TakeWidget()];
    FWidgetRenderer Renderer(false, true);
    auto* Target = Renderer.DrawWidget(Surface, Size);
    if (!Target) return false;
    Renderer.DrawWidget(Target, Surface, Size, .1f);
    FlushRenderingCommands();
    TArray<FColor> Pixels;
    FReadSurfaceDataFlags Flags(RCM_UNorm);
    Flags.SetLinearToGamma(false);
    if (!Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels, Flags)) return false;
    // The BGRA8 readback contains linear values. The PNG is viewed as sRGB.
    for (FColor& Pixel : Pixels)
    {
        Pixel = Pixel.ReinterpretAsLinear().ToFColorSRGB();
        Pixel.A = 255;
    }
    const FColor Paper = Pixels[600 * 1600 + 800];
    TArray64<uint8> Png;
    FImageUtils::PNGCompressImageArray(Size.X, Size.Y, Pixels, Png);
    return FFileHelper::SaveArrayToFile(Png, *File) && (!bRequirePaper || (Paper.R > Paper.B && Paper.R > 175));
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICNPCGiftPickerCheck,"IC.UI.NPCGiftPicker",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICNPCGiftPickerCheck::RunTest(const FString&)
{
    auto* Class=LoadClass<UICNPCGiftWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_NPCGiftPicker.WBP_IC_NPCGiftPicker_C"));
    if(!TestNotNull(TEXT("Gift picker WBP exists and compiles"),Class))return false;
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto& Context=*GEngine->GetWorldContextFromWorld(World);auto* Viewport=NewObject<UGameViewportClient>(GEngine);
    Context.GameViewport=Viewport;Viewport->Init(Context,GI,false);World->InitializeActorsForPlay(FURL(),false);
    PRAGMA_DISABLE_DEPRECATION_WARNINGS
    Viewport->SetViewportOverlayWidget(nullptr,SNew(SOverlay));
    PRAGMA_ENABLE_DEPRECATION_WARNINGS
    auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();
    auto* Staging=NewObject<UICInventoryComponent>();Staging->BeginStaging(D,0);
    for(const auto ID:{TEXT("ITM_NEW_R04_G05"),TEXT("ITM_R01_PLANT_01"),TEXT("ITM_NEW_R01_M05"),TEXT("ITM_R01_FISH_BAIT"),TEXT("ITM_QST_001")})
        TestTrue(FString::Printf(TEXT("Seed actual inventory definition %s"), ID),Staging->AddItem(ID,2,false));
    FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("선물선택 검증");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");Initial.Inventory=Staging->GetSnapshot();
    for(auto& Item:Initial.Inventory.Bag.Slots)if(Item.ItemID==TEXT("ITM_NEW_R01_M05"))Item.bLocked=true;
    FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;Initial.Characters.Add(Player.CharacterId,Player);
    TestTrue(TEXT("Inventory state restores"),State->RestoreState(Initial));
    auto* PC=World->SpawnActor<AICPlayerController>();FString Error;PC->SetPlayer(GI->CreateLocalPlayer(0,Error,false));
    auto* Pawn=World->SpawnActor<AICPlayerCharacter>();Pawn->EnableCombat(true,true);PC->Possess(Pawn);PC->bCreated=true;PC->Menu=TEXT("Dialogue");
    Pawn->Inventory->BindWorldState(State);TestTrue(TEXT("Live player initializes"),Pawn->InitializeState(Player.CharacterId));
    auto* NPC=World->SpawnActorDeferred<AICNPCBase>(AICNPCBase::StaticClass(), FTransform::Identity);
    NPC->AutoPossessAI=EAutoPossessAI::Disabled;
    NPC->AIControllerClass=nullptr;
    NPC->FinishSpawning(FTransform::Identity);
    TestTrue(TEXT("Actual NPC initializes"),NPC->InitializeNPC(TEXT("NPC_R01_002")));
    NPC->SetActorLocation(Pawn->GetActorLocation()+FVector(100,0,0));State->SetAffinity(TEXT("NPC_R01_002"),0);
    TestTrue(TEXT("NPC conversation begins"),NPC->TryInteract(PC));
    PC->SetMenu(TEXT("Dialogue"));
    TestTrue(TEXT("NPC dialogue keeps the mouse visible"),PC->bShowMouseCursor);
    TestEqual(TEXT("NPC dialogue does not capture the mouse"),Viewport->GetMouseCaptureMode(),EMouseCaptureMode::NoCapture);
    TArray<TSharedPtr<SWidget>> HeldSlate;
    auto* DialogueClass=LoadClass<UICNPCDialogueWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_NPCDialogue.WBP_IC_NPCDialogue_C"));
    if (auto* Dialogue=DialogueClass?CreateWidget<UICNPCDialogueWidget>(PC,DialogueClass):nullptr)
    {
        HeldSlate.Add(Dialogue->TakeWidget());
        Dialogue->OpenForNPC(NPC);
        Dialogue->ShowInteractionOptions();
        bool bFoundGift=false;
        for (auto* Option : Dialogue->Entries->GetAllChildren())
        {
            auto* Entry=Cast<UICDialogueEntryWidget>(Option);
            if (!Entry || Entry->GetEntryID()!=TEXT("IC.Dialogue.Gift")) continue;
            bFoundGift=true;
            TestTrue(TEXT("Gift ribbon keeps its own click area"),CastChecked<UVerticalBoxSlot>(Entry->Slot)->GetPadding().Bottom>=0);
            auto* Button=CastChecked<UButton>(Entry->GetWidgetFromName(TEXT("EntryButton")));
            const FLinearColor Idle=Button->GetBackgroundColor();
            Button->OnPressed.Broadcast();
            Button->OnClicked.Broadcast();
            TestTrue(TEXT("One click on the conversation ribbon opens the picker"),IsValid(Dialogue->GiftPicker));
            TestEqual(TEXT("Opening the picker clears the pressed ribbon"),Button->GetBackgroundColor(),Idle);
            if (Dialogue->GiftPicker) Dialogue->GiftPicker->ClosePicker();
            break;
        }
        TestTrue(TEXT("Gift ribbon is present in the NPC actions"),bFoundGift);
    }
    auto Open=[&](){auto* Picker=CreateWidget<UICNPCGiftWidget>(PC,Class);HeldSlate.Add(Picker->TakeWidget());Picker->OpenForNPC(NPC);return Picker;};
    auto Key=[](UICNPCGiftWidget* Picker,FKey Pressed,bool Repeat=false)
    {return Picker->TakeWidget()->OnPreviewKeyDown(FGeometry(),FKeyEvent(Pressed,FModifierKeysState(),0,Repeat,0,0));};
    auto Send=[&](UICNPCGiftWidget* Widget){Key(Widget,EKeys::Enter);Key(Widget,EKeys::W);Key(Widget,EKeys::Enter);};
    auto* Picker=Open();auto* List=CastChecked<UGridPanel>(Picker->GetWidgetFromName(TEXT("GiftGrid")));
    FString CaptureFolder;
    FParse::Value(FCommandLine::Get(), TEXT("ICGiftPickerCapture="), CaptureFolder);
    if (!CaptureFolder.IsEmpty()) IFileManager::Get().MakeDirectory(*CaptureFolder, true);
    TestEqual(TEXT("Gift inventory has a five-column, ten-slot page"),List->GetChildrenCount(),10);
    TestEqual(TEXT("First item selected automatically"),Picker->GetSelectedItemID(),FName(TEXT("ITM_NEW_R04_G05")));
    auto* First=CastChecked<UICInventorySlotWidget>(List->GetChildAt(0));
    TestEqual(TEXT("Inventory cells show the actual owned quantity"),CastChecked<UTextBlock>(First->GetWidgetFromName(TEXT("TXT_Count")))->GetText().ToString(),FString(TEXT("2개")));
    Key(Picker,EKeys::S);TestEqual(TEXT("Keyboard does not focus a transparent slot"),Picker->GetSelectedItemID(),FName(TEXT("ITM_NEW_R04_G05")));
    Key(Picker,EKeys::D);TestEqual(TEXT("D selects the item to the right"),Picker->GetSelectedItemID(),FName(TEXT("ITM_R01_PLANT_01")));
    Key(Picker,EKeys::A);TestEqual(TEXT("A selects the item to the left"),Picker->GetSelectedItemID(),FName(TEXT("ITM_NEW_R04_G05")));
    Key(Picker,EKeys::D);Key(Picker,EKeys::Enter,true);
    TestEqual(TEXT("Holding Enter does not send a gift"),Pawn->Inventory->CountItem(TEXT("ITM_R01_PLANT_01")),2);
    Key(Picker,EKeys::Enter);
    TestTrue(TEXT("Selecting an item opens confirmation"),Picker->bConfirming);
    TestEqual(TEXT("Opening confirmation consumes nothing"),Pawn->Inventory->CountItem(TEXT("ITM_R01_PLANT_01")),2);
    auto* Confirm=CastChecked<UICItemConfirmWidget>(Picker->GetWidgetFromName(TEXT("GiftConfirm")));
    const auto Message=CastChecked<UTextBlock>(Confirm->GetWidgetFromName(TEXT("TXT_Message")))->GetText().ToString();
    const auto NPCName=UICTextLibrary::ResolveText(LoadObject<UStringTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Definitions.ST_IC_Definitions")),NPC->GetNPCDefinition().NameKey);
    TestTrue(TEXT("Confirmation names the selected item and actual NPC"),NPCName.bSuccess&&Message.Contains(TEXT("들꽃 줄기"))&&Message.Contains(NPCName.Text.ToString()));
    auto ModalText=[](const UUserWidget* Widget, FName Name)
    {
        const auto* Caption = Cast<UTextBlock>(Widget->GetWidgetFromName(Name));
        return Caption ? Caption->GetText().ToString() : FString();
    };
    TestEqual(TEXT("Confirmation shows the localized question"),ModalText(Confirm,TEXT("GiftModalTitle")),FString(TEXT("선물하시겠습니까?")));
    TestEqual(TEXT("Confirmation labels the gift action"),ModalText(Confirm,TEXT("GiftModalAcceptLabel")),FString(TEXT("선물하기")));
    TestEqual(TEXT("Confirmation labels the cancel action"),ModalText(Confirm,TEXT("GiftModalCancelLabel")),FString(TEXT("취소")));
    auto* ConfirmIcon = CastChecked<UImage>(Confirm->GetWidgetFromName(TEXT("GiftModalItemIcon")));
    TestNotNull(TEXT("Missing item artwork falls back to a gift icon"),ConfirmIcon->GetBrush().GetResourceObject());
    if (!CaptureFolder.IsEmpty())
        TestTrue(TEXT("Render the gift confirmation"),CaptureModal(Picker, CaptureFolder / TEXT("GiftConfirm.png")));
    Key(Picker,EKeys::Enter);TestFalse(TEXT("Default Cancel returns to the inventory"),Picker->bConfirming);
    TestEqual(TEXT("Cancel consumes nothing"),Pawn->Inventory->CountItem(TEXT("ITM_R01_PLANT_01")),2);
    Key(Picker,EKeys::Enter);Key(Picker,EKeys::Escape);TestFalse(TEXT("ESC dismisses only confirmation"),Picker->bConfirming);
    Send(Picker);
    TestEqual(TEXT("Enter gives exactly one selected item"),Pawn->Inventory->CountItem(TEXT("ITM_R01_PLANT_01")),1);
    TestEqual(TEXT("Choosing another item never sends the preferred item"),Pawn->Inventory->CountItem(TEXT("ITM_NEW_R04_G05")),2);
    const int32 OrdinaryDelta = State->GetSnapshot(TEXT("NPC_R01_002")).Affinity;
    TestTrue(TEXT("An ordinary gift can add between zero and ten affinity"), OrdinaryDelta >= 0 && OrdinaryDelta <= 10);
    auto* Receipt = Cast<UICItemConfirmWidget>(Picker->GetWidgetFromName(TEXT("GiftReceipt")));
    if (!TestNotNull(TEXT("The result is a separate widget"),Receipt)) return false;
    TestTrue(TEXT("The receipt remains visible until acknowledged"),Receipt->IsVisible());
    const FString NeutralResult = ModalText(Receipt,TEXT("TXT_Message"));
    const FString OrdinaryGain = OrdinaryDelta > 0 ? FString::Printf(TEXT("+%d"), OrdinaryDelta) : TEXT("0");
    TestTrue(TEXT("The receipt shows the gifted item and rolled affinity"),
        NeutralResult.Contains(TEXT("들꽃 줄기 × 1")) && NeutralResult.Contains(TEXT("호감도 ") + OrdinaryGain));
    Key(Picker,EKeys::Enter,true);
    TestTrue(TEXT("Holding the gift key keeps the receipt open"),Receipt->IsVisible());
    Key(Picker,EKeys::Enter);
    Key(Picker,EKeys::Enter);
    TestFalse(TEXT("Acknowledging the receipt dismisses it"),Receipt->IsVisible());
    TestEqual(TEXT("Closed picker cannot send twice"),Pawn->Inventory->CountItem(TEXT("ITM_R01_PLANT_01")),1);
    Picker=Open();Key(Picker,EKeys::Escape);
    TestEqual(TEXT("ESC consumes nothing"),Pawn->Inventory->CountItem(TEXT("ITM_NEW_R04_G05")),2);
    Picker=Open();Send(Picker);
    TestEqual(TEXT("Preferred gift consumes one selected item"),Pawn->Inventory->CountItem(TEXT("ITM_NEW_R04_G05")),1);
    TestEqual(TEXT("Preferred gift applies actual DT affinity"),State->GetSnapshot(TEXT("NPC_R01_002")).Affinity,OrdinaryDelta + 20);
    Receipt = CastChecked<UICItemConfirmWidget>(Picker->GetWidgetFromName(TEXT("GiftReceipt")));
    TestTrue(TEXT("Receipt reports the actual positive change"),ModalText(Receipt,TEXT("TXT_Message")).Contains(TEXT("호감도 +20")));
    if (!CaptureFolder.IsEmpty())
        TestTrue(TEXT("Render the gift receipt"),CaptureModal(Picker, CaptureFolder / TEXT("GiftReceipt.png")));
    Key(Picker,EKeys::Enter);
    Picker=Open();Key(Picker,EKeys::Enter);TestTrue(TEXT("Pending gift opens confirmation"),Picker->bConfirming);
    const int32 PreferredIndex=Pawn->Inventory->GetSnapshot().Bag.Slots.IndexOfByPredicate([](const auto& Item){return Item.ItemID==TEXT("ITM_NEW_R04_G05");});
    TestTrue(TEXT("The selected item can become locked externally"),Pawn->Inventory->ToggleLock(PreferredIndex));
    TestFalse(TEXT("Locking the pending item invalidates its confirmation"),Picker->bConfirming);
    TestEqual(TEXT("Inventory changes remove a locked selection"),Picker->GetSelectedItemID(),FName(TEXT("ITM_R01_PLANT_01")));
    Send(Picker);TestEqual(TEXT("The last selected item is consumed"),Pawn->Inventory->CountItem(TEXT("ITM_R01_PLANT_01")),0);
    const int32 AffinityAfterGifts = State->GetSnapshot(TEXT("NPC_R01_002")).Affinity;
    TestTrue(TEXT("A second ordinary gift is independently in range"), AffinityAfterGifts >= OrdinaryDelta + 20 && AffinityAfterGifts <= OrdinaryDelta + 30);
    Key(Picker,EKeys::Enter);
    Picker=Open();List=CastChecked<UGridPanel>(Picker->GetWidgetFromName(TEXT("GiftGrid")));
    TestEqual(TEXT("Empty inventory retains its slot layout"),List->GetChildrenCount(),10);
    for (auto* Cell : List->GetAllChildren()) TestEqual(TEXT("Empty slots are transparent and retain their size"),Cell->GetVisibility(),ESlateVisibility::Hidden);
    TestFalse(TEXT("No previous page for empty inventory"),Picker->GetWidgetFromName(TEXT("BTN_GiftPrev"))->GetIsEnabled());
    TestFalse(TEXT("No next page for empty inventory"),Picker->GetWidgetFromName(TEXT("BTN_GiftNext"))->GetIsEnabled());
    TestTrue(TEXT("Empty gift list explains the state"),CastChecked<UTextBlock>(Picker->GetWidgetFromName(TEXT("GiftStatus")))->GetText().ToString().Contains(TEXT("없습니다")));
    Key(Picker,EKeys::Enter);
    TestFalse(TEXT("Locked gifts are rechecked at transaction time"),NPC->TryGiveGift(PC,TEXT("ITM_NEW_R04_G05")));
    TestFalse(TEXT("No implicit gift is chosen without an item ID"),NPC->TryGiveGift(PC,NAME_None));
    TestEqual(TEXT("Failed gifts preserve affinity"),State->GetSnapshot(TEXT("NPC_R01_002")).Affinity,AffinityAfterGifts);
    Pawn->Inventory->ToggleLock(PreferredIndex);State->SetAffinity(TEXT("NPC_R01_002"),300);
    TestTrue(TEXT("NPC joins party for companion gifting"),State->SetPartySlot(TEXT("NPC_R01_002"),0));
    Picker=Open();Send(Picker);
    TestEqual(TEXT("Companion can receive the selected gift"),Pawn->Inventory->CountItem(TEXT("ITM_NEW_R04_G05")),0);
    TestEqual(TEXT("Companion gifting applies DT affinity"),State->GetSnapshot(TEXT("NPC_R01_002")).Affinity,320);
    Key(Picker,EKeys::Enter);

    const TCHAR* PageItems[] = {
        TEXT("ITM_NEW_CROP_R01_02"), TEXT("ITM_FSH_NEW_R01_01"), TEXT("ITM_NEW_R01_M01"), TEXT("ITM_NEW_TREE_R01"),
        TEXT("ITM_NEW_R01_RANCH_01"), TEXT("ITM_NEW_CROP_R01_01"), TEXT("ITM_NEW_CROP_R01_05"), TEXT("ITM_NEW_R04_RANCH_01"),
        TEXT("ITM_NEW_R03_G01"), TEXT("ITM_NEW_R01_M02"), TEXT("ITM_NEW_CROP_R01_03"), TEXT("ITM_NEW_CROP_R01_04"),
        TEXT("ITM_FSH_NEW_R01_02"), TEXT("ITM_FSH_NEW_R01_03"), TEXT("ITM_NEW_R01_RANCH_02"),
        TEXT("ITM_NEW_R01_RANCH_03"), TEXT("ITM_NEW_R01_RANCH_04")
    };
    const int32 PageCounts[] = {5, 8, 4, 6, 3, 12, 7, 2, 4, 5, 11, 6, 1, 8, 3, 10, 5};
    for (int32 Index=0; Index<UE_ARRAY_COUNT(PageItems); ++Index)
        TestTrue(TEXT("Seed a giftable item for the second page"),Pawn->Inventory->AddItem(PageItems[Index],PageCounts[Index],false));
    Picker=Open();
    List=CastChecked<UGridPanel>(Picker->GetWidgetFromName(TEXT("GiftGrid")));
    auto* Previous=CastChecked<UButton>(Picker->GetWidgetFromName(TEXT("BTN_GiftPrev")));
    auto* Next=CastChecked<UButton>(Picker->GetWidgetFromName(TEXT("BTN_GiftNext")));
    TestFalse(TEXT("Previous arrow is disabled on page one"),Previous->GetIsEnabled());
    TestTrue(TEXT("Next arrow is enabled when a second page exists"),Next->GetIsEnabled());
    if (!CaptureFolder.IsEmpty())
    {
        IFileManager::Get().MakeDirectory(*CaptureFolder, true);
        TestTrue(TEXT("Capture Unreal widget with ten items"),CaptureModal(Picker, CaptureFolder / TEXT("GiftPicker_Unreal_Page1.png")));
    }
    Next->OnClicked.Broadcast();
    TestEqual(TEXT("Next chooses the first item of page two"),Picker->GetSelectedItemID(),FName(PageItems[10]));
    TestTrue(TEXT("Previous arrow is enabled on page two"),Previous->GetIsEnabled());
    TestFalse(TEXT("Next arrow is disabled on the final page"),Next->GetIsEnabled());
    Next->OnClicked.Broadcast();
    Key(Picker,EKeys::PageDown);
    TestEqual(TEXT("Unavailable next page cannot be opened"),Picker->GetSelectedItemID(),FName(PageItems[10]));
    for (int32 Index=0; Index<List->GetChildrenCount(); ++Index)
        TestEqual(TEXT("Final page has seven items and three transparent slots"),List->GetChildAt(Index)->GetVisibility(),
            Index<7 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden);
    if (!CaptureFolder.IsEmpty())
        TestTrue(TEXT("Capture Unreal widget with transparent slots"),CaptureModal(Picker, CaptureFolder / TEXT("GiftPicker_Unreal_Page2.png")));
    CastChecked<UButton>(CastChecked<UICInventorySlotWidget>(List->GetChildAt(1))->GetWidgetFromName(TEXT("BTN_Select")))->OnClicked.Broadcast();
    TestEqual(TEXT("Clicking a tile chooses the item"),Picker->GetSelectedItemID(),FName(PageItems[11]));
    TestFalse(TEXT("Choosing a tile does not open confirmation until Gift is pressed"),Picker->bConfirming);
    CastChecked<UButton>(Picker->GetWidgetFromName(TEXT("BTN_Give")))->OnClicked.Broadcast();
    TestTrue(TEXT("Gift action opens confirmation for selected item on page two"),Picker->bConfirming);
    Key(Picker,EKeys::Escape);
    Previous->OnClicked.Broadcast();
    TestEqual(TEXT("Previous returns to the first item of page one"),Picker->GetSelectedItemID(),FName(PageItems[0]));
    CastChecked<UButton>(Picker->GetWidgetFromName(TEXT("BTN_GiftBack")))->OnClicked.Broadcast();
    Key(Picker,EKeys::Enter);
    TestFalse(TEXT("X closes before a key can activate the gift"),Picker->bConfirming);
    Picker=Open();State->RestoreState(Initial);Key(Picker,EKeys::Enter);
    TestEqual(TEXT("Loading closes the picker before another gift can be sent"),Pawn->Inventory->CountItem(TEXT("ITM_NEW_R04_G05")),2);
    if (!CaptureFolder.IsEmpty())
    {
        auto* PaymentClass = LoadClass<UICNPCVillagePaymentWidget>(nullptr,
            TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_NPCVillagePayment.WBP_IC_NPCVillagePayment_C"));
        if (TestNotNull(TEXT("The village payment widget exists"),PaymentClass))
        {
            PC->SetGold(11000);
            auto* Payment = CreateWidget<UICNPCVillagePaymentWidget>(PC,PaymentClass);
            HeldSlate.Add(Payment->TakeWidget());
            Payment->Configure(true,1);
            auto* More = CastChecked<UButton>(Payment->GetWidgetFromName(TEXT("PaymentMore")));
            More->OnClicked.Broadcast();
            More->OnClicked.Broadcast();
            TestTrue(TEXT("Render the village loan popup"),CaptureModal(Payment, CaptureFolder / TEXT("Loan.png")));
            auto Paid = State->ExportState();
            Paid.Gold = 200000;
            Paid.ProgressionStages.Add(TEXT("VILLAGE_LOAN_PAYMENTS"), 10);
            for (int32 Tier = 1; Tier <= 2; ++Tier)
            {
                Paid.PlayerHouse.PlotTier = Tier;
                State->RestoreState(Paid);
                Payment->Configure(false, Tier);
                TestTrue(TEXT("Render the selected house expansion"),CaptureModal(Payment,
                    CaptureFolder / FString::Printf(TEXT("HouseExpansion%d.png"), Tier)));
            }
        }

        auto* EntryClass = LoadClass<UICDialogueEntryWidget>(nullptr,
            TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_DialogueEntry.WBP_IC_DialogueEntry_C"));
        if (TestNotNull(TEXT("Dialogue ribbon widget exists"),EntryClass))
        {
            auto* Columns = NewObject<UHorizontalBox>();
            auto* Overlay = NewObject<UOverlay>();
            auto* Slot = Overlay->AddChildToOverlay(Columns);
            Slot->SetHorizontalAlignment(HAlign_Center);
            Slot->SetVerticalAlignment(VAlign_Center);
            const auto AddColumn = [Columns](const FText& Heading)
            {
                auto* Stack = NewObject<UVerticalBox>();
                auto* FixedWidth = NewObject<USizeBox>();
                FixedWidth->SetWidthOverride(404);
                FixedWidth->SetContent(Stack);
                Columns->AddChildToHorizontalBox(FixedWidth)->SetPadding(FMargin(28, 0));
                auto* Title = NewObject<UTextBlock>();
                Title->SetText(Heading);
                Title->SetFont(ICFrontendLayout::StoryFont(22, true));
                Title->SetJustification(ETextJustify::Center);
                Title->SetColorAndOpacity(FLinearColor::FromSRGBColor(FColor(35, 30, 53)));
                Stack->AddChildToVerticalBox(Title);
                return Stack;
            };
            auto* NormalColumn = AddColumn(FText::FromString(TEXT("기본 상태")));
            auto* PressedColumn = AddColumn(FText::FromString(TEXT("누름 상태")));
            struct FExample
            {
                FName ID;
                FText Label;
                const TCHAR* TextureName;
            };
            const FExample Rows[] = {
                {TEXT("IC.Dialogue.VillageLoan"), ICText::Get(TEXT("VillagePaymentLoan")), TEXT("T_IC_DialogueHouseButton")},
                {TEXT("IC.Dialogue.Recruit"), ICText::Get(TEXT("NPC_Recruit")), TEXT("T_IC_DialogueCompanionButton")},
                {TEXT("IC.Dialogue.Gacha"), ICText::Get(TEXT("VillageGachaEntry")), TEXT("T_IC_DialogueGambleButton")},
                {TEXT("IC.Dialogue.Trade"), ICText::Get(TEXT("NPC_ShopUse")), TEXT("T_IC_DialogueShopButton")},
                {TEXT("IC.Dialogue.Talk"), ICText::Get(TEXT("NPC_Talk")), TEXT("T_IC_DialogueTalkButton")},
                {TEXT("IC.Dialogue.Gift"), ICText::Get(TEXT("NPC_Gift")), TEXT("T_IC_DialogueGiftButton")},
                {TEXT("IC.Dialogue.Quests"), ICText::Get(TEXT("Quest")), TEXT("T_IC_DialogueTalkButton")},
            };
            const auto CreateRibbon = [&](const FExample& Row)
            {
                auto* Entry = CreateWidget<UICDialogueEntryWidget>(PC, EntryClass);
                Entry->SetEntry(Row.ID, Row.Label, true, true);
                const auto* Button = CastChecked<UButton>(Entry->GetWidgetFromName(TEXT("EntryButton")));
                TestEqual(TEXT("Dialogue action uses its authored icon and ribbon"),
                    GetNameSafe(Button->GetStyle().Normal.GetResourceObject()), FString(Row.TextureName));
                return Entry;
            };
            TSet<FColor> NormalInkColors;
            for (const auto& Row : Rows)
            {
                auto* Normal = CreateRibbon(Row);
                auto* Pressed = CreateRibbon(Row);
                NormalColumn->AddChildToVerticalBox(Normal);
                PressedColumn->AddChildToVerticalBox(Pressed);
                HeldSlate.Add(Pressed->TakeWidget());
                const auto* NormalLabel = CastChecked<UTextBlock>(Normal->GetWidgetFromName(TEXT("EntryLabel")));
                const auto* PressedLabel = CastChecked<UTextBlock>(Pressed->GetWidgetFromName(TEXT("EntryLabel")));
                const FLinearColor NormalInk = NormalLabel->GetColorAndOpacity().GetSpecifiedColor();
                NormalInkColors.Add(NormalInk.ToFColorSRGB());
                auto* Button = CastChecked<UButton>(Pressed->GetWidgetFromName(TEXT("EntryButton")));
                const FLinearColor NormalTint = Button->GetBackgroundColor();
                Button->OnPressed.Broadcast();
                TestTrue(TEXT("Each ribbon darkens and uses an ivory caption on press"),
                    Button->GetBackgroundColor().GetLuminance() < NormalTint.GetLuminance()
                    && PressedLabel->GetColorAndOpacity().GetSpecifiedColor().ToFColorSRGB() == FColor(244, 239, 233));
                Button->OnReleased.Broadcast();
                TestTrue(TEXT("Releasing outside the ribbon restores its normal color and ink"),
                    Button->GetBackgroundColor() == NormalTint
                    && PressedLabel->GetColorAndOpacity().GetSpecifiedColor() == NormalInk);
                Button->OnPressed.Broadcast();
            }
            TestEqual(TEXT("Each ribbon palette uses its own normal ink color"), NormalInkColors.Num(), static_cast<int32>(UE_ARRAY_COUNT(Rows)));
            TestTrue(TEXT("Render normal and pressed conversation ribbon colors"),CaptureModal(Overlay,
                CaptureFolder / TEXT("DialogueButtonStates.png"), false));
        }
    }
    Pawn->ReleaseForLoad();NPC->ReleaseForLoad();GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICShopThemeCheck, "IC.UI.ShopWatercolor",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICShopThemeCheck::RunTest(const FString&)
{
    auto* GI = NewObject<UGameInstance>(GEngine);
    GI->InitializeStandalone();
    auto* World = GI->GetWorld();
    auto& Context = *GEngine->GetWorldContextFromWorld(World);
    auto* Viewport = NewObject<UGameViewportClient>(GEngine);
    Context.GameViewport = Viewport;
    Viewport->Init(Context, GI, false);
    World->InitializeActorsForPlay(FURL(), false);
    PRAGMA_DISABLE_DEPRECATION_WARNINGS
    Viewport->SetViewportOverlayWidget(nullptr, SNew(SOverlay));
    PRAGMA_ENABLE_DEPRECATION_WARNINGS

    auto* State = GI->GetSubsystem<UICWorldStateSubsystem>();
    const FName PlayerID = UICWorldStateSubsystem::PlayerId();
    FICWorldState Initial;
    Initial.bPlayerCreated = true;
    Initial.PlayerName = TEXT("ShopTest");
    Initial.FirstSkill = TEXT("SKL_NPC_R01_002");
    auto& Player = Initial.Characters.Add(PlayerID);
    Player.CharacterId = PlayerID;
    Player.Kind = EICCharacterKind::Player;
    TestTrue(TEXT("Shop test world restores"), State->RestoreState(Initial));
    const FName MerchantID(TEXT("NPC_R01_006"));
    TestTrue(TEXT("Current merchant state initializes"), State->EnsureCharacter(MerchantID, EICCharacterKind::Recruitable));

    auto* PC = World->SpawnActor<AICPlayerController>();
    FString Error;
    PC->SetPlayer(GI->CreateLocalPlayer(0, Error, false));
    auto* Pawn = World->SpawnActor<AICPlayerCharacter>();
    Pawn->EnableCombat(true, true);
    PC->Possess(Pawn);
    PC->bCreated = true;
    Pawn->Inventory->BindWorldState(State);
    Pawn->InitializeState(PlayerID);
    TestTrue(TEXT("Player has funds for checkout"), PC->SetGold(1000));
    TestTrue(TEXT("Real NPC shop opens"), UICShopWidget::Open(PC, TEXT("SRV_R01_006_SHOP")));

    UICShopWidget* Shop = nullptr;
    for (TObjectIterator<UICShopWidget> It; It; ++It)
        if (It->GetOwningPlayer() == PC && It->GetParent()) { Shop = *It; break; }
    if (TestNotNull(TEXT("Shop uses the actual WBP"), Shop))
    {
        auto* Paper = Shop->GetWidgetFromName(TEXT("ShopPaper"));
        auto* Items = Cast<UScrollBox>(Shop->GetWidgetFromName(TEXT("ShopItems")));
        auto* Cart = Cast<UScrollBox>(Shop->GetWidgetFromName(TEXT("ShopCart")));
        auto* Checkout = Cast<UButton>(Shop->GetWidgetFromName(TEXT("BTN_Checkout")));
        auto* Wallet = Cast<UTextBlock>(Shop->GetWidgetFromName(TEXT("TXT_ShopGold")));
        TestNotNull(TEXT("Shop has the watercolor paper"), Paper);
        TestTrue(TEXT("Catalog and basket have independent lists"), Items && Cart && Items != Cart);
        auto* First = Items ? Cast<UICLifeChoiceButton>(Items->GetChildAt(0)) : nullptr;
        auto* FirstButton = First ? Cast<UButton>(First->GetWidgetFromName(TEXT("BTN_Select"))) : nullptr;
        if (TestNotNull(TEXT("First offer has a clickable item row"), FirstButton) &&
            TestNotNull(TEXT("Checkout button is present"), Checkout) &&
            TestNotNull(TEXT("Wallet label is present"), Wallet) && Cart)
        {
            TestFalse(TEXT("Empty basket cannot check out"), Checkout->GetIsEnabled());
            FirstButton->OnClicked.Broadcast();
            if (TestEqual(TEXT("Click adds one basket line"), Shop->Cart.Num(), 1))
            {
                const FName ItemID = Shop->Cart[0].ItemID;
                const int32 Owned = Pawn->Inventory->CountItem(ItemID);
                const int32 Before = State->ExportState().Gold;
                TestTrue(TEXT("Checkout becomes available"), Checkout->GetIsEnabled());
                FString CaptureFolder;
                FParse::Value(FCommandLine::Get(), TEXT("ICShopCapture="), CaptureFolder);
                if (!CaptureFolder.IsEmpty())
                {
                    IFileManager::Get().MakeDirectory(*CaptureFolder, true);
                    TestTrue(TEXT("Capture populated purchase screen"), CaptureModal(Shop, CaptureFolder / TEXT("ShopBuy.png"), false));
                }
                Checkout->OnClicked.Broadcast();
                TestEqual(TEXT("Checkout adds the purchased item"), Pawn->Inventory->CountItem(ItemID), Owned + 1);
                const int32 AfterPurchase = State->ExportState().Gold;
                TestTrue(TEXT("Checkout charges the wallet"), AfterPurchase < Before);
                TestTrue(TEXT("Wallet label shows the updated purchase balance"),
                    Wallet->GetText().ToString().Contains(FText::AsNumber(AfterPurchase).ToString()));
                TestEqual(TEXT("Successful checkout clears basket"), Cart->GetChildrenCount(), 0);
                CastChecked<UButton>(Shop->GetWidgetFromName(TEXT("BTN_SellTab")))->OnClicked.Broadcast();
                TestTrue(TEXT("Sell tab switches to owned items"), Shop->bSelling && Items->GetChildrenCount() > 0);
                Shop->ItemPicked(0);
                if (!CaptureFolder.IsEmpty())
                    TestTrue(TEXT("Capture populated sale screen"), CaptureModal(Shop, CaptureFolder / TEXT("ShopSell.png"), false));
                Checkout->OnClicked.Broadcast();
                TestEqual(TEXT("Sale removes the item"), Pawn->Inventory->CountItem(ItemID), Owned);
                const int32 AfterSale = State->ExportState().Gold;
                TestTrue(TEXT("Sale credits the wallet"), AfterSale > AfterPurchase);
                TestTrue(TEXT("Wallet label shows the updated sale balance"),
                    Wallet->GetText().ToString().Contains(FText::AsNumber(AfterSale).ToString()));
            }
        }
        Shop->CloseShop();
    }
    Pawn->ReleaseForLoad();
    GI->Shutdown();
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
