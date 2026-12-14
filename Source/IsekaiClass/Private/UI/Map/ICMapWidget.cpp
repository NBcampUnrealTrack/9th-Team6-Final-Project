// 플레이어가 보는 전체 지도와 지역 사이의 표시·입력을 연결합니다.
// 현재 선택한 지역과 목표·워프 표식을 지도 화면에 반영합니다.

#include "UI/Map/ICMapWidget.h"
#include "World/ICTreasureChest.h"
#include "World/Streaming/ICDestinationStreaming.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "UI/Map/ICMapTextureImage.h"
#include "UI/Map/ICAtlasMapView.h"
#include "UI/Map/ICAtlasMapMask.h"
#include "UI/Map/ICMapPlayerMarkerShape.h"
#include "UI/Framework/ICWidgetTemplates.h"
#include "UI/Framework/ICText.h"
#include "UI/Framework/ICUITheme.h"
#include "UI/Gameplay/ICGameplayLayout.h"
#include "Components/Image.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Core/Controller/ICPlayerController.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Data/Text/ICLocalization.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/World/ICWarpRow.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/PlatformTime.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Quest/ICQuestGuideComponent.h"
#include "Life/Production/ICPlayerLifeComponent.h"
#include "Rendering/DrawElementTypes.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/IInputProcessor.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "Rendering/SlateRenderer.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Styling/CoreStyle.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "World/Warp/ICPartyWarpComponent.h"
#include "World/Warp/ICWarpStone.h"
#include "NPC/Character/ICNPCBase.h"
#include "Enemy/Character/ICEnemyBase.h"

namespace
{
class FICMinimapWheelInput final : public IInputProcessor
{
public:
    explicit FICMinimapWheelInput(UICMapWidget* Widget):Owner(Widget){}
    virtual void Tick(const float,FSlateApplication&,TSharedRef<ICursor>) override {}
    virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication&,const FPointerEvent& Event,const FPointerEvent*) override
    {
        auto* Widget=Owner.Get();
        auto* World=Widget?Widget->GetWorld():nullptr;
        auto* Client=World?World->GetGameViewport():nullptr;
        // Never intercept the editor, another PIE window, or an uncaptured cursor.
        if(!World||!World->IsGameWorld()||!Client||!Client->Viewport||
            !Client->Viewport->HasFocus()||!Client->Viewport->HasMouseCapture())return false;
        return Widget->HandleMinimapWheel(Event);
    }
private:
    TWeakObjectPtr<UICMapWidget> Owner;
};
FText Local(const FText& Text){return ICLocalization::Localize(Text);}
const FLinearColor PortalInk = FLinearColor::FromSRGBColor(FColor(48, 39, 76));
const FLinearColor PortalMutedInk = FLinearColor::FromSRGBColor(FColor(90, 69, 119));

