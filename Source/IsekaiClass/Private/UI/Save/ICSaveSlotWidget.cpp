// 저장 목록에서 한 슬롯의 이름, 진행과 미리보기를 표시합니다.
// 클릭한 슬롯 ID를 부모 저장 화면의 동작으로 전달합니다.

#include "UI/Save/ICSaveSlotWidget.h"
#include "UI/Framework/ICText.h"
#include "UI/Framework/ICUITheme.h"
#include "Debug/ICLog.h"
#include "UI/Save/ICSavePreviewHelpers.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/ButtonSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Engine/Texture2D.h"

namespace
{
void SetRegionalPhoto(UImage* Image, UTexture2D* Texture)
{
    ICSavePreviewUI::SetImage(Image, Texture);
    if (!Image || !Texture || Texture->GetSizeX() <= 0 || Texture->GetSizeY() <= 0) return;
    const auto* Layout = Cast<UCanvasPanelSlot>(Image->Slot);
    if (!Layout) return;
    const FVector2D SlotSize = Layout->GetSize();
    if (SlotSize.X <= 0.0 || SlotSize.Y <= 0.0) return;

    const double ImageAspect = double(Texture->GetSizeX()) / Texture->GetSizeY();
    const double SlotAspect = SlotSize.X / SlotSize.Y;
    const FVector2f Insets(float((1.0 - FMath::Min(1.0, SlotAspect / ImageAspect)) * .5),
                          float((1.0 - FMath::Min(1.0, ImageAspect / SlotAspect)) * .5));
    auto Brush = Image->GetBrush();
    Brush.SetUVRegion(FBox2f(Insets, FVector2f(1.f, 1.f) - Insets));
    Image->SetBrush(Brush);
}
}

void UICSaveSlotWidget::NativePreConstruct()
{
    Super::NativePreConstruct();
    if (IsDesignTime() && SaveCardLayout) SaveCardLayout->SetActiveWidgetIndex(bDesignPreviewSelected ? 0 : 1);
}

void UICSaveSlotWidget::NativeConstruct()
{
    IC_TRACE_FUNCTION();
    Super::NativeConstruct();
    if (IC_SaveSlot_Label)
    {IC_SaveSlot_Label->SetText(Label);IC_SaveSlot_Label->SetAutoWrapText(false);IC_SaveSlot_Label->SetWrapTextAt(0);IC_SaveSlot_Label->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);}
    SetSelected(bIsSelected);
    ApplyData();
    if (IC_SaveSlot_Button)
    {
        // Picking a list row is a press action. Releasing after input-device or
        // scroll-layout changes must not silently discard the selected row.
        IC_SaveSlot_Button->SetClickMethod(EButtonClickMethod::MouseDown);
        IC_SaveSlot_Button->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
    }
}
void UICSaveSlotWidget::Configure(int32 InSlot, const FText& InLabel)
{
    IC_TRACE_FUNCTION();
    SlotIndex = InSlot; Label = InLabel;
    if (IC_SaveSlot_Label)
    {IC_SaveSlot_Label->SetText(Label);IC_SaveSlot_Label->SetAutoWrapText(false);IC_SaveSlot_Label->SetWrapTextAt(0);IC_SaveSlot_Label->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);}
}
void UICSaveSlotWidget::SetSelected(bool bSelected)
{
    IC_TRACE_FUNCTION();
    bIsSelected = bSelected;
    if (SaveCardLayout)
    {
        SaveCardLayout->SetActiveWidgetIndex(bSelected ? 0 : 1);
        UpdateCard();
    }
    else if (IC_SaveSlot_Button)
    {
        ICUITheme::SetSelected(IC_SaveSlot_Button, bSelected);
        auto Style = IC_SaveSlot_Button->GetStyle();
        Style.Hovered = Style.Pressed = Style.Normal;
        IC_SaveSlot_Button->SetStyle(Style);
    }
    OnSelectionChanged(bSelected);
}
void UICSaveSlotWidget::HandleClicked() { IC_TRACE_FUNCTION(); UE_LOG(LogICUI, Verbose, TEXT("[SaveSlot.Picked] Slot=%d Exists=%d Valid=%d Backup=%d"),SlotIndex,Info.bExists,Info.bValid,Info.bUsesBackup);OnSlotPicked.Broadcast(SlotIndex); }

