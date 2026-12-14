// 가방 아이템, 장비 슬롯과 선택한 아이템의 설명을 표시합니다.
// 이동·사용·착용 요청은 가방 시스템에 넘겨 화면과 실제 아이템 기록을 맞춥니다.

#include "UI/Gameplay/ICInventoryMenuWidget.h"
#include "UI/Gameplay/ICGameplayLayout.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "UI/Gameplay/ICPartyMenuWidget.h"
#include "UI/Codex/ICCodexMenuWidget.h"
#include "Codex/ICCodexSubsystem.h"
#include "Core/Controller/ICPlayerController.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICText.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Life/ICCropRow.h"
#include "Data/Text/ICTextLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/GridPanel.h"
#include "Components/GridSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/SpinBox.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Internationalization/StringTable.h"

namespace
{
const FLinearColor Gold(1,.74f,.3f), InventoryButtonColor(.16f,.21f,.3f);
const FLinearColor BagInk(.045f,.033f,.10f), BagPaper(.99f,.96f,.93f,.92f), BagLilac(.77f,.68f,.92f);
constexpr int32 BagPageSize=10;
FName Indexed(const TCHAR* Prefix,int32 I){return FName(*FString::Printf(TEXT("%s%d"),Prefix,I));}
UTextBlock* InventoryLabel(UWidgetTree* T,FName Name,FText Text,int32 Size=16)
{
    auto* W=T->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);W->SetText(Text);
    W->SetFont(ICFrontendLayout::Font(Size,Size>=24));W->SetColorAndOpacity(FLinearColor(.92f,.94f,.98f));
    W->SetVisibility(ESlateVisibility::HitTestInvisible);return W;
}
USizeBox* Size(UWidgetTree* T,UWidget* Child,float W=0,float H=0)
{
    auto* Box=T->ConstructWidget<USizeBox>();if(W>0)Box->SetWidthOverride(W);if(H>0)Box->SetHeightOverride(H);Box->SetContent(Child);return Box;
}
void InventoryRow(UVerticalBox* Box,UWidget* Child,float Gap=6)
{Box->AddChildToVerticalBox(Child)->SetPadding(FMargin(0,0,0,Gap));}
UButton* InventoryButton(UWidgetTree* T,FName Name,FText Text,bool WithCaption=true)
{
    auto* B=T->ConstructWidget<UButton>(UButton::StaticClass(),Name);auto Style=B->GetStyle();
    for(auto* Brush:{&Style.Normal,&Style.Hovered,&Style.Pressed})
    {Brush->DrawAs=ESlateBrushDrawType::Box;Brush->Margin=FMargin(0);Brush->TintColor=FLinearColor::White;}
    B->SetStyle(Style);B->SetBackgroundColor(InventoryButtonColor);
    if(!WithCaption)return B;
    auto* Caption=InventoryLabel(T,FName(*(Name.ToString()+TEXT("_Text"))),Text);Caption->SetJustification(ETextJustify::Center);
    auto* S=Cast<UButtonSlot>(B->SetContent(Caption));S->SetPadding(FMargin(10,7));return B;
}
UClass* WidgetClass(const TCHAR* Asset,UClass* Fallback)
{
    const FString Path=FString::Printf(TEXT("/Game/IsekaiClass/UI/Widget/%s.%s_C"),Asset,Asset);
    auto* C=LoadClass<UUserWidget>(nullptr,*Path);return C;
}
void Caption(UUserWidget* W,const TCHAR* Name,FText Text)
{if(auto* T=Cast<UTextBlock>(W->GetWidgetFromName(Name)))T->SetText(Text);}
UTextBlock* BagLabel(UWidgetTree* Tree,FName Name,FText Value,int32 FontSize=15)
{
    auto* Text=InventoryLabel(Tree,Name,Value,FontSize);
    Text->SetColorAndOpacity(BagInk);
    return Text;
}
void StyleBagButton(UButton* Button,float Radius=9.f)
{
    auto Style=Button->GetStyle();
    const FLinearColor Outline(.61f,.51f,.73f,.66f);
    Style.Normal=FSlateRoundedBoxBrush(FLinearColor::White,Radius,Outline,1.f);
    Style.Hovered=FSlateRoundedBoxBrush(FLinearColor(.92f,.84f,.98f),Radius,Outline,1.f);
    Style.Pressed=FSlateRoundedBoxBrush(FLinearColor(.80f,.70f,.90f),Radius);
    Style.Disabled=FSlateRoundedBoxBrush(FLinearColor(.61f,.61f,.65f),Radius);
    Button->SetStyle(Style);Button->SetBackgroundColor(BagPaper);
}
FLinearColor BagIconColor(UTexture2D* Icon)
{
    if(Icon&&(Icon->GetPathName().Contains(TEXT("/MorpheusGUI/"))||Icon->GetName().StartsWith(TEXT("EQP_NEW_"))))
        return FLinearColor(.43f,.31f,.59f);
    return FLinearColor::White;
}
UButton* BagButton(UWidgetTree* Tree,FName Name,FText Value,float Radius=9.f)
{
    auto* Button=InventoryButton(Tree,Name,Value);
    StyleBagButton(Button,Radius);
    CastChecked<UTextBlock>(Button->GetContent())->SetColorAndOpacity(BagInk);
    return Button;
}
UBorder* BagPanel(UWidgetTree* Tree,FName Name,UWidget* Child,FMargin Padding=FMargin(10))
{
    auto* Panel=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),Name);
    Panel->SetBrush(FSlateRoundedBoxBrush(BagPaper,13.f));Panel->SetPadding(Padding);Panel->SetContent(Child);
    return Panel;
}
void AddSeedBadge(UWidgetTree* Tree,UOverlay* Overlay)
{
    auto* Badge=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("SeedGradeBadge"));
    Badge->SetPadding(FMargin(5,1));Badge->SetVisibility(ESlateVisibility::Collapsed);
    auto* Text=InventoryLabel(Tree,TEXT("TXT_SeedGrade"),FText::GetEmpty(),15);
    Text->SetFont(ICFrontendLayout::Font(15,true));Text->SetColorAndOpacity(FLinearColor::White);
    Text->SetJustification(ETextJustify::Center);Badge->SetContent(Text);
    auto* Placement=Overlay->AddChildToOverlay(Badge);Placement->SetHorizontalAlignment(HAlign_Left);Placement->SetVerticalAlignment(VAlign_Top);
}
void ShowSeedBadge(UUserWidget* Widget,int32 Grade)
{
    auto* Badge=Cast<UBorder>(Widget->GetWidgetFromName(TEXT("SeedGradeBadge")));
    auto* Text=Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("TXT_SeedGrade")));
    if(!Badge||!Text)return; // Old WBP stays usable until the assets are rebuilt.
    const bool bValid=Grade>=0&&Grade<5;
    Badge->SetVisibility(bValid?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    if(!bValid){Text->SetText(FText::GetEmpty());return;}
    const TCHAR* Letters[]={TEXT("C"),TEXT("B"),TEXT("A"),TEXT("S"),TEXT("R")};
    const FLinearColor Colors[]={FLinearColor(.22f,.25f,.30f),FLinearColor(.08f,.36f,.19f),FLinearColor(.08f,.25f,.53f),FLinearColor(.32f,.16f,.49f),FLinearColor(.48f,.24f,.06f)};
    Text->SetText(FText::AsCultureInvariant(Letters[Grade]));Badge->SetBrushColor(Colors[Grade]);
}
int32 SeedDefinitionGrade(UICInventoryComponent* Inventory,const FPlayerItemInstance& Item,const FICItemRow* Definition)
{
    if(!Inventory||Item.IsEmpty()||!Definition||Definition->CropID.IsNone())return INDEX_NONE;
    FICDefinitionResult Result;const auto* Crop=Inventory->GetDefinitions()?Inventory->GetDefinitions()->Find<FICCropRow>(Definition->CropID,Result):nullptr;
    // The crop/seed DT relationship determines the seed's grade; stack Grade is for other materials.
    if(!Crop||Crop->bDeprecated||Crop->bTestOnly||Crop->SeedItemID!=Item.ItemID)return INDEX_NONE;
    const int32 Grade=static_cast<int32>(Definition->DefaultGrade);
    return Grade>=0&&Grade<5?Grade:INDEX_NONE;
}
}

bool UICInventorySlotWidget::BuildLayout(UWidgetTree* T)
{
    auto* B=InventoryButton(T,TEXT("BTN_Select"),FText::GetEmpty(),false);T->RootWidget=Size(T,B,72,92);
    auto* Column=T->ConstructWidget<UVerticalBox>();B->SetContent(Column);CastChecked<UButtonSlot>(Column->Slot)->SetPadding(FMargin(3));
    auto* Overlay=T->ConstructWidget<UOverlay>();InventoryRow(Column,Size(T,Overlay,64,64),3);
    auto* Image=T->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_Icon"));Image->SetVisibility(ESlateVisibility::Hidden);
    auto* IS=Overlay->AddChildToOverlay(Image);IS->SetHorizontalAlignment(HAlign_Fill);IS->SetVerticalAlignment(VAlign_Fill);
    AddSeedBadge(T,Overlay);
    auto* Count=InventoryLabel(T,TEXT("TXT_Count"),FText::GetEmpty(),14);Count->SetShadowOffset(FVector2D(1,1));Count->SetShadowColorAndOpacity(FLinearColor::Black);
    auto* CS=Overlay->AddChildToOverlay(Count);CS->SetHorizontalAlignment(HAlign_Right);CS->SetVerticalAlignment(VAlign_Bottom);
    auto* Name=InventoryLabel(T,TEXT("TXT_Name"),FText::GetEmpty(),12);Name->SetJustification(ETextJustify::Center);Name->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    InventoryRow(Column,Size(T,Name,64,18),0);return true;
}
void UICInventorySlotWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    auto* Name=CastChecked<UTextBlock>(GetWidgetFromName(TEXT("TXT_Name")));
    BagNameBacking = Cast<UBorder>(GetWidgetFromName(TEXT("BagNamePanel")));
    bBagStyle = BagNameBacking != nullptr;
    if (BagNameBacking)
    {
        // WBP_IC_InventoryBagSlot의 TXT_Name에서 줄바꿈 폭을 조정한다.
        // 긴 이름의 배경을 표시할 때 디자이너에 저장한 폭으로 텍스트를 측정한다.
        BagNameWidth = Name->GetWrapTextAt();
    }
    else
    {
        Name->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
        Name->SetClipping(EWidgetClipping::ClipToBounds);
    }
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Select")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Pick);
}
void UICInventorySlotWidget::Present(int32 Index,FText Name,UTexture2D* Icon,int32 Count,bool Selected,int32 SeedGrade)
{
    CellIndex=Index;Caption(this,TEXT("TXT_Name"),Name);ShowSeedBadge(this,SeedGrade);
    if(BagNameBacking)
    {
        const auto* Label=CastChecked<UTextBlock>(GetWidgetFromName(TEXT("TXT_Name")));
        const FString CaptionText=Name.ToString();
        const bool bWraps=CaptionText.Contains(TEXT("\n"))||(FSlateApplication::IsInitialized()&&
            FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(CaptionText,Label->GetFont()).X>BagNameWidth);
        BagNameBacking->SetBrushColor(bWraps?FLinearColor(.99f,.96f,.94f,.95f):FLinearColor::Transparent);
        BagNameBacking->SetVisibility(Name.IsEmpty()?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);
    }
    Caption(this,TEXT("TXT_Count"),Count>0?FText::AsNumber(Count):FText::GetEmpty());
    auto* Image=CastChecked<UImage>(GetWidgetFromName(TEXT("IMG_Icon")));Image->SetBrushFromTexture(Icon);
    if(bBagStyle)Image->SetColorAndOpacity(BagIconColor(Icon));
    Image->SetVisibility(Icon?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Select")))->SetBackgroundColor(bBagStyle?(Selected?BagLilac:BagPaper):(Selected?Gold:InventoryButtonColor));
}
#if WITH_EDITOR
bool UICInventorySlotWidget::BuildBagLayout(UWidgetTree& Tree)
{
    auto* Root = Cast<USizeBox>(Tree.RootWidget);
    auto* Button = Cast<UButton>(Tree.FindWidget(TEXT("BTN_Select")));
    auto* Name = Cast<UTextBlock>(Tree.FindWidget(TEXT("TXT_Name")));
    auto* Count = Cast<UTextBlock>(Tree.FindWidget(TEXT("TXT_Count")));
    auto* Image = Cast<UImage>(Tree.FindWidget(TEXT("IMG_Icon")));
    auto* NameFrame = Name ? Cast<USizeBox>(Name->GetParent()) : nullptr;
    auto* IconFrame = Image && Image->GetParent() ? Cast<USizeBox>(Image->GetParent()->GetParent()) : nullptr;
    auto* IconColumn = Button ? Button->GetContent() : nullptr;
    if (!Root || !Button || !NameFrame || !Count || !IconFrame || !IconColumn) return false;

    StyleBagButton(Button);
    Root->SetWidthOverride(122.f);
    Root->SetHeightOverride(117.f);
    IconFrame->SetWidthOverride(116.f);
    IconFrame->SetHeightOverride(91.f);
    NameFrame->SetWidthOverride(116.f);
    NameFrame->ClearHeightOverride();
    NameFrame->SetVisibility(ESlateVisibility::HitTestInvisible);
    Name->SetColorAndOpacity(BagInk);
    Name->SetFont(ICFrontendLayout::Font(12, true));
    Name->SetAutoWrapText(true);
    Name->SetWrapTextAt(106.f);
    Name->SetTextOverflowPolicy(ETextOverflowPolicy::Clip);
    Name->SetWrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping);
    Name->SetClipping(EWidgetClipping::ClipToBounds);
    Count->SetFont(ICFrontendLayout::Font(13, true));
    Count->SetColorAndOpacity(BagInk);
    Count->SetShadowColorAndOpacity(FLinearColor::White);
    if (auto* CountSlot = Cast<UOverlaySlot>(Count->Slot))
    {
        CountSlot->SetVerticalAlignment(VAlign_Top);
        CountSlot->SetPadding(FMargin(0, 1, 3, 0));
    }

    NameFrame->RemoveFromParent();
    IconColumn->RemoveFromParent();
    auto* Layers = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("BagCellLayers"));
    auto* IconSlot = Layers->AddChildToOverlay(IconColumn);
    IconSlot->SetHorizontalAlignment(HAlign_Center);
    IconSlot->SetVerticalAlignment(VAlign_Top);
    auto* Backing = BagPanel(&Tree, TEXT("BagNamePanel"), NameFrame, FMargin(2, 3));
    Backing->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, 8.f));
    Backing->SetBrushColor(FLinearColor::Transparent);
    Backing->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* NameSlot = Layers->AddChildToOverlay(Backing);
    NameSlot->SetHorizontalAlignment(HAlign_Fill);
    NameSlot->SetVerticalAlignment(VAlign_Bottom);
    auto* LayerSlot = CastChecked<UButtonSlot>(Button->SetContent(Layers));
    LayerSlot->SetHorizontalAlignment(HAlign_Fill);
    LayerSlot->SetVerticalAlignment(VAlign_Fill);
    LayerSlot->SetPadding(FMargin(3));
    Layers->SetClipping(EWidgetClipping::ClipToBoundsAlways);
    return true;
}
#endif

