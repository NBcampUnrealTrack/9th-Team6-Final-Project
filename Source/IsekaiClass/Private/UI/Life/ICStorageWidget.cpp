#include "UI/Life/ICStorageWidget.h"
#include "Settings/ICGameUserSettings.h"
#include "UI/Gameplay/ICInventoryMenuWidget.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Text/ICLocalization.h"
#include "Data/Text/ICTextLibrary.h"
#include "Internationalization/StringTable.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/BackgroundBlur.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"

namespace ICStorageLayout
{
const FLinearColor Ink(FColor::FromHex(TEXT("36304D")));
const FLinearColor Muted(FColor::FromHex(TEXT("635876")));
const FLinearColor Paper(FColor::FromHex(TEXT("FFFAF3")));
const FLinearColor Lilac(FColor::FromHex(TEXT("DED2F1")));
const FLinearColor LilacEdge(FColor::FromHex(TEXT("BCA8D9")));

FText Text(const TCHAR* Key) { return ICLocalization::Localize(ICFrontendLayout::Text(Key)); }

UTextBlock* Label(UWidgetTree& Tree, FName Name, FText Value, int32 Size, bool bBold = false)
{
    auto* Label = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
    Label->SetText(Value);
    // The approved frame uses 96 DPI pixel sizes. Slate font sizes are points.
    Label->SetFont(ICFrontendLayout::StoryFont(FMath::RoundToInt(Size * .75f), bBold));
    Label->SetColorAndOpacity(Ink);
    Label->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    Label->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Label;
}

void Caption(UUserWidget* UI, FName Name, const FText& Value)
{
    if (auto* Label = Cast<UTextBlock>(UI->GetWidgetFromName(Name))) Label->SetText(Value);
}

UBorder* Panel(UWidgetTree& Tree, FName Name, FLinearColor Fill, float Radius, FLinearColor Edge = FLinearColor::Transparent)
{
    auto* Panel = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
    Panel->SetBrush(FSlateRoundedBoxBrush(Fill, Radius, Edge, 1.f));
    Panel->SetPadding(FMargin(0));
    Panel->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Panel;
}

UTexture2D* Art(const TCHAR* Folder, const TCHAR* Name)
{
    return LoadObject<UTexture2D>(nullptr, *FString::Printf(
        TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/%s/%s.%s"), Folder, Name, Name));
}

UImage* Image(UWidgetTree& Tree, FName Name, UTexture2D* Texture = nullptr)
{
    auto* Image = Tree.ConstructWidget<UImage>(UImage::StaticClass(), Name);
    Image->SetBrushFromTexture(Texture);
    Image->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Image;
}

void Fill(UOverlay& Root, UWidget* Child)
{
    auto* Slot = Root.AddChildToOverlay(Child);
    Slot->SetHorizontalAlignment(HAlign_Fill);
    Slot->SetVerticalAlignment(VAlign_Fill);
}

void Place(UCanvasPanel& Canvas, UWidget* Child, FVector2D Position, FVector2D Size)
{
    auto* Slot = Canvas.AddChildToCanvas(Child);
    Slot->SetPosition(Position);
    Slot->SetSize(Size);
}

UCanvasPanel* Screen(UWidgetTree& Tree, bool bPopup)
{
    auto* Root = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass(), bPopup ? TEXT("QuantityRoot") : TEXT("StorageRoot"));
    Tree.RootWidget = Root;
    auto* Blur = Tree.ConstructWidget<UBackgroundBlur>(UBackgroundBlur::StaticClass(), TEXT("StorageBackdropBlur"));
    Blur->SetBlurStrength(bPopup ? 2.4f : 7.f);
    Blur->SetVisibility(ESlateVisibility::HitTestInvisible);
    Fill(*Root, Blur);
    Fill(*Root, Panel(Tree, TEXT("StorageBackdropTint"), FLinearColor(FColor::FromHex(bPopup ? TEXT("241D3E77") : TEXT("332B4D9D"))), 0));
    auto* Scale = Tree.ConstructWidget<UScaleBox>();
    Scale->SetStretch(EStretch::ScaleToFit);
    Fill(*Root, Scale);
    auto* Size = Tree.ConstructWidget<USizeBox>();
    Size->SetWidthOverride(1600);
    Size->SetHeightOverride(900);
    Scale->SetContent(Size);
    auto* Canvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("StorageCanvas"));
    Size->SetContent(Canvas);
    return Canvas;
}

UButton* Button(UWidgetTree& Tree, FName Name, FText Value, const FLinearColor& FillColor, bool bBold = true)
{
    auto* Button = Tree.ConstructWidget<UButton>(UButton::StaticClass(), Name);
    auto Style = Button->GetStyle();
    Style.Normal = FSlateRoundedBoxBrush(FillColor, 10.f, LilacEdge, 1.f);
    Style.Hovered = FSlateRoundedBoxBrush(Lilac, 10.f, LilacEdge, 1.f);
    Style.Pressed = FSlateRoundedBoxBrush(FLinearColor(FColor::FromHex(TEXT("D6C6ED"))), 10.f, LilacEdge, 1.f);
    Style.Disabled = FSlateRoundedBoxBrush(Paper, 10.f, LilacEdge, 1.f);
    Style.NormalPadding = Style.PressedPadding = FMargin(0);
    Button->SetStyle(Style);
    auto* Caption = Label(Tree, *FString::Printf(TEXT("%s_Text"), *Name.ToString()), Value, 17, bBold);
    Caption->SetJustification(ETextJustify::Center);
    auto* Slot = CastChecked<UButtonSlot>(Button->SetContent(Caption));
    Slot->SetPadding(FMargin(4,0));
    Slot->SetHorizontalAlignment(HAlign_Fill);
    Slot->SetVerticalAlignment(VAlign_Center);
    return Button;
}

UBorder* Badge(UWidgetTree& Tree, FName Name, FText Value)
{
    auto* Badge = Panel(Tree, Name, FLinearColor(FColor::FromHex(TEXT("E9E0F2"))), 6.f);
    Badge->SetPadding(FMargin(7,2));
    auto* Caption = Label(Tree, *FString::Printf(TEXT("%s_Text"), *Name.ToString()), Value, 13, true);
    Caption->SetJustification(ETextJustify::Center);
    Badge->SetContent(Caption);
    return Badge;
}

void ItemTile(UWidgetTree& Tree, UCanvasPanel& Canvas, FVector2D Position, FVector2D Size, const TCHAR* IconName)
{
    Place(Canvas, Panel(Tree, NAME_None, Lilac, 11.f, LilacEdge), Position, Size);
    Place(Canvas, Image(Tree, TEXT("IMG_StorageSelectedPaint"), Art(TEXT("Storage"), TEXT("T_IC_StorageLilac"))), Position + FVector2D(1,1), Size - FVector2D(2,2));
    auto* Scale = Tree.ConstructWidget<UScaleBox>();
    Scale->SetStretch(EStretch::ScaleToFit);
    Scale->SetContent(Image(Tree, IconName));
    Scale->SetVisibility(ESlateVisibility::HitTestInvisible);
    Place(Canvas, Scale, Position + FVector2D(5,5), Size - FVector2D(10,10));
}

void SetIcon(UUserWidget& Widget, const TCHAR* Name, UTexture2D* Texture)
{
    if (auto* Icon = Cast<UImage>(Widget.GetWidgetFromName(Name)))
    {
        Icon->SetBrushFromTexture(Texture, true);
        Icon->SetVisibility(Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
    }
}

UICUIManagerSubsystem* Manager(UUserWidget* Widget)
{
    auto* Local = Widget->GetOwningLocalPlayer();
    return Local ? Local->GetSubsystem<UICUIManagerSubsystem>() : nullptr;
}

UClass* WidgetClass(const TCHAR* Name)
{
    return LoadClass<UUserWidget>(nullptr, *FString::Printf(TEXT("/Game/IsekaiClass/UI/Widget/%s.%s_C"), Name, Name));
}

FText ItemKind(const FICItemRow& Definition)
{
    if (Definition.bAtlasFood) return Text(TEXT("StorageFood"));
    switch (Definition.Kind)
    {
        case EPlayerItemKind::Material: return Text(TEXT("StorageMaterial"));
        case EPlayerItemKind::Equipment: return Text(TEXT("StorageEquipment"));
        case EPlayerItemKind::Quest: return Text(TEXT("StorageQuestItem"));
        case EPlayerItemKind::Consumable: return Text(TEXT("StorageConsumable"));
        default: return FText::GetEmpty();
    }
}

void StyleCell(UICInventorySlotWidget& Cell, bool bChest, bool bOccupied, bool bSelected, UTexture2D* Wash)
{
    auto& Button = *CastChecked<UButton>(Cell.GetWidgetFromName(TEXT("BTN_Select")));
    const FLinearColor Edge(FColor::FromHex(bChest ? TEXT("A0A88A78") : TEXT("9A81B666")));
    const FLinearColor Base(FColor::FromHex(bOccupied ? TEXT("FFFCF8") : TEXT("FFFAF3A0")));
    auto Style = Button.GetStyle();
    Style.Normal = FSlateRoundedBoxBrush(Base, 9.f, Edge, 1.f);
    Style.Hovered = FSlateRoundedBoxBrush(FLinearColor(FColor::FromHex(TEXT("F3ECFA"))), 9.f, LilacEdge, 1.f);
    Style.Pressed = Style.Hovered;
    Style.NormalPadding = Style.PressedPadding = FMargin(0);
    if (bSelected)
    {
        Style.Normal = FSlateRoundedBoxBrush(Lilac, 9.f, LilacEdge, 1.f);
        if (Wash) Style.Normal.SetResourceObject(Wash);
        Style.Hovered = Style.Pressed = Style.Normal;
    }
    Button.SetStyle(Style);
    Button.SetBackgroundColor(FLinearColor::White);
}

void PrepareCell(UICInventorySlotWidget& Cell)
{
    Cell.UseBagStyle(61,55,false);
    if (auto* Icon = Cast<UImage>(Cell.GetWidgetFromName(TEXT("IMG_Icon"))))
        if (auto* IconSlot = Cast<UOverlaySlot>(Icon->Slot))
        {
            IconSlot->SetHorizontalAlignment(HAlign_Center);
            IconSlot->SetVerticalAlignment(VAlign_Center);
        }
    if (auto* Count = Cast<UTextBlock>(Cell.GetWidgetFromName(TEXT("TXT_Count"))))
        Count->SetFont(ICFrontendLayout::StoryFont(10, true));
}

void SizeCellIcon(UICInventorySlotWidget& Cell, UTexture2D* Texture)
{
    if (!Texture) return;
    if (auto* Icon = Cast<UImage>(Cell.GetWidgetFromName(TEXT("IMG_Icon"))))
    {
        const FVector2D Size(FMath::Max(1, Texture->GetSizeX()), FMath::Max(1, Texture->GetSizeY()));
        Icon->SetDesiredSizeOverride(Size * FMath::Min(49.0 / Size.X, 46.0 / Size.Y));
    }
}
}

bool UICStorageTransferPopup::BuildLayout(UWidgetTree* Tree)
{
    auto& Canvas = *ICStorageLayout::Screen(*Tree, true);
    ICStorageLayout::Place(Canvas, ICStorageLayout::Image(*Tree, TEXT("IMG_QuantityPaper"), ICStorageLayout::Art(TEXT("Party"), TEXT("T_IC_PartyMenuSheet"))), {558,239}, {484,422});
    ICStorageLayout::Place(Canvas, ICStorageLayout::Label(*Tree, TEXT("TXT_QuantityTitle"), ICStorageLayout::Text(TEXT("StorageDepositAmount")), 26, true), {640,289}, {318,41});
    ICStorageLayout::Place(Canvas, ICStorageLayout::Panel(*Tree, TEXT("QuantityItemCard"), ICStorageLayout::Paper, 13, ICStorageLayout::LilacEdge), {610,343}, {380,107});
    ICStorageLayout::ItemTile(*Tree, Canvas, {621,359}, {83,76}, TEXT("IMG_QuantityItem"));
    ICStorageLayout::Place(Canvas, ICStorageLayout::Label(*Tree, TEXT("TXT_ItemName"), FText::GetEmpty(), 21, true), {718,355}, {262,28});
    auto* Source = ICStorageLayout::Label(*Tree, TEXT("TXT_ItemSource"), FText::GetEmpty(), 15);
    Source->SetColorAndOpacity(ICStorageLayout::Muted);
    ICStorageLayout::Place(Canvas, Source, {718,385}, {262,25});
    auto* Effects = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("QuantityEffects"));
    for (const auto* Name : {TEXT("HPBadge"), TEXT("MPBadge"), TEXT("SPBadge")})
        Effects->AddChildToHorizontalBox(ICStorageLayout::Badge(*Tree, Name, FText::GetEmpty()))->SetPadding(FMargin(0,0,5,0));
    ICStorageLayout::Place(Canvas, Effects, {718,415}, {262,23});
    auto* Details = Tree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("QuantityDescription"));
    auto* Description = ICStorageLayout::Label(*Tree, TEXT("TXT_Description"), FText::GetEmpty(), 13);
    Description->SetAutoWrapText(true);
    Description->SetColorAndOpacity(ICStorageLayout::Muted);
    Details->AddChild(Description);
    ICStorageLayout::Place(Canvas, Details, {718,412}, {260,31});

    const FLinearColor StepTint(FColor::FromHex(TEXT("F2E9F7")));
    ICStorageLayout::Place(Canvas, ICStorageLayout::Button(*Tree, TEXT("BTN_Less"), FText::AsCultureInvariant(TEXT("-")), StepTint), {610,467}, {47,44});
    ICStorageLayout::Place(Canvas, ICStorageLayout::Button(*Tree, TEXT("BTN_More"), FText::AsCultureInvariant(TEXT("+")), StepTint), {943,467}, {47,44});
    auto* NumberField = ICStorageLayout::Panel(*Tree, TEXT("QuantityNumberField"), ICStorageLayout::Paper, 9, ICStorageLayout::LilacEdge);
    auto* NumberRow = Tree->ConstructWidget<UHorizontalBox>();
    const auto AddNumberPart = [NumberRow](UTextBlock* Part)
    {
        auto* PartSlot = NumberRow->AddChildToHorizontalBox(Part);
        PartSlot->SetPadding(FMargin(2,0));
        PartSlot->SetVerticalAlignment(VAlign_Center);
    };
    AddNumberPart(ICStorageLayout::Label(*Tree, TEXT("TXT_Quantity"), FText::AsNumber(1), 24, true));
    AddNumberPart(ICStorageLayout::Label(*Tree, TEXT("TXT_QuantityUnit"), ICStorageLayout::Text(TEXT("StorageUnit")), 15));
    NumberField->SetHorizontalAlignment(HAlign_Center);
    NumberField->SetVerticalAlignment(VAlign_Center);
    NumberField->SetContent(NumberRow);
    ICStorageLayout::Place(Canvas, NumberField, {665,467}, {270,44});
    auto* Notice = ICStorageLayout::Label(*Tree, TEXT("TXT_TransferNotice"), FText::GetEmpty(), 14);
    Notice->SetJustification(ETextJustify::Center);
    Notice->SetAutoWrapText(true);
    Notice->SetColorAndOpacity(ICStorageLayout::Muted);
    ICStorageLayout::Place(Canvas, Notice, {610,520}, {380,36});
    ICStorageLayout::Place(Canvas, ICStorageLayout::Button(*Tree, TEXT("BTN_TransferBack"), ICStorageLayout::Text(TEXT("StorageBack")), ICStorageLayout::Paper, false), {610,560}, {132,51});
    ICStorageLayout::Place(Canvas, ICStorageLayout::Button(*Tree, TEXT("BTN_Transfer"), ICStorageLayout::Text(TEXT("StorageDeposit")), ICStorageLayout::Lilac), {751,560}, {239,51});
    return true;
}
void UICStorageTransferPopup::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Less")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Decrease);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_More")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Increase);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Transfer")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Move);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_TransferBack")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Back);
    for(const auto* Name:{TEXT("BTN_Less_Text"),TEXT("BTN_More_Text"),TEXT("BTN_Transfer_Text"),TEXT("BTN_TransferBack_Text")})
        if(auto* Text=Cast<UTextBlock>(GetWidgetFromName(Name))){Text->SetAutoWrapText(false);Text->SetJustification(ETextJustify::Center);}
}
void UICStorageTransferPopup::Present(const FICItemRow& Definition,int32 Owned,int32 Count,int32 Maximum,bool bToStorage,FText Description,FText Notice)
{
    ICStorageLayout::Caption(this, TEXT("TXT_QuantityTitle"), ICStorageLayout::Text(bToStorage ? TEXT("StorageDepositAmount") : TEXT("StorageWithdrawAmount")));
    ICStorageLayout::Caption(this, TEXT("TXT_ItemName"), Definition.GetLabel());
    ICStorageLayout::Caption(this, TEXT("TXT_ItemSource"), FText::Format(ICStorageLayout::Text(bToStorage ? TEXT("StorageFromBag") : TEXT("StorageFromChest")), FText::AsNumber(Owned)));
    ICStorageLayout::Caption(this, TEXT("TXT_Description"), Description);
    ICStorageLayout::SetIcon(*this, TEXT("IMG_QuantityItem"), Definition.Icon.LoadSynchronous());
    const auto Effect = [this](const TCHAR* BadgeName, double Value, const TCHAR* Key)
    {
        if (auto* Badge = GetWidgetFromName(BadgeName))
        {
            Badge->SetVisibility(Value > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
            ICStorageLayout::Caption(this, *FString::Printf(TEXT("%s_Text"), BadgeName), FText::Format(ICStorageLayout::Text(Key), FText::AsNumber(Value)));
        }
    };
    Effect(TEXT("HPBadge"), Definition.RestoreHP, TEXT("StorageEffectHP"));
    Effect(TEXT("MPBadge"), Definition.RestoreMP, TEXT("StorageEffectMP"));
    Effect(TEXT("SPBadge"), Definition.RestoreSP, TEXT("StorageEffectSP"));
    const bool bHasEffects = Definition.RestoreHP > 0 || Definition.RestoreMP > 0 || Definition.RestoreSP > 0;
    if (auto* Details = GetWidgetFromName(TEXT("QuantityDescription")))
    {
        Details->SetVisibility(bHasEffects ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
        Details->SetToolTipText(Description);
        if (auto* Scroll = Cast<UScrollBox>(Details)) Scroll->ScrollToStart();
    }
    if (auto* Item = GetWidgetFromName(TEXT("QuantityItemCard")))
    {
        Item->SetVisibility(ESlateVisibility::Visible);
        Item->SetToolTipText(Description);
    }
    ICStorageLayout::Caption(this, TEXT("TXT_Quantity"), FText::AsNumber(Count));
    ICStorageLayout::Caption(this, TEXT("TXT_TransferNotice"), Notice.IsEmpty() ? FText::Format(ICStorageLayout::Text(TEXT("StorageTransferLimit")), FText::AsNumber(Maximum)) : Notice);
    ICStorageLayout::Caption(this, TEXT("BTN_Transfer_Text"), ICStorageLayout::Text(bToStorage ? TEXT("StorageDeposit") : TEXT("StorageWithdraw")));
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Less")))->SetIsEnabled(Count>1);CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_More")))->SetIsEnabled(Count<Maximum);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Transfer")))->SetIsEnabled(Maximum>0);Highlight();
}
void UICStorageTransferPopup::Highlight()
{
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Transfer")))->SetBackgroundColor(Action == 0 ? FLinearColor::White : FLinearColor(.93f,.93f,.93f));
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_TransferBack")))->SetBackgroundColor(Action == 1 ? ICStorageLayout::Lilac : FLinearColor::White);
}
bool UICStorageTransferPopup::HandleKey(FKey Key,bool Repeat)
{
    if((Key==EKeys::Escape||UICGameUserSettings::IsGamepadBackKey(Key))){if(!Repeat)Back();return true;}
    if(Key==EKeys::A||Key==EKeys::Left||Key==EKeys::Gamepad_DPad_Left){Decrease();return true;}if(Key==EKeys::D||Key==EKeys::Right||Key==EKeys::Gamepad_DPad_Right){Increase();return true;}
    if(Key==EKeys::W||Key==EKeys::Up||Key==EKeys::Gamepad_DPad_Up){Action=0;Highlight();return true;}if(Key==EKeys::S||Key==EKeys::Down||Key==EKeys::Gamepad_DPad_Down){Action=1;Highlight();return true;}
    if((Key==EKeys::G||Key==EKeys::F||Key==EKeys::Enter)||Key==EKeys::SpaceBar||UICGameUserSettings::IsGamepadAcceptKey(Key)){if(!Repeat){if(Action==0)Move();else Back();}return true;}return false;
}