UTexture2D* PortalPaper()
{
    return LoadObject<UTexture2D>(nullptr, TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Party/T_IC_PartyMenuSheet.T_IC_PartyMenuSheet"));
}

UTextBlock* PortalLabel(UWidgetTree* Tree, FName Name, int32 Size, bool bBold = false)
{
    auto* Label = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
    Label->SetFont(ICFrontendLayout::StoryFont(Size, bBold));
    Label->SetColorAndOpacity(PortalInk);
    Label->SetVisibility(ESlateVisibility::HitTestInvisible);
    Label->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    return Label;
}

UButton* PortalButton(UWidgetTree* Tree, FName Name, UTextBlock* Label, bool bPrimary = false)
{
    auto* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
    ICUITheme::PaintWatercolorButton(*Button, bPrimary);
    Label->SetJustification(ETextJustify::Center);
    Button->SetContent(Label);
    return Button;
}
void BuildWarpListLayout(UWidgetTree* Tree)
{
    auto* Root = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("PortalLayout"));
    Tree->RootWidget = Root;
    auto FillScreen = [&](UWidget* Widget, int32 ZOrder = 0, FMargin Inset = FMargin(0))
    {
        auto* Slot = Root->AddChildToCanvas(Widget);
        Slot->SetAnchors(FAnchors(0,0,1,1));
        Slot->SetOffsets(Inset);
        Slot->SetZOrder(ZOrder);
    };

    auto* Shade = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PortalShade"));
    Shade->SetBrushColor(FLinearColor(.028f, .021f, .058f, .68f));
    FillScreen(Shade);

    const FVector2D MapSize = ICAtlasMapMask::ArtSize * (1080. / ICAtlasMapMask::ArtSize.X);
    const FVector2D MapStart(32., 126.);
    const FVector2D PanelSize(MapSize.X + MapStart.X * 2., MapStart.Y + MapSize.Y + 115.);
    auto* Fit = Tree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("PortalFit"));
    Fit->SetStretch(EStretch::ScaleToFit);
    FillScreen(Fit, 1, FMargin(24));
    auto* PanelBounds = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PortalPanelBounds"));
    PanelBounds->SetWidthOverride(PanelSize.X);
    PanelBounds->SetHeightOverride(PanelSize.Y);
    Fit->SetContent(PanelBounds);
    auto* FitSlot = CastChecked<UScaleBoxSlot>(PanelBounds->Slot);
    FitSlot->SetHorizontalAlignment(HAlign_Center);
    FitSlot->SetVerticalAlignment(VAlign_Center);
    auto* Panel = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("PortalPanel"));
    PanelBounds->SetContent(Panel);
    auto Place = [&](UWidget* Widget, FVector2D Position, FVector2D Size, int32 ZOrder = 0)
    {
        auto* Slot = Panel->AddChildToCanvas(Widget);
        Slot->SetPosition(Position);
        Slot->SetSize(Size);
        Slot->SetZOrder(ZOrder);
    };

    auto* PortalPaperImage = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IMG_PortalPaper"));
    PortalPaperImage->SetBrushFromTexture(PortalPaper());
    PortalPaperImage->SetVisibility(ESlateVisibility::HitTestInvisible);
    Place(PortalPaperImage, FVector2D::ZeroVector, PanelSize);
    auto* Title = PortalLabel(Tree, TEXT("TXT_MapTitle"), 36, true);
    Title->SetJustification(ETextJustify::Center);
    Place(Title, {MapStart.X, 24.}, {MapSize.X, 49.});
    auto* Help = PortalLabel(Tree, TEXT("TXT_MapHelp"), 19);
    Help->SetColorAndOpacity(PortalMutedInk);
    Help->SetJustification(ETextJustify::Center);
    Help->SetAutoWrapText(true);
    Place(Help, {MapStart.X + 45., 83.}, {MapSize.X - 90., 37.});
    auto* Status = PortalLabel(Tree, TEXT("TXT_MapStatus"), 17);
    Status->SetColorAndOpacity(FLinearColor::FromSRGBColor(FColor(138, 55, 77)));
    Place(Status, {MapStart.X, MapStart.Y + MapSize.Y + 73.}, {MapSize.X, 30.});

    auto* Host = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("AtlasHost"));
    auto* AtlasClass = LoadClass<UICAtlasMapView>(nullptr,
        TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_AtlasMapView.WBP_IC_AtlasMapView_C"));
    if (auto* Atlas = Tree->ConstructWidget<UICAtlasMapView>(AtlasClass, TEXT("PortalAtlasView")))
        Host->SetContent(Atlas);
    Host->SetClipping(EWidgetClipping::ClipToBounds);
    Place(Host, MapStart, MapSize, 8);

    auto* Selection = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("PortalSelection"));
    Selection->SetVisibility(ESlateVisibility::Collapsed);
    Place(Selection, {MapStart.X, MapStart.Y + MapSize.Y + 12.}, {MapSize.X, 54.}, 9);
    auto* SelectionLabel = PortalLabel(Tree, TEXT("TXT_PortalSelection"), 24, true);
    auto* CaptionSlot = Selection->AddChildToHorizontalBox(SelectionLabel);
    CaptionSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    CaptionSlot->SetVerticalAlignment(VAlign_Center);
    CaptionSlot->SetPadding(FMargin(0,0,20,0));
    auto* TravelLabel = PortalLabel(Tree, TEXT("TXT_PortalTravel"), 23, true);
    TravelLabel->SetText(ICText::Get(TEXT("Atlas_TravelAction")));
    auto* TravelSize = Tree->ConstructWidget<USizeBox>();
    TravelSize->SetMinDesiredWidth(195.f);
    TravelSize->SetContent(PortalButton(Tree, TEXT("BTN_PortalTravel"), TravelLabel, true));
    Selection->AddChildToHorizontalBox(TravelSize);

    auto* Destinations=Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("WarpDestinations"));
    Place(Destinations, {112., MapStart.Y + 34.}, {PanelSize.X - 224., MapSize.Y - 68.}, 5);
    for(int32 I=0;I<4;++I)
    {
        auto* Label = PortalLabel(Tree, FName(*FString::Printf(TEXT("TXT_Warp%d"),I)), 24, true);
        auto* Button = PortalButton(Tree, FName(*FString::Printf(TEXT("BTN_Warp%d"),I)), Label, I == 0);
        auto* S=Destinations->AddChildToVerticalBox(Button);S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));S->SetPadding(FMargin(0,6));
    }
    auto* Close = ICGameplayLayout::AddMenuClose(*Tree, *Panel, TEXT("BTN_MapClose"));
    auto* CloseSlot = CastChecked<UCanvasPanelSlot>(Close->Slot);
    CloseSlot->SetAnchors(FAnchors(1.f,0.f));
    CloseSlot->SetPosition({-47.,48.});
    CloseSlot->SetZOrder(10);
    auto* Confirm=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("WarpConfirm"));Confirm->SetBrushColor(FLinearColor(.032f,.022f,.057f,.66f));
    Confirm->SetHorizontalAlignment(HAlign_Center);Confirm->SetVerticalAlignment(VAlign_Center);FillScreen(Confirm, 40);
    auto* Card=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("WarpConfirmPaper"));
    Card->SetBrushFromTexture(PortalPaper());Card->SetPadding(FMargin(58,46));
    auto* CardSize=Tree->ConstructWidget<USizeBox>();CardSize->SetWidthOverride(650);CardSize->SetContent(Card);Confirm->SetContent(CardSize);
    auto* ConfirmContent=Tree->ConstructWidget<UVerticalBox>();Card->SetContent(ConfirmContent);
    auto* Question=PortalLabel(Tree,TEXT("TXT_WarpQuestion"),28,true);Question->SetJustification(ETextJustify::Center);Question->SetAutoWrapText(true);
    ConfirmContent->AddChildToVerticalBox(Question)->SetPadding(FMargin(0,8,0,17));
    auto* Error=PortalLabel(Tree,TEXT("TXT_WarpConfirmError"),18);Error->SetColorAndOpacity(FLinearColor::FromSRGBColor(FColor(138,55,77)));Error->SetJustification(ETextJustify::Center);Error->SetAutoWrapText(true);
    ConfirmContent->AddChildToVerticalBox(Error)->SetPadding(FMargin(0,0,0,12));
    auto* ConfirmButtons=Tree->ConstructWidget<UHorizontalBox>();ConfirmContent->AddChildToVerticalBox(ConfirmButtons);
    for(int32 I=0;I<2;++I)
    {
        auto* Label=PortalLabel(Tree, NAME_None, 23, true);
        Label->SetText(ICText::Get(I==0?TEXT("Menu_Confirm"):TEXT("Save_Cancel")));
        auto* Button=PortalButton(Tree,I==0?TEXT("BTN_WarpConfirm"):TEXT("BTN_WarpCancel"),Label);
        auto* S=ConfirmButtons->AddChildToHorizontalBox(Button);S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));S->SetPadding(FMargin(8));
    }
    Confirm->SetVisibility(ESlateVisibility::Collapsed);
    auto* Loading=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("MapLoading"));
    Loading->SetBrushColor(FLinearColor(.045f,.034f,.088f,1.f));FillScreen(Loading, 50);
    auto* LoadingCard = Tree->ConstructWidget<UBorder>();
    LoadingCard->SetBrushFromTexture(PortalPaper());
    LoadingCard->SetPadding(FMargin(90,52));
    auto* LoadingLabel=PortalLabel(Tree,TEXT("TXT_PortalLoading"),31,true);
    LoadingLabel->SetText(ICText::Get(TEXT("Atlas_TravelLoading")));
    LoadingLabel->SetJustification(ETextJustify::Center);
    LoadingCard->SetContent(LoadingLabel);
    Loading->SetHorizontalAlignment(HAlign_Center);
    Loading->SetVerticalAlignment(VAlign_Center);
    Loading->SetContent(LoadingCard);
    Loading->SetVisibility(ESlateVisibility::Collapsed);
}

}

