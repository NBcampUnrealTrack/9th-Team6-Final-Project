// 작업대에서 배운 레시피, 필요 재료와 제작 결과를 보여 줍니다.
// 사용자가 제작을 누르면 선택한 레시피 ID를 실제 제작 시스템에 전달합니다.

#include "UI/Life/ICCraftingStationWidget.h"
#include "Life/World/ICHouseStyleRow.h"
#include "UI/Life/ICEnhancementWidget.h"
#include "UI/Framework/ICText.h"
#include "Components/Border.h"
#include "UI/Framework/ICWidgetTemplates.h"
#include "UI/Framework/ICUITheme.h"
#include "UI/Gameplay/ICGameplayLayout.h"
#include "Life/Production/ICBuiltInTools.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Life/Crafting/ICCraftingStation.h"
#include "Life/Production/ICProductionSubsystem.h"
#include "Data/Rows/Life/ICRecipeRow.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Inventory/Use/ICItemUseService.h"
#include "Data/Rows/Combat/ICStatusEffectRow.h"
#include "Life/Production/ICLifeSkillBonuses.h"
#include "World/ICAtlasCatalog.h"
#include "UI/Life/ICEquipmentBonusText.h"
#include "Core/Controller/ICPlayerController.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "Data/Text/ICTextLibrary.h"
#include "Internationalization/StringTable.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ButtonSlot.h"
#include "Components/ComboBoxString.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/WidgetSwitcher.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "InputCoreTypes.h"
#include "Engine/Texture2D.h"
#include "HAL/PlatformTime.h"

namespace ICCraftingLayout
{
UTextBlock* Caption(UWidgetTree* T,FName Name,const FText& Text,int32 Size=22)
{
    auto* C=T->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);C->SetText(Text);C->SetFont(ICFrontendLayout::StoryFont(Size,Size>=23));
    C->SetColorAndOpacity(FLinearColor(.058f,.036f,.118f));C->SetAutoWrapText(true);return C;
}
void Add(UVerticalBox* Box,UWidget* Child,float Bottom=16)
{auto* S=Box->AddChildToVerticalBox(Child);S->SetPadding(FMargin(0,0,0,Bottom));}
UButton* ActionButton(UWidgetTree* T,FName Name,const FText& Text,FName LabelName=NAME_None,bool bPrimary=false)
{
    auto* B=T->ConstructWidget<UButton>(UButton::StaticClass(),Name);
    auto* C=Caption(T,LabelName,Text,bPrimary?24:19);C->SetAutoWrapText(false);
    C->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    auto* Slot=CastChecked<UButtonSlot>(B->SetContent(C));
    Slot->SetPadding(bPrimary?FMargin(18,9):FMargin(14,6));
    Slot->SetHorizontalAlignment(LabelName.IsNone()?HAlign_Center:HAlign_Fill);
    ICUITheme::PaintWashButton(*B,bPrimary);
    return B;
}
UBorder* PaperPanel(UWidgetTree* T,FName Name,FLinearColor Color)
{
    auto* Panel=T->ConstructWidget<UBorder>(UBorder::StaticClass(),Name);
    Panel->SetBrush(FSlateRoundedBoxBrush(Color,16.f,FLinearColor(.30f,.21f,.45f,.22f),1.f));
    Panel->SetPadding(FMargin(20,16));
    return Panel;
}
UBorder* TimeWash(UWidgetTree* T,FName Name,UWidget* Child)
{
    auto* Wash=T->ConstructWidget<UBorder>(UBorder::StaticClass(),Name);
    Wash->SetBrush(ICUITheme::WatercolorWash(true));
    Wash->SetBrushColor(FLinearColor(.92f,.84f,1.f,.88f));
    Wash->SetPadding(FMargin(18,10));
    Wash->SetContent(Child);
    return Wash;
}
FText WorkDuration(double Seconds)
{
    const int64 WholeSeconds=FMath::CeilToInt64(FMath::Max(0.,Seconds));
    return WholeSeconds>=60 ? ICText::FormatText(TEXT("CraftWorkMinutesSeconds"),WholeSeconds/60,WholeSeconds%60)
        : ICText::FormatText(TEXT("CraftWorkSeconds"),WholeSeconds);
}
void Text(UUserWidget* UI,FName Name,const FText& Value)
{
    if(auto* W=Cast<UTextBlock>(UI->GetWidgetFromName(Name)))
    {
        W->SetText(Value);
        if (Name==TEXT("TXT_Error")) W->SetVisibility(Value.IsEmpty()?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);
    }
}
FText ItemName(AICPlayerController* PC,FName ID)
{const auto* D=PC&&PC->GetInventory()?PC->GetInventory()->Find(ID):nullptr;return D&&!D->DisplayName.IsEmpty()?D->DisplayName:FText::FromName(ID);}

const TCHAR* ProcessingTitle(FName Type)
{
    if(Type==TEXT("SMOKE")||Type==TEXT("SmokeStation"))return TEXT("SystemSmoke");
    if(Type==TEXT("FERMENT")||Type==TEXT("FermentStation"))return TEXT("SystemFerment");
    if(Type==TEXT("DRY")||Type==TEXT("DryStation"))return TEXT("SystemDry");
    return nullptr;
}