bool UICStorageWidget::BuildLayout(UWidgetTree* Tree)
{
    auto& Canvas = *ICStorageLayout::Screen(*Tree, false);
    ICStorageLayout::Place(Canvas, ICStorageLayout::Image(*Tree, TEXT("IMG_StoragePaper"), ICStorageLayout::Art(TEXT("Party"), TEXT("T_IC_PartyMenuSheet"))), {147,89}, {1306,723});
    ICStorageLayout::Place(Canvas, ICStorageLayout::Label(*Tree, TEXT("TXT_StorageTitle"), ICStorageLayout::Text(TEXT("StorageTitle")), 37, true), {347,160}, {375,53});
    auto* Close = Tree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("BTN_StorageClose"));
    auto CloseStyle = Close->GetStyle();
    CloseStyle.NormalPadding = CloseStyle.PressedPadding = FMargin(0);
    CloseStyle.Normal.DrawAs = CloseStyle.Hovered.DrawAs = CloseStyle.Pressed.DrawAs = ESlateBrushDrawType::NoDrawType;
    Close->SetStyle(CloseStyle);
    Close->SetToolTipText(ICStorageLayout::Text(TEXT("GrowthDesk_Close")));
    auto* CloseArt = Tree->ConstructWidget<UOverlay>();
    for (const auto* Name : {TEXT("T_IC_PartyMenuClosePaint"), TEXT("T_IC_PartyMenuCloseGlyph")})
        ICStorageLayout::Fill(*CloseArt, ICStorageLayout::Image(*Tree, NAME_None, ICStorageLayout::Art(TEXT("Party"), Name)));
    auto* CloseContent = CastChecked<UButtonSlot>(Close->SetContent(CloseArt));
    CloseContent->SetHorizontalAlignment(HAlign_Fill);
    CloseContent->SetVerticalAlignment(VAlign_Fill);
    CloseContent->SetPadding(FMargin(0));
    ICStorageLayout::Place(Canvas, Close, {1382,88}, {68,68});

    for (int32 Side = 0; Side < 2; ++Side)
    {
        const bool bChest = Side == 0;
        const double X = bChest ? 226 : 810;
        const FLinearColor Edge(FColor::FromHex(bChest ? TEXT("A0A88A78") : TEXT("9A81B666")));
        const FLinearColor HeadingInk(FColor::FromHex(bChest ? TEXT("536344") : TEXT("57456F")));
        const FLinearColor Tint(FColor::FromHex(bChest ? TEXT("F9F8EFEF") : TEXT("F9F3FAEF")));
        const FLinearColor HeadingTint(FColor::FromHex(bChest ? TEXT("E9EEE1") : TEXT("EFE5F6")));
        ICStorageLayout::Place(Canvas, ICStorageLayout::Panel(*Tree, bChest ? TEXT("ChestPane") : TEXT("BagPane"), Tint, 19, Edge), {X,240}, {564,387});
        ICStorageLayout::Place(Canvas, ICStorageLayout::Panel(*Tree, bChest ? TEXT("ChestHeading") : TEXT("BagHeading"), HeadingTint, 12, Edge), {X+15,255}, {535,48});
        auto* Heading = ICStorageLayout::Label(*Tree, bChest ? TEXT("TXT_ChestTitle") : TEXT("TXT_BagTitle"), ICStorageLayout::Text(bChest ? TEXT("StorageChestTitle") : TEXT("PartyMenuBag")), 24, true);
        Heading->SetColorAndOpacity(HeadingInk);
        ICStorageLayout::Place(Canvas, Heading, {X+30,263}, {385,38});
        auto* Capacity = ICStorageLayout::Label(*Tree, bChest ? TEXT("TXT_ChestCapacity") : TEXT("TXT_BagCapacity"), FText::AsCultureInvariant(TEXT("0 / 40")), 16, true);
        Capacity->SetColorAndOpacity(HeadingInk);
        Capacity->SetJustification(ETextJustify::Right);
        ICStorageLayout::Place(Canvas, Capacity, {X+410,268}, {125,28});
        auto* Scroll = Tree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), bChest ? TEXT("ChestScroll") : TEXT("StorageBagScroll"));
        Scroll->SetScrollBarVisibility(ESlateVisibility::Collapsed);
        auto* Grid = Tree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), bChest ? TEXT("ChestGrid") : TEXT("StorageBagGrid"));
        Grid->SetSlotPadding(FMargin(3));
        Scroll->AddChild(Grid);
        ICStorageLayout::Place(Canvas, Scroll, {X+12,311}, {541,304});
    }

    ICStorageLayout::Place(Canvas, ICStorageLayout::Panel(*Tree, TEXT("StorageSelectionStrip"), FLinearColor(FColor::FromHex(TEXT("FAF5F5EF"))), 14, ICStorageLayout::LilacEdge), {226,640}, {1148,81});
    ICStorageLayout::ItemTile(*Tree, Canvas, {237,650}, {62,62}, TEXT("IMG_SelectedStorageItem"));
    ICStorageLayout::Place(Canvas, ICStorageLayout::Label(*Tree, TEXT("TXT_SelectedStorageItem"), ICStorageLayout::Text(TEXT("BagPickItem")), 21, true), {312,652}, {690,31});
    auto* Source = ICStorageLayout::Label(*Tree, TEXT("TXT_SelectedStorageSource"), FText::GetEmpty(), 15);
    Source->SetColorAndOpacity(ICStorageLayout::Muted);
    ICStorageLayout::Place(Canvas, Source, {312,684}, {690,28});
    ICStorageLayout::Place(Canvas, ICStorageLayout::Button(*Tree, TEXT("BTN_OpenStorageQuantity"), ICStorageLayout::Text(TEXT("StorageDeposit")), ICStorageLayout::Lilac), {1195,658}, {165,46});
    ICStorageLayout::Place(Canvas, ICStorageLayout::Badge(*Tree, TEXT("StorageTabKey"), FText::AsCultureInvariant(TEXT("Tab"))), {226,736}, {38,27});
    ICStorageLayout::Place(Canvas, ICStorageLayout::Label(*Tree, TEXT("TXT_StorageSwitchHint"), ICStorageLayout::Text(TEXT("StorageSwitchHint")), 14), {273,738}, {300,25});
    ICStorageLayout::Place(Canvas, ICStorageLayout::Badge(*Tree, TEXT("StorageEscapeKey"), FText::AsCultureInvariant(TEXT("ESC"))), {1301,736}, {40,27});
    ICStorageLayout::Place(Canvas, ICStorageLayout::Label(*Tree, TEXT("TXT_StorageCloseHint"), ICStorageLayout::Text(TEXT("GrowthDesk_Close")), 14), {1348,738}, {75,25});
    auto* Notice = ICStorageLayout::Label(*Tree, TEXT("TXT_StorageNotice"), FText::GetEmpty(), 14);
    Notice->SetJustification(ETextJustify::Center);
    ICStorageLayout::Place(Canvas, Notice, {573,738}, {630,25});

    auto* PopupClass = ICStorageLayout::WidgetClass(TEXT("WBP_IC_StorageTransferPopup"));
    if (!PopupClass) return false;
    auto* Popup = Tree->ConstructWidget<UICStorageTransferPopup>(PopupClass, TEXT("TransferPopup"));
    ICStorageLayout::Fill(*CastChecked<UOverlay>(Tree->RootWidget), Popup);
    Popup->SetVisibility(ESlateVisibility::Collapsed);
    return true;
}
void UICStorageWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();SetIsFocusable(true);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_StorageClose")))->OnClicked.AddUniqueDynamic(this,&ThisClass::CloseStorage);
    if (auto* Select = Cast<UButton>(GetWidgetFromName(TEXT("BTN_OpenStorageQuantity"))))
        Select->OnClicked.AddUniqueDynamic(this, &ThisClass::OpenSelectedItem);
    auto* Popup=CastChecked<UICStorageTransferPopup>(GetWidgetFromName(TEXT("TransferPopup")));Popup->OnQuantity.AddUniqueDynamic(this,&ThisClass::AdjustQuantity);Popup->OnMove.AddUniqueDynamic(this,&ThisClass::MovePressed);Popup->OnBack.AddUniqueDynamic(this,&ThisClass::CloseItem);
}
bool UICStorageWidget::OpenStorage(FName ID)
{
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());if(!PC||ID.IsNone()||bOpen)return false;Inventory=PC->GetInventory();State=PC->GetWorldState();
    if(!Inventory||!State)return false;const auto Snapshot=Inventory->GetSnapshot();const auto* Chest=Snapshot.Storage.Find(ID);if(!Chest||Chest->Slots.Num()!=40)return false;
    ContainerID=ID;bOpen=true;Inventory->OnChanged.AddUniqueDynamic(this,&ThisClass::RefreshStorage);State->OnWorldRestored.AddUniqueDynamic(this,&ThisClass::CloseStorage);
    auto* UI=ICStorageLayout::Manager(this);if(!UI||!UI->OpenScreen(this,true,190)){bOpen=false;return false;}
    const auto Occupied = [](const FPlayerItemInstance& Item) { return !Item.IsEmpty(); };
    Selected = Snapshot.Bag.Slots.IndexOfByPredicate(Occupied);
    bStorageSide = Selected == INDEX_NONE;
    if (bStorageSide) Selected = FMath::Max(0, Chest->Slots.IndexOfByPredicate(Occupied));
    RefreshStorage();SetKeyboardFocus();return true;
}
void UICStorageWidget::CloseStorage()
{
    if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer()))PC->CloseChestPresentation();
    if(!bOpen)return;bOpen=false;bPopupOpen=false;
    if(Inventory)Inventory->OnChanged.RemoveDynamic(this,&ThisClass::RefreshStorage);if(State)State->OnWorldRestored.RemoveDynamic(this,&ThisClass::CloseStorage);
    if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer());PC&&PC->StorageScreen==this){PC->StorageScreen=nullptr;PC->OpenStorage=NAME_None;}
    if(auto* UI=ICStorageLayout::Manager(this))UI->CloseScreen(this);else RemoveFromParent();
}
void UICStorageWidget::NativeDestruct()
{
    if(Inventory)Inventory->OnChanged.RemoveDynamic(this,&ThisClass::RefreshStorage);if(State)State->OnWorldRestored.RemoveDynamic(this,&ThisClass::CloseStorage);
    Super::NativeDestruct();
}
void UICStorageWidget::NativeConstruct()
{
    Super::NativeConstruct();
    // Slate can rebuild the screen during mounting or viewport changes.
    if(bOpen){if(Inventory)Inventory->OnChanged.AddUniqueDynamic(this,&ThisClass::RefreshStorage);if(State)State->OnWorldRestored.AddUniqueDynamic(this,&ThisClass::CloseStorage);}
}
FPlayerItemInstance UICStorageWidget::CurrentItem() const
{
    if(!Inventory||!bPopupOpen)return {};const auto Snapshot=Inventory->GetSnapshot();const auto* Chest=Snapshot.Storage.Find(ContainerID);
    const auto* Source=bDetailFromStorage?Chest:&Snapshot.Bag;return Source&&Source->Slots.IsValidIndex(DetailSlot)?Source->Slots[DetailSlot]:FPlayerItemInstance();
}
void UICStorageWidget::RefreshStorage()
{
    if(!bOpen||!Inventory||bRefreshing||bSubmitting)return;TGuardValue<bool> Guard(bRefreshing,true);
    const auto Snapshot=Inventory->GetSnapshot();const auto* Chest=Snapshot.Storage.Find(ContainerID);if(!Chest){CloseStorage();return;}
    const bool bWatercolor = GetWidgetFromName(TEXT("StorageSelectionStrip")) != nullptr;
    const auto Capacity = [](const TArray<FPlayerItemInstance>& Slots)
    {
        int32 Used = 0;
        for (const auto& Item : Slots) Used += !Item.IsEmpty();
        return FText::Format(ICStorageLayout::Text(TEXT("BagFraction")), Used, Slots.Num());
    };
    ICStorageLayout::Caption(this, TEXT("TXT_ChestCapacity"), Capacity(Chest->Slots));
    ICStorageLayout::Caption(this, TEXT("TXT_BagCapacity"), Capacity(Snapshot.Bag.Slots));
    const auto* WashArt = Cast<UImage>(GetWidgetFromName(TEXT("IMG_StorageSelectedPaint")));
    auto* Wash = WashArt ? Cast<UTexture2D>(WashArt->GetBrush().GetResourceObject()) : nullptr;
    for(int32 Side=0;Side<2;++Side)
    {
        const bool bChest = Side == 0;
        auto* Grid=CastChecked<UUniformGridPanel>(GetWidgetFromName(bChest?TEXT("ChestGrid"):TEXT("StorageBagGrid")));const auto& Slots=bChest?Chest->Slots:Snapshot.Bag.Slots;
        if(Grid->GetChildrenCount()!=Slots.Num())
        {
            auto* CellClass = ICStorageLayout::WidgetClass(TEXT("WBP_IC_InventorySlot"));
            if (!CellClass) return;
            Grid->ClearChildren();
            for (int32 Index = 0; Index < Slots.Num(); ++Index)
            {
                auto* Cell = WidgetTree->ConstructWidget<UICInventorySlotWidget>(CellClass);
                if (bWatercolor) ICStorageLayout::PrepareCell(*Cell);
                Cell->OnPicked.AddUniqueDynamic(this, &ThisClass::CellPicked);
                auto* CellSlot = Grid->AddChildToUniformGrid(Cell, Index/8, Index%8);
                CellSlot->SetHorizontalAlignment(HAlign_Fill);
                CellSlot->SetVerticalAlignment(VAlign_Fill);
            }
        }
        for(int32 Index=0;Index<Slots.Num();++Index)
        {
            const auto& Item=Slots[Index];const auto* Definition=Inventory->Find(Item.ItemID);
            auto* Cell = CastChecked<UICInventorySlotWidget>(Grid->GetChildAt(Index));
            const bool bSelected = bStorageSide == bChest && Selected == Index;
            auto* Icon = Definition ? Definition->Icon.LoadSynchronous() : nullptr;
            Cell->Present(Side*1000+Index,Definition?Definition->GetLabel():FText::GetEmpty(),Icon,Item.Count,bSelected);
            if (bWatercolor)
            {
                ICStorageLayout::SizeCellIcon(*Cell, Icon);
                ICStorageLayout::StyleCell(*Cell, bChest, !Item.IsEmpty(), bSelected, Wash);
            }
        }
    }
    if (auto* Action = Cast<UButton>(GetWidgetFromName(TEXT("BTN_OpenStorageQuantity"))))
    {
        const auto& Slots = bStorageSide ? Chest->Slots : Snapshot.Bag.Slots;
        const auto* Item = Slots.IsValidIndex(Selected) && !Slots[Selected].IsEmpty() ? &Slots[Selected] : nullptr;
        const auto* Definition = Item ? Inventory->Find(Item->ItemID) : nullptr;
        Action->SetIsEnabled(Definition != nullptr);
        ICStorageLayout::SetIcon(*this, TEXT("IMG_SelectedStorageItem"), Definition ? Definition->Icon.LoadSynchronous() : nullptr);
        ICStorageLayout::Caption(this, TEXT("TXT_SelectedStorageItem"), Definition ? Definition->GetLabel() : ICStorageLayout::Text(TEXT("BagPickItem")));
        FText Source;
        if (Definition)
        {
            const FText Stock = FText::Format(ICStorageLayout::Text(bStorageSide ? TEXT("StorageFromChest") : TEXT("StorageFromBag")), Item->Count);
            const FText Category = ICStorageLayout::ItemKind(*Definition);
            Source = Category.IsEmpty() ? Stock : FText::Format(ICStorageLayout::Text(TEXT("StorageItemSource")), Category, Stock);
        }
        ICStorageLayout::Caption(this, TEXT("TXT_SelectedStorageSource"), Source);
        ICStorageLayout::Caption(this, TEXT("BTN_OpenStorageQuantity_Text"), ICStorageLayout::Text(bStorageSide ? TEXT("StorageWithdrawArrow") : TEXT("StorageDepositArrow")));
    }
    if(bPopupOpen){const auto Item=CurrentItem();if(Item.IsEmpty()||Item.InstanceID!=DetailInstance)CloseItem();else RefreshPopup();}
}
bool UICStorageWidget::OpenItem(bool FromStorage,int32 Index)
{
    if(!bOpen||bSubmitting||bPopupOpen)return false;bDetailFromStorage=FromStorage;DetailSlot=Index;bPopupOpen=true;const auto Item=CurrentItem();
    if(Item.IsEmpty()){bPopupOpen=false;return false;}
    DetailInstance=Item.InstanceID;bStorageSide=FromStorage;Selected=Index;Quantity=1;PopupNotice=FText::GetEmpty();
    CastChecked<UICStorageTransferPopup>(GetWidgetFromName(TEXT("TransferPopup")))->ResetSelection();
    GetWidgetFromName(TEXT("TransferPopup"))->SetVisibility(ESlateVisibility::Visible);RefreshStorage();RefreshPopup();SetKeyboardFocus();return true;
}
void UICStorageWidget::RefreshPopup()
{
    const auto Item=CurrentItem();const auto* Definition=Inventory?Inventory->Find(Item.ItemID):nullptr;if(!Definition)return;
    MaximumQuantity=Inventory->GetTransferableCount(ContainerID,DetailSlot,!bDetailFromStorage);Quantity=MaximumQuantity>0?FMath::Clamp(Quantity,1,MaximumQuantity):0;
    auto* Strings=LoadObject<UStringTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Definitions.ST_IC_Definitions"));const auto Text=UICTextLibrary::ResolveText(Strings,Definition->DescriptionKey);
    FText Description=Text.bSuccess?Text.Text:NSLOCTEXT("ICStorage","NoDescription","등록된 설명이 없습니다.");
    if(Definition->RestoreHP>0||Definition->RestoreSP>0)
        Description=FText::Format(NSLOCTEXT("ICStorage","RecoveryInfo","{0}\nHP {1} · SP {2} 회복"),Description,FText::AsNumber(Definition->RestoreHP),FText::AsNumber(Definition->RestoreSP));
    if(Definition->Kind==EPlayerItemKind::Equipment)
    {
        FICDefinitionResult R;if(const auto* Gear=Inventory->GetDefinitions()->Find<FICEquipmentRow>(Definition->EquipmentID,R))
        {double Attack=0;for(const auto& M:Gear->BaseModifiers)if(M.Stat==EICStat::PhysicalAttack||M.Stat==EICStat::MagicAttack)Attack+=M.Flat;Description=FText::Format(NSLOCTEXT("ICStorage","EquipmentInfo","{0}\n기본 공격력 {1} · 강화 +{2}"),Description,FText::AsNumber(Attack),FText::AsNumber(Item.Upgrade));}
    }
    if(MaximumQuantity==0&&PopupNotice.IsEmpty())PopupNotice=NSLOCTEXT("ICStorage","ReservedItem","잠금·제작 예약된 아이템은 이동할 수 없습니다.");
    CastChecked<UICStorageTransferPopup>(GetWidgetFromName(TEXT("TransferPopup")))->Present(*Definition,Item.Count,Quantity,MaximumQuantity,!bDetailFromStorage,Description,PopupNotice);
}
void UICStorageWidget::CloseItem(){bPopupOpen=false;DetailInstance.Invalidate();DetailSlot=INDEX_NONE;GetWidgetFromName(TEXT("TransferPopup"))->SetVisibility(ESlateVisibility::Collapsed);SetKeyboardFocus();}
void UICStorageWidget::AdjustQuantity(int32 Delta){if(!bPopupOpen||bSubmitting)return;Quantity=FMath::Clamp<int64>(int64(Quantity)+Delta,1,FMath::Max(1,MaximumQuantity));PopupNotice=FText::GetEmpty();RefreshPopup();}
bool UICStorageWidget::TransferSelected()
{
    if(!bOpen||!bPopupOpen||!Inventory||bSubmitting)return false;const auto Item=CurrentItem();
    if(Item.IsEmpty()||Item.InstanceID!=DetailInstance){CloseItem();RefreshStorage();return false;}
    bool Success=false;{TGuardValue<bool> Guard(bSubmitting,true);Success=Inventory->TransferAmount(ContainerID,DetailSlot,Quantity,!bDetailFromStorage,PopupNotice);}
    if(Success){CloseItem();ICStorageLayout::Caption(this,TEXT("TXT_StorageNotice"),NSLOCTEXT("ICStorage","Moved","선택한 수량을 이동했습니다."));}
    RefreshStorage();if(!Success)RefreshPopup();SetKeyboardFocus();return Success;
}
void UICStorageWidget::CellPicked(int32 Cell)
{
    if (!bOpen || bSubmitting || bPopupOpen) return;
    if (!GetWidgetFromName(TEXT("BTN_OpenStorageQuantity")))
    {
        OpenItem(Cell < 1000, Cell % 1000);
        return;
    }
    bStorageSide = Cell < 1000;
    Selected = Cell % 1000;
    ICStorageLayout::Caption(this, TEXT("TXT_StorageNotice"), FText::GetEmpty());
    RefreshStorage();
    SetKeyboardFocus();
}
FReply UICStorageWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    const auto Key=Event.GetKey();if(bPopupOpen){if(CastChecked<UICStorageTransferPopup>(GetWidgetFromName(TEXT("TransferPopup")))->HandleKey(Key,Event.IsRepeat()))return FReply::Handled();return FReply::Handled();}
    if((Key==EKeys::Escape||UICGameUserSettings::IsGamepadBackKey(Key))){if(!Event.IsRepeat())CloseStorage();return FReply::Handled();}
    if(Key==EKeys::Tab||Key==EKeys::Gamepad_LeftShoulder||Key==EKeys::Gamepad_RightShoulder){if(!Event.IsRepeat()){bStorageSide=!bStorageSide;Selected=0;RefreshStorage();}return FReply::Handled();}
    int32 Delta=0;if(Key==EKeys::W||Key==EKeys::Up||Key==EKeys::Gamepad_DPad_Up)Delta=-8;else if(Key==EKeys::S||Key==EKeys::Down||Key==EKeys::Gamepad_DPad_Down)Delta=8;else if(Key==EKeys::A||Key==EKeys::Left||Key==EKeys::Gamepad_DPad_Left)Delta=-1;else if(Key==EKeys::D||Key==EKeys::Right||Key==EKeys::Gamepad_DPad_Right)Delta=1;
    if(Delta){const int32 Count=bStorageSide?40:Inventory->GetSnapshot().Bag.Slots.Num();Selected=FMath::Clamp(Selected+Delta,0,Count-1);RefreshStorage();auto* Grid=CastChecked<UUniformGridPanel>(GetWidgetFromName(bStorageSide?TEXT("ChestGrid"):TEXT("StorageBagGrid")));CastChecked<UScrollBox>(GetWidgetFromName(bStorageSide?TEXT("ChestScroll"):TEXT("StorageBagScroll")))->ScrollWidgetIntoView(Grid->GetChildAt(Selected));return FReply::Handled();}
    if((Key==EKeys::G||Key==EKeys::F||Key==EKeys::Enter)||Key==EKeys::SpaceBar||UICGameUserSettings::IsGamepadAcceptKey(Key)){if(!Event.IsRepeat())OpenItem(bStorageSide,Selected);return FReply::Handled();}
    return Super::NativeOnPreviewKeyDown(Geometry,Event);
}