void UICInventorySlotWidget::UseBagStyle(int32 Width,int32 Height,bool bShowName)
{
    bBagStyle=true;
    auto* Button=CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Select")));
    StyleBagButton(Button);
    if(auto* Root=Cast<USizeBox>(GetRootWidget()))
    {Root->SetWidthOverride(Width);Root->SetHeightOverride(Height);}
    if(auto* Name=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_Name"))))
    {
        Name->SetColorAndOpacity(BagInk);Name->SetFont(ICFrontendLayout::Font(12,true));
        Name->SetAutoWrapText(true);Name->SetWrapTextAt(FMath::Max(Width-9,12));
        if(auto* NameFrame=Cast<USizeBox>(Name->GetParent()))
        {
            NameFrame->SetWidthOverride(FMath::Max(Width-6,12));NameFrame->SetHeightOverride(36);
            NameFrame->SetVisibility(bShowName?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
        }
    }
    if(auto* Count=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_Count"))))
    {
        Count->SetFont(ICFrontendLayout::Font(13,true));Count->SetColorAndOpacity(BagInk);
        Count->SetShadowColorAndOpacity(FLinearColor::White);
        if(auto* CountSlot=Cast<UOverlaySlot>(Count->Slot))
        {CountSlot->SetVerticalAlignment(VAlign_Top);CountSlot->SetPadding(FMargin(0,1,3,0));}
    }
    if(auto* Image=GetWidgetFromName(TEXT("IMG_Icon")))
        if(auto* Overlay=Image->GetParent())
            if(auto* Frame=Cast<USizeBox>(Overlay->GetParent()))
            {Frame->SetWidthOverride(FMath::Max(Width-6,12));Frame->SetHeightOverride(FMath::Max(Height-(bShowName?46:9),12));}
}
void UICInventorySlotWidget::Pick(){OnPicked.Broadcast(CellIndex);}

bool UICItemConfirmWidget::BuildLayout(UWidgetTree* T)
{
    auto* Shade=T->ConstructWidget<UBorder>();Shade->SetBrushColor(FLinearColor(0,0,0,.88f));Shade->SetPadding(FMargin(18));T->RootWidget=Shade;
    Shade->SetHorizontalAlignment(HAlign_Center);Shade->SetVerticalAlignment(VAlign_Center);
    auto* Panel=T->ConstructWidget<UBorder>();Panel->SetBrushColor(FLinearColor(.07f,.09f,.13f));Panel->SetPadding(FMargin(24));Shade->SetContent(Size(T,Panel,550));
    auto* Column=T->ConstructWidget<UVerticalBox>();Panel->SetContent(Column);
    auto* Message=InventoryLabel(T,TEXT("TXT_Message"),FText::GetEmpty(),20);Message->SetAutoWrapText(true);Message->SetJustification(ETextJustify::Center);InventoryRow(Column,Message,24);
    auto* Actions=T->ConstructWidget<UHorizontalBox>();InventoryRow(Column,Actions,0);
    for(const auto* Key:{TEXT("Accept"),TEXT("Cancel")})
    {
        auto* B=InventoryButton(T,FName(*(FString(TEXT("BTN_"))+Key)),Key==FString(TEXT("Accept"))?NSLOCTEXT("ICInventory","Accept","수락"):NSLOCTEXT("ICInventory","Cancel","취소"));
        auto* S=Actions->AddChildToHorizontalBox(B);S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));S->SetPadding(FMargin(4,0));
    }
    return true;
}
void UICItemConfirmWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Accept")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Accept);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Cancel")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Cancel);
}
void UICItemConfirmWidget::Present(FText Message)
{
    Choice = GetWidgetFromName(TEXT("BTN_Cancel"))->GetVisibility() == ESlateVisibility::Collapsed ? 0 : 1;
    Caption(this, TEXT("TXT_Message"), Message);
    SetVisibility(ESlateVisibility::Visible);
    RefreshChoice();
}
void UICItemConfirmWidget::UseBagStyle()
{
    bBagStyle=true;
    if(auto* Backdrop=Cast<UBorder>(GetRootWidget()))Backdrop->SetBrushColor(FLinearColor(.045f,.045f,.10f,.52f));
    auto* Message=CastChecked<UTextBlock>(GetWidgetFromName(TEXT("TXT_Message")));
    Message->SetColorAndOpacity(BagInk);
    if(auto* Panel=Cast<UBorder>(Message->GetParent()->GetParent()))Panel->SetBrush(FSlateRoundedBoxBrush(BagPaper,13.f));
    for(const auto* Name:{TEXT("BTN_Accept"),TEXT("BTN_Cancel")})
    {
        auto* Button=CastChecked<UButton>(GetWidgetFromName(Name));StyleBagButton(Button);
        CastChecked<UTextBlock>(Button->GetContent())->SetColorAndOpacity(BagInk);
    }
}
void UICItemConfirmWidget::RefreshChoice()
{
    if (GetWidgetFromName(TEXT("GiftConfirmPaint")))
    {
        const auto FocusedTint = FLinearColor(.87f, .79f, .92f);
        CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Accept")))->SetBackgroundColor(Choice == 0 ? FocusedTint : FLinearColor::White);
        CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Cancel")))->SetBackgroundColor(Choice == 1 ? FocusedTint : FLinearColor::White);
        return;
    }
    const auto Active=bBagStyle?BagLilac:Gold;
    const auto Inactive=bBagStyle?BagPaper:InventoryButtonColor;
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Accept")))->SetBackgroundColor(Choice==0?Active:Inactive);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Cancel")))->SetBackgroundColor(Choice==1?Active:Inactive);
}
bool UICItemConfirmWidget::HandleKey(FKey Key,bool Repeat)
{
    if(Key==EKeys::A||Key==EKeys::Left||Key==EKeys::W||Key==EKeys::Up||Key==EKeys::Gamepad_DPad_Left||Key==EKeys::Gamepad_DPad_Up)Choice=0;
    else if(Key==EKeys::D||Key==EKeys::Right||Key==EKeys::S||Key==EKeys::Down||Key==EKeys::Gamepad_DPad_Right||Key==EKeys::Gamepad_DPad_Down)Choice=1;
    else if((Key==EKeys::G||Key==EKeys::F||Key==EKeys::Enter)||Key==EKeys::SpaceBar||UICGameUserSettings::IsGamepadAcceptKey(Key)){if(!Repeat)OnResolved.Broadcast(Choice==0);}
    else if(Key==EKeys::Escape||Key==EKeys::Equals||UICGameUserSettings::IsGamepadBackKey(Key)){if(!Repeat)Cancel();}
    else return false;
    RefreshChoice();return true;
}
void UICItemConfirmWidget::Accept(){OnResolved.Broadcast(true);}
void UICItemConfirmWidget::Cancel(){OnResolved.Broadcast(false);}