FText ResultEffect(AICPlayerController* PC,const FICItemRow& Item,int32 Grade,const FICLifeSkillBonuses& FoodBonus)
{
    auto* Definitions=PC->GetInventory()->GetDefinitions();
    TArray<FText> Lines;
    const double RatioScale=Item.bAtlasFood?FoodBonus.FoodPotency:1.;
    const double RecoveryScale=Item.bAtlasFood?UICItemUseService::FoodGradePotency(Grade)*RatioScale:1.;
    const double Flat[]={Item.RestoreHP,Item.RestoreMP,Item.RestoreSP};
    const double Ratio[]={Item.RestoreHPRatio,Item.RestoreMPRatio,Item.RestoreSPRatio};
    const TCHAR* Vitals[]={TEXT("HP"),TEXT("MP"),TEXT("SP")};
    if(Item.UseEffect==EICItemEffect::Recovery)
        for(int32 Index=0;Index<UE_ARRAY_COUNT(Flat);++Index)
        {
            if(Flat[Index]>0)Lines.Add(ICText::FormatText(TEXT("SystemCraftRecovery"),
                FText::AsCultureInvariant(Vitals[Index]),FText::AsNumber(FMath::FloorToInt(Flat[Index]*RecoveryScale))));
            if(Ratio[Index]>0)Lines.Add(ICText::FormatText(TEXT("SystemCraftRecoveryRatio"),
                FText::AsCultureInvariant(Vitals[Index]),FText::AsPercent(Ratio[Index]*RatioScale)));
        }
    FICDefinitionResult Lookup;
    auto* Strings=LoadObject<UStringTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Definitions.ST_IC_Definitions"));
    for(FName ID:Item.StatusEffectIDs)
    {
        const FName GradeID=Item.bAtlasFood?UICItemUseService::FoodStatusForGrade(ID,Grade):ID;
        const auto* Status=Definitions->Find<FICStatusEffectRow>(GradeID,Lookup);
        if(!Status)continue;
        const auto* Base=Definitions->Find<FICStatusEffectRow>(ID,Lookup);
        auto StatusName=UICTextLibrary::ResolveText(Strings,Status->NameKey);
        if(!StatusName.bSuccess&&Base)StatusName=UICTextLibrary::ResolveText(Strings,Base->NameKey);
        TArray<FText> Effects;
        if(StatusName.bSuccess)Effects.Add(StatusName.Text);
        auto Mods=Status->StatModifiers;
        for(auto& Mod:Mods){Mod.Flat*=RatioScale;Mod.Percent*=RatioScale;}
        if(!Mods.IsEmpty())Effects.Add(ICEquipmentBonusText::Describe(Mods));
        FNumberFormattingOptions Format;Format.SetAlwaysSign(true).SetMaximumFractionalDigits(2);
        for(const auto& Pair:Status->FinalStatMultipliers)
            Effects.Add(FText::Format(FText::AsCultureInvariant(TEXT("{0} {1}")),ICEquipmentBonusText::Label(Pair.Key),
                FText::AsPercent((Pair.Value-1)*RatioScale,&Format)));
        FText Effect=FText::Join(FText::AsCultureInvariant(TEXT(" · ")),Effects);
        if(Effect.IsEmpty())Effect=FText::FromName(ID);
        if(Status->bPermanent)Lines.Add(ICText::FormatText(TEXT("SystemCraftPermanentEffect"),Effect));
        else if(Status->DurationPlaySeconds>0)Lines.Add(ICText::FormatText(TEXT("SystemCraftTimedEffect"),Effect,
            Status->DurationPlaySeconds*(Item.bAtlasFood?FoodBonus.FoodDuration:1.)));
        else Lines.Add(Effect);
    }
    return FText::Join(FText::AsCultureInvariant(TEXT("\n")),Lines);
}

FText CraftedWeaponPreview(UICInventoryComponent* Inventory,FName ItemID)
{
    if(!Inventory)return FText::GetEmpty();
    const auto* Item=Inventory->Find(ItemID);
    auto* Definitions=Inventory->GetDefinitions();FICDefinitionResult Result;
    const auto* Gear=Item&&Definitions&&Item->EquipSlot==EPlayerEquipSlot::Weapon
        ?Definitions->Find<FICEquipmentRow>(Item->EquipmentID,Result):nullptr;
    TArray<FICStatModifier> Created;
    if(!Gear||!Inventory->GetFixedEquipmentModifiers(ItemID,0,Created))return FText::GetEmpty();

    FText Preview=FText::Format(NSLOCTEXT("ICCraft","NewWeaponBonuses","새 무기의 고정 효과 · {0}"),ICEquipmentBonusText::Describe(Created));
    const auto Loadout=Inventory->GetWeaponLoadout();
    const int32 FamilySlot=static_cast<int32>(Gear->WeaponFamily)-1;
    if(!Loadout.IsValidIndex(FamilySlot))return Preview;
    const auto& Current=Loadout[FamilySlot];
    TArray<FICStatModifier> Equipped;
    if(!Current.IsEmpty()&&Inventory->GetFixedEquipmentModifiers(Current.ItemID,Current.Upgrade,Equipped))
    {
        const auto* CurrentItem=Inventory->Find(Current.ItemID);
        Preview=FText::Format(NSLOCTEXT("ICCraft","CompareCraftedWeapon","{0}\n같은 계열 장착 무기 · {1} · {2}"),
            Preview,CurrentItem?CurrentItem->DisplayName:FText::FromName(Current.ItemID),ICEquipmentBonusText::Describe(Equipped));
    }
    return Preview;
}
}

namespace
{
void UpdateRecipeResultIcon(UUserWidget& Widget, UICInventoryComponent* Inventory, const FICRecipeRow* Recipe)
{
    auto* Image = Cast<UImage>(Widget.GetWidgetFromName(TEXT("IMG_RecipeResult")));
    if (!Image) return;
    const FICItemRow* Item = Inventory && Recipe && !Recipe->Results.IsEmpty() ? Inventory->Find(Recipe->Results[0].ItemID) : nullptr;
    auto* Texture = Item ? Item->Icon.LoadSynchronous() : nullptr;
    Image->SetBrushFromTexture(Texture);
    if (auto* Frame = Image->GetParent())
        Frame->SetVisibility(Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}
}

bool UICCraftingStationWidget::AddResultIcon(UWidgetTree& Tree, FName CaptionName)
{
    if (Tree.FindWidget(TEXT("IMG_RecipeResult"))) return true;
    auto* Label = Cast<UTextBlock>(Tree.FindWidget(CaptionName));
    auto* Parent = Label ? Label->GetParent() : nullptr;
    if (!Parent) return false;
    auto* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("RecipeResultHeading"));
#if WITH_EDITOR
    if (!Parent->ReplaceChild(Label, Row)) return false;
#else
    // ReplaceChild는 에디터에만 있습니다. 패키지에서는 원래 제목의 순서와
    // 여백·정렬을 새 행에 복사한 뒤, 아래에서 제목을 아이콘 옆에 붙입니다.
    const int32 LabelIndex = Parent->GetChildIndex(Label);
    UPanelSlot* LabelSlot = Label->Slot;
    if (LabelIndex == INDEX_NONE || !Parent->RemoveChild(Label)) return false;
    if (!Parent->InsertChildAt(LabelIndex, Row, LabelSlot))
    {
        Parent->InsertChildAt(LabelIndex, Label, LabelSlot);
        return false;
    }
#endif
    auto* Frame = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("RecipeResultIconFrame"));
    const float Size = CaptionName == TEXT("TXT_Label") ? 32.f : 44.f;
    Frame->SetWidthOverride(Size);
    Frame->SetHeightOverride(Size);
    Frame->SetVisibility(ESlateVisibility::Collapsed);
    Frame->AddChild(Tree.ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IMG_RecipeResult")));
    auto* IconSlot = Row->AddChildToHorizontalBox(Frame);
    IconSlot->SetVerticalAlignment(VAlign_Center);
    IconSlot->SetPadding(FMargin(0, 0, 8, 0));
    auto* TextSlot = Row->AddChildToHorizontalBox(Label);
    TextSlot->SetVerticalAlignment(VAlign_Center);
    TextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    return true;
}