void UICMapWidget::BuildLayout(UWidgetTree* Tree,bool Mini)
{
    if(!Mini){BuildWarpListLayout(Tree);return;}
    auto* Image = Tree->ConstructWidget<UICMapTextureImage>(UICMapTextureImage::StaticClass(), TEXT("IMG_Map"));
    Image->SetVisibility(ESlateVisibility::HitTestInvisible);
    Tree->RootWidget = Image;
}
void UICMapWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    bMinimap=bMinimap||GetClass()->GetName().Contains(TEXT("Minimap"));
    SetIsFocusable(!bMinimap);

    if (auto* Button=Cast<UButton>(GetWidgetFromName(TEXT("BTN_MapClose"))))
        Button->OnClicked.AddUniqueDynamic(this,&ThisClass::CloseMap);
    if (auto* Button=Cast<UButton>(GetWidgetFromName(TEXT("BTN_PortalTravel"))))
        Button->OnClicked.AddUniqueDynamic(this,&ThisClass::RequestSelectedTravel);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_WarpConfirm"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::ConfirmTravel);
    if(auto* B=Cast<UButton>(GetWidgetFromName(TEXT("BTN_WarpCancel"))))B->OnClicked.AddUniqueDynamic(this,&ThisClass::CancelTravelConfirmation);
    const FName Actions[]={TEXT("Portal0"),TEXT("Portal1"),TEXT("Portal2"),TEXT("Portal3")};
    for(int32 I=0;I<4;++I)if(auto* B=Cast<UButton>(GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_Warp%d"),I)))))
    {FScriptDelegate Click;Click.BindUFunction(this,Actions[I]);B->OnClicked.AddUnique(Click);}
    RefreshMap();RefreshLabels();
    if (bMinimap) RefreshMinimap();
}
void UICMapWidget::NativeConstruct()
{
    Super::NativeConstruct();
    // Nested HUD widgets may initialize before their owning player is assigned.
    RefreshMap();RefreshLabels();UpdateCanTick();
    if (bMinimap) RefreshMinimap();
    MountAtlasView();
    if(bMinimap&&!MinimapWheelInput&&FSlateApplication::IsInitialized())
    {
        MinimapWheelInput=MakeShared<FICMinimapWheelInput>(this);
        FSlateApplication::Get().RegisterInputPreProcessor(MinimapWheelInput,0);
    }
}
void UICMapWidget::NativeDestruct()
{
    if(MinimapWheelInput&&FSlateApplication::IsInitialized())FSlateApplication::Get().UnregisterInputPreProcessor(MinimapWheelInput);
    MinimapWheelInput.Reset();
    if(bTraveling)if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer()))PC->bInEvent=false;
    if (TravelDestination) ClearTravelPreparation();
    bTraveling=false;bConfirming=false;Super::NativeDestruct();
}