bool UICInventoryItemPopupWidget::BuildLayout(UWidgetTree* T)
{
    auto* Column=T->ConstructWidget<UVerticalBox>();
    T->RootWidget=BagPanel(T,TEXT("ItemDetailPanel"),Column,FMargin(11));
    auto* Header=T->ConstructWidget<UHorizontalBox>();
    InventoryRow(Column,Header,7);
    auto* Name=BagLabel(T,TEXT("TXT_Name"),FText::GetEmpty(),22);
    Name->SetFont(ICFrontendLayout::Font(22,true));Name->SetAutoWrapText(true);
    auto* NameSlot=Header->AddChildToHorizontalBox(Name);NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));NameSlot->SetVerticalAlignment(VAlign_Center);
    auto* Grade=T->ConstructWidget<UOverlay>();AddSeedBadge(T,Grade);
    auto* GradeBox=T->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("DetailGradeBox"));
    GradeBox->SetWidthOverride(26);GradeBox->SetHeightOverride(22);GradeBox->SetContent(Grade);GradeBox->SetVisibility(ESlateVisibility::Collapsed);
    Header->AddChildToHorizontalBox(GradeBox)->SetPadding(FMargin(3,2));
    auto* QuantitySlot=Header->AddChildToHorizontalBox(BagLabel(T,TEXT("TXT_DetailQuantity"),FText::GetEmpty(),15));
    QuantitySlot->SetVerticalAlignment(VAlign_Top);QuantitySlot->SetPadding(FMargin(3,2,0,0));
    auto* Scroll=T->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),TEXT("DescriptionScroll"));
    Column->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Description=BagLabel(T,TEXT("TXT_Description"),FText::GetEmpty(),18);Description->SetAutoWrapText(true);Scroll->AddChild(Description);
    auto* Message=BagLabel(T,TEXT("TXT_Message"),FText::GetEmpty(),13);Message->SetAutoWrapText(true);InventoryRow(Column,Message,3);
    auto* Quantity=T->ConstructWidget<USpinBox>(USpinBox::StaticClass(),TEXT("SplitQuantity"));
    Quantity->SetMinValue(1);Quantity->SetDelta(1);Quantity->SetMaxFractionalDigits(0);Quantity->SetVisibility(ESlateVisibility::Collapsed);InventoryRow(Column,Quantity,0);
    auto* Actions=T->ConstructWidget<UHorizontalBox>();InventoryRow(Column,Actions,0);
    const TCHAR* Keys[]={TEXT("BTN_Equip"),TEXT("BTN_Use"),TEXT("BTN_Quick"),TEXT("BTN_Lock"),TEXT("BTN_Split"),TEXT("BTN_Trash"),TEXT("BTN_Back")};
    const TCHAR* Names[]={TEXT("BagEquip"),TEXT("BagUse"),TEXT("BagQuickSet"),TEXT("BagLock"),TEXT("BagSplit"),TEXT("BagTrash"),TEXT("BagCancel")};
    for(int32 Index=0;Index<UE_ARRAY_COUNT(Keys);++Index)
    {
        auto* Button=BagButton(T,Keys[Index],ICText::Get(Names[Index]));
        CastChecked<UTextBlock>(Button->GetContent())->SetFont(ICFrontendLayout::Font(13,true));
        CastChecked<UButtonSlot>(Button->GetContent()->Slot)->SetPadding(FMargin(5,7));
        auto* ActionSlot=Actions->AddChildToHorizontalBox(Button);
        ActionSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));ActionSlot->SetPadding(FMargin(Index?3:0,4,0,0));
        Button->SetVisibility(ESlateVisibility::Collapsed);
    }
    return true;
}
void UICInventoryItemPopupWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Equip")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Equip);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Lock")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Lock);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Split")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Split);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Use")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Use);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Quick")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Quick);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Trash")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Trash);
    CastChecked<UButton>(GetWidgetFromName(TEXT("BTN_Back")))->OnClicked.AddUniqueDynamic(this,&ThisClass::Back);
}
void UICInventoryItemPopupWidget::Present(FText Name,FText Description,UTexture2D* Icon,EPlayerItemKind Kind,bool CanDiscard,bool CanBind,bool CanUse,int32 SeedGrade)
{
    Caption(this,TEXT("TXT_Name"),Name);Caption(this,TEXT("TXT_Description"),Description);ShowSeedBadge(this,SeedGrade);
    if(auto* Image=Cast<UImage>(GetWidgetFromName(TEXT("IMG_Item"))))
    {Image->SetBrushFromTexture(Icon);Image->SetVisibility(Icon?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);}
    Buttons.Reset();if(Kind==EPlayerItemKind::Equipment)Buttons.Add(TEXT("BTN_Equip"));else if(Kind==EPlayerItemKind::Consumable||Kind==EPlayerItemKind::Expansion){if(CanUse)Buttons.Add(TEXT("BTN_Use"));Buttons.Add(TEXT("BTN_Quick"));}
    Buttons.Append({TEXT("BTN_Trash"),TEXT("BTN_Back")});
    for(const auto* Key:{TEXT("BTN_Equip"),TEXT("BTN_Use"),TEXT("BTN_Quick"),TEXT("BTN_Lock"),TEXT("BTN_Split"),TEXT("BTN_Trash"),TEXT("BTN_Back")})GetWidgetFromName(Key)->SetVisibility(Buttons.Contains(FName(Key))?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("BTN_Trash"))->SetIsEnabled(CanDiscard);GetWidgetFromName(TEXT("BTN_Quick"))->SetIsEnabled(CanBind);
    ActionIndex=FMath::Clamp(ActionIndex,0,Buttons.Num()-1);RefreshSelection();
}
void UICInventoryItemPopupWidget::PresentForBag(FText Name,FText Description,EICBagView View,bool bCanAct,bool bQuickBound,bool bCanBind,bool bHasItem,int32 SeedGrade)
{
    Caption(this,TEXT("TXT_Name"),Name);Caption(this,TEXT("TXT_Description"),Description);ShowSeedBadge(this,SeedGrade);
    if(auto* GradeBox=GetWidgetFromName(TEXT("DetailGradeBox")))
        GradeBox->SetVisibility(SeedGrade>=0?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    Buttons.Reset();
    if(bHasItem)
    {
        if(View==EICBagView::All)Buttons.Add(TEXT("BTN_Trash"));
        if(View==EICBagView::Use)Buttons.Append({TEXT("BTN_Use"),TEXT("BTN_Quick")});
        if(View==EICBagView::Weapons)Buttons.Add(TEXT("BTN_Equip"));
    }
    for(const auto* Key:{TEXT("BTN_Equip"),TEXT("BTN_Use"),TEXT("BTN_Quick"),TEXT("BTN_Trash"),TEXT("BTN_Back"),TEXT("BTN_Lock"),TEXT("BTN_Split")})
        GetWidgetFromName(Key)->SetVisibility(Buttons.Contains(FName(Key))?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    for(const auto* Key:{TEXT("BTN_Equip"),TEXT("BTN_Trash")})GetWidgetFromName(Key)->SetIsEnabled(bCanAct);
    GetWidgetFromName(TEXT("BTN_Quick"))->SetIsEnabled(bQuickBound||bCanBind);
    Caption(this,TEXT("BTN_Quick_Text"),ICText::Get(bQuickBound?TEXT("BagQuickClear"):TEXT("BagQuickSet")));
    PresentCooldown(0,bCanAct);
    ActionIndex=FMath::Clamp(ActionIndex,0,FMath::Max(0,Buttons.Num()-1));RefreshSelection();
}

void UICInventoryItemPopupWidget::PresentCooldown(double Remaining,bool bCanUse)
{
    GetWidgetFromName(TEXT("BTN_Use"))->SetIsEnabled(bCanUse&&Remaining<=KINDA_SMALL_NUMBER);
    Caption(this,TEXT("BTN_Use_Text"),Remaining>KINDA_SMALL_NUMBER?ICText::FormatText(TEXT("BagSeconds"),FMath::CeilToInt(Remaining)):ICText::Get(TEXT("BagUse")));
}
void UICInventoryItemPopupWidget::SetMessage(FText Message)
{Caption(this,TEXT("TXT_Message"),Message);GetWidgetFromName(TEXT("TXT_Message"))->SetVisibility(Message.IsEmpty()?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);}
void UICInventoryItemPopupWidget::ConfigureStack(bool Locked,int32 Count,bool AllowLock,bool AllowSplit)
{
    GetWidgetFromName(TEXT("BTN_Equip"))->SetIsEnabled(!Locked);GetWidgetFromName(TEXT("BTN_Use"))->SetIsEnabled(!Locked);
    if(AllowLock)Buttons.Insert(TEXT("BTN_Lock"),FMath::Max(0,Buttons.Num()-2));
    if(AllowSplit&&!Locked&&Count>1)Buttons.Insert(TEXT("BTN_Split"),FMath::Max(0,Buttons.Num()-2));
    for(const auto* Key:{TEXT("BTN_Lock"),TEXT("BTN_Split")})GetWidgetFromName(Key)->SetVisibility(Buttons.Contains(FName(Key))?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Lock"))))if(auto* T=Cast<UTextBlock>(B->GetContent()))T->SetText(Locked?NSLOCTEXT("ICInventory","Unlock","잠금 해제"):NSLOCTEXT("ICInventory","Lock","잠금"));
    auto* Q=CastChecked<USpinBox>(GetWidgetFromName(TEXT("SplitQuantity")));Q->SetVisibility(AllowSplit&&!Locked&&Count>1?ESlateVisibility::Visible:ESlateVisibility::Collapsed);Q->SetMaxValue(FMath::Max(1,Count-1));Q->SetMaxSliderValue(FMath::Max(1,Count-1));if(Q->GetValue()<1||Q->GetValue()>=Count)Q->SetValue(FMath::Max(1,Count/2));
    RefreshSelection();
}
void UICInventoryItemPopupWidget::Lock(){OnLock.Broadcast();}void UICInventoryItemPopupWidget::Split(){OnSplit.Broadcast();}
void UICInventoryItemPopupWidget::RefreshSelection()
{for(int32 I=0;I<Buttons.Num();++I)CastChecked<UButton>(GetWidgetFromName(Buttons[I]))->SetBackgroundColor(I==ActionIndex?BagLilac:BagPaper);}
bool UICInventoryItemPopupWidget::HandleKey(FKey Key,bool Repeat)
{
    if(Key==EKeys::Gamepad_LeftShoulder||Key==EKeys::Gamepad_RightShoulder||Key==EKeys::Add||Key==EKeys::Subtract)
    {if(auto* Q=Cast<USpinBox>(GetWidgetFromName(TEXT("SplitQuantity")));Q&&Q->IsVisible())Q->SetValue(FMath::Clamp(Q->GetValue()+((Key==EKeys::Gamepad_RightShoulder||Key==EKeys::Add)?1:-1),Q->GetMinValue(),Q->GetMaxValue()));return true;}
    if(Key==EKeys::Escape||Key==EKeys::Equals||UICGameUserSettings::IsGamepadBackKey(Key)){if(!Repeat)Back();return true;}
    if(Key==EKeys::A||Key==EKeys::Left||Key==EKeys::Gamepad_DPad_Left)ActionIndex=FMath::Max(0,ActionIndex-1);
    else if(Key==EKeys::D||Key==EKeys::Right||Key==EKeys::Gamepad_DPad_Right)ActionIndex=FMath::Clamp(ActionIndex+1,0,FMath::Max(0,Buttons.Num()-1));
    else if(Key==EKeys::W||Key==EKeys::Up||Key==EKeys::S||Key==EKeys::Down)
    {auto* Scroll=CastChecked<UScrollBox>(GetWidgetFromName(TEXT("DescriptionScroll")));Scroll->SetScrollOffset(FMath::Clamp(Scroll->GetScrollOffset()+(Key==EKeys::S||Key==EKeys::Down?60:-60),0.f,Scroll->GetScrollOffsetOfEnd()));}
    else if((Key==EKeys::G||Key==EKeys::F||Key==EKeys::Enter)||Key==EKeys::SpaceBar||UICGameUserSettings::IsGamepadAcceptKey(Key)){if(!Repeat&&Buttons.IsValidIndex(ActionIndex)){auto* B=CastChecked<UButton>(GetWidgetFromName(Buttons[ActionIndex]));if(B->GetIsEnabled())B->OnClicked.Broadcast();}}
    else return false;RefreshSelection();return true;
}
void UICInventoryItemPopupWidget::Equip(){OnEquip.Broadcast();}void UICInventoryItemPopupWidget::Use(){OnUse.Broadcast();}void UICInventoryItemPopupWidget::Quick(){OnQuick.Broadcast();}void UICInventoryItemPopupWidget::Trash(){OnTrash.Broadcast();}void UICInventoryItemPopupWidget::Back(){OnBack.Broadcast();}

bool UICInventoryMenuWidget::BuildLayout(UWidgetTree* T)
{
    auto* Root=T->ConstructWidget<UOverlay>();T->RootWidget=Root;
    const auto AddLayer=[Root](UWidget* Widget)
    {
        auto* Placement=Root->AddChildToOverlay(Widget);
        Placement->SetHorizontalAlignment(HAlign_Fill);Placement->SetVerticalAlignment(VAlign_Fill);
    };
    auto* Column=T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("InventoryBody"));
    auto* Fit=T->ConstructWidget<UScaleBox>();Fit->SetStretch(EStretch::ScaleToFit);
    Fit->SetContent(Size(T,Column,1004,376));AddLayer(Fit);
    auto* Bar=T->ConstructWidget<UHorizontalBox>();InventoryRow(Column,Bar,8);
    const TCHAR* Tabs[]={TEXT("TAB_All"),TEXT("TAB_Use"),TEXT("TAB_Weapons")};
    const TCHAR* Labels[]={TEXT("BagAll"),TEXT("BagUse"),TEXT("BagWeapons")};
    for(int32 Index=0;Index<3;++Index)
    {
        auto* Button=BagButton(T,Tabs[Index],ICText::Get(Labels[Index]),18.f);
        Bar->AddChildToHorizontalBox(Size(T,Button,Index==2?105:72,34))->SetPadding(FMargin(0,0,5,0));
    }
    auto* Notice=BagLabel(T,TEXT("TXT_InventoryNotice"),FText::GetEmpty(),13);
    Notice->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    auto* NoticeSlot=Bar->AddChildToHorizontalBox(Notice);
    NoticeSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));NoticeSlot->SetPadding(FMargin(9,0,7,0));NoticeSlot->SetVerticalAlignment(VAlign_Center);
    const auto AddRight=[Bar](UWidget* Widget){auto* RightSlot=Bar->AddChildToHorizontalBox(Widget);RightSlot->SetVerticalAlignment(VAlign_Center);RightSlot->SetPadding(FMargin(9,0,0,0));};
    AddRight(BagLabel(T,TEXT("TXT_Capacity"),FText::GetEmpty(),15));
    AddRight(BagButton(T,TEXT("BTN_SortItems"),ICText::Get(TEXT("BagSort")),15.f));
    AddRight(BagLabel(T,TEXT("TXT_Gold"),FText::GetEmpty(),17));
    auto* Line=T->ConstructWidget<UHorizontalBox>();Column->AddChildToVerticalBox(Line)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Roster=T->ConstructWidget<UVerticalBox>();
    auto* RosterPanel=BagPanel(T,TEXT("WeaponRoster"),Roster,FMargin(5));
    Line->AddChildToHorizontalBox(RosterPanel)->SetPadding(FMargin(0,0,8,0));
    auto* PortraitClass=WidgetClass(TEXT("WBP_IC_PartyPortrait"),UICPartyPortraitWidget::StaticClass());
    for(int32 Index=0;Index<4;++Index)
    {
        auto* Member=T->ConstructWidget<UICPartyPortraitWidget>(PortraitClass,Indexed(TEXT("Member"),Index));
        InventoryRow(Roster,Size(T,Member,71,71),5);
    }
    auto* Side=T->ConstructWidget<UVerticalBox>();
    Line->AddChildToHorizontalBox(Size(T,Side,239))->SetPadding(FMargin(0,0,10,0));
    auto* Detail=T->ConstructWidget<UICInventoryItemPopupWidget>(WidgetClass(TEXT("WBP_IC_InventoryItemPopup"),UICInventoryItemPopupWidget::StaticClass()),TEXT("ItemPopup"));
    Side->AddChildToVerticalBox(Detail)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

    auto* CellClass=WidgetClass(TEXT("WBP_IC_InventorySlot"),UICInventorySlotWidget::StaticClass());
    const auto Cell=[T,CellClass](FName Name){return T->ConstructWidget<UICInventorySlotWidget>(CellClass,Name);};
    auto* Quick=T->ConstructWidget<UVerticalBox>();
    InventoryRow(Quick,BagLabel(T,TEXT("TXT_QuickPrompt"),ICText::Get(TEXT("BagQuick")),16),4);
    auto* QuickCells=T->ConstructWidget<UHorizontalBox>();InventoryRow(Quick,QuickCells,0);
    for(int32 Index=0;Index<4;++Index)
        QuickCells->AddChildToHorizontalBox(Cell(Indexed(TEXT("QuickSlot"),Index)))->SetPadding(FMargin(0,0,4,0));
    auto* QuickPanel=BagPanel(T,TEXT("QuickPanel"),Quick,FMargin(9,6));
    auto* QuickPanelSlot=Side->AddChildToVerticalBox(QuickPanel);QuickPanelSlot->SetPadding(FMargin(0,8,0,0));

    auto* Gear=T->ConstructWidget<UVerticalBox>();
    auto* GearBox=BagPanel(T,TEXT("WeaponPanel"),Gear,FMargin(8,7));
    auto* GearSlot=Side->AddChildToVerticalBox(Size(T,GearBox,0,143));GearSlot->SetPadding(FMargin(0,8,0,0));
    auto* Weapons=T->ConstructWidget<UGridPanel>();Weapons->SetColumnFill(0,1);Weapons->SetColumnFill(1,1);
    InventoryRow(Gear,Weapons,0);
    for(int32 Index=0;Index<4;++Index)
    {
        auto* Pair=T->ConstructWidget<UOverlay>(UOverlay::StaticClass(),Indexed(TEXT("WeaponFrame"),Index));
        auto* Place=Pair->AddChildToOverlay(Cell(Indexed(TEXT("Equipment"),Index)));
        Place->SetHorizontalAlignment(HAlign_Fill);Place->SetVerticalAlignment(VAlign_Fill);
        auto* Icon=T->ConstructWidget<UImage>(UImage::StaticClass(),Indexed(TEXT("WeaponFamilyIcon"),Index));
        Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
        auto* Corner=Pair->AddChildToOverlay(Size(T,Icon,20,20));
        Corner->SetHorizontalAlignment(HAlign_Left);Corner->SetVerticalAlignment(VAlign_Top);Corner->SetPadding(FMargin(4,2,0,0));
        Weapons->AddChildToGrid(Pair,Index/2,Index%2)->SetPadding(FMargin(2));
    }
    auto* StatsScroll=T->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),TEXT("CompanionWeaponScroll"));
    auto* Stats=BagLabel(T,TEXT("TXT_CompanionWeapon"),FText::GetEmpty(),16);Stats->SetAutoWrapText(true);StatsScroll->AddChild(Stats);
    Gear->AddChildToVerticalBox(StatsScroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

    auto* Inventory=T->ConstructWidget<UVerticalBox>();
    Line->AddChildToHorizontalBox(BagPanel(T,TEXT("SlotPanel"),Inventory))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Grid=T->ConstructWidget<UGridPanel>(UGridPanel::StaticClass(),TEXT("ItemGrid"));
    for(int32 Index=0;Index<5;++Index)Grid->SetColumnFill(Index,1);
    Grid->SetRowFill(0,1);Grid->SetRowFill(1,1);
    Inventory->AddChildToVerticalBox(Grid)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* BagCellClass=WidgetClass(TEXT("WBP_IC_InventoryBagSlot"),UICInventorySlotWidget::StaticClass());
    for(int32 Index=0;Index<BagPageSize;++Index)
    {
        auto* CellOverlay=T->ConstructWidget<UOverlay>();
        auto* Card=T->ConstructWidget<UICInventorySlotWidget>(BagCellClass,Indexed(TEXT("VisibleSlot"),Index));
        auto* Base=CellOverlay->AddChildToOverlay(Card);Base->SetHorizontalAlignment(HAlign_Fill);Base->SetVerticalAlignment(VAlign_Fill);
        auto* Gray=BagPanel(T,Indexed(TEXT("Cooldown"),Index),BagLabel(T,Indexed(TEXT("CooldownText"),Index),FText::GetEmpty(),19),FMargin(0));
        Gray->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.29f,.27f,.32f,.62f),9.f));Gray->SetHorizontalAlignment(HAlign_Center);Gray->SetVerticalAlignment(VAlign_Center);
        CastChecked<UTextBlock>(Gray->GetContent())->SetColorAndOpacity(FLinearColor::White);
        Gray->SetVisibility(ESlateVisibility::Collapsed);
        auto* Shade=CellOverlay->AddChildToOverlay(Gray);Shade->SetHorizontalAlignment(HAlign_Fill);Shade->SetVerticalAlignment(VAlign_Fill);
        auto* Badge=BagPanel(T,Indexed(TEXT("QuickBadge"),Index),BagLabel(T,NAME_None,ICText::Get(TEXT("BagQuickActive")),11),FMargin(5,1));
        Badge->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.66f,.82f,.54f),7.f));Badge->SetVisibility(ESlateVisibility::Collapsed);
        auto* Mark=CellOverlay->AddChildToOverlay(Badge);Mark->SetHorizontalAlignment(HAlign_Left);Mark->SetVerticalAlignment(VAlign_Top);Mark->SetPadding(FMargin(4,4,0,0));
        Grid->AddChildToGrid(CellOverlay,Index/5,Index%5)->SetPadding(FMargin(3));
    }
    auto* Pages=T->ConstructWidget<UHorizontalBox>();
    auto* PageSlot=Inventory->AddChildToVerticalBox(Pages);PageSlot->SetHorizontalAlignment(HAlign_Center);PageSlot->SetPadding(FMargin(0,6,0,0));
    Pages->AddChildToHorizontalBox(Size(T, ICGameplayLayout::CreateGiftPageArrow(T, TEXT("BTN_PreviousPage"), false), 54, 52));
    auto* PageNumber=Pages->AddChildToHorizontalBox(BagLabel(T,TEXT("TXT_Page"),FText::GetEmpty(),14));
    PageNumber->SetVerticalAlignment(VAlign_Center);PageNumber->SetPadding(FMargin(13,0));
    Pages->AddChildToHorizontalBox(Size(T, ICGameplayLayout::CreateGiftPageArrow(T, TEXT("BTN_NextPage"), true), 54, 52));

    auto* QuickModal=T->ConstructWidget<UOverlay>(UOverlay::StaticClass(),TEXT("QuickPicker"));AddLayer(QuickModal);
    QuickModal->SetVisibility(ESlateVisibility::Collapsed);
    auto* Backdrop=T->ConstructWidget<UBorder>();Backdrop->SetBrushColor(FLinearColor(.045f,.045f,.10f,.52f));
    auto* Dim=QuickModal->AddChildToOverlay(Backdrop);Dim->SetHorizontalAlignment(HAlign_Fill);Dim->SetVerticalAlignment(VAlign_Fill);
    auto* Picker=T->ConstructWidget<UVerticalBox>();
    auto* PickerSlot=QuickModal->AddChildToOverlay(Size(T,BagPanel(T,NAME_None,Picker,FMargin(19)),422));
    PickerSlot->SetHorizontalAlignment(HAlign_Center);PickerSlot->SetVerticalAlignment(VAlign_Center);
    InventoryRow(Picker,BagLabel(T,TEXT("TXT_QuickChoice"),ICText::Get(TEXT("BagQuickSet")),19),10);
    auto* Choices=T->ConstructWidget<UHorizontalBox>();InventoryRow(Picker,Choices,11);
    for(int32 Index=0;Index<4;++Index)
        Choices->AddChildToHorizontalBox(Cell(Indexed(TEXT("QuickChoice"),Index)))->SetPadding(FMargin(0,0,6,0));
    auto* Buttons=T->ConstructWidget<UHorizontalBox>();InventoryRow(Picker,Buttons,0);
    for(const auto& Button:{TPair<FName,const TCHAR*>(TEXT("BTN_AcceptQuick"),TEXT("BagConfirm")),TPair<FName,const TCHAR*>(TEXT("BTN_CancelQuick"),TEXT("BagCancel"))})
    {
        auto* ButtonSlot=Buttons->AddChildToHorizontalBox(BagButton(T,Button.Key,ICText::Get(Button.Value)));
        ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));ButtonSlot->SetPadding(FMargin(4,0));
    }
    auto* Confirm=T->ConstructWidget<UICItemConfirmWidget>(WidgetClass(TEXT("WBP_IC_ItemConfirm"),UICItemConfirmWidget::StaticClass()),TEXT("ItemConfirm"));
    Confirm->SetVisibility(ESlateVisibility::Collapsed);AddLayer(Confirm);
    auto* Targets=T->ConstructWidget<UICCodexTargetsWidget>(WidgetClass(TEXT("WBP_IC_CodexTargets"),UICCodexTargetsWidget::StaticClass()),TEXT("UseTargets"));
    Targets->SetVisibility(ESlateVisibility::Collapsed);AddLayer(Targets);
    return true;
}