UICCraftingStationWidget::UICCraftingStationWidget(const FObjectInitializer& Initializer):Super(Initializer){SetIsFocusable(true);}
void UICRecipeChoiceButton::BuildLayout(UWidgetTree* T)
{
    auto* Button=ICCraftingLayout::ActionButton(T,TEXT("BTN_Select"),FText::GetEmpty(),TEXT("TXT_Label"));
    T->RootWidget=Button;
    UICCraftingStationWidget::AddResultIcon(*T, TEXT("TXT_Label"));
}
void UICCraftingStationWidget::BuildLayout(UWidgetTree* T,FName Processing)
{
    using namespace ICCraftingLayout;
    // Resolve our helper explicitly when UI sources share a Unity translation unit.
    using ICCraftingLayout::Add;
    auto* Root=T->ConstructWidget<UOverlay>();T->RootWidget=Root;
    auto* Shade=T->ConstructWidget<UBorder>();Shade->SetBrushColor(FLinearColor(0,0,0,.65f));auto* ShadeSlot=Root->AddChildToOverlay(Shade);ShadeSlot->SetHorizontalAlignment(HAlign_Fill);ShadeSlot->SetVerticalAlignment(VAlign_Fill);
    auto* Scale=T->ConstructWidget<UScaleBox>();Scale->SetStretch(EStretch::ScaleToFit);Scale->SetStretchDirection(EStretchDirection::DownOnly);
    auto* Slot=Root->AddChildToOverlay(Scale);Slot->SetHorizontalAlignment(HAlign_Center);Slot->SetVerticalAlignment(VAlign_Center);Slot->SetPadding(FMargin(20));
    auto* Size=T->ConstructWidget<USizeBox>();Size->SetWidthOverride(1400);Size->SetHeightOverride(790);Scale->SetContent(Size);
    auto* CardLayers=T->ConstructWidget<UOverlay>();Size->SetContent(CardLayers);
    auto* Card=T->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("WatercolorStationPanel"));Card->SetPadding(FMargin(105,91,105,88));
    const TCHAR* Image=Processing==TEXT("CookingStation")?TEXT("Kitchen"):Processing==TEXT("SmokeStation")?TEXT("Smoke"):
        Processing==TEXT("FermentStation")?TEXT("Ferment"):Processing==TEXT("DryStation")?TEXT("Dry"):TEXT("Craft");
    const FString TexturePath=FString::Printf(TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Stations/T_IC_Station_%s.T_IC_Station_%s"),Image,Image);
    if(auto* Texture=LoadObject<UTexture2D>(nullptr,*TexturePath)){FSlateBrush Brush;Brush.SetResourceObject(Texture);Brush.DrawAs=ESlateBrushDrawType::Image;Card->SetBrush(Brush);}
    Card->SetBrushColor(FLinearColor::White);
    auto* CardSlot=CardLayers->AddChildToOverlay(Card);CardSlot->SetHorizontalAlignment(HAlign_Fill);CardSlot->SetVerticalAlignment(VAlign_Fill);
    auto* CloseCanvas=T->ConstructWidget<UCanvasPanel>();CloseCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto* CloseLayer=CardLayers->AddChildToOverlay(CloseCanvas);CloseLayer->SetHorizontalAlignment(HAlign_Fill);CloseLayer->SetVerticalAlignment(VAlign_Fill);
    auto* Close=ActionButton(T,TEXT("BTN_CloseStation"),ICText::Get(TEXT("CraftStationExit")),NAME_None,true);
    FButtonStyle CloseStyle;
    CloseStyle.SetNormal(FSlateRoundedBoxBrush(FLinearColor(1.f,.94f,.81f),18.f));
    CloseStyle.SetHovered(FSlateRoundedBoxBrush(FLinearColor(1.f,.85f,.65f),18.f));
    CloseStyle.SetPressed(FSlateRoundedBoxBrush(FLinearColor(.89f,.73f,.56f),18.f));
    Close->SetStyle(CloseStyle);
    auto* CloseSlot=CloseCanvas->AddChildToCanvas(Close);
    CloseSlot->SetAnchors(FAnchors(1.f,0.f));CloseSlot->SetAlignment({1.,0.});
    CloseSlot->SetPosition({-105.,71.});CloseSlot->SetSize({149.,54.});
    auto* Body=T->ConstructWidget<UVerticalBox>();Card->SetContent(Body);
    const auto* Title=ProcessingTitle(Processing);
    auto* TitleWash=TimeWash(T,TEXT("StationTitleCloud"),Caption(T,TEXT("TXT_StationTitle"),
        Title?ICText::Get(Title):NSLOCTEXT("ICCraft","Recipes","만들 수 있는 레시피"),33));
    TitleWash->SetBrushColor(FLinearColor(.97f,.90f,1.f));
    TitleWash->SetPadding(FMargin(27,9,36,10));
    auto* TitleSlot=Body->AddChildToVerticalBox(TitleWash);
    TitleSlot->SetHorizontalAlignment(HAlign_Left);TitleSlot->SetPadding(FMargin(0,0,0,12));
    auto* Columns=T->ConstructWidget<UHorizontalBox>();Body->AddChildToVerticalBox(Columns)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* ListPanel=PaperPanel(T,TEXT("StationRecipePaper"),FLinearColor(.96f,.93f,1.f,.84f));
    auto* ListSlot=Columns->AddChildToHorizontalBox(ListPanel);ListSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));ListSlot->SetPadding(FMargin(0,0,16,0));
    auto* List=T->ConstructWidget<UVerticalBox>();ListPanel->SetContent(List);
    auto* Regions=T->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(),TEXT("RecipeRegion"));
    auto RegionStyle=Regions->GetWidgetStyle();RegionStyle.ComboButtonStyle.SetButtonStyle(ICUITheme::WashButtonStyle(false));
    RegionStyle.ComboButtonStyle.MenuBorderBrush=FSlateRoundedBoxBrush(FLinearColor(.97f,.95f,1.f),10.f);
    Regions->SetWidgetStyle(RegionStyle);
    Add(List,Regions,12);
    auto* Scroll=T->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(),TEXT("RecipeScroll"));
    auto* ScrollSlot=List->AddChildToVerticalBox(Scroll);ScrollSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Add(List,Caption(T,TEXT("TXT_Empty"),FText::GetEmpty(),18),8);
    auto* Gemcraft=ActionButton(T,TEXT("BTN_Gemcraft"),ICText::Get(TEXT("Prompt_Gemcraft")),NAME_None,true);
    Gemcraft->SetVisibility(ESlateVisibility::Collapsed);
    Add(List,Gemcraft,8);
    Add(List,Caption(T,NAME_None,NSLOCTEXT("ICCraft","Keys","W / S · ↑ / ↓ 선택     Enter 상세 보기     Esc 닫기"),16),0);
    auto* DetailsPanel=PaperPanel(T,TEXT("StationDetailPaper"),FLinearColor(1.f,.98f,.95f,.90f));
    auto* DetailsSlot=Columns->AddChildToHorizontalBox(DetailsPanel);auto DetailsSize=FSlateChildSize(ESlateSizeRule::Fill);
    DetailsSize.Value=1.45f;DetailsSlot->SetSize(DetailsSize);
    auto* Pages=T->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(),TEXT("StationPages"));DetailsPanel->SetContent(Pages);
    auto* EmptyPage=T->ConstructWidget<UVerticalBox>();Pages->AddChild(EmptyPage);
    Add(EmptyPage,Caption(T,NAME_None,ICText::Get(TEXT("CraftChooseRecipe")),21));
    auto* Detail=T->ConstructWidget<UVerticalBox>();Pages->AddChild(Detail);
    auto* DetailScroll=T->ConstructWidget<UScrollBox>();auto* DS=Detail->AddChildToVerticalBox(DetailScroll);DS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Content=T->ConstructWidget<UVerticalBox>();DetailScroll->AddChild(Content);
    Add(Content,Caption(T,TEXT("TXT_RecipeName"),FText::GetEmpty(),28),10);
    AddResultIcon(*T, TEXT("TXT_RecipeName"));
    auto* Cost=Caption(T,TEXT("TXT_RecipeWorkCost"),FText::GetEmpty(),21);Cost->SetJustification(ETextJustify::Center);
    Add(Content,TimeWash(T,TEXT("StationRecipeTimeWash"),Cost),12);
    Add(Content,Caption(T,TEXT("TXT_RecipeInfo"),FText::GetEmpty(),18),10);
    Add(Content,Caption(T,TEXT("TXT_Ingredients"),FText::GetEmpty(),21));
    Add(Content,Caption(T,TEXT("TXT_Requirements"),FText::GetEmpty(),18));
    Add(Detail,ActionButton(T,TEXT("BTN_Make"),ICText::Get(TEXT("Production_Started")),NAME_None,true),6);
    Add(Detail,ActionButton(T,TEXT("BTN_Back"),NSLOCTEXT("ICCraft","QueueBack","제작 목록으로")),0);
    auto* Progress=T->ConstructWidget<UVerticalBox>();Pages->AddChild(Progress);
    Add(Progress,Caption(T,TEXT("TXT_WorkName"),FText::GetEmpty(),30),24);
    auto* WorkTime=Caption(T,TEXT("TXT_WorkTime"),FText::GetEmpty(),30);WorkTime->SetJustification(ETextJustify::Center);
    Add(Progress,TimeWash(T,TEXT("StationProgressWash"),WorkTime),15);
    auto* Bar=T->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(),TEXT("BAR_Work"));
    auto BarStyle=Bar->GetWidgetStyle();BarStyle.BackgroundImage=ICUITheme::WatercolorWash();BarStyle.FillImage=ICUITheme::WatercolorWash(true);
    BarStyle.BackgroundImage.TintColor=FLinearColor(.77f,.72f,.86f);Bar->SetWidgetStyle(BarStyle);
    Bar->SetFillColorAndOpacity(FLinearColor(.56f,.41f,.88f));Bar->SetBorderPadding(FVector2D::ZeroVector);
    auto* BarSize=T->ConstructWidget<USizeBox>();BarSize->SetHeightOverride(22);BarSize->SetContent(Bar);Add(Progress,BarSize,10);
    auto* WorkStatus=Caption(T,TEXT("TXT_WorkStatus"),FText::GetEmpty(),18);WorkStatus->SetJustification(ETextJustify::Center);
    Add(Progress,WorkStatus,16);
    Add(Progress,Caption(T,NAME_None,NSLOCTEXT("ICCraft","Continue","창을 닫아도 제작은 계속됩니다."),17));
    Add(Progress,ActionButton(T,TEXT("BTN_Collect"),ICText::Get(TEXT("SystemReceiveResults")),NAME_None,true));
    Add(Progress,ActionButton(T,TEXT("BTN_ProgressBack"),NSLOCTEXT("ICCraft","QueueBack","제작 목록으로")));
    auto* GemcraftPage=T->ConstructWidget<UVerticalBox>();Pages->AddChild(GemcraftPage);
    auto* GemcraftHost=T->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("EnhancementHost"));
    GemcraftHost->SetBrushColor(FLinearColor::Transparent);
    GemcraftPage->AddChildToVerticalBox(GemcraftHost)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Add(GemcraftPage,ActionButton(T,TEXT("BTN_GemcraftBack"),NSLOCTEXT("ICCraft","QueueBack","제작 목록으로")),0);
    auto* Receipt=T->ConstructWidget<UVerticalBox>();Pages->AddChild(Receipt);
    Add(Receipt,Caption(T,NAME_None,ICText::Get(TEXT("SystemCraftReceived")),27),14);
    auto* ReceiptScroll=T->ConstructWidget<UScrollBox>();Receipt->AddChildToVerticalBox(ReceiptScroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    ReceiptScroll->AddChild(Caption(T,TEXT("TXT_Receipt"),FText::GetEmpty(),19));
    Add(Receipt,ActionButton(T,TEXT("BTN_ReceiptBack"),NSLOCTEXT("ICCraft","QueueBack","제작 목록으로")),0);
    auto* Error=Caption(T,TEXT("TXT_Error"),FText::GetEmpty(),20);
    Error->SetFont(ICFrontendLayout::StoryFont(20,true));
    Error->SetColorAndOpacity(FLinearColor(1.f,.98f,.96f));
    Error->SetShadowColorAndOpacity(FLinearColor(.035f,.02f,.07f,.92f));
    Error->SetShadowOffset({1.,1.});Error->SetJustification(ETextJustify::Center);Error->SetWrapTextAt(645.f);
    auto* Notice=TimeWash(T,TEXT("StationErrorNotice"),Error);
    Notice->SetBrushColor(FLinearColor(.55f,.38f,.83f,1.f));Notice->SetPadding(FMargin(26,15,26,17));
    Notice->SetVisibility(ESlateVisibility::Collapsed);
    auto* NoticeSlot=CardLayers->AddChildToOverlay(Notice);
    NoticeSlot->SetHorizontalAlignment(HAlign_Center);NoticeSlot->SetVerticalAlignment(VAlign_Bottom);
    NoticeSlot->SetPadding(FMargin(24,0,24,18));
}
void UICCraftingStationWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Make"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::MakeRecipe);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Back"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::ShowRecipeList);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_ProgressBack"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::ShowRecipeList);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Gemcraft"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::OpenGemcraft);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_GemcraftBack"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::ShowRecipeList);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_CloseStation"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::CloseStation);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Collect"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::MakeRecipe);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_ReceiptBack"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::ShowRecipeList);
    if(auto* Combo=Cast<UComboBoxString>(GetWidgetFromName(TEXT("RecipeRegion"))))
    {
        Combo->OnSelectionChanged.AddUniqueDynamic(this,&ThisClass::RegionChanged);
        Combo->OnGenerateWidgetEvent.BindDynamic(this,&ThisClass::RegionOptionWidget);
    }
}
void UICCraftingStationWidget::OpenStation(AICCraftingStation* Station)
{
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());if(!Station||!PC||!PC->GetLocalPlayer())return;
    Workstation=Station;bOpen=true;ActiveJob.Invalidate();PC->ActiveStation=Station->RecipeType==EPlayerRecipeType::Cook?TEXT("Kitchen"):TEXT("Forge");PC->ActiveWorkAnchor=Station->WorkAnchorID;
    SelectedRegion=NAME_None;
    RegionOptions=ICAtlas::RegionIDs();
    if(auto* Combo=Cast<UComboBoxString>(GetWidgetFromName(TEXT("RecipeRegion"))))
    {
        Combo->ClearOptions();Combo->AddOption(ICText::Get(TEXT("SystemAllRegions")).ToString());
        for(FName ID:RegionOptions)
            if(const auto* Region=ICAtlas::Region(ID))Combo->AddOption(
                FText::Format(FText::AsCultureInvariant(TEXT("{0} · {1}")),FText::FromName(ID),Region->GetDisplayName()).ToString());
        Combo->SetSelectedIndex(0);
    }
    if(auto* Tabs=GetWidgetFromName(TEXT("StationTabs")))Tabs->SetVisibility(ESlateVisibility::Collapsed);
    PC->SetMenu(TEXT("Station"));
    auto* Manager=PC->GetLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>();
    if(!Manager||!Manager->OpenScreen(this,false,500)){bOpen=false;PC->SetMenu(TEXT(""));return;}
    // Gameplay commands use PC.Menu, while this screen deliberately leaves the play clock running.
    Manager->SetMenuContext(PC,this,false);ShowRecipeList();
    SetKeyboardFocus();
}
void UICCraftingStationWidget::SetPage(int32 Page)
{
    bDetails=Page==1;
    bGemcraftPage=Page==3;
    bReceiptPage=Page==4;
    if (auto* List=GetWidgetFromName(TEXT("StationRecipePaper")))
    {
        const bool bDedicatedDesk=Workstation && Workstation->StationType==TEXT("ENHANCE");
        List->SetVisibility(bGemcraftPage||bDedicatedDesk?ESlateVisibility::Collapsed:ESlateVisibility::Visible);
    }
    if(auto* W=Cast<UWidgetSwitcher>(GetWidgetFromName(TEXT("StationPages"))))W->SetActiveWidgetIndex(Page);
}
void UICCraftingStationWidget::CraftTab(){if(ActiveJob.IsValid())SetPage(2);else ShowRecipeList();}
void UICCraftingStationWidget::EnhanceTab(){CraftTab();}
UWidget* UICCraftingStationWidget::RegionOptionWidget(FString Option)
{
    return ICWidgetTemplates::Text(this, FText::AsCultureInvariant(MoveTemp(Option)), TEXT("WBP_IC_CraftingRegionOption"));
}

