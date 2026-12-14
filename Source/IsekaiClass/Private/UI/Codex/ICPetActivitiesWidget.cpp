// 펫 사육과 활동의 목록 및 동작을 보여 주는 화면입니다.
// 선택한 펫이나 슬롯에 관한 동작을 실제 펫 활동 시스템에 전달합니다.

#include "UI/Codex/ICPetActivitiesWidget.h"
#include "Life/Crafting/ICPetEssenceCombiner.h"
#include "Core/Controller/ICPlayerController.h"
#include "Codex/ICPetFence.h"
#include "EngineUtils.h"
#include "Components/Image.h"
#include "Animation/AnimSequence.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemy/ICMonsterPresentation.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "PreviewScene.h"
#include "Rendering/SkeletalMeshRenderData.h"

#include "Blueprint/WidgetTree.h"
#include "Codex/ICCodexSubsystem.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/BorderSlot.h"
#include "Components/ButtonSlot.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Texture2D.h"
#include "UI/Codex/ICCodexMenuWidget.h"
#include "UI/Framework/ICUITheme.h"
#include "UI/Framework/ICWidgetTemplates.h"
#include "UI/Gameplay/ICGameplayLayout.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "UI/Gameplay/ICQuickSlotsWidget.h"
#include "Data/Text/ICLocalization.h"
#include "Engine/LocalPlayer.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Time/ICTimeSubsystem.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Framework/ICText.h"
#include "UI/Management/ICUIManagerSubsystem.h"
#include "World/ICAtlasCatalog.h"
#include "World/State/ICWorldStateSubsystem.h"

class FICPetPortraitScene
{
public:
    FICPetPortraitScene()
        : Scene(FPreviewScene::ConstructionValues().SetEditor(false).SetTransactional(false)
            .SetCreatePhysicsScene(false).SetForceMipsResident(false)
            .SetLightRotation(FRotator(-40.,-160.,0.)).SetLightBrightness(2.4f))
    {
        Mesh=NewObject<USkeletalMeshComponent>(Scene.GetWorld());
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(false);
        Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        Scene.AddComponent(Mesh,FTransform::Identity);

        auto* Fill=NewObject<UDirectionalLightComponent>(Scene.GetWorld());
        Fill->SetMobility(EComponentMobility::Movable);
        Fill->SetIntensity(1.1f);
        Fill->SetCastShadows(false);
        Scene.AddComponent(Fill,FTransform(FRotator(-12.,140.,0.)));

        Camera=NewObject<USceneCaptureComponent2D>(Scene.GetWorld());
        Camera->ProjectionType=ECameraProjectionMode::Orthographic;
        Camera->CaptureSource=SCS_SceneColorHDR;
        Camera->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
        Camera->ShowOnlyComponent(Mesh);
        Camera->bCaptureEveryFrame=false;
        Camera->bCaptureOnMovement=false;
        Camera->bUseRayTracingIfEnabled=false;
        Camera->ShowFlags.SetAtmosphere(false);
        Camera->ShowFlags.SetFog(false);
        Camera->ShowFlags.SetMotionBlur(false);
        Camera->ShowFlags.SetTemporalAA(false);
        Scene.AddComponent(Camera,FTransform::Identity);
    }

    UTextureRenderTarget2D* Capture(const FICMonsterRow& Pet, const FICPetIndividual* Individual,
        const UICPetActivitySubsystem& Activities, UObject* Outer)
    {
        if (!ICMonsterPresentation::ConfigurePetMesh(*Mesh,Pet)) return nullptr;
        if (Individual) Activities.ApplyAppearance(*Mesh,*Individual);
        // Use a fixed idle pose so the roster and detail use the same portrait.
        Mesh->PlayAnimation(Pet.IdleAnimation.LoadSynchronous(),false);
        Mesh->SetPosition(0.f,false);
        Mesh->TickAnimation(0.f,false);
        Mesh->RefreshBoneTransforms();

        const auto Bounds=ICMonsterPresentation::VisualBounds(Mesh);
        const FVector Offset=FVector(1.,.42,.26).GetSafeNormal()*FMath::Max(240.,Bounds.SphereRadius*3.);
        const FRotator Facing=(-Offset).Rotation();
        const FTransform ViewToWorld(Facing);
        const FBox Framing=GetViewBounds(Mesh->GetComponentTransform()*ViewToWorld.Inverse());
        const FVector Extent=Framing.GetExtent();
        Camera->OrthoWidth=FMath::Max(1.,2.16*FMath::Max(Extent.Y,Extent.Z));
        Camera->SetWorldLocationAndRotation(ViewToWorld.TransformPosition(Framing.GetCenter())+Offset,Facing);
        auto* Target=NewObject<UTextureRenderTarget2D>(Outer);
        Target->ClearColor=FLinearColor(0.,0.,0.,1.);
        Target->InitCustomFormat(384,384,PF_FloatRGBA,true);
        Camera->TextureTarget=Target;
        Camera->CaptureScene();
        Camera->TextureTarget=nullptr;
        return Target;
    }

private:
    FBox GetViewBounds(const FTransform& MeshToView) const
    {
        // Skin the idle pose once to frame the visible model tightly, including extended wings.
        if (const auto* RenderData=Mesh->GetSkeletalMeshRenderData())
        {
            const int32 LOD=RenderData->GetFirstValidLODIdx(RenderData->CurrentFirstLODIdx);
            if (RenderData->LODRenderData.IsValidIndex(LOD))
            {
                const auto& LODData=RenderData->LODRenderData[LOD];
                const auto* Weights=LODData.GetSkinWeightVertexBuffer();
                if (LODData.StaticVertexBuffers.PositionVertexBuffer.GetVertexData() && Weights &&
                    Weights->GetDataVertexBuffer()->GetWeightData() &&
                    (!Weights->GetVariableBonesPerVertex() || Weights->GetLookupVertexBuffer()->GetLookupData()))
                {
                    TArray<FMatrix44f> Bones;
                    Mesh->GetCurrentRefToLocalMatrices(Bones,LOD);
                    if (!Bones.IsEmpty())
                    {
                        TArray<FVector3f> Positions;
                        USkinnedMeshComponent::ComputeSkinnedPositions(Mesh,Positions,Bones,LODData,*Weights);
                        FBox Posed(ForceInit);
                        for (const auto& Position : Positions) Posed+=MeshToView.TransformPosition(FVector(Position));
                        if (Posed.IsValid) return Posed;
                    }
                }
            }
        }
        const auto Imported=Mesh->GetSkeletalMeshAsset()->GetBounds().TransformBy(MeshToView);
        const FVector Extent=Imported.BoxExtent*.94;
        return FBox(Imported.Origin-Extent,Imported.Origin+Extent);
    }

    FPreviewScene Scene;
    USkeletalMeshComponent* Mesh=nullptr;
    USceneCaptureComponent2D* Camera=nullptr;
};

void UICPetActivitiesWidget::SetCombiner(AICPetEssenceCombiner* Actor) { Combiner=Actor; }