UICInventoryComponent* UICInventoryMenuWidget::Inventory() const
{auto* P=GetOwningPlayer()?Cast<AICPlayerCharacter>(GetOwningPlayer()->GetPawn()):nullptr;return P?P->Inventory:nullptr;}
FText UICInventoryMenuWidget::ItemName(FName ID) const
{
    if(ID.IsNone())return FText::GetEmpty();auto* Inv=Inventory();const auto* D=Inv?Inv->Find(ID):nullptr;
    return D&&!D->DisplayName.IsEmpty()?D->DisplayName:FText::FromName(ID);
}

FText UICInventoryMenuWidget::ItemName(const FPlayerItemInstance& Item) const
{
    auto* Inv = Inventory();
    const auto* Definition = Inv ? Inv->Find(Item.ItemID) : nullptr;
    const FText Name = ItemName(Item.ItemID);
    if (!Definition || Definition->Kind != EPlayerItemKind::Material) return Name;
    constexpr const TCHAR* Grades[] = {TEXT("C"),TEXT("B"),TEXT("A"),TEXT("S"),TEXT("R")};
    const int32 Grade=Definition->CropID.IsNone()?Item.Grade:static_cast<int32>(Definition->DefaultGrade);
    return FText::Format(NSLOCTEXT("ICInventory","RanchGrade","{0} · {1}"),Name,
        FText::FromString(Grades[FMath::Clamp(Grade,0,int32(UE_ARRAY_COUNT(Grades)-1))]));
}
void UICInventoryMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    const auto Bind=[this](const TCHAR* Name,FName Function)
    {
        FScriptDelegate Click;Click.BindUFunction(this,Function);
        CastChecked<UButton>(GetWidgetFromName(Name))->OnClicked.AddUnique(Click);
    };
    Bind(TEXT("TAB_All"),GET_FUNCTION_NAME_CHECKED(ThisClass,AllTab));
    Bind(TEXT("TAB_Use"),GET_FUNCTION_NAME_CHECKED(ThisClass,UseTab));
    Bind(TEXT("TAB_Weapons"),GET_FUNCTION_NAME_CHECKED(ThisClass,WeaponsTab));
    Bind(TEXT("BTN_PreviousPage"),GET_FUNCTION_NAME_CHECKED(ThisClass,PreviousPage));
    Bind(TEXT("BTN_NextPage"),GET_FUNCTION_NAME_CHECKED(ThisClass,NextPage));
    Bind(TEXT("BTN_SortItems"),GET_FUNCTION_NAME_CHECKED(ThisClass,SortItems));
    Bind(TEXT("BTN_AcceptQuick"),GET_FUNCTION_NAME_CHECKED(ThisClass,AcceptQuick));
    Bind(TEXT("BTN_CancelQuick"),GET_FUNCTION_NAME_CHECKED(ThisClass,CancelAction));
    for(int32 Index=0;Index<BagPageSize;++Index)
    {
        auto* Cell=CastChecked<UICInventorySlotWidget>(GetWidgetFromName(Indexed(TEXT("VisibleSlot"),Index)));
        Cell->OnPicked.AddUniqueDynamic(this,&ThisClass::ItemPicked);
    }
    for(int32 Index=0;Index<4;++Index)
    {
        CastChecked<UICPartyPortraitWidget>(GetWidgetFromName(Indexed(TEXT("Member"),Index)))->OnPicked.AddUniqueDynamic(this,&ThisClass::PortraitPicked);
        CastChecked<UICInventorySlotWidget>(GetWidgetFromName(Indexed(TEXT("Equipment"),Index)))->OnPicked.AddUniqueDynamic(this,&ThisClass::EquipmentPicked);
        auto* Quick=CastChecked<UICInventorySlotWidget>(GetWidgetFromName(Indexed(TEXT("QuickSlot"),Index)));
        Quick->UseBagStyle(51,44,false);Quick->OnPicked.AddUniqueDynamic(this,&ThisClass::QuickPicked);
        auto* Choice=CastChecked<UICInventorySlotWidget>(GetWidgetFromName(Indexed(TEXT("QuickChoice"),Index)));
        Choice->UseBagStyle(87,78,true);Choice->OnPicked.AddUniqueDynamic(this,&ThisClass::QuickPicked);
        const TCHAR* Icons[]={TEXT("SWORD"),TEXT("BOW"),TEXT("STAFF"),TEXT("WAND")};
        const FString Art=FString::Printf(TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Icons/T_IC_WC_EQP_WPN_%s_001.T_IC_WC_EQP_WPN_%s_001"),Icons[Index],Icons[Index]);
        CastChecked<UImage>(GetWidgetFromName(Indexed(TEXT("WeaponFamilyIcon"),Index)))->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,*Art));
    }
    auto* Details=CastChecked<UICInventoryItemPopupWidget>(GetWidgetFromName(TEXT("ItemPopup")));
    Details->OnEquip.AddUniqueDynamic(this,&ThisClass::EquipAction);Details->OnQuick.AddUniqueDynamic(this,&ThisClass::QuickAction);
    Details->OnTrash.AddUniqueDynamic(this,&ThisClass::TrashAction);Details->OnBack.AddUniqueDynamic(this,&ThisClass::CloseItem);
    Details->OnUse.AddUniqueDynamic(this,&ThisClass::UseAction);
    auto* Confirm=CastChecked<UICItemConfirmWidget>(GetWidgetFromName(TEXT("ItemConfirm")));
    Confirm->UseBagStyle();Confirm->OnResolved.AddUniqueDynamic(this,&ThisClass::ResolveConfirmation);
    auto* Targets=CastChecked<UICCodexTargetsWidget>(GetWidgetFromName(TEXT("UseTargets")));
    Targets->OnPicked.AddUniqueDynamic(this,&ThisClass::UseTargetPicked);Targets->OnBack.AddUniqueDynamic(this,&ThisClass::CancelUseTarget);
    RefreshInventory();
}
void UICInventoryMenuWidget::NativeConstruct()
{
    Super::NativeConstruct();
    BoundState=GetGameInstance()?GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>():nullptr;
    if(BoundState)
    {
        BoundState->OnCharacterChanged.AddUniqueDynamic(this,&ThisClass::CharacterChanged);
        BoundState->OnInventoryChanged.AddUniqueDynamic(this,&ThisClass::RefreshInventory);
        BoundState->OnWorldRestored.AddUniqueDynamic(this,&ThisClass::RefreshInventory);
        BoundState->OnPlayerGoldChanged.AddUniqueDynamic(this,&ThisClass::RefreshInventory);
    }
    RefreshInventory();
}
void UICInventoryMenuWidget::NativeDestruct()
{
    if(BoundState)
    {
        BoundState->OnCharacterChanged.RemoveDynamic(this,&ThisClass::CharacterChanged);
        BoundState->OnInventoryChanged.RemoveDynamic(this,&ThisClass::RefreshInventory);
        BoundState->OnWorldRestored.RemoveDynamic(this,&ThisClass::RefreshInventory);
        BoundState->OnPlayerGoldChanged.RemoveDynamic(this,&ThisClass::RefreshInventory);BoundState=nullptr;
    }
    Super::NativeDestruct();
}
void UICInventoryMenuWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);
    const double Now=FPlatformTime::Seconds();
    if(BagView==EICBagView::Use&&Now>=NextCooldownRefresh)
    {NextCooldownRefresh=Now+.15;RefreshCooldowns();}
}
void UICInventoryMenuWidget::Activate(){if(!IsBusy()){NavigationArea=3;RefreshInventory();}}
void UICInventoryMenuWidget::CharacterChanged(FName){RefreshInventory();}
void UICInventoryMenuWidget::RefreshInventory()
{
    if(bRefreshing)return;
    TGuardValue<bool> Guard(bRefreshing,true);
    auto* Game=GetGameInstance();
    auto* State=Game?Game->GetSubsystem<UICWorldStateSubsystem>():nullptr;
    auto* D=Game?Game->GetSubsystem<UICDefinitionSubsystem>():nullptr;
    const auto Data=State?State->ExportState():FICWorldState();
    Caption(this,TEXT("TXT_Gold"),ICText::FormatText(TEXT("BagGold"),FText::AsNumber(Data.Gold)));
    Members.Reset();
    if(Data.Characters.Contains(UICWorldStateSubsystem::PlayerId()))Members.Add(UICWorldStateSubsystem::PlayerId());
    for(int32 PartySlot=0;PartySlot<3;++PartySlot)
        for(const auto& Pair:Data.Characters)
            if(Pair.Value.Kind==EICCharacterKind::Recruitable&&Pair.Value.Mode==EICCharacterMode::Companion&&Pair.Value.PartySlot==PartySlot)
            {Members.Add(Pair.Key);break;}
    const int32 Previous=Members.IndexOfByKey(SelectedCharacter);
    SelectedMember=Previous!=INDEX_NONE?Previous:FMath::Clamp(SelectedMember,0,FMath::Max(0,Members.Num()-1));
    SelectedCharacter=Members.IsValidIndex(SelectedMember)?Members[SelectedMember]:NAME_None;
    if(BagView==EICBagView::Weapons)
    {
        for(int32 Index=0;Index<4;++Index)
        {
            UTexture2D* Portrait=nullptr;
            FICDefinitionResult Lookup;
            if(D&&Members.IsValidIndex(Index))
            {
                if(Members[Index]==UICWorldStateSubsystem::PlayerId())
                {
                    const auto* Preset=D->Find<FICPlayerPresetRow>(Data.Preset==1?TEXT("PRESET_PLAYER_F"):TEXT("PRESET_PLAYER_M"),Lookup);
                    if(Preset)Portrait=Preset->Portrait.LoadSynchronous();
                }
                else if(const auto* NPC=D->Find<FICNPCRow>(Members[Index],Lookup))Portrait=NPC->Portrait.LoadSynchronous();
            }
            auto* Card=CastChecked<UICPartyPortraitWidget>(GetWidgetFromName(Indexed(TEXT("Member"),Index)));
            Card->Present(Index,Members.IsValidIndex(Index)?Members[Index]:NAME_None,Portrait,Index==SelectedMember);
            if(auto* Name=Cast<UTextBlock>(Card->GetWidgetFromName(TEXT("MemberCaption"))))
            {Name->SetVisibility(ESlateVisibility::Collapsed);}
            Card->GetParent()->SetVisibility(Members.IsValidIndex(Index)?ESlateVisibility::Visible:ESlateVisibility::Hidden);
        }
    }
    if(bPickingQuickSlot&&!PendingStillValid())CancelPending();
    if(bConfirming&&(SelectedCharacter!=PendingMember||EquippedItem(PendingWeapon).InstanceID!=PendingWeaponInstance))CancelPending();
    RefreshEquipment();RefreshItems();RefreshPresentation();
}