void UICCraftingStationWidget::RegionChanged(FString Option,ESelectInfo::Type Selection)
{
    if(Option.IsEmpty())return;
    auto* Combo=Cast<UComboBoxString>(GetWidgetFromName(TEXT("RecipeRegion")));
    const int32 Index=Combo->FindOptionIndex(Option)-1;
    SelectedRegion=RegionOptions.IsValidIndex(Index)?RegionOptions[Index]:NAME_None;
    if(bOpen)RefreshList();
}

void UICCraftingStationWidget::RefreshList()
{
    using namespace ICCraftingLayout;auto* PC=Cast<AICPlayerController>(GetOwningPlayer());if(!PC||!Workstation||!PC->GetCrafting())return;
    Recipes=PC->GetCrafting()->GetRecipes(Workstation->RecipeType);
    const auto State=PC->GetWorldState()->ExportState();
    Recipes.RemoveAll([&](FName ID){
        const auto* R=PC->GetCrafting()->Find(ID);
        if(!R || R->bDeprecated || (R->ResultKind!=EICProductionResultKind::BagItems&&R->ResultKind!=EICProductionResultKind::InstallStorage&&R->ResultKind!=EICProductionResultKind::HousingPart)
            || (!R->bUnlockedByDefault&&!State.UnlockedRecipeIDs.Contains(ID))
            || (!R->RequiredDiscoveredItem.IsNone()&&!State.Codex.AcquiredItemIDs.Contains(R->RequiredDiscoveredItem))) return true;
        if(!SelectedRegion.IsNone()&&R->DisplayRegionID!=SelectedRegion)return true;
        if (R->MasteryTrack.IsNone()) return !Workstation->StationTrack.IsNone();
        if (R->StationTier > Workstation->StationTier) return true;
        if(R->bAtlasProduction&&!Workstation->StationType.IsNone()&&R->StationType!=Workstation->StationType)return true;
        const FName Track = R->MasteryTrack == TEXT("alchemy") ? FName(TEXT("cook")) : R->MasteryTrack;
        return !Workstation->StationTrack.IsNone() && Track != Workstation->StationTrack;
    });
    Recipes.Sort([this,PC](FName A,FName B)
    {
        const int32 ARegion=RegionOptions.IndexOfByKey(PC->GetCrafting()->Find(A)->DisplayRegionID);
        const int32 BRegion=RegionOptions.IndexOfByKey(PC->GetCrafting()->Find(B)->DisplayRegionID);
        return ARegion==BRegion?A.LexicalLess(B):ARegion>BRegion;
    });
    auto* Scroll=Cast<UScrollBox>(GetWidgetFromName(TEXT("RecipeScroll")));if(!Scroll)return;Scroll->ClearChildren();
    for (const auto& Pair:State.ProductionJobs)
    {
        const auto& Job = Pair.Value;
        if (Job.WorkAnchorID != Workstation->WorkAnchorID ||
            (Job.Status != EICProductionJobStatus::Running && Job.Status != EICProductionJobStatus::Ready)) continue;
        const auto* Definition = PC->GetCrafting()->Find(Job.RecipeID);
        if (!Definition && !Job.bEnhancementJob) continue;
        auto* Button = ICWidgetTemplates::Create<UICRecipeChoiceButton>(this,TEXT("WBP_IC_RecipeChoice"));
        Button->QueuedJobID=Pair.Key;Button->StationUI=this;
        Button->SetCaption(FText::Format(Job.Status==EICProductionJobStatus::Ready
            ? NSLOCTEXT("ICCraft","ReadyJobLabel","수령 · {0}") : NSLOCTEXT("ICCraft","RunningJobLabel","대기열 · {0}"),
            Job.bEnhancementJob ? ICText::Get(TEXT("AtlasEnhanceWork")) : Definition->DisplayName));
        UpdateRecipeResultIcon(*Button, PC->GetInventory(), Definition);
        Button->OnClicked.AddDynamic(Button,&UICRecipeChoiceButton::Choose);
        Scroll->AddChild(Button);
    }
    for(FName ID:Recipes)
    {
        auto* B=ICWidgetTemplates::Create<UICRecipeChoiceButton>(this,TEXT("WBP_IC_RecipeChoice"));B->RecipeID=ID;B->StationUI=this;B->OnClicked.AddDynamic(B,&UICRecipeChoiceButton::Choose);
        const auto* Definition = PC->GetCrafting()->Find(ID);
        B->SetCaption(Definition->DisplayName);
        UpdateRecipeResultIcon(*B, PC->GetInventory(), Definition);
        Scroll->AddChild(B);
    }
    Text(this,TEXT("TXT_Empty"),Recipes.IsEmpty()?NSLOCTEXT("ICCraft","NoRecipes","아직 사용할 수 있는 레시피가 없습니다."):FText::GetEmpty());
    Highlight(FMath::Max(0,Recipes.IndexOfByKey(SelectedRecipe)));
}
void UICCraftingStationWidget::Highlight(int32 Index)
{
    if(!Recipes.IsValidIndex(Index))return;SelectedRecipe=Recipes[Index];
    if(auto* Scroll=Cast<UScrollBox>(GetWidgetFromName(TEXT("RecipeScroll"))))
    {
        for(int32 I=0;I<Scroll->GetChildrenCount();++I)
            if(auto* B=Cast<UICRecipeChoiceButton>(Scroll->GetChildAt(I)))
            {
                B->SetSelected(B->RecipeID==SelectedRecipe);
                if (B->RecipeID==SelectedRecipe) Scroll->ScrollWidgetIntoView(B,true,EDescendantScrollDestination::IntoView);
            }
    }
}
void UICRecipeChoiceButton::Choose()
{
    if (!StationUI.IsValid()) return;
    if (QueuedJobID.IsValid()) StationUI->SelectQueuedJob(QueuedJobID);
    else StationUI->SelectRecipe(RecipeID);
}
void UICCraftingStationWidget::SelectRecipe(FName RecipeID)
{if(ActiveJob.IsValid()||!Recipes.Contains(RecipeID))return;SelectedRecipe=RecipeID;SetPage(1);RefreshDetails();SetKeyboardFocus();}
void UICCraftingStationWidget::ShowRecipeList()
{
    const auto* Processing=Workstation?ICCraftingLayout::ProcessingTitle(Workstation->StationType):nullptr;
    ICCraftingLayout::Text(this,TEXT("TXT_StationTitle"),Processing?ICText::Get(Processing):
        Workstation?Workstation->GetInteractionText():NSLOCTEXT("ICCraft","Workbench","제작대"));
    ActiveJob.Invalidate();
    ShowError(FText::GetEmpty());
    if (auto* Button=GetWidgetFromName(TEXT("BTN_Gemcraft")))
        Button->SetVisibility(Workstation&&Workstation->SupportsGemcraft()?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    if (Workstation && Workstation->StationType==TEXT("ENHANCE")) { OpenGemcraft(); return; }
    SetPage(0);RefreshList();
    SetKeyboardFocus();
}

void UICCraftingStationWidget::SelectQueuedJob(FGuid JobID)
{
    auto* PC = Cast<AICPlayerController>(GetOwningPlayer());
    if (!PC || !PC->GetWorldState() || !Workstation) return;
    const auto State = PC->GetWorldState()->ExportState();
    const auto* Job = State.ProductionJobs.Find(JobID);
    if (!Job || Job->WorkAnchorID != Workstation->WorkAnchorID ||
        (Job->Status != EICProductionJobStatus::Running && Job->Status != EICProductionJobStatus::Ready)) return;
    ActiveJob = JobID;
    SetPage(2);
    RefreshList();
    RefreshProgress();
}

FGuid UICCraftingStationWidget::PendingEnhancement() const
{
    const auto* PC=Cast<AICPlayerController>(GetOwningPlayer());
    if (!PC || !PC->GetWorldState() || !Workstation) return {};
    for (const auto& Pair : PC->GetWorldState()->ExportState().ProductionJobs)
        if (Pair.Value.bEnhancementJob && Pair.Value.WorkAnchorID==Workstation->WorkAnchorID &&
            (Pair.Value.Status==EICProductionJobStatus::Running || Pair.Value.Status==EICProductionJobStatus::Ready))
            return Pair.Key;
    return {};
}

void UICCraftingStationWidget::OpenGemcraft()
{
    if (!Workstation || !Workstation->SupportsGemcraft()) return;
    if (const FGuid Job=PendingEnhancement(); Job.IsValid()) { SelectQueuedJob(Job); return; }
    auto* Host=Cast<UBorder>(GetWidgetFromName(TEXT("EnhancementHost")));
    if (!Host) return;
    if (!EnhancementScreen) EnhancementScreen=ICWidgetTemplates::Create<UICEnhancementWidget>(this,TEXT("WBP_IC_Enhancement"));
    if (!EnhancementScreen) return;
    ShowError(FText::GetEmpty());
    Host->SetContent(EnhancementScreen);
    EnhancementScreen->StationScreen=this;
    EnhancementScreen->Activate();
    SetPage(3);
    if (auto* Back=GetWidgetFromName(TEXT("BTN_GemcraftBack")))
        Back->SetVisibility(Workstation->StationType==TEXT("ENHANCE")?ESlateVisibility::Collapsed:ESlateVisibility::Visible);
    SetKeyboardFocus();
}

void UICCraftingStationWidget::ShowError(const FText& Message)
{
    ICCraftingLayout::Text(this,TEXT("TXT_Error"),Message);
    if (auto* Notice=GetWidgetFromName(TEXT("StationErrorNotice")))
    {
        NoticeShownAt=FPlatformTime::Seconds();
        Notice->SetRenderOpacity(1.f);
        Notice->SetVisibility(Message.IsEmpty()?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);
    }
}
void UICCraftingStationWidget::RefreshDetails()
{
    using namespace ICCraftingLayout;auto* PC=Cast<AICPlayerController>(GetOwningPlayer());const auto* R=PC&&PC->GetCrafting()?PC->GetCrafting()->Find(SelectedRecipe):nullptr;if(!R)return;
    Text(this,TEXT("TXT_RecipeName"),R->DisplayName);
    UpdateRecipeResultIcon(*this, PC->GetInventory(), R);
    FText Info;auto* Strings=LoadObject<UStringTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Definitions.ST_IC_Definitions"));
    if(!R->DescriptionKey.IsEmpty()){const auto Found=UICTextLibrary::ResolveText(Strings,R->DescriptionKey);if(Found.bSuccess)Info=Found.Text;}
    if(Info.IsEmpty())Info=R->Type==EPlayerRecipeType::Cook?NSLOCTEXT("ICCraft","DefaultCookInfo","재료를 조리해 음식을 만듭니다."):NSLOCTEXT("ICCraft","DefaultCraftInfo","재료를 조합해 아이템을 만듭니다.");
    FString Output;
    TArray<FText> WeaponPreviews;
    for(const auto& I:R->Results)
    {
        Output+=FText::Format(NSLOCTEXT("ICCraft","ResultLine","{0} × {1}  "),ItemName(PC,I.ItemID),FText::AsNumber(I.Count)).ToString();
        const auto Preview=CraftedWeaponPreview(PC->GetInventory(),I.ItemID);
        if(!Preview.IsEmpty())WeaponPreviews.Add(Preview);
    }
    if(R->ResultKind==EICProductionResultKind::InstallStorage)Output=NSLOCTEXT("ICCraft","StorageResult","개인 창고 1개 설치 · 40칸").ToString();
    if(R->ResultKind==EICProductionResultKind::HousingPart)
        if(const auto* Table=FICHouseStyleRow::GetTable())
            if(const auto* Part=Table->FindRow<FICHouseStyleRow>(R->HousingVariant,TEXT("Construction result"),false))
                Output=FText::Format(NSLOCTEXT("ICCraft","ResultLine","{0} × {1}  "),Part->DisplayName,FText::AsNumber(R->HousingCount)).ToString();
    Info=ICText::FormatText(TEXT("CraftRecipeResult"),Info,FText::FromString(Output.TrimEnd()));
    double CostSP,Duration;
    GetGameInstance()->GetSubsystem<UICProductionSubsystem>()->PreviewRecipeWork(*R,CostSP,Duration);
    Text(this,TEXT("TXT_RecipeWorkCost"),ICText::FormatText(TEXT("CraftEstimatedWork"),WorkDuration(Duration),FText::AsNumber(CostSP)));
    if(!WeaponPreviews.IsEmpty())
        Info=FText::Format(NSLOCTEXT("ICCraft","RecipeAndWeaponBonuses","{0}\n\n{1}\n장비 고정 수치 기준"),Info,FText::Join(FText::FromString(TEXT("\n")),WeaponPreviews));
    Text(this,TEXT("TXT_RecipeInfo"),Info);
    FString Materials=ICText::Get(TEXT("CraftMaterialsHeading")).ToString()+TEXT("\n");bool Ready=true;
    if(R->RequiredMainStatValue>0){const int32 Have=PC->GetPlayerSnapshot().MainStats.Get(R->RequiredMainStat);Ready&=Have>=R->RequiredMainStatValue;Materials+=FText::Format(NSLOCTEXT("ICCraft","StatRequirement","요구 능력치 {0}  {1} / {2}\n"),FText::FromString(StaticEnum<EICMainStat>()->GetNameStringByValue(int64(R->RequiredMainStat))),FText::AsNumber(Have),FText::AsNumber(R->RequiredMainStatValue)).ToString();}
    for(const auto& I:R->Ingredients){const int32 Have=PC->GetInventory()->CountItem(I.ItemID);Ready&=Have>=I.Count;Materials+=FText::Format(NSLOCTEXT("ICCraft","MaterialLine","{0}  {1} / {2}\n"),ItemName(PC,I.ItemID),FText::AsNumber(Have),FText::AsNumber(I.Count)).ToString();}
    for(const auto& Group:R->IngredientGroups)
    {
        int32 Have=0;for(FName ID:Group.ItemIDs)Have+=PC->GetInventory()->CountItem(ID);
        Ready&=Have>=Group.Count;Materials+=FText::Format(NSLOCTEXT("ICCraft","GroupLine","{0} (종류 혼합 가능)  {1} / {2}\n"),Group.DisplayName,FText::AsNumber(Have),FText::AsNumber(Group.Count)).ToString();
    }
    for(const auto& I:R->Tools){const int32 Have=ICBuiltInTools::IsTool(I.ItemID)?I.Count:PC->GetInventory()->CountItem(I.ItemID);Ready&=Have>=I.Count;Materials+=FText::Format(NSLOCTEXT("ICCraft","ToolLine","도구: {0}  {1} / {2}\n"),ItemName(PC,I.ItemID),FText::AsNumber(Have),FText::AsNumber(I.Count)).ToString();}
    Text(this,TEXT("TXT_Ingredients"),FText::FromString(Materials.TrimEnd()));
    const bool bHasSP=PC->GetPlayerSnapshot().SP>=CostSP;
    Text(this,TEXT("TXT_Requirements"),!Ready?NSLOCTEXT("ICCraft","Missing","재료, 도구 또는 SP가 부족합니다."):
        bHasSP?FText::GetEmpty():ICText::Get(TEXT("AtlasLifeNeedSP")));
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Make"))))B->SetIsEnabled(Ready&&bHasSP);
}
void UICCraftingStationWidget::MakeRecipe()
{
    using namespace ICCraftingLayout;auto* PC=Cast<AICPlayerController>(GetOwningPlayer());if(!PC||!Workstation||PC->IsDead()||PC->bInCombat||PC->bInEvent||PC->bInDialogue)return;
    FString Reason;
    if(ActiveJob.IsValid())
    {
        auto* Production=GetGameInstance()->GetSubsystem<UICProductionSubsystem>();
        const auto State=PC->GetWorldState()->ExportState();
        const auto* Job=State.ProductionJobs.Find(ActiveJob);
        TArray<FICItemAmount> Rewards;
        if(Job&&Production->CompleteJobWithReceipt(ActiveJob,PC->GetInventory(),Reason,Rewards))
            ShowReceipt(*Job,Rewards);
        else ShowError(FText::FromString(Reason));
        return;
    }
    if(!Recipes.Contains(SelectedRecipe))return;
    if(!PC->GetCrafting()->StartCraft(SelectedRecipe,Workstation->WorkAnchorID,PC->GetInventory(),ActiveJob,Reason))
    {ShowError(FText::FromString(Reason));RefreshDetails();return;}
    SetPage(2);ShowError(FText::GetEmpty());RefreshList();RefreshProgress();SetKeyboardFocus();
}
void UICCraftingStationWidget::ShowReceipt(const FICProductionJobState& Job,const TArray<FICItemAmount>& Rewards)
{
    using namespace ICCraftingLayout;
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());
    if(!PC||!GetWidgetFromName(TEXT("TXT_Receipt"))){ShowRecipeList();return;}
    const auto* Recipe=PC->GetCrafting()->Find(Job.RecipeID);
    TArray<FText> Entries;
    const auto SkillBonus=FICLifeSkillBonuses::Resolve(PC->GetWorldState()->ExportState(),PC->GetInventory()->GetDefinitions(),PC->GetTime()->GetClock().PlaySecond);
    for(const auto& Reward:Rewards)
        if(const auto* Item=PC->GetInventory()->Find(Reward.ItemID))
        {
            const int32 Grade=FMath::Clamp(Job.bAtlasJob&&Recipe&&Recipe->bRollResultGrade?Job.ResultGrade:static_cast<int32>(Item->DefaultGrade),0,4);
            const TCHAR* Grades[]={TEXT("C"),TEXT("B"),TEXT("A"),TEXT("S"),TEXT("R")};
            FText Entry=FText::Format(FText::AsCultureInvariant(TEXT("{0} × {1}")),ItemName(PC,Reward.ItemID),FText::AsNumber(Reward.Count));
            if(Job.bAtlasJob&&Recipe&&Recipe->bRollResultGrade)
                Entry=ICText::FormatText(TEXT("SystemCraftQuality"),Entry,FText::AsCultureInvariant(Grades[Grade]));
            const auto Effects=ResultEffect(PC,*Item,Grade,SkillBonus);
            const auto Equipment=CraftedWeaponPreview(PC->GetInventory(),Reward.ItemID);
            if(!Effects.IsEmpty())Entry=FText::Format(FText::AsCultureInvariant(TEXT("{0}\n{1}")),Entry,Effects);
            if(!Equipment.IsEmpty())Entry=FText::Format(FText::AsCultureInvariant(TEXT("{0}\n{1}")),Entry,Equipment);
            Entries.Add(Entry);
        }
    if(Entries.IsEmpty()&&Recipe&&Recipe->ResultKind==EICProductionResultKind::HousingPart)
        if(const auto* Table=FICHouseStyleRow::GetTable())
            if(const auto* Part=Table->FindRow<FICHouseStyleRow>(Recipe->HousingVariant,TEXT("Housing receipt"),false))
                Entries.Add(FText::Format(FText::AsCultureInvariant(TEXT("{0} × {1}")),Part->DisplayName,FText::AsNumber(Recipe->HousingCount)));
    if(Job.bEnhancementJob)
    {
        Entries.Add(ICText::Get(Job.bEnhancementSucceeded?TEXT("AtlasEnhanceSuccess"):TEXT("AtlasEnhanceFailure")));
        Entries.Add(FText::Format(INVTEXT("{0} +{1}"),ItemName(PC,Job.EnhancementWeapon.ItemID),
            Job.EnhancementWeapon.Upgrade+(Job.bEnhancementSucceeded?1:0)));
    }
    if(Entries.IsEmpty()&&Recipe)Entries.Add(Recipe->DisplayName);
    ActiveJob.Invalidate();SetPage(4);
    Text(this,TEXT("TXT_Receipt"),FText::Join(FText::AsCultureInvariant(TEXT("\n\n")),Entries));
    ShowError(FText::GetEmpty());SetKeyboardFocus();
}
void UICCraftingStationWidget::RefreshProgress()
{
    using namespace ICCraftingLayout;auto* PC=Cast<AICPlayerController>(GetOwningPlayer());if(!PC||!PC->GetWorldState()||!PC->GetTime())return;
    const auto State=PC->GetWorldState()->ExportState();const auto* Job=State.ProductionJobs.Find(ActiveJob);if(!Job){CloseStation();return;}
    if(Job->Status==EICProductionJobStatus::Completed||Job->Status==EICProductionJobStatus::Cancelled){CloseStation();return;}
    const auto* R=PC->GetCrafting()->Find(Job->RecipeID);Text(this,TEXT("TXT_WorkName"),Job->bEnhancementJob?ICText::Get(TEXT("AtlasEnhanceWork")):R?R->DisplayName:FText::FromName(Job->RecipeID));
    const double Total=FMath::Max(.001,Job->CompletesAtPlaySecond-Job->StartedAtPlaySecond),Left=FMath::Max(0.,Job->CompletesAtPlaySecond-PC->GetTime()->GetClock().PlaySecond);
    const bool Pending=Job->Status==EICProductionJobStatus::Ready;
    if(auto* Bar=Cast<UProgressBar>(GetWidgetFromName(TEXT("BAR_Work"))))
    {
        Bar->SetPercent(Pending?1.f:FMath::Clamp(1.-Left/Total,0.,1.));
        Bar->SetFillColorAndOpacity(Pending?FLinearColor(.36f,.63f,.51f):FLinearColor(.56f,.41f,.88f));
    }
    Text(this,TEXT("TXT_WorkTime"),Pending?ICText::Get(TEXT("CraftReadyToCollect")):
        ICText::FormatText(TEXT("CraftTimeRemaining"),WorkDuration(Left)));
    Text(this,TEXT("TXT_WorkStatus"),Pending?FText::GetEmpty():ICText::Get(TEXT("CraftWorkInProgress")));
    if(auto* B=GetWidgetFromName(TEXT("BTN_Collect")))B->SetVisibility(Pending?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
}
void UICCraftingStationWidget::CloseStation()
{
    if(!bOpen)return;bOpen=false;auto* PC=Cast<AICPlayerController>(GetOwningPlayer());
    if(PC&&PC->GetLocalPlayer())if(auto* UI=PC->GetLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>())UI->CloseScreen(this);
    if(PC&&PC->Menu==TEXT("Station"))PC->SetMenu(TEXT(""));Workstation=nullptr;ActiveJob.Invalidate();
}
void UICCraftingStationWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);if(!bOpen)return;auto* PC=Cast<AICPlayerController>(GetOwningPlayer());
    if(!IsValid(Workstation)||!PC||PC->Menu!=TEXT("Station")||PC->IsDead()||PC->bInCombat){CloseStation();return;}
    if (auto* Notice=GetWidgetFromName(TEXT("StationErrorNotice")); Notice && Notice->GetVisibility()==ESlateVisibility::HitTestInvisible)
    {
        const double Age=FPlatformTime::Seconds()-NoticeShownAt;
        if (Age>=3.27) Notice->SetVisibility(ESlateVisibility::Collapsed);
        else if (Age>3.) Notice->SetRenderOpacity(1.f-FMath::SmoothStep(3.,3.27,Age));
    }
    if(ActiveJob.IsValid())RefreshProgress();else if(bDetails&&(RefreshAt-=DeltaSeconds)<=0){RefreshAt=.3f;RefreshDetails();}
}
FReply UICCraftingStationWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    if(Event.IsRepeat()&&UICGameUserSettings::MenuKey(Event.GetKey())==EKeys::Enter)return FReply::Handled();
    return HandleStationKey(UICGameUserSettings::MenuKey(Event.GetKey()))?FReply::Handled():Super::NativeOnPreviewKeyDown(Geometry,Event);
}
bool UICCraftingStationWidget::HandleStationKey(FKey Key)
{
    if(!bOpen)return false;
    if(bGemcraftPage&&EnhancementScreen)
    {
        if(EnhancementScreen->HandleKey(Key))return true;
        if(Key==EKeys::Escape && Workstation && Workstation->StationType==TEXT("ENHANCE")){CloseStation();return true;}
    }
    if(Key==EKeys::Escape){if(bDetails||bGemcraftPage||bReceiptPage)ShowRecipeList();else CloseStation();return true;}
    if(bReceiptPage&&Key==EKeys::Enter){ShowRecipeList();return true;}
    if(ActiveJob.IsValid()&&(Key==EKeys::Enter||Key==EKeys::F||Key==EKeys::G))
    {
        if(const auto* Button=GetWidgetFromName(TEXT("BTN_Collect"));Button&&Button->IsVisible())MakeRecipe();
        return true;
    }
    if(bDetails&&(Key==EKeys::G||Key==EKeys::F||Key==EKeys::Enter))
    {if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_Make")));B&&B->GetIsEnabled())MakeRecipe();return true;}
    if(!ActiveJob.IsValid()&&!bDetails&&!bGemcraftPage&&!bReceiptPage)
    {
        if(Key==EKeys::W||Key==EKeys::Up||Key==EKeys::S||Key==EKeys::Down)
        {
            if(auto* Combo=GetWidgetFromName(TEXT("RecipeRegion"));Combo&&Combo->HasKeyboardFocus())return false;
            if(!Recipes.IsEmpty())
            {
                const int32 Step=Key==EKeys::W||Key==EKeys::Up?-1:1;
                Highlight(FMath::Clamp(Recipes.IndexOfByKey(SelectedRecipe)+Step,0,Recipes.Num()-1));
            }
            return true;
        }
        if((Key==EKeys::G||Key==EKeys::F||Key==EKeys::Enter)){SelectRecipe(SelectedRecipe);return true;}
    }
    return false;
}