void UICMapWidget::MountAtlasView()
{
    if (bMinimap || !GetOwningPlayer()) return;
    auto* Host = Cast<USizeBox>(GetWidgetFromName(TEXT("AtlasHost")));
    if (!Host) return;
    const bool bAtlasSource = ICAtlas::RegionForWarp(SourcePortal) != nullptr;
    const FString WorldName = UGameplayStatics::GetCurrentLevelName(this, true);
    if (!bAtlasSource && (!SourcePortal.IsNone() || (WorldName != TEXT("L_NewOpenWorld") && WorldName != TEXT("L_NewOpenWorld_WP"))))
    {
        Host->SetVisibility(ESlateVisibility::Collapsed);
        return;
    }
    AtlasView = Cast<UICAtlasMapView>(Host->GetContent());
    if (!AtlasView) return;

    Host->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    AtlasView->SetVisibility(ESlateVisibility::Visible);
    if (auto* List = GetWidgetFromName(TEXT("WarpDestinations"))) List->SetVisibility(ESlateVisibility::Collapsed);
    TArray<FName> Loaded;
    for (const auto& Portal : Portals)
        if (Portal.IsValid()) Loaded.Add(Portal->GetEffectiveWarpID());
    AtlasView->Configure(SourcePortal, Loaded, bRevealSourcePortal);
    AtlasView->OnTravel.BindUObject(this, &ThisClass::ChooseAtlasPortal);
    AtlasView->OnRegionChanged.BindUObject(this, &ThisClass::OnAtlasSelectionChanged);
    if (auto* Selection = GetWidgetFromName(TEXT("PortalSelection")))
        Selection->SetVisibility(bAtlasSource ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
    RefreshLabels();
}

void UICMapWidget::ChooseAtlasPortal(FName ID)
{
    if (!RequestTravel(ID))
    {
        Status = ICText::Get(TEXT("Atlas_TravelUnavailable"));
        RefreshLabels();
    }
}

void UICMapWidget::RequestSelectedTravel()
{
    if (AtlasView && AtlasView->CanTravelToSelection()) ChooseAtlasPortal(AtlasView->SelectedWarp());
}

void UICMapWidget::OnAtlasSelectionChanged()
{
    Status = FText::GetEmpty();
    RefreshLabels();
}

void UICMapWidget::RefreshAtlasSelection()
{
    if (!AtlasView || SourcePortal.IsNone()) return;
    const FName Selected = AtlasView->SelectedWarp();
    const bool bCanTravel = AtlasView->CanTravelToSelection();
    if (auto* Label = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_PortalSelection"))))
    {
        if (Selected.IsNone())
            Label->SetText(ICText::Get(TEXT("Atlas_DestinationPrompt")));
        else
        {
            const FText State = ICText::Get(Selected == SourcePortal ? TEXT("Atlas_YouAreHere") :
                bCanTravel ? TEXT("Atlas_DestinationReady") : TEXT("Atlas_TravelUnavailable"));
            Label->SetText(FText::Format(INVTEXT("{0}  ·  {1}"), DestinationName(Selected), State));
        }
    }
    if (auto* Action = GetWidgetFromName(TEXT("BTN_PortalTravel"))) Action->SetIsEnabled(bCanTravel && !bConfirming && !bTraveling);
}
void UICMapWidget::RefreshMap()
{
    if(MapTable.IsNull())MapTable=TSoftObjectPtr<UDataTable>(FSoftObjectPath(TEXT("/Game/IsekaiClass/Data/DataTable/World/DT_IC_Map.DT_IC_Map")));
    if(PresentationTable.IsNull())PresentationTable=TSoftObjectPtr<UDataTable>(FSoftObjectPath(TEXT("/Game/IsekaiClass/Data/DataTable/Settings/DT_IC_MapPresentation.DT_IC_MapPresentation")));
    if(auto* T=PresentationTable.LoadSynchronous())if(auto* R=T->FindRow<FICMapPresentationRow>(TEXT("Default"),TEXT("Map"),false))Rules=*R;
    const FICMapRow* MapRow=nullptr;
    ActiveLevelMap=NAME_None;
    FString MapName = UGameplayStatics::GetCurrentLevelName(this,true);
    if (MapName == TEXT("L_NewOpenWorld_WP")) MapName = TEXT("L_NewOpenWorld");
    const FName LevelName(*MapName);
    if(auto* T=LevelMapTable.LoadSynchronous())
        if(const auto* R=T->FindRow<FICMapRow>(LevelName,TEXT("Level map"),false);R&&!R->Layers.IsEmpty())
        {MapRow=R;ActiveLevelMap=LevelName;}
    if(!MapRow)if(auto* T=MapTable.LoadSynchronous())MapRow=T->FindRow<FICMapRow>(Rules.MapID,TEXT("Map"),false);
    Layer=FICMapLayerDefinition();TerrainLayers.Reset();MapTexture=nullptr;MapMinimumZoom=1.;MapMaximumZoom=4.;
    DefaultMapRegion = MapRow ? MapRow->RegionID : NAME_None;
    if(MapRow&&!MapRow->Layers.IsEmpty())
    {
        Layer=MapRow->Layers[0];MapTexture=Layer.MapTexture.LoadSynchronous();
        if(bMinimap)TerrainLayers=MapRow->Layers;
        MapMinimumZoom=FMath::Max(1.,MapRow->MinimumZoom);MapMaximumZoom=FMath::Max(MapMinimumZoom,MapRow->MaximumZoom);
    }
    RefreshPortals();
    SelectedPortal=FMath::Clamp(SelectedPortal,0,FMath::Max(0,Portals.Num()-1));
    Monsters.Reset();
    if (bMinimap) RefreshMinimapMonsters();
    if(!bRegistered&&Rules.bUnlockPlacedPortals)if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer());PC&&PC->bCreated&&PC->GetWorldState())
    {
        auto Next=PC->GetWorldState()->ExportState();bool Changed=false;
        for(const auto& P:Portals)if(P.IsValid()&&P->AtlasRegionID.IsNone()&&!Next.UnlockedWarps.Contains(P->WarpID)){Next.UnlockedWarps.Add(P->WarpID);Changed=true;}
        bRegistered=!Changed||PC->GetWorldState()->ApplyWorldProgress(Next);
    }
}
void UICMapWidget::RefreshPortals()
{
    Portals.Reset();
    MinimapLegacyPortalRegions.Reset();
    auto* World = GetWorld();
    if (!World) return;

    const bool bLegacyPortalList = !bMinimap && !SourcePortal.IsNone() && !ICAtlas::RegionForWarp(SourcePortal);
    auto* Instance = GetGameInstance();
    auto* Definitions = bMinimap && Instance ? Instance->GetSubsystem<UICDefinitionSubsystem>() : nullptr;
    for (TActorIterator<AICWarpStone> It(World); It; ++It)
    {
        const FName ID = It->GetEffectiveWarpID();
        if (ID.IsNone() || (bLegacyPortalList && !It->AtlasRegionID.IsNone())) continue;
        Portals.Add(*It);
        if (Definitions && It->AtlasRegionID.IsNone())
        {
            FICDefinitionResult Lookup;
            if (const auto* Row = Definitions->Find<FICWarpRow>(ID, Lookup); Row && !Row->bDeprecated)
                MinimapLegacyPortalRegions.Add(ID, Row->RegionID);
        }
    }
    Portals.Sort([](const auto& A, const auto& B) { return A->GetEffectiveWarpID().LexicalLess(B->GetEffectiveWarpID()); });
    if (AtlasView)
    {
        TArray<FName> Loaded;
        for (const auto& Portal : Portals)
            Loaded.Add(Portal->GetEffectiveWarpID());
        AtlasView->SetDestinations(Loaded);
        AtlasView->RefreshDiscovery();
    }
}

TOptional<FVector2D> UICMapWidget::FindNearestPortalOffset(FVector2D From, FName RegionID) const
{
    if (RegionID.IsNone()) return {};

    TOptional<FVector2D> Nearest;
    double NearestDistanceSquared = TNumericLimits<double>::Max();
    for (const auto& Entry : Portals)
    {
        const auto* Portal = Entry.Get();
        if (!Portal || Portal->IsHidden()) continue;
        const FName PortalRegion = Portal->AtlasRegionID.IsNone()
            ? MinimapLegacyPortalRegions.FindRef(Portal->WarpID) : Portal->AtlasRegionID;
        if (PortalRegion != RegionID) continue;

        const FVector2D Offset = FVector2D(Portal->GetActorLocation()) - From;
        const double DistanceSquared = Offset.SizeSquared();
        if (DistanceSquared < NearestDistanceSquared)
        {
            Nearest = Offset;
            NearestDistanceSquared = DistanceSquared;
        }
    }
    return Nearest;
}