FPlayerItemInstance UICInventoryMenuWidget::EquippedItem(int32 Index) const
{
    auto* Inv=Inventory();
    if(!Inv||Index<0||Index>=4||SelectedCharacter.IsNone())return {};
    if(SelectedCharacter==UICWorldStateSubsystem::PlayerId())
    {
        const auto Loadout=Inv->GetWeaponLoadout();
        return Loadout.IsValidIndex(Index)?Loadout[Index]:FPlayerItemInstance();
    }
    const auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    const auto Gear=State->GetSnapshot(SelectedCharacter).Equipment;
    return Index==0&&!Gear.IsEmpty()?Gear[0]:FPlayerItemInstance();
}

void UICInventoryMenuWidget::RefreshEquipment()
{
    GetWidgetFromName(TEXT("WeaponPanel"))->GetParent()->SetVisibility(BagView==EICBagView::Weapons?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("WeaponRoster"))->SetVisibility(BagView==EICBagView::Weapons?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    if(BagView!=EICBagView::Weapons)return;
    auto* Inv=Inventory();
    const bool bPlayer=SelectedCharacter==UICWorldStateSubsystem::PlayerId();
    EquipmentCells.Reset();
    for(int32 Index=0;Index<4;++Index)
    {
        const bool bShow=bPlayer||Index==0;
        GetWidgetFromName(Indexed(TEXT("WeaponFrame"),Index))->SetVisibility(bShow?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
        GetWidgetFromName(Indexed(TEXT("WeaponFamilyIcon"),Index))->SetVisibility(bPlayer?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
        if(!bShow)continue;
        EquipmentCells.Add(Index);
        auto* Card=CastChecked<UICInventorySlotWidget>(GetWidgetFromName(Indexed(TEXT("Equipment"),Index)));
        Card->UseBagStyle(bPlayer?100:212,bPlayer?58:63,false);
        const auto Item=EquippedItem(Index);
        const auto* Definition=Inv?Inv->Find(Item.ItemID):nullptr;
        Card->Present(Index,Definition?ItemName(Item):ICText::Get(TEXT("BagEmpty")),Definition?Definition->Icon.LoadSynchronous():nullptr,0,NavigationArea==1&&EquipmentIndex==Index);
    }
    EquipmentIndex=FMath::Clamp(EquipmentIndex,0,FMath::Max(0,EquipmentCells.Num()-1));
    GetWidgetFromName(TEXT("CompanionWeaponScroll"))->SetVisibility(bPlayer?ESlateVisibility::Collapsed:ESlateVisibility::Visible);
    if(!bPlayer)
    {
        const auto Item=EquippedItem(0);
        Caption(this,TEXT("TXT_CompanionWeapon"),Item.IsEmpty()?ICText::Get(TEXT("BagEmpty")):
            FText::Format(FText::AsCultureInvariant(TEXT("{0}\n{1}")),ItemName(Item),EquipmentDescription(Item)));
    }
}

namespace
{
FPlayerItemInstance BagItemAt(const FICInventoryState& State,int32 Index)
{
    if(Index>=0)return State.Bag.Slots.IsValidIndex(Index)?State.Bag.Slots[Index]:FPlayerItemInstance();
    return State.QuestItems.IsValidIndex(-Index-1)?State.QuestItems[-Index-1]:FPlayerItemInstance();
}
}
int32 UICInventoryMenuWidget::PageCount() const
{
    return FMath::Max(1,FMath::DivideAndRoundUp(VisibleBagIndices.Num(),BagPageSize));
}
void UICInventoryMenuWidget::RefreshItems()
{
    auto* Inv=Inventory();
    const auto Data=Inv?Inv->GetSnapshot():FICInventoryState();
    VisibleBagIndices.Reset();
    int32 QuestIndex=0,Occupied=0;
    for(int32 Index=0;Index<Data.Bag.Slots.Num();++Index)
    {
        const auto& Item=Data.Bag.Slots[Index];
        if(!Item.IsEmpty())++Occupied;
        if(BagView==EICBagView::All)
        {
            VisibleBagIndices.Add(Item.IsEmpty()&&Data.QuestItems.IsValidIndex(QuestIndex)?-1-QuestIndex++:Index);
            continue;
        }
        const auto* D=Inv->Find(Item.ItemID);
        if(D&&!Item.IsEmpty()&&(BagView==EICBagView::Use?
            D->Kind==EPlayerItemKind::Consumable:(D->Kind==EPlayerItemKind::Equipment&&D->EquipSlot==EPlayerEquipSlot::Weapon)))VisibleBagIndices.Add(Index);
    }
    if(BagView==EICBagView::All)for(;QuestIndex<Data.QuestItems.Num();++QuestIndex)VisibleBagIndices.Add(-QuestIndex-1);
    Caption(this,TEXT("TXT_Capacity"),ICText::FormatText(TEXT("BagFraction"),Occupied,Data.Bag.Slots.Num()));
    if(bDetailOpen)
    {
        const int32 Found=VisibleBagIndices.IndexOfByPredicate([&](int32 Index)
        {const auto Item=BagItemAt(Data,Index);return !Item.IsEmpty()&&Item.InstanceID==DetailInstance;});
        if(Found!=INDEX_NONE){SelectedItem=Found;PageIndex=Found/BagPageSize;}
        else {bDetailOpen=false;bPickingUseTarget=false;DetailInstance.Invalidate();if(NavigationArea==4)NavigationArea=3;}
    }
    PageIndex=FMath::Clamp(PageIndex,0,PageCount()-1);
    const int32 First=PageIndex*BagPageSize;
    if(!bDetailOpen)SelectedItem=FMath::Clamp(SelectedItem,First,FMath::Max(First,FMath::Min(VisibleBagIndices.Num()-1,First+BagPageSize-1)));
    for(int32 Index=0;Index<BagPageSize;++Index)
    {
        const int32 CellIndex=First+Index;
        auto* Cell=CastChecked<UICInventorySlotWidget>(GetWidgetFromName(Indexed(TEXT("VisibleSlot"),Index)));
        const auto Item=VisibleBagIndices.IsValidIndex(CellIndex)?BagItemAt(Data,VisibleBagIndices[CellIndex]):FPlayerItemInstance();
        const auto* D=Inv?Inv->Find(Item.ItemID):nullptr;
        const auto Label=Item.bLocked?FText::Format(NSLOCTEXT("ICInventory","LockedName","[잠금] {0}"),ItemName(Item)):ItemName(Item);
        Cell->Present(CellIndex,Label,D?D->Icon.LoadSynchronous():nullptr,Item.Count,CellIndex==SelectedItem&&!Item.IsEmpty(),SeedDefinitionGrade(Inv,Item,D));
        Cell->SetVisibility(Item.IsEmpty()?ESlateVisibility::HitTestInvisible:ESlateVisibility::Visible);
        const bool bBound=!Item.IsEmpty()&&Data.QuickSlots.Contains(Item.ItemID);
        GetWidgetFromName(Indexed(TEXT("QuickBadge"),Index))->SetVisibility(bBound?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    }
    Caption(this,TEXT("TXT_Page"),ICText::FormatText(TEXT("BagFraction"),PageIndex+1,PageCount()));
    auto* Previous = GetWidgetFromName(TEXT("BTN_PreviousPage"));
    auto* Next = GetWidgetFromName(TEXT("BTN_NextPage"));
    const bool bHasPrevious = PageIndex > 0;
    const bool bHasNext = PageIndex + 1 < PageCount();
    Previous->SetIsEnabled(bHasPrevious);
    Next->SetIsEnabled(bHasNext);
}
FPlayerItemInstance UICInventoryMenuWidget::CurrentItem() const
{
    auto* Inv=Inventory();
    return Inv&&VisibleBagIndices.IsValidIndex(SelectedItem)?BagItemAt(Inv->GetSnapshot(),VisibleBagIndices[SelectedItem]):FPlayerItemInstance();
}
bool UICInventoryMenuWidget::HasUsableEffect(const FICItemRow* Definition) const
{
    return Definition&&Definition->Kind==EPlayerItemKind::Consumable&&(Definition->UseEffect!=EICItemEffect::None||
        !Definition->StatusEffectIDs.IsEmpty()||Definition->SocketStat!=EICStat::None);
}
bool UICInventoryMenuWidget::CanQuickSlot() const
{
    const auto Item=CurrentItem();auto* Inv=Inventory();const auto* Definition=Inv?Inv->Find(Item.ItemID):nullptr;
    return BagView==EICBagView::Use&&!Item.IsEmpty()&&!Item.bLocked&&VisibleBagIndices.IsValidIndex(SelectedItem)&&
        VisibleBagIndices[SelectedItem]>=0&&Definition&&Definition->Kind==EPlayerItemKind::Consumable;
}
bool UICInventoryMenuWidget::CanTrash() const
{
    const auto Item=CurrentItem();auto* Inv=Inventory();const auto* D=Inv?Inv->Find(Item.ItemID):nullptr;
    return BagView==EICBagView::All&&!Item.IsEmpty()&&!Item.bLocked&&D&&D->bCanDiscard&&D->Kind!=EPlayerItemKind::Quest&&
        VisibleBagIndices.IsValidIndex(SelectedItem)&&VisibleBagIndices[SelectedItem]>=0;
}
void UICInventoryMenuWidget::RefreshPresentation()
{
    auto* Inv=Inventory();const auto Data=Inv?Inv->GetSnapshot():FICInventoryState();
    GetWidgetFromName(TEXT("InventoryBody"))->SetIsEnabled(!IsBusy());
    GetWidgetFromName(TEXT("QuickPicker"))->SetVisibility(bPickingQuickSlot?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("QuickPanel"))->SetVisibility(BagView==EICBagView::Weapons?ESlateVisibility::Collapsed:ESlateVisibility::Visible);
    GetWidgetFromName(TEXT("UseTargets"))->SetVisibility(bPickingUseTarget?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    const TCHAR* Tabs[]={TEXT("TAB_All"),TEXT("TAB_Use"),TEXT("TAB_Weapons")};
    for(int32 Index=0;Index<3;++Index)
        CastChecked<UButton>(GetWidgetFromName(Tabs[Index]))->SetBackgroundColor(Index==static_cast<int32>(BagView)?BagLilac:BagPaper);
    const bool bChosen=bPickingQuickSlot&&Data.QuickSlots.IsValidIndex(QuickIndex);
    GetWidgetFromName(TEXT("BTN_AcceptQuick"))->SetIsEnabled(bChosen);
    Caption(this,TEXT("TXT_QuickChoice"),bChosen&&!PendingPreviousQuick.IsNone()?
        ICText::FormatText(TEXT("BagQuickReplace"),ItemName(PendingPreviousQuick)):ICText::Get(TEXT("BagQuickSet")));
    for(int32 Index=0;Index<4;++Index)
    {
        const FName ID=Data.QuickSlots.IsValidIndex(Index)?Data.QuickSlots[Index]:NAME_None;
        const int32 Count=Inv?Inv->CountItem(ID):0;const auto* Definition=Inv?Inv->Find(ID):nullptr;
        auto* Icon=Definition&&Count>0?Definition->Icon.LoadSynchronous():nullptr;
        const auto Label=ICText::FormatText(TEXT("BagQuickNumber"),Index+1);
        auto* Quick=CastChecked<UICInventorySlotWidget>(GetWidgetFromName(Indexed(TEXT("QuickSlot"),Index)));
        Quick->Present(Index,Definition?ItemName(ID):Label,Icon,0,NavigationArea==5&&QuickIndex==Index&&!bPickingQuickSlot);
        Caption(Quick,TEXT("TXT_Count"),FText::AsNumber(Index+1));
        auto* Choice=CastChecked<UICInventorySlotWidget>(GetWidgetFromName(Indexed(TEXT("QuickChoice"),Index)));
        Choice->Present(Index,Definition?ItemName(ID):Label,Icon,0,bPickingQuickSlot&&QuickIndex==Index);
        Caption(Choice,TEXT("TXT_Count"),FText::AsNumber(Index+1));
    }
    RefreshDetail();RefreshCooldowns();
}
bool UICInventoryMenuWidget::SelectMember(int32 Index)
{
    if(IsBusy()||!Members.IsValidIndex(Index))return false;
    SelectedMember=Index;SelectedCharacter=Members[Index];EquipmentIndex=0;RefreshInventory();return true;
}
void UICInventoryMenuWidget::SelectItemTab(EPlayerItemTab)
{
    SelectBagView(EICBagView::All);
}
void UICInventoryMenuWidget::SelectBagView(EICBagView View)
{
    if(IsBusy())return;
    BagView=View;PageIndex=0;SelectedItem=0;NavigationArea=2;bDetailOpen=false;DetailInstance.Invalidate();
    Caption(this,TEXT("TXT_InventoryNotice"),FText::GetEmpty());
    RefreshInventory();NotifyNavigation();
}
bool UICInventoryMenuWidget::SelectItem(int32 Index)
{
    if(IsBusy()||!VisibleBagIndices.IsValidIndex(Index))return false;
    SelectedItem=Index;PageIndex=Index/BagPageSize;bDetailOpen=false;DetailInstance.Invalidate();
    RefreshItems();
    return true;
}
bool UICInventoryMenuWidget::OpenItem(int32 Index)
{
    if(!SelectItem(Index)||CurrentItem().IsEmpty())return false;
    bDetailOpen=true;DetailInstance=CurrentItem().InstanceID;NavigationArea=4;
    auto* Detail=CastChecked<UICInventoryItemPopupWidget>(GetWidgetFromName(TEXT("ItemPopup")));
    Detail->ActionIndex=0;
    Detail->SetMessage(FText::GetEmpty());
    CastChecked<UScrollBox>(Detail->GetWidgetFromName(TEXT("DescriptionScroll")))->SetScrollOffset(0);
    Caption(this,TEXT("TXT_InventoryNotice"),FText::GetEmpty());
    RefreshPresentation();NotifyNavigation();return true;
}
void UICInventoryMenuWidget::CloseItem()
{
    if(IsBusy())return;
    bDetailOpen=false;DetailInstance.Invalidate();NavigationArea=3;RefreshPresentation();NotifyNavigation();
}
FText UICInventoryMenuWidget::EquipmentDescription(const FPlayerItemInstance& Item) const
{
    auto* Inv=Inventory();TArray<FICStatModifier> Stats;TArray<FText> Lines;
    if(!Inv||!Inv->GetItemEquipmentModifiers(Item,Stats))return FText::GetEmpty();
    const auto StatName=[](EICStat Stat)
    {
        switch(Stat)
        {
            case EICStat::STR:return ICText::Get(TEXT("PartyStatSTR"));
            case EICStat::DEX:return ICText::Get(TEXT("PartyStatDEX"));
            case EICStat::INT:return ICText::Get(TEXT("PartyStatINT"));
            case EICStat::CON:return ICText::Get(TEXT("PartyStatCON"));
            case EICStat::LUK:return ICText::Get(TEXT("PartyStatLUK"));
            case EICStat::PhysicalAttack:return ICText::Get(TEXT("PartyPhysicalAttack"));
            case EICStat::MagicAttack:return ICText::Get(TEXT("PartyMagicAttack"));
            case EICStat::Defense:return ICText::Get(TEXT("PartyDefense"));
            case EICStat::MoveSpeed:return ICText::Get(TEXT("PartyMoveSpeed"));
            case EICStat::AttackSpeed:return ICText::Get(TEXT("SystemAttackSpeed"));
            case EICStat::CriticalChance:return ICText::Get(TEXT("SystemCriticalChance"));
            case EICStat::CriticalMultiplier:return ICText::Get(TEXT("SystemCriticalDamage"));
            case EICStat::AutoDodgeChance:return ICText::Get(TEXT("SystemAutoDodge"));
            case EICStat::MaxHP:return ICText::Get(TEXT("BagMaxHP"));
            case EICStat::MaxMP:return ICText::Get(TEXT("BagMaxMP"));
            case EICStat::MaxSP:return ICText::Get(TEXT("BagMaxSP"));
            default:return FText::FromName(StaticEnum<EICStat>()->GetNameByValue(static_cast<int64>(Stat)));
        }
    };
    TArray<FICStatModifier> Combined;
    for(const auto& Stat:Stats)
    {
        auto* Existing=Combined.FindByPredicate([&](const auto& Other){return Other.Stat==Stat.Stat;});
        if(!Existing)Combined.Add(Stat);
        else {Existing->Flat+=Stat.Flat;Existing->Percent+=Stat.Percent;}
    }
    for(const auto& Stat:Combined)
    {
        const auto Name=StatName(Stat.Stat);
        if(!FMath::IsNearlyZero(Stat.Flat))Lines.Add(FText::Format(FText::AsCultureInvariant(TEXT("{0} {1}{2}")),Name,
            FText::AsCultureInvariant(Stat.Flat>0?TEXT("+"):TEXT("")),FText::AsNumber(Stat.Flat)));
        if(!FMath::IsNearlyZero(Stat.Percent))Lines.Add(FText::Format(FText::AsCultureInvariant(TEXT("{0} {1}{2}")),Name,
            FText::AsCultureInvariant(Stat.Percent>0?TEXT("+"):TEXT("")),FText::AsPercent(Stat.Percent)));
    }
    return FText::Join(FText::AsCultureInvariant(TEXT("\n")),Lines);
}
void UICInventoryMenuWidget::RefreshDetail()
{
    auto* Popup=CastChecked<UICInventoryItemPopupWidget>(GetWidgetFromName(TEXT("ItemPopup")));
    auto* Inv=Inventory();const auto Item=CurrentItem();const auto* D=bDetailOpen&&Inv?Inv->Find(Item.ItemID):nullptr;
    if(!D)
    {
        Caption(Popup,TEXT("TXT_DetailQuantity"),FText::GetEmpty());
        Popup->PresentForBag(FText::GetEmpty(),ICText::Get(TEXT("BagPickItem")),BagView,false,false,false,false);
        return;
    }
    auto* Strings=LoadObject<UStringTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Definitions.ST_IC_Definitions"));
    const auto Description=UICTextLibrary::ResolveText(Strings,D->DescriptionKey);
    TArray<FText> Lines;
    if(Description.bSuccess&&!Description.Text.IsEmpty()&&!Description.Text.EqualTo(ItemName(Item.ItemID)))Lines.Add(Description.Text);
    if(D->Kind==EPlayerItemKind::Equipment)
    {
        const auto Stats=EquipmentDescription(Item);if(!Stats.IsEmpty())Lines.Add(Stats);
        FText Reason;
        if(BagView==EICBagView::Weapons&&!Inv->MeetsEquipmentRequirements(SelectedCharacter,Item.ItemID,Reason)&&!Reason.IsEmpty())Lines.Add(Reason);
    }
    if(D->Kind==EPlayerItemKind::Consumable)
    {
        const float Amounts[]={D->RestoreHP,D->RestoreMP,D->RestoreSP};
        const TCHAR* Resource[]={TEXT("HP"),TEXT("MP"),TEXT("SP")};
        for(int32 Index=0;Index<3;++Index)if(Amounts[Index]>0&&(!Description.bSuccess||!Description.Text.ToString().Contains(Resource[Index])))
            Lines.Add(FText::Format(FText::AsCultureInvariant(TEXT("{0} +{1}")),FText::AsCultureInvariant(Resource[Index]),FText::AsNumber(Amounts[Index])));
    }
    const bool bCanAct=BagView==EICBagView::All?CanTrash():!Item.bLocked&&
        (BagView==EICBagView::Weapons?!SelectedCharacter.IsNone():HasUsableEffect(D));
    Caption(Popup,TEXT("TXT_DetailQuantity"),FText::AsNumber(Item.Count));
    Popup->PresentForBag(ItemName(Item),FText::Join(FText::AsCultureInvariant(TEXT("\n")),Lines),
        BagView,bCanAct,Inv->GetSnapshot().QuickSlots.Contains(Item.ItemID),CanQuickSlot(),true,SeedDefinitionGrade(Inv,Item,D));
}
void UICInventoryMenuWidget::RefreshCooldowns()
{
    auto* Player=Cast<AICPlayerController>(GetOwningPlayer());auto* Inv=Inventory();
    if(!Inv||!Player||!GetWidgetFromName(Indexed(TEXT("Cooldown"),0)))return;
    const auto Data=Inv->GetSnapshot();
    for(int32 Index=0;Index<BagPageSize;++Index)
    {
        const int32 CellIndex=PageIndex*BagPageSize+Index;
        const auto Item=VisibleBagIndices.IsValidIndex(CellIndex)?BagItemAt(Data,VisibleBagIndices[CellIndex]):FPlayerItemInstance();
        const double Remaining=BagView==EICBagView::Use&&!Item.IsEmpty()?Player->GetItemCooldown(Item.ItemID):0.;
        auto* Shade=GetWidgetFromName(Indexed(TEXT("Cooldown"),Index));
        Shade->SetVisibility(Remaining>KINDA_SMALL_NUMBER?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
        if(Remaining>KINDA_SMALL_NUMBER)
            CastChecked<UTextBlock>(GetWidgetFromName(Indexed(TEXT("CooldownText"),Index)))->SetText(ICText::FormatText(TEXT("BagSeconds"),FMath::CeilToInt(Remaining)));
    }
    if(BagView==EICBagView::Use)
    {
        const auto Item=CurrentItem();
        CastChecked<UICInventoryItemPopupWidget>(GetWidgetFromName(TEXT("ItemPopup")))->PresentCooldown(
            Item.IsEmpty()?0.:Player->GetItemCooldown(Item.ItemID),bDetailOpen&&!Item.bLocked&&HasUsableEffect(Inv->Find(Item.ItemID)));
    }
}

bool UICInventoryMenuWidget::BeginUseSelected()
{
    auto* Inv=Inventory();const auto Item=CurrentItem();const auto* Definition=Inv?Inv->Find(Item.ItemID):nullptr;
    if(IsBusy()||BagView!=EICBagView::Use||!bDetailOpen||Item.IsEmpty()||Item.bLocked||Item.InstanceID!=DetailInstance||!HasUsableEffect(Definition))return false;
    auto* Player = Cast<AICPlayerController>(GetOwningPlayer());
    if (!Player) return false;
    FText Message;
    bool bUsed;
    if (Definition->SocketStat != EICStat::None && Definition->SocketAmount > 0)
    {
        const int32 Before = Inv->CountItem(Item.ItemID);
        Player->BeginItem(Item.ItemID);
        bUsed = Inv->CountItem(Item.ItemID) < Before;
        Message = Player->NoticeDisplayText;
    }
    else
    {
        bUsed = Player->UseInventoryItem(Item.ItemID, NAME_None, Message);
        if (bUsed) Message = ICText::Get(TEXT("PartyItemApplied"));
    }
    RefreshInventory();
    Caption(this, TEXT("TXT_InventoryNotice"), Message);
    CastChecked<UICInventoryItemPopupWidget>(GetWidgetFromName(TEXT("ItemPopup")))->SetMessage(bUsed?FText::GetEmpty():Message);
    NotifyNavigation();
    return bUsed;
}

bool UICInventoryMenuWidget::ChooseUseTarget(int32 Index)
{
    auto* Targets=CastChecked<UICCodexTargetsWidget>(GetWidgetFromName(TEXT("UseTargets")));
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());const auto Item=CurrentItem();
    if(!bPickingUseTarget||!PC||!Targets->Members.IsValidIndex(Index)||Item.IsEmpty()||Item.bLocked||Item.InstanceID!=DetailInstance)return false;
    const FName Target=Targets->Members[Index];FText Reason;
    if(!PC->UseInventoryItem(Item.ItemID,Target,Reason)){Caption(Targets,TEXT("TargetsTitle"),Reason);return false;}
    const FText Message=FText::Format(NSLOCTEXT("ICInventory","UsedOnMember","{0}에게 {1} 사용 완료"),GetGameInstance()->GetSubsystem<UICCodexSubsystem>()->CharacterName(Target),ItemName(Item.ItemID));
    bPickingUseTarget=false;RefreshInventory();Caption(this,TEXT("TXT_InventoryNotice"),Message);
    CastChecked<UICInventoryItemPopupWidget>(GetWidgetFromName(TEXT("ItemPopup")))->SetMessage(Message);NotifyNavigation();return true;
}

void UICInventoryMenuWidget::CancelUseTarget(){bPickingUseTarget=false;RefreshPresentation();NotifyNavigation();}
void UICInventoryMenuWidget::UseAction(){BeginUseSelected();}
void UICInventoryMenuWidget::UseTargetPicked(int32 Index){ChooseUseTarget(Index);}
void UICInventoryMenuWidget::NotifyNavigation(){OnNavigationChanged.Broadcast();}
bool UICInventoryMenuWidget::PendingStillValid() const
{
    auto* Inv=Inventory();if(!Inv)return false;
    const auto Data=Inv->GetSnapshot();
    if(!Data.Bag.Slots.IsValidIndex(PendingBagIndex))return false;
    const auto& Item=Data.Bag.Slots[PendingBagIndex];
    return !Item.IsEmpty()&&!Item.bLocked&&Item.InstanceID==PendingItem.InstanceID&&Item.ItemID==PendingItem.ItemID&&Item.Count==PendingItem.Count;
}
bool UICInventoryMenuWidget::BeginQuickSlot()
{
    if(IsBusy()||!bDetailOpen||!CanQuickSlot())return false;
    PendingBagIndex=VisibleBagIndices[SelectedItem];PendingItem=CurrentItem();bPickingQuickSlot=true;
    QuickIndex=INDEX_NONE;PendingPreviousQuick=NAME_None;
    RefreshPresentation();NotifyNavigation();return true;
}
bool UICInventoryMenuWidget::ChooseQuickSlot(int32 Index)
{
    if(!bPickingQuickSlot||!PendingStillValid())return false;
    const auto Data=Inventory()->GetSnapshot();
    if(!Data.QuickSlots.IsValidIndex(Index))return false;
    QuickIndex=Index;PendingPreviousQuick=Data.QuickSlots[Index];
    RefreshPresentation();return true;
}
bool UICInventoryMenuWidget::BeginTrash()
{
    if(IsBusy()||!bDetailOpen||!CanTrash()||CurrentItem().InstanceID!=DetailInstance)return false;
    auto* Inv=Inventory();
    const bool bDone=Inv->TrashOneItem(VisibleBagIndices[SelectedItem]);
    if(!bDone)Caption(this,TEXT("TXT_InventoryNotice"),ICText::Get(TEXT("BagChanged")));
    RefreshInventory();NotifyNavigation();return bDone;
}
void UICInventoryMenuWidget::CancelPending()
{
    bPickingQuickSlot=false;bConfirming=false;PendingBagIndex=INDEX_NONE;PendingItem={};PendingPreviousQuick=NAME_None;
    PendingWeapon=INDEX_NONE;PendingMember=NAME_None;PendingWeaponInstance.Invalidate();
    GetWidgetFromName(TEXT("ItemConfirm"))->SetVisibility(ESlateVisibility::Collapsed);
}
void UICInventoryMenuWidget::ResolveConfirmation(bool bAccept)
{
    if(!bConfirming&&!bPickingQuickSlot)return;
    auto* Inv=Inventory();
    if(bPickingQuickSlot)
    {
        const auto Data=Inv?Inv->GetSnapshot():FICInventoryState();
        const bool bValid=PendingStillValid()&&Data.QuickSlots.IsValidIndex(QuickIndex)&&Data.QuickSlots[QuickIndex]==PendingPreviousQuick;
        const int32 SelectedQuick=QuickIndex,OldBagIndex=PendingBagIndex;
        CancelPending();
        if(bAccept)
        {
            const bool bDone=bValid&&Inv->BindQuickSlot(SelectedQuick,OldBagIndex);
            Caption(this,TEXT("TXT_InventoryNotice"),ICText::Get(bDone?TEXT("BagQuickSetDone"):TEXT("BagChanged")));
        }
    }
    else
    {
        const int32 Weapon=PendingWeapon;
        const FName Member=PendingMember;
        const auto Current=EquippedItem(Weapon);
        const bool bValid=Inv&&Member==SelectedCharacter&&!Current.IsEmpty()&&Current.InstanceID==PendingWeaponInstance;
        CancelPending();
        if(bAccept)
        {
            const bool bDone=bValid&&(Member==UICWorldStateSubsystem::PlayerId()?Inv->UnequipWeapon(static_cast<EICWeaponFamily>(Weapon+1)):
                Inv->UnequipForCharacter(Member,EPlayerEquipSlot::Weapon));
            Caption(this,TEXT("TXT_InventoryNotice"),bDone?FText::GetEmpty():ICText::Get(TEXT("BagCannotUnequip")));
        }
    }
    RefreshInventory();NotifyNavigation();
}
bool UICInventoryMenuWidget::EquipSelected()
{
    if(IsBusy()||BagView!=EICBagView::Weapons||!bDetailOpen||CurrentItem().InstanceID!=DetailInstance||
        !VisibleBagIndices.IsValidIndex(SelectedItem)||VisibleBagIndices[SelectedItem]<0)return false;
    auto* Inv=Inventory();
    const bool bDone=Inv&&Inv->EquipForCharacter(SelectedCharacter,VisibleBagIndices[SelectedItem]);
    Caption(this,TEXT("TXT_InventoryNotice"),bDone?FText::GetEmpty():ICText::Get(TEXT("BagCannotEquip")));
    RefreshInventory();NotifyNavigation();return bDone;
}
void UICInventoryMenuWidget::PortraitPicked(int32 Index)
{
    if(SelectMember(Index)){NavigationArea=0;RefreshInventory();NotifyNavigation();}
}
void UICInventoryMenuWidget::ItemPicked(int32 Index)
{
    if(OpenItem(Index)){NavigationArea=3;NotifyNavigation();}
}
void UICInventoryMenuWidget::EquipmentPicked(int32 Index)
{
    if(IsBusy()||BagView!=EICBagView::Weapons)return;
    const auto Item=EquippedItem(Index);
    if(Item.IsEmpty())return;
    EquipmentIndex=Index;NavigationArea=1;
    PendingWeapon=Index;PendingMember=SelectedCharacter;PendingWeaponInstance=Item.InstanceID;bConfirming=true;
    auto* Confirm=CastChecked<UICItemConfirmWidget>(GetWidgetFromName(TEXT("ItemConfirm")));
    Caption(Confirm,TEXT("BTN_Accept_Text"),ICText::Get(TEXT("BagUnequip")));
    Caption(Confirm,TEXT("BTN_Cancel_Text"),ICText::Get(TEXT("BagCancel")));
    Confirm->Present(ICText::FormatText(TEXT("BagUnequipAsk"),ItemName(Item)));
    RefreshPresentation();NotifyNavigation();
}
void UICInventoryMenuWidget::QuickPicked(int32 Index)
{
    if(bPickingQuickSlot){ChooseQuickSlot(Index);return;}
    auto* Inv=Inventory();if(IsBusy()||!Inv)return;
    const auto Data=Inv->GetSnapshot();
    if(!Data.QuickSlots.IsValidIndex(Index)||Data.QuickSlots[Index].IsNone())return;
    const FName ItemID=Data.QuickSlots[Index];
    if(BagView!=EICBagView::Use)SelectBagView(EICBagView::Use);
    const int32 Cell=VisibleBagIndices.IndexOfByPredicate([&](int32 BagIndex)
    {return Data.Bag.Slots.IsValidIndex(BagIndex)&&Data.Bag.Slots[BagIndex].ItemID==ItemID;});
    if(Cell!=INDEX_NONE)ItemPicked(Cell);
}
void UICInventoryMenuWidget::AllTab(){SelectBagView(EICBagView::All);}
void UICInventoryMenuWidget::UseTab(){SelectBagView(EICBagView::Use);}
void UICInventoryMenuWidget::WeaponsTab(){SelectBagView(EICBagView::Weapons);}
void UICInventoryMenuWidget::PreviousPage(){if(!IsBusy()&&PageIndex>0&&SelectItem((PageIndex-1)*BagPageSize)){NavigationArea=3;RefreshPresentation();}}
void UICInventoryMenuWidget::NextPage(){if(!IsBusy()&&PageIndex+1<PageCount()&&SelectItem((PageIndex+1)*BagPageSize)){NavigationArea=3;RefreshPresentation();}}
void UICInventoryMenuWidget::AcceptQuick(){if(bPickingQuickSlot&&QuickIndex!=INDEX_NONE)ResolveConfirmation(true);}
void UICInventoryMenuWidget::QuickAction()
{
    auto* Inv=Inventory();const auto Item=CurrentItem();
    if(IsBusy()||BagView!=EICBagView::Use||!bDetailOpen||Item.IsEmpty()||!Inv)return;
    if(Inv->GetSnapshot().QuickSlots.Contains(Item.ItemID))
    {
        if(Inv->ClearQuickSlotsForItem(Item.ItemID))Caption(this,TEXT("TXT_InventoryNotice"),ICText::Get(TEXT("BagQuickCleared")));
        RefreshInventory();NotifyNavigation();
        return;
    }
    BeginQuickSlot();
}
void UICInventoryMenuWidget::TrashAction(){BeginTrash();}
void UICInventoryMenuWidget::EquipAction(){EquipSelected();}
void UICInventoryMenuWidget::CancelAction(){ResolveConfirmation(false);}
FText UICInventoryMenuWidget::NavigationHint(bool bGamepad) const
{
    if(bPickingQuickSlot)return ICText::Get(bGamepad?TEXT("BagQuickPadHint"):TEXT("BagQuickKeyHint"));
    return ICText::Get(bGamepad?TEXT("BagPadHint"):TEXT("BagKeyHint"));
}
bool UICInventoryMenuWidget::HandleMenuKey(FKey Key,bool bRepeat)
{
    if(bConfirming)return CastChecked<UICItemConfirmWidget>(GetWidgetFromName(TEXT("ItemConfirm")))->HandleKey(Key,bRepeat);
    if(bPickingUseTarget)return CastChecked<UICCodexTargetsWidget>(GetWidgetFromName(TEXT("UseTargets")))->HandleKey(Key,bRepeat);
    const bool Up=Key==EKeys::W||Key==EKeys::Up||Key==EKeys::Gamepad_DPad_Up;
    const bool Down=Key==EKeys::S||Key==EKeys::Down||Key==EKeys::Gamepad_DPad_Down;
    const bool Left=Key==EKeys::A||Key==EKeys::Left||Key==EKeys::Gamepad_DPad_Left;
    const bool Right=Key==EKeys::D||Key==EKeys::Right||Key==EKeys::Gamepad_DPad_Right;
    const bool Accept=Key==EKeys::Enter||Key==EKeys::F||Key==EKeys::G||Key==EKeys::SpaceBar||UICGameUserSettings::IsGamepadAcceptKey(Key);
    const bool Back=Key==EKeys::Escape||Key==EKeys::Equals||UICGameUserSettings::IsGamepadBackKey(Key);
    if(bPickingQuickSlot)
    {
        const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
        for(int32 Index=0;Index<4;++Index)if(Key==Keys[Index]){if(!bRepeat)ChooseQuickSlot(Index);return true;}
        if(Left||Right)ChooseQuickSlot(QuickIndex==INDEX_NONE?0:FMath::Clamp(QuickIndex+(Right?1:-1),0,3));
        else if(Accept&&!bRepeat){if(QuickIndex==INDEX_NONE)ChooseQuickSlot(0);else AcceptQuick();}
        else if(Back&&!bRepeat)CancelAction();
        return true;
    }
    if(Key==EKeys::V||Key==UICGameUserSettings::GamepadFaceKey(0)){if(!bRepeat)SortItems();return true;}
    const bool PageUp=Key==EKeys::PageUp||Key==EKeys::Gamepad_LeftTrigger;
    const bool PageDown=Key==EKeys::PageDown||Key==EKeys::Gamepad_RightTrigger;
    if(PageUp||PageDown){if(!bRepeat){if(PageUp)PreviousPage();else NextPage();}return true;}
    if(NavigationArea==4&&bDetailOpen)
    {
        if(Back){CloseItem();return true;}
        return CastChecked<UICInventoryItemPopupWidget>(GetWidgetFromName(TEXT("ItemPopup")))->HandleKey(Key,bRepeat);
    }
    if(!Up&&!Down&&!Left&&!Right&&!Accept)return false;
    if(NavigationArea==2)
    {
        if(Up)return false;
        if(Left||Right)SelectBagView(static_cast<EICBagView>(FMath::Clamp(static_cast<int32>(BagView)+(Right?1:-1),0,2)));
        else if(Down||Accept)NavigationArea=3;
    }
    else if(NavigationArea==0&&BagView==EICBagView::Weapons)
    {
        if(Up&&SelectedMember==0){NavigationArea=2;}
        else if(Up||Down)SelectMember(FMath::Clamp(SelectedMember+(Down?1:-1),0,FMath::Max(0,Members.Num()-1)));
        else if(Right||Accept)NavigationArea=1;
        else if(Left)return false;
    }
    else if(NavigationArea==1&&BagView==EICBagView::Weapons)
    {
        if(Accept&&!bRepeat&&EquipmentCells.IsValidIndex(EquipmentIndex))EquipmentPicked(EquipmentCells[EquipmentIndex]);
        else if(Left&&EquipmentIndex==0)NavigationArea=0;
        else if(Right&&EquipmentIndex==EquipmentCells.Num()-1)NavigationArea=3;
        else if(Up&&EquipmentIndex<2)NavigationArea=2;
        else if(Up||Down||Left||Right)EquipmentIndex=FMath::Clamp(EquipmentIndex+(Up?-2:Down?2:Left?-1:1),0,FMath::Max(0,EquipmentCells.Num()-1));
    }
    else if(NavigationArea==5&&BagView!=EICBagView::Weapons)
    {
        if(Up)NavigationArea=3;
        else if(Left||Right)QuickIndex=FMath::Clamp(QuickIndex+(Right?1:-1),0,3);
        else if(Accept&&!bRepeat)QuickPicked(QuickIndex);
    }
    else
    {
        NavigationArea=3;
        const int32 Cell=SelectedItem%BagPageSize;
        if(Accept&&!bRepeat)OpenItem(SelectedItem);
        else if(Up&&Cell<5)NavigationArea=2;
        else if(Left&&Cell%5==0)
        {
            if(BagView==EICBagView::Weapons)NavigationArea=0;
            else {NavigationArea=5;QuickIndex=0;}
        }
        else if(Right&&Cell%5==4&&PageIndex+1<PageCount())NextPage();
        else if(Up||Down||Left||Right)
        {
            const int32 Next=SelectedItem+(Up?-5:Down?5:Left?-1:1);
            if(VisibleBagIndices.IsValidIndex(Next))SelectItem(Next);
        }
    }
    RefreshEquipment();RefreshPresentation();NotifyNavigation();return true;
}