UICPetActivitiesWidget* UICPetActivitiesWidget::Create(APlayerController* Controller, EICPetPanel InMode, bool bRanch)
{
    const auto Class = LoadClass<UICPetActivitiesWidget>(nullptr, bRanch
        ? TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_PetRanch.WBP_IC_PetRanch_C")
        : InMode==EICPetPanel::Synthesis ? TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_PetSynthesizer.WBP_IC_PetSynthesizer_C")
        : TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_PetActivities.WBP_IC_PetActivities_C"));
    auto* Widget = Controller && Class ? CreateWidget<UICPetActivitiesWidget>(Controller, Class) : nullptr;
    if (!Widget || !Widget->Heading || !Widget->First || !Widget->PrimaryButton || !Widget->Notice) return nullptr;
    Widget->Mode = InMode;
    Widget->PresentFrame();
    Widget->RefreshChoices();
    return Widget;
}

void UICPetActivitiesWidget::PresentFrame()
{
    const bool bPopup = Fence.IsValid() || Mode == EICPetPanel::Breeding || Mode == EICPetPanel::Synthesis;
    if (auto* Backdrop = GetWidgetFromName(TEXT("PetBackdrop")))
        Backdrop->SetVisibility(bPopup ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (auto* Frame = Cast<USizeBox>(GetWidgetFromName(TEXT("PetFrame"))))
    {
        auto* FrameSlot = CastChecked<UOverlaySlot>(Frame->Slot);
        FrameSlot->SetHorizontalAlignment(bPopup ? HAlign_Center : HAlign_Fill);
        FrameSlot->SetVerticalAlignment(bPopup ? VAlign_Center : VAlign_Top);
        if (bPopup && !GetWidgetFromName(TEXT("RanchRosterGrid"))) Frame->SetWidthOverride(540);
    }
}

FText UICPetActivitiesWidget::Text(const TCHAR* Korean) const
{
    return ICLocalization::Localize(FText::FromString(Korean));
}

// Editor authoring only: the resulting tree is saved into the WBP and remains editable.
void UICPetActivitiesWidget::BuildLayout(UWidgetTree* Tree, bool bRanch)
{
    auto* Root=Tree->ConstructWidget<UOverlay>();Tree->RootWidget=Root;
    auto* Shade=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("PetBackdrop"));
    Shade->SetBrushColor(FLinearColor(0,0,0,.75f));
    auto* ShadeSlot=Root->AddChildToOverlay(Shade);ShadeSlot->SetHorizontalAlignment(HAlign_Fill);ShadeSlot->SetVerticalAlignment(VAlign_Fill);
    auto* Frame=Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("PetFrame"));
    UHorizontalBox* RanchLayout=nullptr;
    UVerticalBox* MemberControls=nullptr;
    if (bRanch)
    {
        auto* Fit=Tree->ConstructWidget<UScaleBox>();Fit->SetStretch(EStretch::ScaleToFit);
        auto* FitSlot=Root->AddChildToOverlay(Fit);FitSlot->SetHorizontalAlignment(HAlign_Fill);FitSlot->SetVerticalAlignment(VAlign_Fill);
        FitSlot->SetPadding(FMargin(36));
        RanchLayout=Tree->ConstructWidget<UHorizontalBox>();Fit->SetContent(RanchLayout);
        auto* Selector=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("RanchMemberSelector"));
        Selector->SetBrush(FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(FColor(247,236,219,249)),18.f,
            FLinearColor::FromSRGBColor(FColor(204,180,144,230)),1.f));
        Selector->SetPadding(FMargin(7,19,7,17));
        auto* SelectorSlot=RanchLayout->AddChildToHorizontalBox(Selector);
        SelectorSlot->SetVerticalAlignment(VAlign_Center);SelectorSlot->SetPadding(FMargin(0,20,13,0));
        MemberControls=Tree->ConstructWidget<UVerticalBox>();Selector->SetContent(MemberControls);
        auto* MemberRail=Tree->ConstructWidget<UHorizontalBox>();
        MemberControls->AddChildToVerticalBox(MemberRail)->SetHorizontalAlignment(HAlign_Center);
        for (bool bNext : {false,true})
        {
            if (bNext)
            {
                auto* Size=Tree->ConstructWidget<USizeBox>();Size->SetWidthOverride(134);Size->SetHeightOverride(142);
                auto* MemberFit=Tree->ConstructWidget<UScaleBox>();MemberFit->SetStretch(EStretch::ScaleToFit);
                MemberFit->SetContent(Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("RanchMemberPortrait")));
                Size->SetContent(MemberFit);MemberRail->AddChildToHorizontalBox(Size);
            }
            auto* Arrow=ICGameplayLayout::CreateGiftPageArrow(Tree,bNext?TEXT("RanchNextMember"):TEXT("RanchPreviousMember"),bNext);
            MemberRail->AddChildToHorizontalBox(Arrow)->SetVerticalAlignment(VAlign_Center);
        }
        auto* Center=Tree->ConstructWidget<UOverlay>();RanchLayout->AddChildToHorizontalBox(Center);Center->AddChildToOverlay(Frame);
        Frame->SetWidthOverride(1035.f);Frame->SetMinDesiredHeight(445.f);
    }
    else Root->AddChildToOverlay(Frame);
    auto* Card=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("PetCard"));
    Card->SetPadding(FMargin(20));Card->SetBrushColor(FLinearColor(.025f,.055f,.025f,.96f));Frame->SetContent(Card);
    auto* Body=Tree->ConstructWidget<UVerticalBox>();Card->SetContent(Body);
    auto* Rows=Body;
    UVerticalBox* ActivityResult=nullptr;
    UVerticalBox* ActivityChoices=nullptr;
    UVerticalBox* Rail=nullptr;
    if (bRanch)
    {
        Card->SetPadding(FMargin(52,35,51,34));Card->SetBrushColor(FLinearColor::White);
        Card->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Party/T_IC_PartyMenuSheet.T_IC_PartyMenuSheet")));
        auto* Header=Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),TEXT("RanchTitle"));
        Header->SetText(ICText::Get(TEXT("PetRanchTitle")));Header->SetFont(ICFrontendLayout::StoryFont(37,true));
        Header->SetColorAndOpacity(FLinearColor(.05f,.031f,.094f));
        Header->SetJustification(ETextJustify::Center);
        Body->AddChildToVerticalBox(Header)->SetPadding(FMargin(0,0,0,11));
        auto* Columns=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("RanchOverviewColumns"));
        Body->AddChildToVerticalBox(Columns)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        Rows=Tree->ConstructWidget<UVerticalBox>();
        auto* Details=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("RanchDetails"));
        Details->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.93f,.94f,.99f,.60f),14.f,FLinearColor(.65f,.54f,.76f,.62f),1.f));
        Details->SetPadding(FMargin(14,10));Details->SetContent(Rows);
        auto* DetailSlot=Columns->AddChildToHorizontalBox(Details);
        DetailSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));DetailSlot->SetPadding(FMargin(0,0,14,0));
        auto* Roster=Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("RanchRoster"));
        auto* RosterSlot=Columns->AddChildToHorizontalBox(Roster);
        RosterSlot->SetPadding(FMargin(0,0,0,0));
        auto* Grid=Tree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(),TEXT("RanchRosterGrid"));
        Grid->SetSlotPadding(FMargin(5));
        for (int32 Index=0; Index<10; ++Index)
        {
            auto* Class=LoadClass<UICCodexCellWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_CodexCell.WBP_IC_CodexCell_C"));
            if (auto* Cell=Tree->ConstructWidget<UICCodexCellWidget>(Class,FName(*FString::Printf(TEXT("RanchPet%d"),Index))))
                Grid->AddChildToUniformGrid(Cell,Index/5,Index%5);
        }
        Roster->AddChildToVerticalBox(Grid);
        Rail=Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("RanchActionRail"));
        auto* RailSize=Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("RanchActionRailBounds"));
        RailSize->SetWidthOverride(234);RailSize->SetContent(Rail);
        auto* RailSlot=RanchLayout->AddChildToHorizontalBox(RailSize);
        RailSlot->SetPadding(FMargin(12,33,0,0));RailSlot->SetVerticalAlignment(VAlign_Top);

        auto* Activity=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("RanchActivityColumns"));
        Activity->SetVisibility(ESlateVisibility::Collapsed);
        auto* ActivitySlot=Body->AddChildToVerticalBox(Activity);
        ActivitySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));ActivitySlot->SetPadding(FMargin(0,0,0,12));
        ActivityChoices=Tree->ConstructWidget<UVerticalBox>();
        auto* ChoiceSlot=Activity->AddChildToHorizontalBox(ActivityChoices);
        ChoiceSlot->SetVerticalAlignment(VAlign_Center);ChoiceSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        ChoiceSlot->SetPadding(FMargin(0,0,18,0));

        auto* Result=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("RanchActivityResult"));
        Result->SetBrush(FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(FColor(230,234,249)),20.f,
            FLinearColor::FromSRGBColor(FColor(161,171,211)),1.f));
        Result->SetPadding(FMargin(25,20));
        ActivityResult=Tree->ConstructWidget<UVerticalBox>();Result->SetContent(ActivityResult);
        auto* ResultWidth=Tree->ConstructWidget<USizeBox>();ResultWidth->SetWidthOverride(342);ResultWidth->SetContent(Result);
        Activity->AddChildToHorizontalBox(ResultWidth);
    }
    const auto Add=[Rows](UWidget* Child){Rows->AddChildToVerticalBox(Child)->SetPadding(FMargin(0,0,0,9));};
    const auto AddResult=[ActivityResult,&Add](UWidget* Child)
    {
        if (ActivityResult) ActivityResult->AddChildToVerticalBox(Child)->SetPadding(FMargin(0,0,0,9));
        else Add(Child);
    };
    const auto Label=[Tree,bRanch](FName Name,int32 Size){auto* W=Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);W->SetFont(ICFrontendLayout::StoryFont(Size,Size>=21));W->SetAutoWrapText(true);if(bRanch)W->SetColorAndOpacity(FLinearColor(.05f,.035f,.10f));return W;};
    auto* HeadingLabel=Label(TEXT("PetHeading"),24);
    if (ActivityResult)
    {
        auto* HeadingWash=Tree->ConstructWidget<UBorder>();
        HeadingWash->SetBrush(ICUITheme::WatercolorWash());
        HeadingWash->SetBrushColor(FLinearColor(.83f,.77f,.99f));
        HeadingWash->SetPadding(FMargin(14,8));
        HeadingWash->SetContent(HeadingLabel);
        HeadingLabel->SetJustification(ETextJustify::Center);
        AddResult(HeadingWash);
    }
    else AddResult(HeadingLabel);
    if (bRanch) Add(Label(TEXT("RanchSelectedPet"),24));
    AddResult(Label(TEXT("PetDetail"),18));
    if (bRanch)
    {
        Add(Label(TEXT("RanchSelectedPetDetail"),17));
        auto* ResultPhoto=Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("RanchResultPhotoBounds"));
        ResultPhoto->SetWidthOverride(132);ResultPhoto->SetHeightOverride(124);
        auto* ResultFit=Tree->ConstructWidget<UScaleBox>();ResultFit->SetStretch(EStretch::ScaleToFit);
        ResultFit->SetContent(Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("RanchResultPhoto")));
        ResultPhoto->SetContent(ResultFit);AddResult(ResultPhoto);
        CastChecked<UVerticalBoxSlot>(ResultPhoto->Slot)->SetHorizontalAlignment(HAlign_Center);
        auto* ResultName=Label(TEXT("RanchResultName"),21);ResultName->SetJustification(ETextJustify::Center);AddResult(ResultName);
    }
    if (bRanch)
    {
        auto* Roster=CastChecked<UVerticalBox>(Tree->FindWidget(TEXT("RanchRoster")));
        auto* Count=Label(TEXT("PetRosterCount"),14);Count->SetJustification(ETextJustify::Right);
        Roster->AddChildToVerticalBox(Count)->SetPadding(FMargin(0,3,5,0));
        for (const auto Name : {FName(TEXT("RanchMemberName")),FName(TEXT("RanchMemberEquipped"))})
        {
            auto* Caption=Label(Name,Name==TEXT("RanchMemberName")?21:15);Caption->SetJustification(ETextJustify::Center);
            MemberControls->AddChildToVerticalBox(Caption)->SetPadding(FMargin(8,2,8,4));
        }
        for (const bool bEquip : {true,false})
        {
            auto* Button=Tree->ConstructWidget<UButton>(UButton::StaticClass(),bEquip?TEXT("RanchEquip"):TEXT("RanchUnequip"));
            ICUITheme::PaintWashButton(*Button,bEquip);
            auto* Caption=Label(NAME_None,16);Caption->SetJustification(ETextJustify::Center);Caption->SetAutoWrapText(false);
            Caption->SetText(ICText::Get(bEquip?TEXT("PetRanchEquipSelected"):TEXT("PetRanchUnequipCurrent")));
            auto* Slot=CastChecked<UButtonSlot>(Button->SetContent(Caption));
            Slot->SetHorizontalAlignment(HAlign_Fill);Slot->SetVerticalAlignment(VAlign_Center);Slot->SetPadding(FMargin(5,2));
            auto* Bounds=Tree->ConstructWidget<USizeBox>();Bounds->SetWidthOverride(152);Bounds->SetHeightOverride(34);Bounds->SetContent(Button);
            auto* Placement=MemberControls->AddChildToVerticalBox(Bounds);
            Placement->SetHorizontalAlignment(HAlign_Center);Placement->SetPadding(FMargin(0,4,0,0));
        }
    }
    else Add(Label(TEXT("PetRosterCount"),16));
    auto* Photo=Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("PetPortraitFrame"));auto* Fit=Tree->ConstructWidget<UScaleBox>();Fit->SetStretch(EStretch::ScaleToFit);
    Fit->SetContent(Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("PetPortrait")));Photo->SetWidthOverride(180);Photo->SetHeightOverride(bRanch?162.f:140.f);Photo->SetContent(Fit);Add(Photo);
    CastChecked<UVerticalBoxSlot>(Photo->Slot)->SetHorizontalAlignment(HAlign_Center);
    auto* Parents=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("BreedParents"));
    Parents->SetVisibility(ESlateVisibility::Collapsed);
    if (ActivityChoices) ActivityChoices->AddChildToVerticalBox(Parents);
    else Add(Parents);
    const auto AddPetSelector=[Tree,&Label](UHorizontalBox& Row,FName ImageName,FName LabelName,const TCHAR* Prefix,
        float PortraitSize,FColor Paper)
    {
        auto* PetCard=Tree->ConstructWidget<UBorder>();
        PetCard->SetBrush(FSlateRoundedBoxBrush(FLinearColor::FromSRGBColor(Paper),18.f,
            FLinearColor::FromSRGBColor(FColor(196,174,167)),1.f));
        PetCard->SetPadding(FMargin(11,18,11,14));
        auto* Stack=Tree->ConstructWidget<UVerticalBox>();PetCard->SetContent(Stack);
        auto* Picker=Tree->ConstructWidget<UHorizontalBox>();Stack->AddChildToVerticalBox(Picker)->SetHorizontalAlignment(HAlign_Center);
        for (bool bNext : {false,true})
        {
            if (bNext)
            {
                auto* PickerPhoto=Tree->ConstructWidget<USizeBox>();PickerPhoto->SetWidthOverride(PortraitSize);PickerPhoto->SetHeightOverride(PortraitSize);
                auto* PickerFit=Tree->ConstructWidget<UScaleBox>();PickerFit->SetStretch(EStretch::ScaleToFit);
                PickerFit->SetContent(Tree->ConstructWidget<UImage>(UImage::StaticClass(),ImageName));PickerPhoto->SetContent(PickerFit);
                Picker->AddChildToHorizontalBox(PickerPhoto);
            }
            const FName Name(*FString::Printf(TEXT("%s%s"),Prefix,bNext?TEXT("Next"):TEXT("Previous")));
            Picker->AddChildToHorizontalBox(ICGameplayLayout::CreateGiftPageArrow(Tree,Name,bNext))->SetVerticalAlignment(VAlign_Center);
        }
        auto* Name=Label(LabelName,19);Name->SetJustification(ETextJustify::Center);
        Stack->AddChildToVerticalBox(Name)->SetPadding(FMargin(2,7));
        auto* Slot=Row.AddChildToHorizontalBox(PetCard);Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));Slot->SetPadding(FMargin(5));
    };
    for(int32 Index=0;Index<2;++Index)
    {
        const FName ImageName(*FString::Printf(TEXT("BreedParentImage%d"),Index));
        const FName LabelName(*FString::Printf(TEXT("BreedParentName%d"),Index));
        if (bRanch)
        {
            AddPetSelector(*Parents,ImageName,LabelName,Index==0?TEXT("RanchParentA"):TEXT("RanchParentB"),176,
                Index==0?FColor(251,239,218):FColor(244,230,240));
            continue;
        }
        auto* ParentCard=Tree->ConstructWidget<UVerticalBox>();
        auto* Slot=Parents->AddChildToHorizontalBox(ParentCard);
        Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));Slot->SetPadding(FMargin(0,0,12,0));
        auto* ParentFrame=Tree->ConstructWidget<USizeBox>();ParentFrame->SetHeightOverride(90);ParentFrame->SetWidthOverride(90);
        ParentFrame->SetContent(Tree->ConstructWidget<UImage>(UImage::StaticClass(),ImageName));
        ParentCard->AddChildToVerticalBox(ParentFrame)->SetHorizontalAlignment(HAlign_Center);
        auto* Name=Label(LabelName,16);Name->SetJustification(ETextJustify::Center);ParentCard->AddChildToVerticalBox(Name);
    }
    auto* First=Tree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(),TEXT("PetFirst"));
    auto* Second=Tree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(),TEXT("PetSecond"));
    if (ActivityChoices)
    {
        auto* Scout=Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("RanchScoutSelector"));
        ActivityChoices->AddChildToVerticalBox(Scout)->SetHorizontalAlignment(HAlign_Center);
        AddPetSelector(*Scout,TEXT("RanchScoutPortrait"),TEXT("RanchScoutName"),TEXT("RanchScout"),202,FColor(248,231,229));
        auto Style=First->GetWidgetStyle();Style.ComboButtonStyle.SetButtonStyle(ICUITheme::WashButtonStyle(false));First->SetWidgetStyle(Style);
        auto* Region=Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("RanchScoutRegionBounds"));Region->SetWidthOverride(292);Region->SetContent(First);
        auto* RegionSlot=ActivityChoices->AddChildToVerticalBox(Region);RegionSlot->SetHorizontalAlignment(HAlign_Center);RegionSlot->SetPadding(FMargin(0,10));
        ActivityChoices->AddChildToVerticalBox(Second);
        auto* Dispatch=Tree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("RanchScoutDispatch"));
        ICUITheme::PaintWashButton(*Dispatch,true);
        auto* DispatchLabel=Label(NAME_None,20);DispatchLabel->SetText(ICText::Get(TEXT("PetRanchScoutStart")));
        DispatchLabel->SetAutoWrapText(false);DispatchLabel->SetJustification(ETextJustify::Center);
        auto* DispatchSlot=CastChecked<UButtonSlot>(Dispatch->SetContent(DispatchLabel));
        DispatchSlot->SetHorizontalAlignment(HAlign_Fill);DispatchSlot->SetVerticalAlignment(VAlign_Center);
        DispatchSlot->SetPadding(FMargin(12,0));
        auto* Size=Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("RanchScoutDispatchBounds"));Size->SetWidthOverride(245);Size->SetHeightOverride(47);Size->SetContent(Dispatch);
        ActivityChoices->AddChildToVerticalBox(Size)->SetHorizontalAlignment(HAlign_Center);
    }
    else { Add(First);Add(Second); }
    auto* Name=Tree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(),TEXT("PetName"));
    auto EditStyle=Name->GetWidgetStyle();EditStyle.TextStyle.SetFont(ICFrontendLayout::Font(17));Name->SetWidgetStyle(EditStyle);
    Name->SetHintText(ICLocalization::Localize(FText::FromString(TEXT("새끼 펫 이름 입력"))));AddResult(Name);
    const auto Button=[Tree,&Add,&Label,bRanch,Body,Rows,Rail,ActivityResult](FName Name,FName LabelName,FText Caption)
    {
        auto* B=Tree->ConstructWidget<UButton>(UButton::StaticClass(),Name);
        auto* L=Label(LabelName,17);L->SetText(Caption);B->SetContent(L);
        if (!bRanch) { Add(B); return; }
        ICUITheme::PaintWashButton(*B,Name==TEXT("PetPrimary"));
        L->SetJustification(ETextJustify::Center);
        if (Name==TEXT("PetCare") || Name==TEXT("PetFarm"))
        {
            const bool bBreeding=Name==TEXT("PetCare");
            auto Style=B->GetStyle();
            auto Art=FSlateBrush();
            Art.SetResourceObject(LoadObject<UTexture2D>(nullptr,bBreeding
                ? TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Ranch/T_IC_RanchBreedAction.T_IC_RanchBreedAction")
                : TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Ranch/T_IC_RanchScoutAction.T_IC_RanchScoutAction")));
            Art.DrawAs=ESlateBrushDrawType::Image;
            Art.ImageSize=FVector2D(234.,82.);
            Style.SetNormal(Art).SetHovered(Art).SetPressed(Art);
            Style.Hovered.TintColor=FLinearColor(.80f,.80f,.80f);
            Style.Pressed.TintColor=FLinearColor(.68f,.68f,.68f);
            Style.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0,1,0,0));
            B->SetStyle(Style);
            L->SetAutoWrapText(false);
            auto* CaptionSlot=CastChecked<UButtonSlot>(L->Slot);
            CaptionSlot->SetHorizontalAlignment(HAlign_Fill);CaptionSlot->SetVerticalAlignment(VAlign_Center);
            CaptionSlot->SetPadding(FMargin(97,0,20,0));
            auto* Ribbon=Tree->ConstructWidget<USizeBox>();Ribbon->SetHeightOverride(82);Ribbon->SetContent(B);
            Rail->AddChildToVerticalBox(Ribbon)->SetPadding(FMargin(0,0,0,12));
        }
        else if (Name==TEXT("PetClose"))
        {
            auto* Bounds=Tree->ConstructWidget<USizeBox>();Bounds->SetWidthOverride(158);Bounds->SetHeightOverride(42);Bounds->SetContent(B);
            Body->AddChildToVerticalBox(Bounds)->SetHorizontalAlignment(HAlign_Right);
        }
        else
        {
            auto* Bounds=Tree->ConstructWidget<USizeBox>();Bounds->SetMinDesiredWidth(172.f);Bounds->SetContent(B);
            L->SetAutoWrapText(false);
            auto* ButtonRows=Name==TEXT("PetRelease")?Rows:ActivityResult;
            auto* Slot=ButtonRows->AddChildToVerticalBox(Bounds);
            Slot->SetHorizontalAlignment(HAlign_Left);Slot->SetPadding(FMargin(0,0,0,9));
            CastChecked<UButtonSlot>(L->Slot)->SetPadding(FMargin(24,6));
        }
    };
    Button(TEXT("PetPrimary"),TEXT("PetPrimaryLabel"),FText::GetEmpty());
    Button(TEXT("PetSecondary"),TEXT("PetSecondaryLabel"),FText::GetEmpty());
    Button(TEXT("PetCare"),TEXT("PetCareLabel"),ICText::Get(TEXT("PetCareButton")));
    Button(TEXT("PetFarm"),TEXT("PetFarmLabel"),FText::GetEmpty());
    Button(TEXT("PetClose"),TEXT("PetCloseLabel"),ICLocalization::Localize(FText::FromString(TEXT("닫기"))));
    Button(TEXT("PetRelease"),TEXT("PetReleaseLabel"),ICText::Get(TEXT("PetRosterRelease")));
    auto* Feedback=Label(TEXT("PetFeedback"),14);Feedback->SetColorAndOpacity(bRanch ? FLinearColor(.30f,.078f,.20f) : FLinearColor(1.f,.75f,.35f));AddResult(Feedback);
    if (bRanch) Add(Label(TEXT("RanchRosterFeedback"),14));
    auto* Notice=Tree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("PetNotice"));Notice->SetBrushColor(FLinearColor(.04f,.07f,.04f));Notice->SetPadding(FMargin(20));
    auto* NoticeRows=Tree->ConstructWidget<UVerticalBox>();Notice->SetContent(NoticeRows);NoticeRows->AddChildToVerticalBox(Label(TEXT("PetNoticeText"),18));
    auto* Confirm=Tree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("PetConfirmRelease"));auto* ConfirmText=Label(TEXT("PetConfirmLabel"),17);ConfirmText->SetText(ICText::Get(TEXT("PetRosterConfirmRelease")));Confirm->SetContent(ConfirmText);NoticeRows->AddChildToVerticalBox(Confirm);
    auto* Dismiss=Tree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("PetDismissNotice"));auto* DismissText=Label(TEXT("PetDismissLabel"),17);DismissText->SetText(ICText::Get(TEXT("PetRosterCloseNotice")));Dismiss->SetContent(DismissText);NoticeRows->AddChildToVerticalBox(Dismiss);
    if (bRanch)
    {
        Notice->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,TEXT("/Game/IsekaiClass/UI/Textures/Watercolor/Sleep/T_IC_SleepPaper.T_IC_SleepPaper")));
        Notice->SetBrushColor(FLinearColor::White);Notice->SetPadding(FMargin(42,32));
        ICUITheme::PaintWashButton(*Confirm,true);ICUITheme::PaintWashButton(*Dismiss);
    }
    auto* NoticeFrame=Tree->ConstructWidget<USizeBox>();NoticeFrame->SetWidthOverride(500);NoticeFrame->SetContent(Notice);
    auto* NoticeSlot=Root->AddChildToOverlay(NoticeFrame);NoticeSlot->SetHorizontalAlignment(HAlign_Center);NoticeSlot->SetVerticalAlignment(VAlign_Center);Notice->SetVisibility(ESlateVisibility::Collapsed);
}

void UICPetActivitiesWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    Heading=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetHeading")));Detail=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetDetail")));
    Feedback=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetFeedback")));RosterCount=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetRosterCount")));
    PrimaryLabel=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetPrimaryLabel")));SecondaryLabel=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetSecondaryLabel")));FarmLabel=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetFarmLabel")));
    First=Cast<UComboBoxString>(GetWidgetFromName(TEXT("PetFirst")));Second=Cast<UComboBoxString>(GetWidgetFromName(TEXT("PetSecond")));
    NameBox=Cast<UEditableTextBox>(GetWidgetFromName(TEXT("PetName")));Portrait=Cast<UImage>(GetWidgetFromName(TEXT("PetPortrait")));
    PrimaryButton=Cast<UButton>(GetWidgetFromName(TEXT("PetPrimary")));SecondaryButton=Cast<UButton>(GetWidgetFromName(TEXT("PetSecondary")));
    CareButton=Cast<UButton>(GetWidgetFromName(TEXT("PetCare")));FarmButton=Cast<UButton>(GetWidgetFromName(TEXT("PetFarm")));CloseButton=Cast<UButton>(GetWidgetFromName(TEXT("PetClose")));
    CareLabel=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetCareLabel")));
    ReleaseButton=Cast<UButton>(GetWidgetFromName(TEXT("PetRelease")));ConfirmButton=Cast<UButton>(GetWidgetFromName(TEXT("PetConfirmRelease")));
    Notice=Cast<UBorder>(GetWidgetFromName(TEXT("PetNotice")));NoticeText=Cast<UTextBlock>(GetWidgetFromName(TEXT("PetNoticeText")));
    if(!ensure(Heading&&Detail&&Feedback&&RosterCount&&PrimaryLabel&&SecondaryLabel&&FarmLabel&&First&&Second&&NameBox&&Portrait&&PrimaryButton&&SecondaryButton&&CareButton&&FarmButton&&CloseButton&&ReleaseButton&&ConfirmButton&&Notice&&NoticeText))return;
    for(auto* Combo:{First.Get(),Second.Get()})Combo->OnGenerateWidgetEvent.BindDynamic(this,&ThisClass::ChoiceLabel);
    PrimaryButton->OnClicked.AddUniqueDynamic(this,&ThisClass::Primary);SecondaryButton->OnClicked.AddUniqueDynamic(this,&ThisClass::Secondary);
    CareButton->OnClicked.AddUniqueDynamic(this,&ThisClass::Care);FarmButton->OnClicked.AddUniqueDynamic(this,&ThisClass::FarmWork);
    CloseButton->OnClicked.AddUniqueDynamic(this,&ThisClass::Close);ReleaseButton->OnClicked.AddUniqueDynamic(this,&ThisClass::Release);
    ConfirmButton->OnClicked.AddUniqueDynamic(this,&ThisClass::ConfirmRelease);
    if(auto* Dismiss=Cast<UButton>(GetWidgetFromName(TEXT("PetDismissNotice"))))Dismiss->OnClicked.AddUniqueDynamic(this,&ThisClass::DismissNotice);
    if(auto* Left=Cast<UButton>(GetWidgetFromName(TEXT("RanchPreviousMember"))))Left->OnClicked.AddUniqueDynamic(this,&ThisClass::PreviousRanchMember);
    if(auto* Right=Cast<UButton>(GetWidgetFromName(TEXT("RanchNextMember"))))Right->OnClicked.AddUniqueDynamic(this,&ThisClass::NextRanchMember);
    if(auto* Left=Cast<UButton>(GetWidgetFromName(TEXT("RanchParentAPrevious"))))Left->OnClicked.AddUniqueDynamic(this,&ThisClass::PreviousActivityFirst);
    if(auto* Right=Cast<UButton>(GetWidgetFromName(TEXT("RanchParentANext"))))Right->OnClicked.AddUniqueDynamic(this,&ThisClass::NextActivityFirst);
    for(const auto* Key:{TEXT("RanchParentBPrevious"),TEXT("RanchScoutPrevious")})
        if(auto* Left=Cast<UButton>(GetWidgetFromName(Key)))Left->OnClicked.AddUniqueDynamic(this,&ThisClass::PreviousActivitySecond);
    for(const auto* Key:{TEXT("RanchParentBNext"),TEXT("RanchScoutNext")})
        if(auto* Right=Cast<UButton>(GetWidgetFromName(Key)))Right->OnClicked.AddUniqueDynamic(this,&ThisClass::NextActivitySecond);
    if(auto* Dispatch=Cast<UButton>(GetWidgetFromName(TEXT("RanchScoutDispatch"))))Dispatch->OnClicked.AddUniqueDynamic(this,&ThisClass::Primary);
    if(auto* Equip=Cast<UButton>(GetWidgetFromName(TEXT("RanchEquip"))))Equip->OnClicked.AddUniqueDynamic(this,&ThisClass::Primary);
    if(auto* Unequip=Cast<UButton>(GetWidgetFromName(TEXT("RanchUnequip"))))Unequip->OnClicked.AddUniqueDynamic(this,&ThisClass::Secondary);
    if (auto* Grid=Cast<UUniformGridPanel>(GetWidgetFromName(TEXT("RanchRosterGrid"))))
        for (auto* Widget : Grid->GetAllChildren())
            if (auto* Cell=Cast<UICCodexCellWidget>(Widget)) Cell->OnPicked.AddUniqueDynamic(this,&ThisClass::PickRanchPet);
    SetIsFocusable(true);
}