void UICMapWidget::RefreshMinimapMonsters()
{
    Monsters.Reset();
    TreasureChests.Reset();
    if (UWorld* World = GetWorld())
    {
        for (TActorIterator<AICEnemyBase> It(World); It; ++It) Monsters.Add(*It);
        for (TActorIterator<AICTreasureChest> It(World); It; ++It)
            if (ICAtlas::Chest(It->ChestID)) TreasureChests.Add(*It);
    }
}
FText UICMapWidget::DestinationName(FName ID) const
{
    if (const auto* Region = ICAtlas::RegionForWarp(ID)) return Region->GetDisplayName();
    if(auto* GI=GetGameInstance())if(auto* D=GI->GetSubsystem<UICDefinitionSubsystem>())
    {
        FICDefinitionResult Result;
        if(const auto* Row=D->Find<FICWarpRow>(ID,Result);Row&&!Row->NameKey.IsEmpty())
            return Local(FText::FromStringTable(TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Definitions.ST_IC_Definitions"),Row->NameKey));
    }
    return FText::FromName(ID);
}
void UICMapWidget::RefreshLabels()
{
    if(bMinimap)return;
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());
    const auto* Player=PC?Cast<AICPlayerCharacter>(PC->GetPawn()):nullptr;
    const int32 PlayerGold=PC&&PC->GetWorldState()?PC->GetWorldState()->ExportState().Gold:0;
    if(auto* T=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_MapTitle"))))T->SetText(ICText::Get(TEXT("Atlas_PortalTitle")));
    if(auto* T=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_MapHelp"))))
        T->SetText(FText::Format(Local(NSLOCTEXT("ICMap","WarpListHelp","목적지 클릭 / ↑↓ 선택 · 확인  |  이동 {0}G · 보유 {1}G\n잠긴 목적지는 현장의 워프돌과 상호작용하면 열립니다.")),Rules.TravelCostGold,PlayerGold));
    if (AtlasView)
    {
        if (auto* Title = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_MapTitle"))))
            Title->SetText(ICText::Get(SourcePortal.IsNone() ? TEXT("Atlas_WorldMap") : TEXT("Atlas_PortalTitle")));
        if (auto* Help = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_MapHelp"))))
            Help->SetText(SourcePortal.IsNone() ? Local(NSLOCTEXT("ICAtlas", "ReadHelp", "지역 이름이나 지형을 눌러 확대하세요.")) :
                ICText::Get(TEXT("Atlas_TravelHelp")));
        RefreshAtlasSelection();
    }
    for(const auto* Name:{TEXT("TXT_MapStatus"),TEXT("TXT_WarpConfirmError")})
        if(auto* T=Cast<UTextBlock>(GetWidgetFromName(Name)))T->SetText(Status);
    for(int32 I=0;I<4;++I)
    {
        auto* Portal=Portals.IsValidIndex(I)?Portals[I].Get():nullptr;
        auto* Button=Cast<UButton>(GetWidgetFromName(FName(*FString::Printf(TEXT("BTN_Warp%d"),I))));
        if(Button)Button->SetVisibility(Portal?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
        if(!Portal)continue;
        const bool Unlocked=Player&&Player->PartyWarp&&Player->PartyWarp->IsWarpUnlocked(Portal->GetEffectiveWarpID());
        if(Button)
        {
            Button->SetIsEnabled(Unlocked&&!bConfirming&&!bTraveling);
            ICUITheme::SetSelected(Button, I==SelectedPortal);
        }
        if(auto* T=Cast<UTextBlock>(GetWidgetFromName(FName(*FString::Printf(TEXT("TXT_Warp%d"),I)))))
        {
            T->SetText(FText::Format(NSLOCTEXT("ICMap","DestinationLabel","{0}\n{1}"),DestinationName(Portal->GetEffectiveWarpID()),Local(Unlocked?NSLOCTEXT("ICMap","Available","이동 가능"):NSLOCTEXT("ICMap","LockedVisit","잠김 · 워프돌에서 활성화"))));
            T->SetColorAndOpacity(Unlocked?PortalInk:PortalMutedInk);
        }
    }
    if(bConfirming)
    {
        const FText Name=DestinationName(PendingWarp);const FString String=Name.ToString();
        const TCHAR Last=String.IsEmpty()?0:String[String.Len()-1];
        const int32 Final=Last>=0xac00&&Last<=0xd7a3?(Last-0xac00)%28:0;
        const FText Particle=UICGameUserSettings::Get()->LanguageIndex==0?FText::AsCultureInvariant(Final!=0&&Final!=8?TEXT("으로"):TEXT("로")):FText::GetEmpty();
        if(auto* T=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_WarpQuestion"))))
            T->SetText(FText::Format(ICFrontendLayout::Text(TEXT("Atlas_ConfirmDestination")),Name,Particle));
        ICUITheme::SetSelected(Cast<UButton>(GetWidgetFromName(TEXT("BTN_WarpConfirm"))),bConfirmSelected);
        ICUITheme::SetSelected(Cast<UButton>(GetWidgetFromName(TEXT("BTN_WarpCancel"))),!bConfirmSelected);
    }
}
FVector2D UICMapWidget::WorldToMapUV(FVector P) const
{
    const FVector2D D=FVector2D(P.X,P.Y)-Layer.WorldOriginCm;
    return Layer.MapOriginUV+FVector2D(FVector2D::DotProduct(D,Layer.WorldAxisU)/FMath::Max(1.,Layer.WorldCmPerUV.X),FVector2D::DotProduct(D,Layer.WorldAxisV)/FMath::Max(1.,Layer.WorldCmPerUV.Y));
}
namespace
{
int32 CountValidActors(const TArray<TWeakObjectPtr<AActor>>& Actors)
{int32 Count=0;for(const auto& Actor:Actors)if(Actor.IsValid())++Count;return Count;}
}
int32 UICMapWidget::GetTrackedMonsterCount() const{return CountValidActors(Monsters);}
FVector2D UICMapWidget::MinimapDisplayUV(FVector2D MapUV,FVector2D CenterUV,float Zoom)
{return FVector2D(.5,.5)+(MapUV-CenterUV)*FMath::Max(1.f,Zoom);}
float UICMapWidget::MinimapOpacity(FVector2D UV)
{
    const double X=FMath::Abs(UV.X*2-1),Y=FMath::Abs(UV.Y*2-1);
    return FMath::Square(FMath::Clamp(1.-X*X,0.,1.))*FMath::Square(FMath::Clamp(1.-Y*Y,0.,1.));
}
void UICMapWidget::RefreshVisuals(const FGeometry& G)
{
    if (bMinimap)
    {
        RefreshMinimap();
        return;
    }
}

int32 UICMapWidget::FindTerrainLayer(const TArray<FICMapLayerDefinition>& Layers, FVector2D Position, double ViewWidthCm)
{
    int32 Best = INDEX_NONE;
    double BestArea = TNumericLimits<double>::Max(), BestDistance = TNumericLimits<double>::Max();
    // Require the whole circular view to fit. The world overview covers gaps and
    // border crossings, while the smaller regional captures retain local detail.
    const double Radius = ViewWidthCm * .5;
    for (int32 I = 0; I < Layers.Num(); ++I)
    {
        const auto& Candidate = Layers[I];
        if (Candidate.MapTexture.IsNull() || Position.X-Radius < Candidate.WorldBoundsMinCm.X
            || Position.Y-Radius < Candidate.WorldBoundsMinCm.Y || Position.X+Radius > Candidate.WorldBoundsMaxCm.X
            || Position.Y+Radius > Candidate.WorldBoundsMaxCm.Y) continue;
        const double Area = Candidate.WorldCmPerUV.X * Candidate.WorldCmPerUV.Y;
        const double Distance = FVector2D::DistSquared(Position, (Candidate.WorldBoundsMinCm + Candidate.WorldBoundsMaxCm) * .5);
        if (Area < BestArea || (FMath::IsNearlyEqual(Area,BestArea) && Distance < BestDistance))
        { Best=I; BestArea=Area; BestDistance=Distance; }
    }
    return Best == INDEX_NONE && !Layers.IsEmpty() ? 0 : Best;
}

const FICMapRow* UICMapWidget::GetTerrainLevel(FName LevelName)
{
    if (LevelName == TEXT("L_NewOpenWorld_WP")) LevelName = TEXT("L_NewOpenWorld");
    const auto* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/IsekaiClass/UI/Map/DT_IC_MinimapLevelMap.DT_IC_MinimapLevelMap"));
    return Table ? Table->FindRow<FICMapRow>(LevelName, TEXT("Minimap terrain"), false) : nullptr;
}

FName UICMapWidget::GetTerrainRegion(FName LevelName, FVector2D Position)
{
    const auto* Map = GetTerrainLevel(LevelName);
    if (!Map) return NAME_None;

    FName Region = Map->RegionID;
    double Closest = TNumericLimits<double>::Max();
    // Regional captures overlap. The nearest capture center wins within the overlap.
    for (const FICMapLayerDefinition& Layer : Map->Layers)
    {
        if (Layer.RegionID.IsNone() || Position.X < Layer.WorldBoundsMinCm.X || Position.X > Layer.WorldBoundsMaxCm.X
            || Position.Y < Layer.WorldBoundsMinCm.Y || Position.Y > Layer.WorldBoundsMaxCm.Y) continue;
        const double Distance = FVector2D::DistSquared(Position, Layer.WorldOriginCm);
        if (Distance < Closest)
        {
            Closest = Distance;
            Region = Layer.RegionID;
        }
    }
    return Region;
}

FName UICMapWidget::GetMinimapRegion() const
{
    const auto* PC = GetOwningPlayer();
    const APawn* Pawn = PC ? PC->GetPawn<APawn>() : nullptr;
    if (!Pawn) return NAME_None;
    const int32 Index = FindTerrainLayer(TerrainLayers, FVector2D(Pawn->GetActorLocation()), 0.);
    return TerrainLayers.IsValidIndex(Index) && !TerrainLayers[Index].RegionID.IsNone()
        ? TerrainLayers[Index].RegionID : DefaultMapRegion;
}

void UICMapWidget::RefreshMinimap()
{
    auto* Image = Cast<UICMapTextureImage>(GetWidgetFromName(TEXT("IMG_Map")));
    if (!Image) return;
    const double Zoom = FMath::Clamp(double(MinimapZoom), MapMinimumZoom, MapMaximumZoom);
    const auto* PC = GetOwningPlayer();
    const auto* Player = PC ? Cast<AICPlayerCharacter>(PC->GetPawn()) : nullptr;
    if (Player && !TerrainLayers.IsEmpty())
    {
        const int32 Index=FindTerrainLayer(TerrainLayers,FVector2D(Player->GetActorLocation()),65000./Zoom);
        if(TerrainLayers.IsValidIndex(Index) && Layer.MapTexture!=TerrainLayers[Index].MapTexture)
        {Layer=TerrainLayers[Index];MapTexture=Layer.MapTexture.LoadSynchronous();}
    }
    Image->SetTexture(MapTexture);
    FICMinimapView View;
    View.WidthCm = FMath::Max(1., FMath::Min3(65000., Layer.WorldCmPerUV.X, Layer.WorldCmPerUV.Y)) / Zoom;
    if (Player)
    {
        const FVector Location = Player->GetActorLocation();
        const double Heading = PC->GetControlRotation().Yaw;
        const FVector Forward = FRotator(0, Heading, 0).Vector();
        View.Forward = FVector2D(Forward);
        View.PlayerAngle = FRotator::NormalizeAxis(Player->GetActorRotation().Yaw - Heading);
        MinimapCenterUV = WorldToMapUV(Location);
        if (const auto Offset = FindNearestPortalOffset(FVector2D(Location), GetMinimapRegion()); Offset && !Offset->IsNearlyZero())
            View.PortalDirection = View.ProjectOffset(Offset->GetSafeNormal() * View.WidthCm);

        const auto AddMarker = [&View, &Location](FVector WorldLocation, EICMinimapMarker Type, double Limit)
        {
            const FVector2D Offset = View.ProjectOffset(FVector2D(WorldLocation - Location));
            if (Offset.SizeSquared() <= FMath::Square(Limit))
                View.Markers.Add({Offset, Type});
        };
        for (const auto& Entry : Monsters)
        {
            const auto* Enemy = Cast<AICEnemyBase>(Entry.Get());
            if (!Enemy || !Enemy->GetICAbilitySystem() || !Enemy->GetICAbilitySystem()->IsAlive()) continue;
            const bool bBoss = Enemy->GetMonsterDefinition().Kind != EICMonsterKind::Normal;
            AddMarker(Enemy->GetActorLocation(), bBoss ? EICMinimapMarker::Boss : EICMinimapMarker::Monster, bBoss ? .435 : .475);
        }
        for (const auto& Entry : TreasureChests)
        {
            const auto* Chest = Cast<AICTreasureChest>(Entry.Get());
            if (!Chest || Chest->IsOpened() || Chest->IsHidden()) continue;
            const auto Type = Chest->GetTreasureType();
            AddMarker(Chest->GetActorLocation(), Type == EICTreasureType::B ? EICMinimapMarker::RecipeChest :
                Type == EICTreasureType::A ? EICMinimapMarker::ItemChest : EICMinimapMarker::GrowthChest, .435);
        }
        if (Player->QuestGuide)
            if (const auto& Target = Player->QuestGuide->GetGuidedTargetLocation(); Target)
            {
                FVector2D Offset = View.ProjectOffset(FVector2D(*Target - Location));
                if (Offset.SizeSquared() > FMath::Square(.4)) Offset = Offset.GetSafeNormal() * .4;
                View.Markers.Add({Offset,EICMinimapMarker::Quest});
            }

        View.Markers.StableSort([](const FICMinimapMarker& A, const FICMinimapMarker& B) { return A.Type < B.Type; });
    }
    View.CenterUV = MinimapCenterUV;
    const FVector2D OriginUV = WorldToMapUV(FVector::ZeroVector);
    View.RightUV = WorldToMapUV(FVector(-View.Forward.Y, View.Forward.X, 0) * View.WidthCm) - OriginUV;
    View.DownUV = WorldToMapUV(FVector(-View.Forward.X, -View.Forward.Y, 0) * View.WidthCm) - OriginUV;
    Image->SetMinimapView(MoveTemp(View));
}
void UICMapWidget::ChoosePortal(int32 Index)
{if(Portals.IsValidIndex(Index)&&Portals[Index].IsValid()){SelectedPortal=Index;RequestTravel(Portals[Index]->GetEffectiveWarpID());}}
void UICMapWidget::Portal0(){ChoosePortal(0);}
void UICMapWidget::Portal1(){ChoosePortal(1);}
void UICMapWidget::Portal2(){ChoosePortal(2);}
void UICMapWidget::Portal3(){ChoosePortal(3);}
bool UICMapWidget::RequestTravel(FName ID)
{
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());auto* Player=PC?Cast<AICPlayerCharacter>(PC->GetPawn()):nullptr;
    if(bMinimap||bConfirming||bTraveling||(!GetParent()&&!IsInViewport())||!PC||!Player||!Player->PartyWarp||!PC->bCreated||PC->IsDead()||PC->bInCombat||PC->bInDialogue||PC->bInEvent||PC->Menu!=TEXT("Map")||(Player->LifeActions&&(Player->LifeActions->IsWorking()||Player->LifeActions->IsSleeping())))return false;
    if (AtlasView && (SourcePortal.IsNone() || ID == SourcePortal || !ICAtlas::RegionForWarp(ID))) return false;
    const int32 Index=Portals.IndexOfByPredicate([ID](const auto& P){return P.IsValid()&&P->GetEffectiveWarpID()==ID;});
    if(Index==INDEX_NONE||!Player->PartyWarp->IsWarpUnlocked(ID))return false;
    PendingWarp=ID;SelectedPortal=Index;bConfirming=true;bConfirmSelected=true;Status=FText::GetEmpty();
    TravelDestination = Player->PartyWarp->PrepareDestination(ID);
    if(auto* W=GetWidgetFromName(TEXT("WarpConfirm")))W->SetVisibility(ESlateVisibility::Visible);
    RefreshLabels();SetUserFocus(PC);return true;
}
void UICMapWidget::CancelTravelConfirmation()
{
    if(!bConfirming)return;
    ClearTravelPreparation();
    bConfirming=false;PendingWarp=NAME_None;Status=FText::GetEmpty();
    if(auto* W=GetWidgetFromName(TEXT("WarpConfirm")))W->SetVisibility(ESlateVisibility::Collapsed);
    RefreshLabels();SetUserFocus(GetOwningPlayer());
}
void UICMapWidget::ConfirmTravel()
{
    if(!bConfirming)return;
    if(BeginTravel(PendingWarp))
    {
        bConfirming=false;
        if(auto* W=GetWidgetFromName(TEXT("WarpConfirm")))W->SetVisibility(ESlateVisibility::Collapsed);
        RefreshLabels();
    }
    else if(Status.IsEmpty())
    {Status=ICText::Get(TEXT("Atlas_TravelUnavailable"));RefreshLabels();}
}
bool UICMapWidget::BeginTravel(FName ID)
{
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());auto* Player=PC?Cast<AICPlayerCharacter>(PC->GetPawn()):nullptr;
    if(bMinimap||bTraveling||(!GetParent()&&!IsInViewport())||!PC||!Player||!Player->PartyWarp||!PC->bCreated||PC->IsDead()||PC->bInCombat||PC->bInDialogue||PC->bInEvent||PC->Menu!=TEXT("Map")||(Player->LifeActions&&(Player->LifeActions->IsWorking()||Player->LifeActions->IsSleeping())))return false;
    if (AtlasView && (SourcePortal.IsNone() || ID == SourcePortal || !ICAtlas::RegionForWarp(ID))) return false;
    if(!Portals.ContainsByPredicate([ID](const auto& P){return P.IsValid()&&P->GetEffectiveWarpID()==ID;}))return false;
    FString Reason;if(!Player->PartyWarp->CanWarp(ID,Rules.TravelCostGold,Reason)){Status=Local(FText::FromString(Reason));RefreshLabels();return false;}
    if (!TravelDestination) TravelDestination = Player->PartyWarp->PrepareDestination(ID);
    if (GetWorld()->IsPartitionedWorld() && !TravelDestination) return false;
    // 확인 중에는 패키지를 준비하고, 확정 후에만 도착지의 충돌과 액터를 활성화합니다.
    if (TravelDestination) TravelDestination->ActivateForArrival();
    PendingWarp=ID;bTraveling=true;bMoved=false;TravelElapsed=0;PC->bInEvent=true;Player->GetCharacterMovement()->StopMovementImmediately();
    TravelStartedAt = FPlatformTime::Seconds();
    if (TravelDestination)
        if (auto* LocalPlayer = GetOwningLocalPlayer())
            LocalPlayer->GetSubsystem<UICUIManagerSubsystem>()->SetScreenPreparingWorld(this, true);
    if(auto* W=GetWidgetFromName(TEXT("MapLoading")))W->SetVisibility(ESlateVisibility::Visible);return true;
}

void UICMapWidget::ClearTravelPreparation()
{
    TravelDestination.Reset();
    if (auto* LocalPlayer = GetOwningLocalPlayer())
        if (auto* UI = LocalPlayer->GetSubsystem<UICUIManagerSubsystem>()) UI->SetScreenPreparingWorld(this, false);
}

void UICMapWidget::NativeTick(const FGeometry& G,float Delta)
{
    Super::NativeTick(G,Delta);RefreshElapsed+=Delta;
    if(RefreshElapsed>.5f)
    {
        RefreshElapsed=0;
        if (bMinimap && (bRegistered || !Rules.bUnlockPlacedPortals))
        {
            RefreshPortals();
            RefreshMinimapMonsters();
        }
        else { RefreshMap(); RefreshLabels(); }
    }
    RefreshVisuals(G);
    if(!bTraveling)return;
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());auto* Player=PC?Cast<AICPlayerCharacter>(PC->GetPawn()):nullptr;
    const double Now = FPlatformTime::Seconds();
    TravelElapsed = static_cast<float>(Now - TravelStartedAt);
    const float Duration=FMath::Max(.3f,Rules.LoadingSeconds);
    if(!bMoved&&TravelElapsed>=Duration*.6f)
    {
        const bool bCanMove = PC && Player && !PC->IsDead() && !PC->bInCombat && Player->PartyWarp;
        const bool bReady = !TravelDestination || TravelDestination->IsReady();
        if (bCanMove && !bReady && TravelElapsed < 45.f) return;
        FString Reason = ICText::Get(TEXT("Warp_PreparationFailed")).ToString();
        const bool bWarped = bCanMove && bReady && (TravelDestination
            ? Player->PartyWarp->WarpPartyPrepared(PendingWarp, Rules.TravelCostGold, Reason)
            : Player->PartyWarp->WarpParty(PendingWarp, Rules.TravelCostGold, Reason));
        if (!bWarped)
        {
            ClearTravelPreparation();
            bTraveling=false;if(PC)PC->bInEvent=false;Status=Local(FText::FromString(Reason));
            if(auto* W=GetWidgetFromName(TEXT("MapLoading")))W->SetVisibility(ESlateVisibility::Collapsed);RefreshLabels();return;
        }
        bMoved=true;TravelMovedAt=Now;
    }
    if (bMoved && TravelElapsed >= Duration && Now - TravelMovedAt >= .35)
    {
        ClearTravelPreparation();
        bTraveling=false;
        if (PC) { PC->bInEvent=false;PC->SetMenu(TEXT(""));PC->AutoSavePlayer(); }
    }
}
void UICMapWidget::CloseMap()
{
    if(bConfirming){CancelTravelConfirmation();return;}
    if(!bTraveling)if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer()))PC->SetMenu(TEXT(""));
}
bool UICMapWidget::HandleMinimapWheel(const FPointerEvent& Event)
{
    auto* PC=Cast<AICPlayerController>(GetOwningPlayer());
    const float Delta=Event.GetWheelDelta();
    if(!Event.IsAltDown()||Event.IsControlDown()||Event.IsCommandDown()||!FMath::IsFinite(Delta)||FMath::IsNearlyZero(Delta)||
        !bMinimap||!IsVisible()||!GetIsEnabled()||!PC||!PC->IsLocalController()||!PC->bCreated||!PC->GetPawn()||
        PC->IsDead()||PC->IsPaused()||!PC->Menu.IsEmpty()||PC->bInEvent||PC->bInDialogue||bTraveling||bConfirming)return false;
    const double Current=FMath::Clamp(double(MinimapZoom),MapMinimumZoom,MapMaximumZoom);
    MinimapZoom=static_cast<float>(FMath::Clamp(Current*FMath::Pow(1.25,FMath::Clamp(double(Delta),-32.,32.)),MapMinimumZoom,MapMaximumZoom));
    RefreshVisuals(GetPaintSpaceGeometry());
    // Consume even at the limit, so an extra wheel notch cannot move the camera.
    return true;
}

FReply UICMapWidget::NativeOnMouseButtonDown(const FGeometry& G,const FPointerEvent& Event)
{
    if(Event.GetEffectingButton()!=EKeys::LeftMouseButton)return Super::NativeOnMouseButtonDown(G,Event);
    if(bTraveling||bConfirming)return FReply::Handled();
    if(bMinimap){if(auto* PC=Cast<AICPlayerController>(GetOwningPlayer());PC&&PC->bCreated&&!PC->bInEvent)PC->SetMenu(TEXT("Map"));return FReply::Handled();}
    return Super::NativeOnMouseButtonDown(G,Event);
}
FReply UICMapWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& Event)
{
    if(bMinimap)return Super::NativeOnPreviewKeyDown(G,Event);
    if(bTraveling)return FReply::Handled();
    const FKey Key=UICGameUserSettings::MenuKey(Event.GetKey());
    if(bConfirming)
    {
        if(Event.IsRepeat())return FReply::Handled();
        if(Key==EKeys::Escape||Key==EKeys::M||Key==EKeys::Gamepad_Special_Left){CancelTravelConfirmation();return FReply::Handled();}
        if(Key==EKeys::Left||Key==EKeys::Right||Key==EKeys::A||Key==EKeys::D||Key==EKeys::Up||Key==EKeys::Down||Key==EKeys::Tab)
        {bConfirmSelected=!bConfirmSelected;RefreshLabels();return FReply::Handled();}
        if(Key==EKeys::G||Key==EKeys::F||Key==EKeys::Enter||Key==EKeys::SpaceBar){if(bConfirmSelected)ConfirmTravel();else CancelTravelConfirmation();return FReply::Handled();}
        return FReply::Handled();
    }
    if(AtlasView&&AtlasView->HandleNavigation(Key,Event.IsRepeat()))return FReply::Handled();
    if(Key==EKeys::Escape||Key==EKeys::M||Key==EKeys::Gamepad_Special_Left){if(!Event.IsRepeat())CloseMap();return FReply::Handled();}
    if(AtlasView)return Super::NativeOnPreviewKeyDown(G,Event);
    if(Key==EKeys::W||Key==EKeys::S||Key==EKeys::A||Key==EKeys::D||Key==EKeys::Left||Key==EKeys::Right||Key==EKeys::Up||Key==EKeys::Down)
    {if(!Portals.IsEmpty())SelectedPortal=(SelectedPortal+((Key==EKeys::W||Key==EKeys::A||Key==EKeys::Left||Key==EKeys::Up)?Portals.Num()-1:1))%Portals.Num();RefreshLabels();return FReply::Handled();}
    if((Key==EKeys::G||Key==EKeys::F||Key==EKeys::Enter)||Key==EKeys::SpaceBar){if(!Event.IsRepeat()&&Portals.IsValidIndex(SelectedPortal)&&Portals[SelectedPortal].IsValid())RequestTravel(Portals[SelectedPortal]->WarpID);return FReply::Handled();}
    return Super::NativeOnPreviewKeyDown(G,Event);
}