void UICSaveSlotWidget::ConfigureData(const FICSaveSlotInfo& InInfo, const TMap<FName, TObjectPtr<UTexture2D>>& Portraits,
                                      UTexture2D* InThumbnail)
{
    IC_TRACE_FUNCTION();
    Info = InInfo; PortraitTextures = Portraits; Thumbnail = InThumbnail;
    FText Text = FText::Format(ICText::Get(TEXT("Native_03ef37db1622")), ICSavePreviewUI::SlotName(Info.Slot));
    if (Info.bExists && !Info.bValid) Text = FText::Format(ICText::Get(TEXT("Native_a5426b8e5330")), ICSavePreviewUI::SlotName(Info.Slot));
    else if (Info.bValid)
    {
        Text=FText::Format(NSLOCTEXT("ICSaveUI","CompactRow","{0}  ·  {1}  ·  {2}  ·  플레이 {3}  ·  저장 {4}"),
            ICSavePreviewUI::SlotName(Info.Slot),FText::FromString(Info.PlayerName),ICSavePreviewUI::Location(Info),ICSavePreviewUI::PlayTime(Info),ICSavePreviewUI::Date(Info));
        if(Info.bUsesBackup)Text=FText::Format(NSLOCTEXT("ICSaveUI","RecoveredRow","{0}  ·  {1}"),Text,ICSavePreviewUI::Recovery(Info));
    }
    FString SingleLine=Text.ToString();SingleLine.ReplaceInline(TEXT("\r"),TEXT(""));SingleLine.ReplaceInline(TEXT("\n"),TEXT("  ·  "));
    Text=FText::FromString(SingleLine);
    Configure(Info.Slot, Text); ApplyData();
}
void UICSaveSlotWidget::ApplyData()
{
    IC_TRACE_FUNCTION();
    if (SaveCardLayout)
    {
        for (const TCHAR* Name : {TEXT("SaveCardThumbnail"), TEXT("SaveCardThumbnailSide")})
            SetRegionalPhoto(Cast<UImage>(GetWidgetFromName(Name)), Info.bValid ? Thumbnail.Get() : nullptr);
        UpdateCard();
        return;
    }
    UImage* Images[] = { IC_SaveSlot_Party0.Get(), IC_SaveSlot_Party1.Get(), IC_SaveSlot_Party2.Get(), IC_SaveSlot_Party3.Get() };
    for (int32 Index = 0; Index < 4; ++Index) ICSavePreviewUI::SetImage(Images[Index], Info.bValid ? ICSavePreviewUI::Portrait(Info, Index, PortraitTextures) : nullptr);
}

void UICSaveSlotWidget::UpdateCard()
{
    const FText SlotName = ICSavePreviewUI::SlotName(Info.Slot);
    const FText Location = ICSavePreviewUI::Location(Info);
    const FText Region = Location.IsEmpty() ? SlotName : Location;
    const FText Time = Info.bValid ? ICSavePreviewUI::PlayTime(Info) : FText::GetEmpty();
    const bool bAutoFlag = Info.Slot == 0 && Info.bValid;
    const bool bSlotBadge = !Location.IsEmpty() && Info.Slot != 0;
    const bool bRegionBadge = !Location.IsEmpty() || !bAutoFlag;

    const auto Show = [this](const TCHAR* Name, bool bShow)
    {
        if (auto* Widget = GetWidgetFromName(Name))
            Widget->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    };
    const auto Text = [this](const TCHAR* Name, const FText& Value)
    {
        if (auto* Widget = Cast<UTextBlock>(GetWidgetFromName(Name))) Widget->SetText(Value);
    };
    Show(TEXT("SaveCardFlowers"), Info.bValid);
    Show(TEXT("SaveCardRegionBadge"), bRegionBadge);
    Show(TEXT("SaveCardRegionNameFit"), bRegionBadge);
    Show(TEXT("SaveCardSlotBadge"), bSlotBadge);
    Show(TEXT("SaveCardSlotName"), bSlotBadge);
    Show(TEXT("SaveCardAutoBadge"), bAutoFlag);
    Show(TEXT("SaveCardAutoWordmark"), bAutoFlag);
    Show(TEXT("SaveCardAutoBadgeSide"), bAutoFlag);
    Show(TEXT("SaveCardAutoWordmarkSide"), bAutoFlag);
    Text(TEXT("SaveCardRegion"), Region);
    Text(TEXT("SaveCardSlotName"), SlotName);
    Text(TEXT("SaveCardTime"), Time);
    Text(TEXT("SaveCardTimeSide"), Time);

    FText Footer = Region;
    if (!Info.bValid) Footer = ICText::Get(Info.bExists ? TEXT("SaveCard_Unavailable") : TEXT("Save_EmptySlot"));
    Text(TEXT("IC_SaveSlot_LabelSide"), Footer);
    if (Info.bValid)
    {
        const FDateTime Date = ICSavePreviewUI::LocalSavedAt(Info);
        const FString TimeOfDay = FString::Printf(TEXT("%02d:%02d"), Date.GetHour(), Date.GetMinute());
        Footer = ICText::FormatText(TEXT("SaveCard_PlayerDate"), Info.PlayerName,
            ICText::FormatText(TEXT("SaveCard_Date"), Date.GetMonth(), Date.GetDay(), TimeOfDay));
    }
    Text(TEXT("IC_SaveSlot_Label"), Footer);
}