namespace
{
FText RanchPetStatus(const FICCodexState& State, int32 Pet)
{
    for (const auto& Pair : State.Breeding)
        if (Pair.Value.ParentA == Pet || Pair.Value.ParentB == Pet) return ICText::Get(TEXT("PetRanchStateBreeding"));
    if (State.Tracking.ID.IsValid() && State.Tracking.Pet == Pet) return ICText::Get(TEXT("PetRanchStateScouting"));
    if (State.CharacterPets.FindKey(Pet)) return ICText::Get(TEXT("PetRanchStateEquipped"));
    if (State.FarmPet == Pet) return ICText::Get(TEXT("PetRanchStateFarming"));
    return FText::GetEmpty();
}
}

void UICPetActivitiesWidget::PickRanchPet(int32 Index)
{
    if (Mode != EICPetPanel::Equipment || !Pets.IsValidIndex(Index) ||
        (Notice && Notice->GetVisibility() == ESlateVisibility::Visible)) return;
    First->SetSelectedIndex(Index);
    ApplyPresentation();
}

void UICPetActivitiesWidget::PreviousRanchMember() { ChangeRanchMember(-1); }
void UICPetActivitiesWidget::NextRanchMember() { ChangeRanchMember(1); }

void UICPetActivitiesWidget::PreviousActivityFirst() { ChangeRanchActivityPet(false,-1); }
void UICPetActivitiesWidget::NextActivityFirst() { ChangeRanchActivityPet(false,1); }
void UICPetActivitiesWidget::PreviousActivitySecond() { ChangeRanchActivityPet(true,-1); }
void UICPetActivitiesWidget::NextActivitySecond() { ChangeRanchActivityPet(true,1); }

void UICPetActivitiesWidget::ChangeRanchActivityPet(bool bSecond, int32 Direction)
{
    const auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    const auto& Codex=State->GetCodexState();
    const bool bBreeding=Mode==EICPetPanel::Breeding;
    if ((Notice && Notice->GetVisibility()==ESlateVisibility::Visible) ||
        (bBreeding ? Codex.Breeding.Contains(Fence) : Mode!=EICPetPanel::Tracking || !bSecond || Codex.Tracking.ID.IsValid())) return;
    auto* Picker=bSecond?Second.Get():First.Get();
    auto* Other=bSecond?First.Get():Second.Get();
    const auto Fresh=GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>()->IdlePets();
    if (Fresh!=Pets) RefreshChoices();
    if (Pets.IsEmpty()) return;
    const int32 Current=Picker->GetSelectedIndex();
    const int32 Excluded=bBreeding?Other->GetSelectedIndex():INDEX_NONE;
    int32 Next=Current==INDEX_NONE?(Direction>0?Pets.Num()-1:0):Current;
    for (int32 Step=0; Step<Pets.Num(); ++Step)
    {
        Next=(Next+Direction+Pets.Num()) % Pets.Num();
        if (Next==Excluded) continue;
        Picker->SetSelectedIndex(Next);
        ApplyPresentation();
        return;
    }
}

void UICPetActivitiesWidget::ChangeRanchMember(int32 Direction)
{
    if (Mode!=EICPetPanel::Equipment || IDs.Num()<2 || (Notice&&Notice->IsVisible())) return;
    const int32 Current=FMath::Max(0,IDs.IndexOfByKey(Member));
    const int32 Next=(Current+Direction+IDs.Num())%IDs.Num();
    Member=IDs[Next];
    Second->SetSelectedIndex(Next);
    Feedback->SetText(FText::GetEmpty());
    ApplyPresentation();
}

void UICPetActivitiesWidget::RefreshRanchRoster(const FICCodexState& CodexState, int32 Selection)
{
    auto* Grid=Cast<UUniformGridPanel>(GetWidgetFromName(TEXT("RanchRosterGrid")));
    if (!Grid) return;
    const bool bShow=Mode==EICPetPanel::Equipment;
    auto* Frame=CastChecked<USizeBox>(GetWidgetFromName(TEXT("PetFrame")));
    const bool bHasActivityLayout=GetWidgetFromName(TEXT("RanchActivityColumns"))!=nullptr;
    Frame->SetWidthOverride(bShow ? 1035.f : bHasActivityLayout?1150.f:835.f);
    Frame->SetMinDesiredHeight(bShow ? 445.f : 510.f);
    if (auto* Overview=GetWidgetFromName(TEXT("RanchOverviewColumns")))
        Overview->SetVisibility(bShow?ESlateVisibility::SelfHitTestInvisible:ESlateVisibility::Collapsed);
    if (auto* Activity=GetWidgetFromName(TEXT("RanchActivityColumns")))
        Activity->SetVisibility(bShow?ESlateVisibility::Collapsed:ESlateVisibility::SelfHitTestInvisible);
    GetWidgetFromName(TEXT("RanchRoster"))->SetVisibility(bShow?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("RanchActionRailBounds"))->SetVisibility(bShow?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    if (auto* MemberSelector=GetWidgetFromName(TEXT("RanchMemberSelector")))
        MemberSelector->SetVisibility(bShow?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    auto* Codex=GetGameInstance()->GetSubsystem<UICCodexSubsystem>();
    if (auto* Name=Cast<UTextBlock>(GetWidgetFromName(TEXT("RanchSelectedPet"))))
    {
        const bool bSelected=bShow&&Pets.IsValidIndex(Selection);
        Name->SetVisibility(bSelected?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
        if (bSelected)
            Name->SetText(FText::Format(INVTEXT("{0}  {1}"), Codex->PetName(Pets[Selection]), RanchPetStatus(CodexState, Pets[Selection])));
    }
    if (!bShow) return;
    if (auto* Image=Cast<UImage>(GetWidgetFromName(TEXT("RanchMemberPortrait"))))
        Image->SetBrushFromTexture(Member.IsNone()?nullptr:Codex->CharacterPortrait(Member),true);
    if (auto* Caption=Cast<UTextBlock>(GetWidgetFromName(TEXT("RanchMemberName"))))
        Caption->SetText(Member.IsNone()?FText::GetEmpty():Codex->CharacterName(Member));
    const int32 Equipped=Codex->GetEquippedPet(Member);
    if (auto* Caption=Cast<UTextBlock>(GetWidgetFromName(TEXT("RanchMemberEquipped"))))
    {
        Caption->SetText(Equipped>=0 ? FText::Format(INVTEXT("{0}  {1}"),Codex->PetName(Equipped),ICText::Get(TEXT("PetRanchStateEquipped"))) : FText::GetEmpty());
        Caption->SetVisibility(Equipped>=0?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    }
    for (const auto* Arrow : {TEXT("RanchPreviousMember"),TEXT("RanchNextMember")})
        if (auto* Control=GetWidgetFromName(Arrow)) Control->SetIsEnabled(IDs.Num()>1);
    if (auto* Equip=GetWidgetFromName(TEXT("RanchEquip"))) Equip->SetIsEnabled(!Member.IsNone()&&Pets.IsValidIndex(Selection));
    if (auto* Unequip=GetWidgetFromName(TEXT("RanchUnequip"))) Unequip->SetIsEnabled(Equipped>=0);
    const FLinearColor Ink = FLinearColor::FromSRGBColor(FColor(52,39,79));
    const FLinearColor CardEdge = FLinearColor::FromSRGBColor(FColor(192,174,205));
    for (int32 Index=0; Index<Grid->GetChildrenCount(); ++Index)
    {
        auto* Cell=Cast<UICCodexCellWidget>(Grid->GetChildAt(Index));
        if (!Cell) continue;
        const bool bOccupied=Pets.IsValidIndex(Index);
        const bool bSelected=bOccupied&&Index==Selection;
        const int32 Pet=bOccupied?Pets[Index]:INDEX_NONE;
        const auto* Row=bOccupied?Codex->FindPet(Pet):nullptr;
        Cell->Present(Index,bOccupied?Codex->PetName(Pet):FText::GetEmpty(),bOccupied?RanchPetStatus(CodexState,Pet):FText::GetEmpty(),
            nullptr,false,bSelected,113,148);
        if (auto* Image=Cast<UImage>(Cell->GetWidgetFromName(TEXT("IMG_Icon"))))
        {
            if (auto* Placement=Cast<UOverlaySlot>(Image->Slot))
            {
                Placement->SetHorizontalAlignment(HAlign_Center);
                Placement->SetVerticalAlignment(VAlign_Center);
            }
            PresentPetPortrait(*Image,Row,CodexState,true);
        }
        Cell->SetIsEnabled(bOccupied);
        if (auto* Card=Cast<UButton>(Cell->GetWidgetFromName(TEXT("BTN_Cell"))))
        {
            auto Style=Card->GetStyle();
            Style.Normal=FSlateRoundedBoxBrush(bSelected?FLinearColor(.69f,.57f,.85f):FLinearColor(.99f,.96f,.93f,.87f),12.f,CardEdge,bSelected?2.f:1.f);
            Style.Hovered=FSlateRoundedBoxBrush(FLinearColor(.84f,.73f,.94f),12.f,CardEdge,2.f);
            Style.Pressed=FSlateRoundedBoxBrush(FLinearColor(.72f,.59f,.88f),12.f,CardEdge,2.f);
            Style.Disabled=FSlateRoundedBoxBrush(FLinearColor(.94f,.90f,.92f,.83f),12.f,CardEdge,1.f);
            Card->SetStyle(Style);
        }
        for (const auto* LabelName : {TEXT("TXT_Name"),TEXT("TXT_Progress")})
            if (auto* Caption=Cast<UTextBlock>(Cell->GetWidgetFromName(LabelName)))
            { Caption->SetColorAndOpacity(Ink);Caption->SetJustification(ETextJustify::Center); }
    }
}

UWidget* UICPetActivitiesWidget::ChoiceLabel(FString Value)
{
    const TCHAR* Asset = GetWidgetFromName(TEXT("RanchActivityColumns"))
        ? TEXT("WBP_IC_RanchOption") : TEXT("WBP_IC_PetOption");
    return ICWidgetTemplates::Text(this, FText::AsCultureInvariant(MoveTemp(Value)), Asset);
}

void UICPetActivitiesWidget::SetFence(FGuid ID)
{
    Fence = ID;
    PresentFrame();
    RefreshChoices();
}

bool UICPetActivitiesWidget::CanUseRanch() const
{
    if (!Fence.IsValid() || !GetWorld()) return false;
    const auto* Player = Cast<AICPlayerController>(GetOwningPlayer());
    for (TActorIterator<AICPetFence> It(GetWorld()); It; ++It)
        if (It->PieceID == Fence && It->CanUse(Player)) return true;
    return false;
}

void UICPetActivitiesWidget::OpenRanchPage(EICPetPanel Page)
{
    if (!CanUseRanch()) { ShowNotice(ICText::Get(TEXT("PetRosterUnavailable"))); return; }
    Mode = Page;
    Feedback->SetText(FText::GetEmpty());
    RefreshChoices();
}

void UICPetActivitiesWidget::SetCompanion(FName ID)
{
    if (Member == ID) return;
    Member = ID;
    RefreshChoices();
}

void UICPetActivitiesWidget::RefreshChoices()
{
    if (!First || !GetGameInstance()) return;
    auto* Codex = GetGameInstance()->GetSubsystem<UICCodexSubsystem>();
    auto* Activities = GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>();
    const FString ChosenFirst = First->GetSelectedOption();
    const FString ChosenSecond = Second->GetSelectedOption();
    First->ClearOptions();
    Second->ClearOptions();
    IDs.Reset();
    Pets.Reset();
    FICDefinitionResult SkillLookup;
    switch (Mode)
    {
        case EICPetPanel::Tracking:
            IDs = Activities->TrackingRegions();
            for (const FName ID : IDs) First->AddOption(ICAtlas::Region(ID)->GetDisplayName().ToString());
            Pets = Activities->IdlePets();
            break;
        case EICPetPanel::Breeding:
            Pets=Activities->IdlePets();
            break;
        case EICPetPanel::Skills:
            for (FName ID : Codex->SkillCells()) if (Codex->IsSkillUnlocked(ID)) IDs.Add(ID);
            for (FName ID : IDs)
                if (const auto* Skill = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>()->Find<FICSkillRow>(ID, SkillLookup))
                    First->AddOption(Codex->DefinitionText(Skill->NameKey, ID).ToString() + TEXT(" · ") + ID.ToString());
            break;
        case EICPetPanel::Synthesis:
            for(const auto* Pet:Codex->PetSpecies())Pets.Add(Pet->PetCodexIndex);
            break;
        case EICPetPanel::Equipment:
            Pets = Activities->OwnedPets();IDs=Codex->GetPartyMembers();
            for(FName ID:IDs)Second->AddOption(Codex->CharacterName(ID).ToString());
            break;
    }
    for (const int32 Pet : Pets)
    {
        const FString Caption = FString::Printf(TEXT("%s  #%d"), *Codex->PetName(Pet).ToString(), Pet);
        if (Mode != EICPetPanel::Tracking) First->AddOption(Caption);
        if (Mode == EICPetPanel::Tracking || Mode == EICPetPanel::Breeding) Second->AddOption(Caption);
    }
    if (First->FindOptionIndex(ChosenFirst) != INDEX_NONE) First->SetSelectedOption(ChosenFirst);
    else if (First->GetOptionCount()) First->SetSelectedIndex(0);
    const int32 RanchMember=Mode==EICPetPanel::Equipment&&GetWidgetFromName(TEXT("RanchMemberSelector"))?IDs.IndexOfByKey(Member):INDEX_NONE;
    if (RanchMember!=INDEX_NONE) Second->SetSelectedIndex(RanchMember);
    else if (Second->FindOptionIndex(ChosenSecond) != INDEX_NONE) Second->SetSelectedOption(ChosenSecond);
    else if (Second->GetOptionCount())
    {
        const bool bTwoPets = (Mode == EICPetPanel::Breeding || Mode == EICPetPanel::Synthesis) && Second->GetOptionCount() > 1;
        Second->SetSelectedIndex(bTwoPets && First->GetSelectedIndex() == 0 ? 1 : 0);
    }
    if (GetWidgetFromName(TEXT("RanchActivityColumns")) && Mode==EICPetPanel::Breeding &&
        First->GetSelectedIndex()==Second->GetSelectedIndex())
    {
        if (Pets.Num()>1) Second->SetSelectedIndex((First->GetSelectedIndex()+1) % Pets.Num());
        else Second->ClearSelection();
    }
    ApplyPresentation();
}

void UICPetActivitiesWidget::ApplyPresentation()
{
    if (!First || !GetGameInstance()) return;
    auto* Codex = GetGameInstance()->GetSubsystem<UICCodexSubsystem>();
    auto* Activities = GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>();
    const auto World = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();
    for (auto It=PetPortraits.CreateIterator();It;++It)
        if (It.Key()>=1000 && !World.Codex.Individuals.Contains(It.Key())) It.RemoveCurrent();
    const auto Clock = GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock();
    bool bFirst = true, bSecond = false, bName = false, bPrimary = true, bSecondary = false;
    bool bCare = false, bFarm = false;
    if(Mode==EICPetPanel::Equipment&&IDs.IsValidIndex(Second->GetSelectedIndex()))Member=IDs[Second->GetSelectedIndex()];
    const int32 Count=Activities->OwnedPets().Num();
    RosterCount->SetText(FText::Format(ICText::Get(TEXT("PetRosterCount")),FText::AsNumber(Count)));
    RosterCount->SetVisibility(Mode==EICPetPanel::Skills?ESlateVisibility::Collapsed:ESlateVisibility::Visible);
    const int32 Selected = Mode == EICPetPanel::Tracking ? Second->GetSelectedIndex() : First->GetSelectedIndex();
    const bool bRanch = GetWidgetFromName(TEXT("RanchRosterGrid")) != nullptr;
    const bool bRanchOverview= bRanch && Mode==EICPetPanel::Equipment;
    const bool bActivityLayout=GetWidgetFromName(TEXT("RanchActivityColumns"))!=nullptr;
    const bool bScouting=bActivityLayout&&Mode==EICPetPanel::Tracking;
    Heading->SetVisibility(bRanchOverview?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);
    if (bRanch) RefreshRanchRoster(World.Codex, Selected);
    if (auto* Header=Cast<UTextBlock>(GetWidgetFromName(TEXT("RanchTitle"))))
        Header->SetText(ICText::Get(bRanchOverview?TEXT("PetRanchTitle"):bScouting?TEXT("PetRanchScoutAction"):TEXT("PetRanchCombineAction")));
    const auto* Preview = Mode == EICPetPanel::Tracking && World.Codex.Tracking.ID.IsValid()
        ? Codex->FindPet(World.Codex.Tracking.Pet) : Pets.IsValidIndex(Selected) ? Codex->FindPet(Pets[Selected]) : nullptr;
    const bool bShowPortrait=Mode!=EICPetPanel::Breeding&&!bScouting&&Preview;
    if (auto* Frame=GetWidgetFromName(TEXT("PetPortraitFrame")))
        Frame->SetVisibility(bShowPortrait?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    if (!bShowPortrait) Portrait->SetVisibility(ESlateVisibility::Collapsed);
    else PresentPetPortrait(*Portrait,Preview,World.Codex,bRanch);
    if(auto* Parents=GetWidgetFromName(TEXT("BreedParents")))
        Parents->SetVisibility(Mode==EICPetPanel::Breeding?(bActivityLayout?ESlateVisibility::SelfHitTestInvisible:ESlateVisibility::HitTestInvisible):ESlateVisibility::Collapsed);
    if (auto* Scout=GetWidgetFromName(TEXT("RanchScoutSelector")))
        Scout->SetVisibility(bScouting?ESlateVisibility::SelfHitTestInvisible:ESlateVisibility::Collapsed);
    const auto ShowScoutControl=[this](const TCHAR* Name,bool bShow)
    {
        if (auto* Control=GetWidgetFromName(Name)) Control->SetVisibility(bShow?ESlateVisibility::SelfHitTestInvisible:ESlateVisibility::Collapsed);
    };
    const bool bChooseScout=bScouting&&!World.Codex.Tracking.ID.IsValid();
    ShowScoutControl(TEXT("RanchScoutRegionBounds"),bChooseScout);
    ShowScoutControl(TEXT("RanchScoutDispatchBounds"),bChooseScout);
    if (auto* Photo=GetWidgetFromName(TEXT("RanchResultPhotoBounds"))) Photo->SetVisibility(ESlateVisibility::Collapsed);
    if (auto* Name=GetWidgetFromName(TEXT("RanchResultName"))) Name->SetVisibility(ESlateVisibility::Collapsed);
    ReleaseButton->SetVisibility(Mode==EICPetPanel::Equipment&&!Pets.IsEmpty()?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    switch (Mode)
    {
        case EICPetPanel::Synthesis:
            Heading->SetText(ICText::Get(TEXT("PetRosterMachine")));
            Detail->SetText(FText::Format(ICText::Get(TEXT("PetRosterSynthesisInfo")),FText::AsNumber(Preview?Codex->GetPetEssence(Preview->PetCodexIndex):0)));
            PrimaryLabel->SetText(ICText::Get(TEXT("PetRosterSynthesize")));bPrimary=Preview!=nullptr;
            break;
        case EICPetPanel::Tracking:
        {
            Heading->SetText(ICText::Get(bRanch ? TEXT("PetRanchScoutingTitle") : TEXT("PetRanchScout")));
            const auto& Job = World.Codex.Tracking;
            const bool bWorking = Job.ID.IsValid();
            const bool bReady = Activities->TrackingReady(Job);
            bFirst = bSecond = !bWorking;
            bPrimary = bReady || (!bWorking && !Pets.IsEmpty() && !IDs.IsEmpty());
            PrimaryLabel->SetText(bRanch ? ICText::Get(bReady ? TEXT("PetRanchClaimScout") : TEXT("PetRanchScoutStart"))
                : Text(bReady ? TEXT("보상 받기") : TEXT("추적 보내기")));
            if (bWorking)
            {
                const FText Remaining=FText::AsNumber(FMath::CeilToInt(FMath::Max(0.,Job.ReadyAtSecond-Clock.PlaySecond)/60));
                Detail->SetText(bReady ? ICText::Get(TEXT("PetRanchScoutReturned")) :
                    ICText::FormatText(TEXT("PetRanchScoutWorking"),Codex->PetName(Job.Pet),Remaining));
            }
            else Detail->SetText(IDs.IsEmpty() ? Text(TEXT("열어 둔 포탈이 있는 지역에서 추적할 수 있습니다.")) :
                ICText::Get(TEXT("PetRanchScoutDestination")));
            if (bScouting)
            {
                bSecond=false;
                if (auto* Dispatch=GetWidgetFromName(TEXT("RanchScoutDispatch")))
                    Dispatch->SetIsEnabled(!bWorking&&bPrimary);
                bPrimary=bReady;
                if (auto* Art=Cast<UImage>(GetWidgetFromName(TEXT("RanchScoutPortrait"))))
                    PresentPetPortrait(*Art,Preview,World.Codex,true);
                if (auto* Name=Cast<UTextBlock>(GetWidgetFromName(TEXT("RanchScoutName"))))
                    Name->SetText(Preview?Codex->PetName(Preview->PetCodexIndex):ICText::Get(TEXT("SystemNone")));
                for (const auto* Arrow : {TEXT("RanchScoutPrevious"),TEXT("RanchScoutNext")})
                    GetWidgetFromName(Arrow)->SetIsEnabled(!bWorking&&Pets.Num()>1);
                if (bWorking)
                    if (const auto* Region=ICAtlas::Region(Job.Region))
                        Detail->SetText(FText::Format(INVTEXT("{0}\n{1}"),Region->GetDisplayName(),Detail->GetText()));
                const FName Reward=bReady?Job.Item:LastScoutItem;
                const int32 Amount=bReady?Job.Count:LastScoutCount;
                if (!Reward.IsNone() && Amount>0)
                {
                    if (!bWorking) Detail->SetText(ICText::Get(TEXT("PetRanchScoutReturned")));
                    FICDefinitionResult Lookup;
                    auto* Item=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>()->Find<FICItemRow>(Reward,Lookup);
                    auto* Art=CastChecked<UImage>(GetWidgetFromName(TEXT("RanchResultPhoto")));
                    auto* Icon=Item?Item->Icon.LoadSynchronous():nullptr;
                    Art->SetBrushFromTexture(Icon?Icon:UICQuickSlotsWidget::ResolveHUDIcon(Item));
                    Art->SetVisibility(ESlateVisibility::HitTestInvisible);
                    GetWidgetFromName(TEXT("RanchResultPhotoBounds"))->SetVisibility(ESlateVisibility::HitTestInvisible);
                    auto* Name=CastChecked<UTextBlock>(GetWidgetFromName(TEXT("RanchResultName")));
                    Name->SetText(FText::Format(INVTEXT("{0} ×{1}"),Codex->ItemName(Reward),FText::AsNumber(Amount)));
                    Name->SetVisibility(ESlateVisibility::HitTestInvisible);
                }
            }
            break;
        }
        case EICPetPanel::Breeding:
        {
            Heading->SetText(ICText::Get(bRanch ? TEXT("PetRanchBreedingTitle") : TEXT("PetRosterBreed")));
            const auto* Job=World.Codex.Breeding.Find(Fence);const bool Ready=Job&&Activities->BreedReady(*Job);
            const int32 FirstIndex=First->GetSelectedIndex(),SecondIndex=Second->GetSelectedIndex();
            const int32 ParentIDs[]={Job?Job->ParentA:Pets.IsValidIndex(FirstIndex)?Pets[FirstIndex]:INDEX_NONE,
                Job?Job->ParentB:Pets.IsValidIndex(SecondIndex)?Pets[SecondIndex]:INDEX_NONE};
            const bool bSameName=bActivityLayout&&ParentIDs[0]>=0&&ParentIDs[1]>=0&&
                Codex->PetName(ParentIDs[0]).EqualTo(Codex->PetName(ParentIDs[1]));
            for(int32 Index=0;Index<2;++Index)
            {
                const auto* Parent=ParentIDs[Index]>=0?Codex->FindPet(ParentIDs[Index]):nullptr;
                if(auto* Image=Cast<UImage>(GetWidgetFromName(FName(*FString::Printf(TEXT("BreedParentImage%d"),Index)))))
                    PresentPetPortrait(*Image,Parent,World.Codex,bRanch);
                if(auto* Name=Cast<UTextBlock>(GetWidgetFromName(FName(*FString::Printf(TEXT("BreedParentName%d"),Index)))))
                {
                    FText PetName=Parent?Codex->PetName(ParentIDs[Index]):ICText::Get(TEXT("SystemNone"));
                    if (bSameName) PetName=FText::Format(INVTEXT("{0} #{1}"),PetName,FText::AsCultureInvariant(FString::FromInt(ParentIDs[Index])));
                    Name->SetText(ICText::FormatText(Index==0?TEXT("SystemParentA"):TEXT("SystemParentB"),PetName));
                }
            }
            bFirst=bSecond=!Job;bName=Ready;
            bPrimary=Ready||(!Job&&ParentIDs[0]>=0&&ParentIDs[1]>=0&&ParentIDs[0]!=ParentIDs[1]);bSecondary=Job&&!Ready;
            PrimaryLabel->SetText(ICText::Get(Ready?TEXT("PetRosterClaim"):TEXT("PetRosterBreedStart")));
            SecondaryLabel->SetText(ICText::Get(TEXT("PetRosterBreedCancel")));
            if(Job)
            {
                const int32 Minutes=FMath::CeilToInt(FMath::Max(0.,Job->ReadyAtMinute-Clock.GameMinute));
                Detail->SetText(Ready?ICText::Get(TEXT("PetRosterReady")):ICText::FormatText(TEXT("SystemBreedTime"),Minutes/1440,(Minutes/60)%24,Minutes%60));
                if (Job->bAtlasJob && !Ready)
                {
                    const int32 Seconds=FMath::CeilToInt(FMath::Max(0.,Job->ReadyAtPlaySecond-Clock.PlaySecond));
                    const auto Remaining=Seconds>=60?ICText::FormatText(TEXT("CraftWorkMinutesSeconds"),Seconds/60,Seconds%60):
                        ICText::FormatText(TEXT("CraftWorkSeconds"),Seconds);
                    Detail->SetText(ICText::FormatText(TEXT("CraftTimeRemaining"),Remaining));
                }
            }
            else Detail->SetText(ICText::Get(bRanch ? TEXT("PetRosterParents") : TEXT("PetRosterBreedInfo")));
            if (bActivityLayout)
            {
                bFirst=bSecond=false;
                const bool bCanChoose=!Job&&Pets.Num()>2;
                for (const auto* Arrow : {TEXT("RanchParentAPrevious"),TEXT("RanchParentANext"),TEXT("RanchParentBPrevious"),TEXT("RanchParentBNext")})
                    GetWidgetFromName(Arrow)->SetIsEnabled(bCanChoose);
                if (!Job && LastHatchedPet>=0)
                    if (const auto* Child=Codex->FindPet(LastHatchedPet))
                    {
                        Detail->SetText(ICText::Get(TEXT("PetRosterClaimed")));
                        auto* Art=CastChecked<UImage>(GetWidgetFromName(TEXT("RanchResultPhoto")));
                        PresentPetPortrait(*Art,Child,World.Codex,true);
                        GetWidgetFromName(TEXT("RanchResultPhotoBounds"))->SetVisibility(ESlateVisibility::HitTestInvisible);
                        auto* Name=CastChecked<UTextBlock>(GetWidgetFromName(TEXT("RanchResultName")));
                        Name->SetText(Codex->PetName(LastHatchedPet));Name->SetVisibility(ESlateVisibility::HitTestInvisible);
                    }
            }
            break;
        }
        case EICPetPanel::Skills:
            Heading->SetText(Text(TEXT("플레이어 스킬")));
            Detail->SetText(Text(TEXT("획득한 스킬을 골라 해당 무기 슬롯에 설정하세요.")));
            PrimaryLabel->SetText(Text(TEXT("스킬 장착")));
            SecondaryLabel->SetText(Text(TEXT("스킬 해제")));
            bPrimary = bSecondary = !IDs.IsEmpty();
            break;
        case EICPetPanel::Equipment:
        {
            bSecond=true;const int32 Equipped = Codex->GetEquippedPet(Member);
            Heading->SetText(ICText::Get(Fence.IsValid() ? TEXT("PetRanchOwned") : TEXT("PetRosterManage")));
            if (Fence.IsValid())
            {
                bCare = bFarm = true;
                if (CareLabel) CareLabel->SetText(ICText::Get(bRanch ? TEXT("PetRanchBreedAction") : TEXT("PetRanchBreed")));
                FarmLabel->SetText(ICText::Get(bRanch ? TEXT("PetRanchScoutAction") : TEXT("PetRanchScout")));
            }
            const FText Bonus=Preview?Codex->PetBuffText(Preview->PetCodexIndex):FText::GetEmpty();
            Detail->SetText(bRanch?Bonus:FText::Format(ICText::Get(TEXT("PetRosterEquipmentInfo")),Codex->CharacterName(Member),
                Equipped>=0?Codex->PetName(Equipped):ICText::Get(TEXT("PetRosterNone")),Bonus));
            PrimaryLabel->SetText(Text(TEXT("펫 교체")));
            SecondaryLabel->SetText(Text(TEXT("장착 해제")));
            bPrimary = !Member.IsNone() && !Pets.IsEmpty();
            bSecondary = Equipped >= 0;
            if (bRanch) bFirst=bSecond=bPrimary=bSecondary=false;
            break;
        }
    }
    if (bActivityLayout && !bRanchOverview) Heading->SetText(ICText::Get(TEXT("PetRanchActivityProgress")));
    if (bRanchOverview)
    {
        if (auto* Caption=Cast<UTextBlock>(GetWidgetFromName(TEXT("RanchSelectedPetDetail")))) Caption->SetText(Detail->GetText());
        if (auto* Caption=Cast<UTextBlock>(GetWidgetFromName(TEXT("RanchRosterFeedback")))) Caption->SetText(Feedback->GetText());
    }
    First->SetVisibility(bFirst ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    Second->SetVisibility(bSecond ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    NameBox->SetVisibility(bName ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    PrimaryButton->SetVisibility(bPrimary ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    SecondaryButton->SetVisibility(bSecondary ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    CloseButton->SetVisibility(Fence.IsValid() || Mode == EICPetPanel::Breeding || Mode == EICPetPanel::Synthesis ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (auto* Label = Cast<UTextBlock>(GetWidgetFromName(TEXT("PetCloseLabel"))))
        Label->SetText(Fence.IsValid() && bRanch && Mode != EICPetPanel::Equipment ? ICText::Get(TEXT("PetRanchBack")) : ICText::Get(TEXT("PetRanchClose")));
    CareButton->SetVisibility(bCare ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    FarmButton->SetVisibility(bFarm ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UICPetActivitiesWidget::Care()
{
    if (Fence.IsValid() && Mode == EICPetPanel::Equipment) { OpenRanchPage(EICPetPanel::Breeding); return; }
    const int32 Selected = First->GetSelectedIndex();
    auto* Activity = GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>();
    const bool bCared = Pets.IsValidIndex(Selected) && Activity->CareForPet(Fence, Pets[Selected]);
    Feedback->SetText(ICText::Get(bCared ? TEXT("PetCareDone") : TEXT("PetCareUnavailable")));
    RefreshChoices();
}

void UICPetActivitiesWidget::FarmWork()
{
    if (Fence.IsValid() && Mode == EICPetPanel::Equipment) { OpenRanchPage(EICPetPanel::Tracking); return; }
    auto* Activity = GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>();
    const auto& State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->GetCodexState();
    const int32 Selected = First->GetSelectedIndex();
    const bool bRelease = State.FarmPet != INDEX_NONE;
    if ((bRelease || Pets.IsValidIndex(Selected)) && Activity->AssignFarmPet(bRelease ? INDEX_NONE : Pets[Selected]))
        Feedback->SetText(ICText::Get(bRelease ? TEXT("PetFarmReleased") : TEXT("PetFarmAssigned")));
    RefreshChoices();
}

void UICPetActivitiesWidget::Primary()
{
    auto* Codex = GetGameInstance()->GetSubsystem<UICCodexSubsystem>();
    auto* Activities = GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>();
    const auto World = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->ExportState();
    const int32 A = First->GetSelectedIndex(), B = Second->GetSelectedIndex();
    bool bSuccess = false;
    FText Reason;
    switch (Mode)
    {
        case EICPetPanel::Tracking:
            if (!CanUseRanch()) { ShowNotice(ICText::Get(TEXT("PetRosterUnavailable"))); return; }
            if (Activities->TrackingReady(World.Codex.Tracking))
            {
                bSuccess = Activities->ClaimTracking();
                if (bSuccess)
                {
                    LastScoutItem=World.Codex.Tracking.Item;
                    LastScoutCount=World.Codex.Tracking.Count;
                }
                Reason = bSuccess ? FText::Format(Text(TEXT("{0} ×{1} 획득")), Codex->ItemName(World.Codex.Tracking.Item),
                    FText::AsNumber(World.Codex.Tracking.Count)) : Text(TEXT("인벤토리에 보상을 넣을 공간을 확인하세요."));
            }
            else
            {
                bSuccess = IDs.IsValidIndex(A) && Pets.IsValidIndex(B) && Activities->StartTracking(Pets[B], IDs[A]);
                if (bSuccess) { LastScoutItem=NAME_None;LastScoutCount=0; }
            }
            break;
        case EICPetPanel::Synthesis:
            if(Combiner.IsValid()&&Combiner->CanAccess(Cast<AICPlayerController>(GetOwningPlayer()))&&Pets.IsValidIndex(A))bSuccess=Activities->Synthesize(Pets[A],Reason);
            else Reason=ICText::Get(TEXT("PetRosterUnavailable"));
            if(!bSuccess)ShowNotice(Reason);
            break;
        case EICPetPanel::Breeding:
        {
            if (!CanUseRanch()) { ShowNotice(ICText::Get(TEXT("PetRosterUnavailable"))); return; }
            if(World.Codex.Breeding.Contains(Fence))
            {
                bSuccess=Activities->ClaimHatch(Fence,NameBox->GetText().ToString());
                Reason=bSuccess?ICText::Get(TEXT("PetRosterClaimed")):Activities->LastFailure;
                if (bSuccess)
                {
                    LastHatchedPet=World.Codex.NextIndividualID;
                    NameBox->SetText(FText::GetEmpty());
                }
                else ShowNotice(Reason);
            }
            else
            {
                bSuccess=Pets.IsValidIndex(A)&&Pets.IsValidIndex(B)&&Activities->StartBreeding(Fence,Pets[A],Pets[B]);
                if (bSuccess) LastHatchedPet=INDEX_NONE;
                Reason=bSuccess?ICText::Get(TEXT("PetRosterStarted")):Activities->LastFailure;
                if(!bSuccess)ShowNotice(Reason);
            }
            break;
        }
        case EICPetPanel::Skills:
            bSuccess = IDs.IsValidIndex(A) && Codex->SetPlayerSkill(IDs[A], Reason);
            break;
        case EICPetPanel::Equipment:
            if(IDs.IsValidIndex(B))Member=IDs[B];
            bSuccess = Pets.IsValidIndex(A) && Codex->EquipPet(Pets[A], Member);
            break;
    }
    const bool bReportHasResult=bSuccess&&GetWidgetFromName(TEXT("RanchActivityColumns"))&&
        (Mode==EICPetPanel::Tracking||(Mode==EICPetPanel::Breeding&&LastHatchedPet>=0));
    Feedback->SetText(bReportHasResult?FText::GetEmpty():Reason.IsEmpty()
        ?Text(bSuccess?TEXT("설정했습니다."):TEXT("선택을 다시 확인하세요.")):ICLocalization::Localize(Reason));
    RefreshChoices();
}

void UICPetActivitiesWidget::Secondary()
{
    auto* Codex = GetGameInstance()->GetSubsystem<UICCodexSubsystem>();
    const int32 Selection = First->GetSelectedIndex();
    bool bSuccess = false;
    if (Mode == EICPetPanel::Breeding && CanUseRanch()) bSuccess = GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>()->CancelBreeding(Fence);
    if (Mode == EICPetPanel::Skills && IDs.IsValidIndex(Selection)) bSuccess = Codex->UnsetPlayerSkill(IDs[Selection]);
    if (Mode == EICPetPanel::Equipment) bSuccess = Codex->UnequipPet(Member);
    Feedback->SetText(Text(bSuccess ? TEXT("해제했습니다.") : TEXT("해제할 항목을 확인하세요.")));
    RefreshChoices();
}

void UICPetActivitiesWidget::Close()
{
    if (Fence.IsValid() && GetWidgetFromName(TEXT("RanchRosterGrid")) && (Mode == EICPetPanel::Breeding || Mode == EICPetPanel::Tracking))
    {
        Mode = EICPetPanel::Equipment;
        Feedback->SetText(FText::GetEmpty());
        RefreshChoices();
        return;
    }
    if ((Fence.IsValid() || Mode == EICPetPanel::Breeding || Mode == EICPetPanel::Synthesis) && GetOwningLocalPlayer())
        GetOwningLocalPlayer()->GetSubsystem<UICUIManagerSubsystem>()->CloseScreen(this);
}

FReply UICPetActivitiesWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if(Notice&&Notice->GetVisibility()==ESlateVisibility::Visible&&Event.GetKey()==EKeys::Escape){DismissNotice();return FReply::Handled();}
    if ((Fence.IsValid() || Mode == EICPetPanel::Breeding || Mode == EICPetPanel::Synthesis) && (Event.GetKey() == EKeys::Escape || UICGameUserSettings::IsGamepadBackKey(Event.GetKey())))
    {
        Close();
        return FReply::Handled();
    }
    if (Mode==EICPetPanel::Equipment && GetWidgetFromName(TEXT("RanchMemberSelector")))
    {
        const auto Key=Event.GetKey();
        if (Key==EKeys::Left || Key==EKeys::Gamepad_DPad_Left) { PreviousRanchMember(); return FReply::Handled(); }
        if (Key==EKeys::Right || Key==EKeys::Gamepad_DPad_Right) { NextRanchMember(); return FReply::Handled(); }
    }
    return Super::NativeOnPreviewKeyDown(Geometry, Event);
}

void UICPetActivitiesWidget::NativeTick(const FGeometry& Geometry, float DeltaSeconds)
{
    Super::NativeTick(Geometry, DeltaSeconds);
    NextRefresh -= DeltaSeconds;
    if (NextRefresh > 0) return;
    NextRefresh = .75;
    if ((Mode==EICPetPanel::Tracking || Mode==EICPetPanel::Breeding) && GetWidgetFromName(TEXT("RanchActivityColumns")) &&
        GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>()->IdlePets()!=Pets)
    {
        RefreshChoices();
        return;
    }
    ApplyPresentation();
}

void UICPetActivitiesWidget::NativeDestruct()
{
    PetPortraits.Reset();
    PetPortraitScene.Reset();
    Super::NativeDestruct();
}

void UICPetActivitiesWidget::PresentPetPortrait(UImage& Image, const FICMonsterRow* Pet,
    const FICCodexState& CodexState, bool bRanch)
{
    if (!bRanch || !Pet)
    {
        auto* Texture=Pet?Pet->Portrait.LoadSynchronous():nullptr;
        Image.SetBrushFromTexture(Texture,true);
        Image.SetVisibility(Texture?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);
        return;
    }

    auto* Material=PetPortraits.FindRef(Pet->PetCodexIndex).Get();
    if (!Material && GetCachedWidget().IsValid() && FApp::CanEverRender() && !PetPortraits.Contains(Pet->PetCodexIndex))
    {
        if (auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/IsekaiClass/UI/Materials/M_IC_PetPortrait.M_IC_PetPortrait")))
        {
            if (!PetPortraitScene) PetPortraitScene=MakeShared<FICPetPortraitScene>();
            const auto* Activities=GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>();
            const auto* Individual=CodexState.Individuals.Find(Pet->PetCodexIndex);
            if (auto* Target=PetPortraitScene->Capture(*Pet,Individual,*Activities,this))
            {
                Material=UMaterialInstanceDynamic::Create(Base,this);
                Material->SetTextureParameterValue(TEXT("PortraitCapture"),Target);
            }
        }
        PetPortraits.Add(Pet->PetCodexIndex,Material);
    }
    auto Brush=Image.GetBrush();
    Brush.SetResourceObject(Material);
    Brush.SetImageSize(FVector2D(105.));
    Image.SetBrush(Brush);
    Image.SetVisibility(Material?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);
}

void UICPetActivitiesWidget::ShowNotice(FText Message,bool bConfirm)
{
    NoticeText->SetText(Message);ConfirmButton->SetVisibility(bConfirm?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    Notice->SetVisibility(ESlateVisibility::Visible);First->SetIsEnabled(false);Second->SetIsEnabled(false);PrimaryButton->SetIsEnabled(false);SecondaryButton->SetIsEnabled(false);NameBox->SetIsEnabled(false);ReleaseButton->SetIsEnabled(false);
    if (auto* Selector=GetWidgetFromName(TEXT("RanchMemberSelector"))) Selector->SetIsEnabled(false);
    if (auto* Activity=GetWidgetFromName(TEXT("RanchActivityColumns"))) Activity->SetIsEnabled(false);
}
void UICPetActivitiesWidget::DismissNotice()
{
    Notice->SetVisibility(ESlateVisibility::Collapsed);PendingRelease=INDEX_NONE;First->SetIsEnabled(true);Second->SetIsEnabled(true);PrimaryButton->SetIsEnabled(true);SecondaryButton->SetIsEnabled(true);NameBox->SetIsEnabled(true);ReleaseButton->SetIsEnabled(true);
    if (auto* Selector=GetWidgetFromName(TEXT("RanchMemberSelector"))) Selector->SetIsEnabled(true);
    if (auto* Activity=GetWidgetFromName(TEXT("RanchActivityColumns"))) Activity->SetIsEnabled(true);
}
void UICPetActivitiesWidget::Release()
{
    const int32 I=First->GetSelectedIndex();if(Mode!=EICPetPanel::Equipment||!Pets.IsValidIndex(I))return;
    PendingRelease=Pets[I];ShowNotice(FText::Format(ICText::Get(TEXT("PetRosterReleaseWarning")),GetGameInstance()->GetSubsystem<UICCodexSubsystem>()->PetName(PendingRelease)),true);
}
void UICPetActivitiesWidget::ConfirmRelease()
{
    if(Mode!=EICPetPanel::Equipment||PendingRelease<1000)return;
    FText Reason;const bool Done=GetGameInstance()->GetSubsystem<UICPetActivitySubsystem>()->ReleasePet(PendingRelease,Reason);
    DismissNotice();Feedback->SetText(Reason);RefreshChoices();if(!Done)ShowNotice(Reason);
}
