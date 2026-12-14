// 여러 Unreal 블루프린트와 관련 에셋의 설정을 에디터에서 정비합니다.
// 각 도구의 실행 조건에 지정된 프로젝트 에셋을 읽거나 업데이트합니다.

#include "Debug/ICBlueprintMaintenanceLibrary.h"
#include "Components/WidgetComponent.h"
#include "Engine/DataTable.h"
#include "Data/Rows/Items/ICItemRows.h"
#include "Data/Rows/Settings/ICSettingsRows.h"
#include "Enemy/ICMonsterPresentation.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "Components/CapsuleComponent.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "Materials/MaterialInterface.h"
#include "UI/Framework/ICUITheme.h"
#include "UI/Gameplay/ICGameplayLayout.h"
#include "UI/Settings/ICSettingsLayout.h"
#include "UI/Gameplay/ICFirefightHUDLayout.h"
#include "UI/Gameplay/ICMonsterHUDLayout.h"
#include "UI/Gameplay/ICInteractionPromptHUD.h"
#include "UI/Life/ICPlayerHouseWidget.h"
#include "UI/Life/ICGrowthDeskWidget.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "SmartObjectComponent.h"
#include "SmartObjectSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Engine/Font.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "Components/WidgetSwitcher.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"
#if WITH_EDITOR
#include "UI/Codex/ICNPCDirectoryWidget.h"
#include "UI/Dialogue/ICDialogueEntryWidget.h"
#include "UI/Gameplay/ICHungerBubble.h"
#include "UI/Gameplay/ICInventoryMenuWidget.h"
#include "UI/Life/ICLifeWidgets.h"
#include "EngineUtils.h"
#include "Landscape.h"
#include "LandscapeDataAccess.h"
#include "LandscapeEdit.h"
#include "LandscapeEditLayer.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "Life/World/ICPlayerHouse.h"
#include "Life/World/ICHouseStyleRow.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/FontFace.h"
#include "Misc/Paths.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#include "UObject/Package.h"
#include "WidgetBlueprint.h"
#include "Animation/WidgetAnimation.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/UserWidget.h"
#include "UI/Framework/ICUIRootWidget.h"
#include "UI/Settings/ICSettingsWidget.h"
#include "UI/CharacterCreate/ICCharacterCreateWidget.h"
#include "Editor.h"
#include "UI/Framework/ICDisplayPolicy.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Styling/CoreStyle.h"
#include "Components/TextBlock.h"
#include "Components/EditableTextBox.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/SizeBox.h"
#include "UI/Dialogue/ICAffinityHeartsWidget.h"
#include "UI/Gameplay/ICCombatFeedbackWidget.h"
#include "UI/Gameplay/ICMovementCooldownWidget.h"
#include "UI/Gameplay/ICCharacterStatusWidget.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Core/Flow/ICGameFlowSubsystem.h"
#include "Slate/WidgetRenderer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Framework/Application/SlateApplication.h"
#include "RenderingThread.h"
#include "AssetCompilingManager.h"
#include "ShaderCompiler.h"
#include "Engine/Blueprint.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraphNode_Comment.h"
#endif

int32 UICBlueprintMaintenanceLibrary::RefreshRegionalBossVisuals(UWorld* World)
{
#if WITH_EDITOR
    if (!World || World->WorldType != EWorldType::Editor) return 0;
    const auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_Monster.DT_IC_Monster"));
    if (!Table) return 0;
    int32 Changed=0;
    for (TActorIterator<AICEnemyBase> It(World);It;++It)
    {
        auto* Enemy=*It;
        const auto* Row=Table->FindRow<FICMonsterRow>(Enemy->MonsterID,TEXT("Boss appearance"));
        if (!Row || Row->Kind==EICMonsterKind::Normal) continue;
        auto* Mesh=Enemy->GetMesh();
        const double FeetZ=Enemy->GetActorLocation().Z-Enemy->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        Enemy->Modify(); Mesh->Modify();
        if (!ICMonsterPresentation::FitHeight(Mesh,ICMonsterPresentation::NormalFieldHeightCm*Row->VisualScaleMultiplier)) continue;
        ICMonsterPresentation::SetFeetHeight(Mesh,FeetZ);
        if(Enemy->HealthBar){Enemy->HealthBar->Modify();Enemy->HealthBar->SetVisibility(false);}
        Enemy->MarkPackageDirty();++Changed;
    }
    return Changed;
#else
    return 0;
#endif
}

TArray<AActor*> UICBlueprintMaintenanceLibrary::BuildStarterHouseEditorPreview(AICPlayerHouse* House)
{
    TArray<AActor*> Actors;
#if WITH_EDITOR
    if (!House || House->GetWorld()->WorldType != EWorldType::Editor) return Actors;
    FICHouseBuildState Layout;
    if (!Layout.SetStarterLayout()) return Actors;
    for (const auto& Piece : Layout.Pieces)
    {
        auto* Mesh = House->GetPieceMesh(Piece);
        if (!Mesh) continue;
        FActorSpawnParameters Params; Params.ObjectFlags |= RF_Transient;
        auto* Actor = House->GetWorld()->SpawnActor<AStaticMeshActor>(Params);
        if (!Actor) continue;
        auto* Shape=Actor->GetStaticMeshComponent();
        Shape->SetMobility(EComponentMobility::Movable);
        Shape->SetStaticMesh(Mesh);
        Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if (const auto* Style=FICHouseStyleRow::Find(Piece))
            if (auto* Finish=Style->Finish.LoadSynchronous()) Shape->SetMaterial(Piece.IsRoofSection()?2:0,Finish);
        Actor->SetActorTransform(House->MeshTransform(Piece,*Mesh));
        Actor->SetActorLabel(FString::Printf(TEXT("HousePreview_%s_%d_%d"),
            *StaticEnum<EICHousePiece>()->GetNameStringByValue(int64(Piece.Kind)),Piece.Cell.X,Piece.Cell.Y));
        Actor->Tags.Add(TEXT("IC_HousePlacementPreview"));
        Actors.Add(Actor);
    }
#endif
    return Actors;
}

bool UICBlueprintMaintenanceLibrary::PrepareHousePlot(AICPlayerHouse* House, FName PavingLayer)
{
#if WITH_EDITOR
    if (!House || House->GetWorld()->WorldType != EWorldType::Editor)
        return false;

    constexpr double Cell = FICHouseBuildState::CellSize;
    constexpr double Width = FICHouseBuildState::GridWidth * Cell;
    constexpr double South = FICHouseBuildState::FirstRow * Cell;
    constexpr double North = FICHouseBuildState::LastRow * Cell;
    constexpr double GradeBlend = 360;
    const FTransform Plot = House->GetPlotTransform();
    for (TActorIterator<ALandscape> It(House->GetWorld()); It; ++It)
    {
        ALandscape& Landscape = **It;
        auto* Info = Landscape.GetLandscapeInfo();
        FIntRect Extent;
        if (!Info || !Info->GetLandscapeExtent(Extent))
            continue;

        const FTransform LandscapeTransform = Landscape.LandscapeActorToWorld();
        const FVector VertexScale = LandscapeTransform.GetScale3D().GetAbs();
        // The surface is interpolated between landscape vertices. Keep those
        // vertices flat and fully painted even for cells at the plot boundary.
        const double GradePadding = FMath::Max(120.0, FMath::Max(VertexScale.X, VertexScale.Y) * 1.5);
        const double PaintPadding = FMath::Max(VertexScale.X, VertexScale.Y) * .75;
        const double Margin = GradePadding + GradeBlend;
        FBox Bounds(ForceInit);
        for (const double X : {-Margin, Width + Margin})
            for (const double Y : {South - Margin, North + Margin})
                Bounds += LandscapeTransform.InverseTransformPosition(Plot.TransformPosition({X, Y, 0}));
        const FIntPoint Min(FMath::FloorToInt(Bounds.Min.X), FMath::FloorToInt(Bounds.Min.Y));
        const FIntPoint Max(FMath::CeilToInt(Bounds.Max.X), FMath::CeilToInt(Bounds.Max.Y));
        if (Min.X < Extent.Min.X || Min.Y < Extent.Min.Y || Max.X > Extent.Max.X || Max.Y > Extent.Max.Y)
            continue;

        const int32 Stride = Max.X - Min.X + 1;
        FLandscapeEditDataInterface Read(Info, FGuid());
        TMap<FIntPoint, uint16> BaseHeights;
        Read.GetHeightDataFast(Min.X, Min.Y, Max.X, Max.Y, BaseHeights);
        if (BaseHeights.Num() != Stride * (Max.Y - Min.Y + 1))
            continue;

        ULandscapeLayerInfoObject* Paint = nullptr;
        ULandscapeLayerInfoObject* PreviousPaving = nullptr;
        TArray<uint8> BasePaint;
        for (const auto& Layer : Info->Layers)
        {
            auto* LayerInfo = Layer.LayerInfoObj.Get();
            if (!LayerInfo)
                continue;
            TArray<uint8> Weights;
            Weights.Init(0, BaseHeights.Num());
            Read.GetWeightDataFast(LayerInfo, Min.X, Min.Y, Max.X, Max.Y, Weights.GetData(), Stride);
            int32 Total = 0;
            for (const uint8 Weight : Weights) Total += Weight;
            UE_LOG(LogTemp, Display, TEXT("IC_HOUSE_PLOT_LAYER %s %0.1f"), *LayerInfo->GetLayerName().ToString(),
                double(Total) / Weights.Num());
            if (LayerInfo->GetLayerName() == PavingLayer)
            {
                Paint = LayerInfo;
                BasePaint = MoveTemp(Weights);
            }
            else if (LayerInfo->GetLayerName() == FName(TEXT("Layer_3")))
                PreviousPaving = LayerInfo;
        }
        if (PavingLayer.IsNone())
            return true;
        if (!Paint)
            return false;

        const bool bLayered = Landscape.HasLayersContent();
        const FName EditName(TEXT("Player House Plot"));
        FGuid EditGuid;
        bool bRepainting = false;
        ULandscapeEditLayerBase* PlotEditLayer = nullptr;
        if (bLayered)
        {
            PlotEditLayer = Landscape.GetEditLayer(EditName);
            bRepainting = PlotEditLayer != nullptr;
            if (!PlotEditLayer) PlotEditLayer = Landscape.GetEditLayer(Landscape.CreateLayer(EditName));
            if (!PlotEditLayer)
                return false;
            EditGuid = PlotEditLayer->GetGuid();
            // A later lawn restoration layer can otherwise cover a strip of the
            // construction area. This dedicated plot layer owns the final grade.
            const int32 PlotIndex = Landscape.GetLayerIndex(EditGuid);
            const int32 TopIndex = Landscape.GetEditLayers().Num()-1;
            UE_LOG(LogTemp, Display, TEXT("IC_HOUSE_PLOT_EDIT_ORDER %d -> %d"), PlotIndex, TopIndex);
            if (PlotIndex != TopIndex && !Landscape.ReorderLayer(PlotIndex, TopIndex)) return false;
        }

        TMap<FIntPoint, uint16> ExistingPlotHeights;
        if (bRepainting)
        {
            FLandscapeEditDataInterface PlotRead(Info, EditGuid);
            PlotRead.GetHeightDataFast(Min.X, Min.Y, Max.X, Max.Y, ExistingPlotHeights);
        }
        TArray<uint16> Heights;
        TArray<uint8> Weights;
        Heights.Reserve(BaseHeights.Num());
        Weights.Reserve(BaseHeights.Num());
        const int32 Target = LandscapeDataAccess::GetTexHeight(
            LandscapeTransform.InverseTransformPosition(Plot.GetLocation() - FVector(0, 0, 25)).Z);
        for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
            for (int32 X = Min.X; X <= Max.X; ++X)
            {
                const FVector Local = Plot.InverseTransformPosition(LandscapeTransform.TransformPosition({double(X), double(Y), 0}));
                const double Distance = FMath::Max(FMath::Max(-Local.X, Local.X - Width), FMath::Max(South - Local.Y, Local.Y - North));
                const double Grade = 1 - FMath::SmoothStep(GradePadding, Margin, Distance);
                const double Pave = 1 - FMath::SmoothStep(PaintPadding, GradePadding, Distance);
                const int32 Base = BaseHeights.FindChecked({X, Y});
                const int32 BaseWeight = bLayered ? 0 : BasePaint[Heights.Num()];
                const uint16* Prior = ExistingPlotHeights.Find({X,Y});
                const int32 Existing = bLayered ? (Prior ? int32(*Prior) : 32768) : Base;
                Heights.Add(uint16(FMath::Clamp(Existing + FMath::RoundToInt((Target - Base) * Grade), 0, 65535)));
                Weights.Add(uint8(FMath::RoundToInt(FMath::Lerp(double(BaseWeight), 255.0, Pave))));
            }

        FLandscapeEditDataInterface Edit(Info, EditGuid);
        Edit.SetHeightData(Min.X, Min.Y, Max.X, Max.Y, Heights.GetData(), Stride, true);
        if (bRepainting)
        {
            if (PreviousPaving)
            {
                TArray<uint8> Cleared;
                Cleared.Init(0, Weights.Num());
                Edit.SetAlphaData(PreviousPaving, Min.X, Min.Y, Max.X, Max.Y, Cleared.GetData(), Stride);
            }
            // Legacy weight blending normalizes against other targets only after the edit layers merge.
            // Subtract the competing paint in this edit layer to fully replace it within the rectangle.
            if (Paint->GetBlendMethod() == ELandscapeTargetLayerBlendMethod::FinalWeightBlending)
                for (const auto& Layer : Info->Layers)
                {
                    auto* Other = Layer.LayerInfoObj.Get();
                    if (!Other || Other == Paint || Other == PreviousPaving || Other == ALandscape::VisibilityLayer ||
                        Other->GetBlendMethod() != ELandscapeTargetLayerBlendMethod::FinalWeightBlending)
                        continue;
                    PlotEditLayer->AddOrUpdateWeightmapAllocationLayerBlend(Other, true, true);
                    Edit.SetAlphaData(Other, Min.X, Min.Y, Max.X, Max.Y, Weights.GetData(), Stride);
                }
        }
        Edit.SetAlphaData(Paint, Min.X, Min.Y, Max.X, Max.Y, Weights.GetData(), Stride);
        Edit.Flush();
        if (bLayered)
        {
            Landscape.RequestLayersContentUpdateForceAll();
            Landscape.ForceUpdateLayersContent();
        }
        Landscape.MarkPackageDirty();
        FLandscapeEditDataInterface Verify(Info, FGuid());
        TArray<uint8> NewPaint;
        TMap<FIntPoint, uint16> NewHeights;
        Verify.GetHeightDataFast(Min.X, Min.Y, Max.X, Max.Y, NewHeights);
        NewPaint.Init(0, Weights.Num());
        Verify.GetWeightDataFast(Paint, Min.X, Min.Y, Max.X, Max.Y, NewPaint.GetData(), Stride);
        int32 PaintedCells = 0;
        int32 FlatCells = 0;
        for (int32 Row = FICHouseBuildState::FirstRow; Row < FICHouseBuildState::LastRow; ++Row)
            for (int32 Column = 0; Column < FICHouseBuildState::GridWidth; ++Column)
            {
                const FVector Sample = LandscapeTransform.InverseTransformPosition(Plot.TransformPosition({(Column + .5) * Cell, (Row + .5) * Cell, 0}));
                const int32 Index = (FMath::RoundToInt(Sample.Y) - Min.Y) * Stride + FMath::RoundToInt(Sample.X) - Min.X;
                if (NewPaint.IsValidIndex(Index) && NewPaint[Index] >= 240) ++PaintedCells;
                else UE_LOG(LogTemp, Warning, TEXT("IC_HOUSE_PLOT_PAINT_MISS Cell=%d,%d Weight=%d"),
                    Column, Row, NewPaint.IsValidIndex(Index) ? int32(NewPaint[Index]) : -1);
                const uint16* Height = NewHeights.Find({FMath::RoundToInt32(Sample.X), FMath::RoundToInt32(Sample.Y)});
                if (Height && FMath::Abs(int32(*Height) - Target) <= 1) ++FlatCells;
            }
        UE_LOG(LogTemp, Display, TEXT("IC_HOUSE_PLOT_PAINT %s %d/%d cells"), *Paint->GetLayerName().ToString(),
            PaintedCells, FICHouseBuildState::GridWidth * FICHouseBuildState::GridDepth);
        UE_LOG(LogTemp, Display, TEXT("IC_HOUSE_PLOT_FLAT %d/%d cells"), FlatCells,
            FICHouseBuildState::GridWidth * FICHouseBuildState::GridDepth);
        if (bRepainting && PaintedCells != FICHouseBuildState::GridWidth * FICHouseBuildState::GridDepth)
            return false;
        if (FlatCells != FICHouseBuildState::GridWidth * FICHouseBuildState::GridDepth) return false;
        return true;
    }
#endif
    return false;
}

UFont* UICBlueprintMaintenanceLibrary::CreateFrontendFont(const FString& RegularFile,const FString& BoldFile)
{
#if WITH_EDITOR
    const TCHAR* PackageName=TEXT("/Game/IsekaiClass/UI/Fonts/FONT_IC_UI");
    auto* Font=LoadObject<UFont>(nullptr,TEXT("/Game/IsekaiClass/UI/Fonts/FONT_IC_UI.FONT_IC_UI"));
    if(Font)return Font;
    auto* Package=CreatePackage(PackageName);
    Font=NewObject<UFont>(Package,TEXT("FONT_IC_UI"),RF_Public|RF_Standalone);
    Font->FontCacheType=EFontCacheType::Runtime;
    for(int32 I=0;I<2;++I)
    {
        const FString& File=I==0?RegularFile:BoldFile;
        TArray<uint8> Bytes;if(!FFileHelper::LoadFileToArray(Bytes,*File))return nullptr;
        const FName Name=I==0?TEXT("Regular"):TEXT("Bold");
        auto* Face=NewObject<UFontFace>(Font,Name);
        Face->InitializeFromBulkData(File,EFontHinting::Default,Bytes.GetData(),Bytes.Num());
        Face->LoadingPolicy=EFontLoadingPolicy::Inline;
        auto& Entry=Font->GetMutableInternalCompositeFont().DefaultTypeface.Fonts.AddDefaulted_GetRef();
        Entry.Name=Name;Entry.Font=FFontData(Face);
    }
    Package->MarkPackageDirty();return Font;
#else
    return nullptr;
#endif
}

#if WITH_EDITOR
static UFont* CreateCompositeStoryFont(const TCHAR* FontName, const FString& RegularFile, const FString& BoldFile)
{
    const FString PackageName = FString::Printf(TEXT("/Game/IsekaiClass/UI/Fonts/%s"), FontName);
    const FString ObjectPath = PackageName + TEXT(".") + FontName;
    if (auto* Existing = LoadObject<UFont>(nullptr, *ObjectPath)) return Existing;
    TArray<uint8> Regular, Bold;
    if (!FFileHelper::LoadFileToArray(Regular, *RegularFile) ||
        (!BoldFile.IsEmpty() && !FFileHelper::LoadFileToArray(Bold, *BoldFile))) return nullptr;
    auto* Existing=LoadObject<UFont>(nullptr,TEXT("/Game/IsekaiClass/UI/Fonts/FONT_IC_UI.FONT_IC_UI"));
    if(!Existing)return nullptr;
    auto* Package = CreatePackage(*PackageName);
    auto* Font = NewObject<UFont>(Package, FontName, RF_Public | RF_Standalone);
    Font->FontCacheType=EFontCacheType::Runtime;
    auto& Composite=Font->GetMutableInternalCompositeFont();
    const int32 FaceCount = BoldFile.IsEmpty() ? 1 : 2;
    for (int32 Index = 0; Index < FaceCount; ++Index)
    {
        const FName FaceName=Index==0?TEXT("Regular"):TEXT("Bold");
        const auto& Bytes=Index==0?Regular:Bold;const FString& File=Index==0?RegularFile:BoldFile;
        auto* Face=NewObject<UFontFace>(Font,FaceName);
        Face->InitializeFromBulkData(File,EFontHinting::Default,Bytes.GetData(),Bytes.Num());Face->LoadingPolicy=EFontLoadingPolicy::Inline;
        auto& Entry=Composite.DefaultTypeface.Fonts.AddDefaulted_GetRef();Entry.Name=FaceName;Entry.Font=FFontData(Face);
    }
    // Each font owns its inline fallback face: another font's private
    // subobject cannot be serialized as an external package reference.
    const FString FallbackFile=FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf");
    TArray<uint8> FallbackBytes;
    if(!FFileHelper::LoadFileToArray(FallbackBytes,*FallbackFile))return nullptr;
    auto* Fallback=NewObject<UFontFace>(Font,TEXT("IC_CJK_Fallback"));
    Fallback->InitializeFromBulkData(FallbackFile,EFontHinting::Default,FallbackBytes.GetData(),FallbackBytes.Num());
    Fallback->LoadingPolicy=EFontLoadingPolicy::Inline;
    const auto AddFallback=[Fallback](FTypeface& Typeface)
    {
        for(const FName Name:{FName(TEXT("Regular")),FName(TEXT("Bold"))})
        {auto& Entry=Typeface.Fonts.AddDefaulted_GetRef();Entry.Name=Name;Entry.Font=FFontData(Fallback);}
    };
    AddFallback(Composite.FallbackTypeface.Typeface);
    auto& Japanese=Composite.SubTypefaces.AddDefaulted_GetRef();
    Japanese.EditorName=TEXT("Japanese");Japanese.Cultures=TEXT("ja");
    Japanese.CharacterRanges.Add(FInt32Range::Inclusive(0x3000,0x30FF));
    Japanese.CharacterRanges.Add(FInt32Range::Inclusive(0x3400,0x9FFF));
    Japanese.CharacterRanges.Add(FInt32Range::Inclusive(0xFF00,0xFFEF));AddFallback(Japanese.Typeface);
    Composite.MakeDirty();Package->MarkPackageDirty();return Font;
}
#endif

UFont* UICBlueprintMaintenanceLibrary::CreateStoryFont(const FString& RegularFile,const FString& BoldFile)
{
#if WITH_EDITOR
    return CreateCompositeStoryFont(TEXT("FONT_IC_StoryPlex"), RegularFile, BoldFile);
#else
    return nullptr;
#endif
}

UFont* UICBlueprintMaintenanceLibrary::CreateDialogueFont(const FString& RegularFile, const FString& BoldFile)
{
#if WITH_EDITOR
    return CreateCompositeStoryFont(TEXT("FONT_IC_DialogueMyeongjo"), RegularFile, BoldFile);
#else
    return nullptr;
#endif
}

UFont* UICBlueprintMaintenanceLibrary::CreateQuestObjectiveFont(const FString& RegularFile, const FString& BoldFile)
{
#if WITH_EDITOR
    return CreateCompositeStoryFont(TEXT("FONT_IC_QuestObjectiveJua"), RegularFile, BoldFile);
#else
    return nullptr;
#endif
}

int32 UICBlueprintMaintenanceLibrary::ApplyStoryFont(UBlueprint* Blueprint)
{
#if WITH_EDITOR
    auto* Widget=Cast<UWidgetBlueprint>(Blueprint);
    auto* Font=LoadObject<UFont>(nullptr,TEXT("/Game/IsekaiClass/UI/Fonts/FONT_IC_StoryPlex.FONT_IC_StoryPlex"));
    if(!Widget||!Widget->WidgetTree||!Font)return -1;
    int32 Count=0;
    Widget->WidgetTree->ForEachWidget([&](UWidget* Child)
    {
        auto* Text=Cast<UTextBlock>(Child);if(!Text)return;
        const FString Name=Text->GetName();
        if(!Name.Contains(TEXT("Title"))&&!Name.Contains(TEXT("Heading"))&&!Name.Contains(TEXT("Speaker"))&&
           Name!=TEXT("DialogueText")&&Name!=TEXT("StoryBody"))return;
        auto Style=Text->GetFont();Style.FontObject=Font;
        Style.TypefaceFontName=Style.Size>=24?TEXT("Bold"):TEXT("Regular");
        Text->SetFont(Style);++Count;
    });
    if(Count)FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Widget);
    return Count;
#else
    return -1;
#endif
}

bool UICBlueprintMaintenanceLibrary::SetTitleLogo(UBlueprint* Blueprint,UTexture2D* Logo)
{
#if WITH_EDITOR
    auto* BP=Cast<UWidgetBlueprint>(Blueprint);if(!BP||!BP->WidgetTree||!Logo)return false;
    auto* Title=BP->WidgetTree->FindWidget(TEXT("TXT_Title"));
    auto* Parent=Title?Cast<UVerticalBox>(Title->GetParent()):nullptr;
    if(!Parent)return false;
    if(auto* ExistingImage=BP->WidgetTree->FindWidget(TEXT("IMG_TitleLogo")))
    {
        ExistingImage->bIsVariable=true;
        BP->WidgetVariableNameToGuidMap.FindOrAdd(ExistingImage->GetFName(),FGuid::NewGuid());
        if(auto* ExistingSize=BP->WidgetTree->FindWidget(TEXT("LogoSize")))
        {ExistingSize->bIsVariable=true;BP->WidgetVariableNameToGuidMap.FindOrAdd(ExistingSize->GetFName(),FGuid::NewGuid());}
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);return true;
    }
    const int32 Index=Parent->GetChildIndex(Title);if(Index==INDEX_NONE)return false;
    auto* Size=BP->WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("LogoSize"));
    Size->SetWidthOverride(480);Size->SetHeightOverride(145);
    auto* Image=BP->WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("IMG_TitleLogo"));
    FSlateBrush Brush;Brush.SetResourceObject(Logo);Brush.DrawAs=ESlateBrushDrawType::Image;
    // The supplied logo is a full screenshot; display only its logo region.
    Brush.SetUVRegion(FBox2D(FVector2D(.35,.34),FVector2D(.65,.50)));Image->SetBrush(Brush);
    Size->SetContent(Image);Image->bIsVariable=true;Size->bIsVariable=true;
    BP->WidgetVariableNameToGuidMap.FindOrAdd(Image->GetFName(),FGuid::NewGuid());
    BP->WidgetVariableNameToGuidMap.FindOrAdd(Size->GetFName(),FGuid::NewGuid());
    if(auto* Slot=Cast<UVerticalBoxSlot>(Parent->InsertChildAt(Index,Size)))
    {Slot->SetHorizontalAlignment(HAlign_Center);Slot->SetPadding(FMargin(0,0,0,24));}
    else return false;
    Title->SetVisibility(ESlateVisibility::Collapsed);
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);return true;
#else
    return false;
#endif
}

bool UICBlueprintMaintenanceLibrary::SetTitleLogoMaterial(UBlueprint* Blueprint, UMaterialInterface* Material)
{
#if WITH_EDITOR
    auto* BP=Cast<UWidgetBlueprint>(Blueprint);
    auto* Logo=BP&&BP->WidgetTree?Cast<UImage>(BP->WidgetTree->FindWidget(TEXT("IMG_TitleLogo"))):nullptr;
    if(!Logo||!Material)return false;
    FSlateBrush Brush=Logo->GetBrush();
    Brush.SetResourceObject(Material);
    Logo->Modify();
    Logo->SetBrush(Brush);
    FBlueprintEditorUtils::MarkBlueprintAsModified(BP);
    return true;
#else
    return false;
#endif
}

bool UICBlueprintMaintenanceLibrary::EnsureFrontendFontFallback()
{
#if WITH_EDITOR
    auto* Font=LoadObject<UFont>(nullptr,TEXT("/Game/IsekaiClass/UI/Fonts/FONT_IC_UI.FONT_IC_UI"));
    if (!Font) return false;
    auto& Composite=Font->GetMutableInternalCompositeFont();
    const bool bHasJapanese=Composite.SubTypefaces.ContainsByPredicate([](const FCompositeSubFont& Face)
    { return Face.Cultures == TEXT("ja"); });
    if (bHasJapanese && Composite.FallbackTypeface.Typeface.Fonts.Num()>0) return true;

    const FString File=FPaths::EngineContentDir()/TEXT("Slate/Fonts/DroidSansFallback.ttf");
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes,*File)) return false;
    Font->Modify();
    auto* Face=NewObject<UFontFace>(Font,TEXT("IC_CJK_Fallback"));
    Face->InitializeFromBulkData(File,EFontHinting::Default,Bytes.GetData(),Bytes.Num());
    Face->LoadingPolicy=EFontLoadingPolicy::Inline;
    auto AddFaces=[Face](FTypeface& Typeface)
    {
        for (const FName Name : {FName(TEXT("Regular")),FName(TEXT("Bold"))})
        {
            auto& Entry=Typeface.Fonts.AddDefaulted_GetRef();
            Entry.Name=Name;Entry.Font=FFontData(Face);
        }
    };
    if (Composite.FallbackTypeface.Typeface.Fonts.IsEmpty()) AddFaces(Composite.FallbackTypeface.Typeface);
    if (!bHasJapanese)
    {
        auto& Japanese=Composite.SubTypefaces.AddDefaulted_GetRef();
        Japanese.EditorName=TEXT("Japanese");
        Japanese.Cultures=TEXT("ja");
        Japanese.CharacterRanges.Add(FInt32Range::Inclusive(0x3000,0x30FF));
        Japanese.CharacterRanges.Add(FInt32Range::Inclusive(0x3400,0x9FFF));
        Japanese.CharacterRanges.Add(FInt32Range::Inclusive(0xFF00,0xFFEF));
        AddFaces(Japanese.Typeface);
    }
    Composite.MakeDirty();
    Font->MarkPackageDirty();
    return true;
#else
    return false;
#endif
}

FString UICBlueprintMaintenanceLibrary::ExportUIStrings(UStringTable* Table)
{
    return Table ? Table->GetStringTable()->ExportStringsToCSVString() : FString();
}

bool UICBlueprintMaintenanceLibrary::ImportUIStrings(UStringTable* Table,const FString& File)
{
    if (!Table) return false;
    Table->Modify();
    if (!Table->GetMutableStringTable()->ImportStringsFromCSVFile(File)) return false;
    Table->MarkPackageDirty();
    return true;
}

TArray<FName> UICBlueprintMaintenanceLibrary::GetFrontendWidgetNames(UBlueprint* Blueprint)
{
    TArray<FName> Names;
#if WITH_EDITOR
    if(auto* Widget=Cast<UWidgetBlueprint>(Blueprint))
    {
        TArray<UWidget*> All;Widget->WidgetTree->GetAllWidgets(All);
        for(auto* Entry:All)Names.Add(Entry->GetFName());
    }
#endif
    return Names;
}

FString UICBlueprintMaintenanceLibrary::InspectFrontendWidget(UBlueprint* Blueprint)
{
    FString Result;
#if WITH_EDITOR
    auto* BP=Cast<UWidgetBlueprint>(Blueprint);if(!BP||!BP->WidgetTree)return Result;
    TArray<TSharedPtr<FJsonValue>> Rows;
    BP->WidgetTree->ForEachWidget([&](UWidget* Widget)
    {
        auto Row=MakeShared<FJsonObject>();Row->SetStringField(TEXT("name"),Widget->GetName());Row->SetStringField(TEXT("class"),Widget->GetClass()->GetPathName());
        Row->SetStringField(TEXT("parent"),GetNameSafe(Widget->GetParent()));
        auto Brush=[&](const TCHAR* Key,const FSlateBrush& Value){Row->SetStringField(Key,GetPathNameSafe(Value.GetResourceObject()));Row->SetStringField(FString(Key)+TEXT("_tint"),Value.TintColor.GetSpecifiedColor().ToString());};
        if(auto* Image=Cast<UImage>(Widget))Brush(TEXT("image"),Image->GetBrush());
        if(auto* Border=Cast<UBorder>(Widget)){Brush(TEXT("border"),Border->Background);Row->SetStringField(TEXT("color"),Border->GetBrushColor().ToString());}
        if(auto* Button=Cast<UButton>(Widget)){Brush(TEXT("normal"),Button->GetStyle().Normal);Brush(TEXT("hovered"),Button->GetStyle().Hovered);}
        if(auto* Text=Cast<UTextBlock>(Widget)){Row->SetStringField(TEXT("text"),Text->GetText().ToString());Row->SetNumberField(TEXT("font"),Text->GetFont().Size);}
        if(auto* Placement=Cast<UCanvasPanelSlot>(Widget->Slot)){Row->SetStringField(TEXT("position"),Placement->GetPosition().ToString());Row->SetStringField(TEXT("size"),Placement->GetSize().ToString());}
        Rows.Add(MakeShared<FJsonValueObject>(Row));
    });
    auto Writer=TJsonWriterFactory<>::Create(&Result);FJsonSerializer::Serialize(Rows,Writer);
#endif
    return Result;
}

bool UICBlueprintMaintenanceLibrary::RenderFrontendPreview(UBlueprint* Blueprint,const FString& File,int32 Width,int32 Height,int32 Question,bool bDesignerPreview)
{
#if WITH_EDITOR
    auto* BP=Cast<UWidgetBlueprint>(Blueprint);if(!BP||!BP->WidgetTree||Width<1||Height<1||!FSlateApplication::IsInitialized())return false;
    const bool bSettings=BP->GetFName()==TEXT("WBP_IC_Settings");
    UUserWidget* Preview=nullptr;
    if(bSettings)Preview=NewObject<UICSettingsWidget>(GetTransientPackage(),BP->GeneratedClass);
    else Preview=NewObject<UICUIRootWidget>(GetTransientPackage());
    if(!Preview)return false;
    if(bSettings)Preview->Initialize();
    if (!bSettings)
    {
        Preview->WidgetTree=DuplicateObject<UWidgetTree>(BP->WidgetTree,Preview);
        if (bDesignerPreview)
            Preview->SetDesignerFlags(EWidgetDesignFlags::Designing | EWidgetDesignFlags::Previewing);
    }
    Preview->SetIsEnabled(true);
    if (BP->GetFName() == TEXT("WBP_CharacterCreate") && Question >= 0 && Question <= 5)
    {
        const bool bIdentity = Question == 0 || Question == 5;
        UICCharacterCreateWidget::ApplyStepVisuals(Preview->WidgetTree, bIdentity ? 0 : Question, Question == 5 ? 0 : 1);
        auto SetText=[Preview](const TCHAR* Name,FText Text){if(auto* Widget=Cast<UTextBlock>(Preview->WidgetTree->FindWidget(Name)))Widget->SetText(Text);};
        SetText(TEXT("TXT_Question"),ICFrontendLayout::Text(*FString::Printf(TEXT("Question%d"),Question+1)));
        if(auto* Name=Cast<UEditableTextBox>(Preview->WidgetTree->FindWidget(TEXT("EDIT_Name"))))
        {if(bIdentity)Name->SetText(FText::FromString(TEXT("민서")));}
        if(auto* Keyboard=Preview->WidgetTree->FindWidget(TEXT("NameKeyboard")))Keyboard->SetVisibility(ESlateVisibility::Collapsed);
        if(auto* Help=Preview->WidgetTree->FindWidget(TEXT("TXT_CreationHelp")))Help->SetVisibility(ESlateVisibility::Collapsed);
        auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Settings/DT_IC_CreationOptions.DT_IC_CreationOptions"));
        for(int32 I=0;I<4;++I)
        {
            auto* Button=Cast<UButton>(Preview->WidgetTree->FindWidget(FName(*FString::Printf(TEXT("BTN_Choice%d"),I))));
            if (!Button || !Table || bIdentity) continue;
            if (auto* Row = Table->FindRow<FICCreationOptionRow>(FName(*FString::Printf(TEXT("Q%d_%d"), Question + 1, I + 1)), TEXT("Preview")))
                if (auto* Text = Cast<UTextBlock>(Button->GetContent())) Text->SetText(Row->Label);
        }
    }
    if(BP->GetFName()==TEXT("WBP_IC_GameMenu")&&Question>=0&&Question<5)
    {
        if(auto* Pages=Cast<UWidgetSwitcher>(Preview->WidgetTree->FindWidget(TEXT("MenuPages"))))Pages->SetActiveWidgetIndex(Question);
        const TCHAR* Tabs[]={TEXT("Party"),TEXT("Inventory"),TEXT("Quest"),TEXT("Codex"),TEXT("Settings")};
        for(int32 I=0;I<5;++I)ICUITheme::SetSelected(Cast<UButton>(Preview->WidgetTree->FindWidget(FName(*(TEXT("TAB_")+FString(Tabs[I]))))),I==Question);
    }
    if(BP->GetFName()==TEXT("WBP_IC_Map"))
    {
        auto SetText=[Preview](const TCHAR* Name,const FText& Value){if(auto* T=Cast<UTextBlock>(Preview->WidgetTree->FindWidget(Name)))T->SetText(Value);};
        SetText(TEXT("TXT_MapTitle"),FText::FromString(TEXT("워프 · 목적지 선택")));
        SetText(TEXT("TXT_MapHelp"),FText::FromString(TEXT("목적지 클릭 / ↑↓ 선택 · 확인  |  이동 500G · 보유 2,000G\n잠긴 목적지는 현장의 워프돌과 상호작용하면 열립니다.")));
        const TCHAR* Names[]={TEXT("집"),TEXT("마을여관"),TEXT("추억의 다리"),TEXT("폐허 마을")};
        for(int32 I=0;I<4;++I)SetText(*FString::Printf(TEXT("TXT_Warp%d"),I),FText::FromString(FString(Names[I])+(I<2?TEXT("\n이동 가능"):TEXT("\n잠김 · 워프돌에서 활성화"))));
        if(auto* W=Preview->WidgetTree->FindWidget(TEXT("WarpConfirm")))W->SetVisibility(Question==1?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
        SetText(TEXT("TXT_WarpQuestion"),FText::FromString(TEXT("집으로 이동하겠습니까?\n\n이동 비용: 500G · 보유 2,000G")));
    }
    FWidgetRenderer Renderer(BP->GetFName()!=TEXT("WBP_IC_Map"));
    FAssetCompilingManager::Get().FinishAllCompilation();
    TSharedRef<SWidget> Surface=Preview->TakeWidget();
    if (bDesignerPreview)
    {
        if (auto* Cooldown = Preview->GetWidgetFromName(TEXT("HUD_MovementCooldown")))
            Cooldown->SetVisibility(ESlateVisibility::Collapsed);
        if (auto* Slots = Cast<UUserWidget>(Preview->GetWidgetFromName(TEXT("HUD_QuickSlots"))))
        {
            for (int32 Index = 0; Index < 4; ++Index)
            {
                auto* Slot = Cast<UUserWidget>(Slots->GetWidgetFromName(*FString::Printf(TEXT("QuickSlot%d"), Index + 1)));
                if (!Slot) continue;
                if (auto* Item = Slot->GetWidgetFromName(TEXT("IMG_ItemIcon")))
                    Item->SetVisibility(ESlateVisibility::Collapsed);
                if (auto* Keys = Cast<UWidgetSwitcher>(Slot->GetWidgetFromName(TEXT("QuickSlotKeyArt"))))
                    Keys->SetActiveWidgetIndex(Index);
            }
        }
    }
    if(auto* Settings=Cast<UICSettingsWidget>(Preview))Settings->SelectTab(FMath::Clamp(Question,0,4));
    if(BP->GetFName()==TEXT("WBP_GameHUD")||BP->GetFName()==TEXT("WBP_IC_GameMenu"))
        Surface=SNew(SBorder).Padding(0).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(.055f,.075f,.10f))
            [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
            [SNew(SBox).WidthOverride(ICDisplayPolicy::DesignWidth).HeightOverride(ICDisplayPolicy::DesignHeight)[Surface]]];
    auto* Target=Renderer.DrawWidget(Surface,FVector2D(Width,Height));
    if(!Target)return false;
    Renderer.DrawWidget(Target,Surface,FVector2D(Width,Height),.1f);
    FlushRenderingCommands();
    TArray<FColor> Pixels;FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);
    if(!Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,Flags))return false;
    TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(Width,Height,Pixels,PNG);
    return FFileHelper::SaveArrayToFile(PNG,*File);
#else
    return false;
#endif
}

bool UICBlueprintMaintenanceLibrary::PrepareManagedWidget(UBlueprint* Blueprint,FName Kind)
{
#if WITH_EDITOR
    auto* BP=Cast<UWidgetBlueprint>(Blueprint);if(!BP||!BP->WidgetTree)return false;
    BP->Modify();
    if(Kind==TEXT("Prologue"))
        for(const auto* Name:{TEXT("Prompt"),TEXT("SkipPrompt")})
            if(auto* Label=Cast<UTextBlock>(BP->WidgetTree->FindWidget(Name))){Label->SetAutoWrapText(false);Label->SetWrapTextAt(0);}
    if(Kind==TEXT("Status"))
    {
        UICCharacterStatusWidget::BuildSkillCooldownOverlay(BP->WidgetTree);
    }
    if (Kind == TEXT("NPCGiftPicker") && !ICGameplayLayout::EnsureGiftReceipt(BP->WidgetTree)) return false;
    if(Kind==TEXT("HUD"))
    {
        ICGameplayLayout::EnsureGameClock(BP->WidgetTree);
        if(!BP->WidgetTree->FindWidget(TEXT("HUD_AimReticle")))
        {
            auto* Type=LoadClass<UUserWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_Crosshair.WBP_IC_Crosshair_C"));
            auto* Canvas=Cast<UCanvasPanel>(BP->WidgetTree->RootWidget);if(!Type||!Canvas)return false;
            auto* Aim=BP->WidgetTree->ConstructWidget<UUserWidget>(Type,TEXT("HUD_AimReticle"));Aim->SetVisibility(ESlateVisibility::Collapsed);
            auto* S=Canvas->AddChildToCanvas(Aim);S->SetAnchors(FAnchors(.5,.5));S->SetAlignment({.5,.5});S->SetSize({64,64});
        }
    }
    if(Kind==TEXT("Feedback")&&!BP->WidgetTree->FindWidget(TEXT("TXT_LockOn")))
    {
        auto* Canvas=Cast<UCanvasPanel>(BP->WidgetTree->FindWidget(TEXT("FeedbackCanvas")));if(!Canvas)return false;
        auto* Marker=BP->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),TEXT("TXT_LockOn"));Marker->SetText(NSLOCTEXT("ICCombat","LockOnMarker","◎"));Marker->SetFont(ICFrontendLayout::Font(34,true));Marker->SetJustification(ETextJustify::Center);Marker->SetColorAndOpacity(FLinearColor(1,.76f,.18f));Marker->SetVisibility(ESlateVisibility::Collapsed);
        auto* S=Canvas->AddChildToCanvas(Marker);S->SetSize({64,64});S->SetAlignment({.5f,.5f});
    }
    BP->WidgetTree->ForEachWidget([&](UWidget* W){W->bIsVariable=true;BP->WidgetVariableNameToGuidMap.FindOrAdd(W->GetFName(),FGuid::NewGuid());});
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);return true;
#else
    return false;
#endif
}

bool UICBlueprintMaintenanceLibrary::BuildFrontendWidget(UBlueprint* Blueprint,FName Kind)
{
#if WITH_EDITOR
    auto* Widget=Cast<UWidgetBlueprint>(Blueprint);if(!Widget||!Widget->WidgetTree)return false;
    const bool bMoveHouseTitle = Kind == TEXT("PlayerHouseRightTitle");
    const bool bBuildBossBar = Kind == TEXT("SegmentedBossHUD");
    const bool bAddPrompts = Kind == TEXT("InteractionPromptHUD");
    const bool bSettingsWatercolor = Kind == TEXT("SettingsWatercolorMenu");
    const bool bSharedMenu = Kind == TEXT("SharedWatercolorMenu");
    const bool bSharedMenuLayout = Kind == TEXT("SharedMenuLayout");
    const bool bShopRow = Kind == TEXT("ShopItemRow");
    const bool bServiceEntry = Kind == TEXT("DialogueEntryService");
    const bool bBagSlot = Kind == TEXT("InventoryBagSlot");
    const bool bExistingWidgetTree = Kind == TEXT("ExistingWidgetTree") || bMoveHouseTitle || bBuildBossBar ||
        bAddPrompts || bSettingsWatercolor || bSharedMenu || bSharedMenuLayout || bShopRow || bServiceEntry || bBagSlot;
    const bool bRefreshWidgetGuids = Kind == TEXT("RefreshWidgetGuids");
    if (bMoveHouseTitle && !UICPlayerHouseWidget::MoveTitleToCatalog(*Widget->WidgetTree)) return false;
    if (bBuildBossBar && !ICMonsterHUDLayout::BuildBoss(*Widget->WidgetTree)) return false;
    if (bAddPrompts && !ICInteractionPromptHUD::AddToHUD(*Widget->WidgetTree)) return false;
    if (bSettingsWatercolor && !ICSettingsLayout::ApplyWatercolorMenu(*Widget->WidgetTree)) return false;
    if (bSharedMenu && !ICGameplayLayout::StyleSharedMenu(*Widget->WidgetTree)) return false;
    if (bSharedMenuLayout && !ICGameplayLayout::UpdateSharedMenuLayout(*Widget->WidgetTree)) return false;
    if (bShopRow && !UICShopWidget::BuildItemRowLayout(*Widget->WidgetTree)) return false;
    if (bServiceEntry && !UICDialogueEntryWidget::BuildServiceLayout(*Widget->WidgetTree)) return false;
    if (bBagSlot && !UICInventorySlotWidget::BuildBagLayout(*Widget->WidgetTree)) return false;
    if (!bExistingWidgetTree && !bRefreshWidgetGuids)
    {
        Widget->WidgetTree=NewObject<UWidgetTree>(Widget,NAME_None,RF_Transactional);
        if (Kind == TEXT("PlayerHouse") || Kind == TEXT("PlayerHousePastelDraft"))
            UICPlayerHouseWidget::BuildLayout(*Widget->WidgetTree, true);
        else if(Kind==TEXT("GrowthDesk"))
            UICGrowthDeskWidget::BuildLayout(Widget->WidgetTree);
        else if(Kind==TEXT("GrowthBookChoice"))
            UICGrowthBookChoice::BuildLayout(Widget->WidgetTree);
        else if (Kind == TEXT("HungerBubble"))
            UICHungerBubble::BuildLayout(*Widget->WidgetTree);
        else if (Kind == TEXT("NPCFavoriteGift"))
            UICNPCDirectoryWidget::BuildGiftCardLayout(*Widget->WidgetTree);
        else if (Kind == TEXT("NPCDirectoryRegion") || Kind == TEXT("NPCNoFavorites"))
            UICNPCDirectoryWidget::BuildListLabel(*Widget->WidgetTree, Kind == TEXT("NPCNoFavorites"));
        else if (Kind == TEXT("CraftingRegionOption") || Kind == TEXT("PetOption") || Kind == TEXT("RanchOption"))
        {
            auto* Label = Widget->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TXT_Label"));
            Label->SetFont(ICFrontendLayout::Font(Kind == TEXT("CraftingRegionOption") ? 17 : 16));
            if (Kind == TEXT("RanchOption")) Label->SetColorAndOpacity(FLinearColor(.05f, .035f, .10f));
            Widget->WidgetTree->RootWidget = Label;
        }
        else
            ICFrontendLayout::Build(Widget->WidgetTree,Kind);
    }
    TSet<FName> Names;
    auto RegisterName = [&](FName Name)
    {
        Names.Add(Name);
        Widget->WidgetVariableNameToGuidMap.FindOrAdd(Name,FGuid::NewGuid());
    };
    Widget->WidgetTree->ForEachWidget([&](UWidget* Child)
    {
        if (!bRefreshWidgetGuids)
        {
            Child->bIsVariable=true;
            Child->SetFlags(RF_Transactional);
        }
        if (bExistingWidgetTree)
        {
            const ESlateVisibility Visibility = Child->GetVisibility();
            Child->bHiddenInDesigner = Visibility == ESlateVisibility::Collapsed || Visibility == ESlateVisibility::Hidden;
        }
        RegisterName(Child->GetFName());
    });
    for (const UWidgetAnimation* Animation : Widget->Animations)
        if (Animation) RegisterName(Animation->GetFName());
    for(auto It=Widget->WidgetVariableNameToGuidMap.CreateIterator();It;++It)if(!Names.Contains(It.Key()))It.RemoveCurrent();
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Widget);
    return Widget->WidgetTree->RootWidget!=nullptr;
#else
    return false;
#endif
}

bool UICBlueprintMaintenanceLibrary::ApplyFrontendTheme(UBlueprint* Blueprint)
{
#if WITH_EDITOR
    auto* Widget=Cast<UWidgetBlueprint>(Blueprint);if(!Widget||!Widget->WidgetTree)return false;
    ICUITheme::Apply(Widget->WidgetTree);
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Widget);return true;
#else
    return false;
#endif
}

bool UICBlueprintMaintenanceLibrary::SetLifeObjectDefinition(AICLifeObjectActor* Object,USmartObjectDefinition* Definition)
{
    if(!Object||!Object->SmartObject||!Definition||!Definition->Validate())return false;
    auto* Component=Object->SmartObject.Get();
    if(Component->GetDefinition()!=Definition)
    {
        // SetDefinition deliberately refuses a registered simulation component.
        // Report success only after the requested slot definition really sticks.
        auto* Subsystem=USmartObjectSubsystem::GetCurrent(Object->GetWorld());
        const bool bWasBound=Component->IsBoundToSimulation();
        if(bWasBound&&(!Subsystem||!Subsystem->RemoveSmartObject(Component)))return false;
        Component->Modify();Component->SetDefinition(Definition);
        if(bWasBound&&!Subsystem->RegisterSmartObject(Component))return false;
        if(Component->GetDefinition()!=Definition)return false;
    }
    if(Object->ObjectType==EICLifeObjectType::Bed&&Object->Shape)
    {
        Object->Shape->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        Object->Shape->SetCanEverAffectNavigation(false);
    }
    return true;
}
bool UICBlueprintMaintenanceLibrary::AddGameClockHUD(UBlueprint* Blueprint)
{
#if WITH_EDITOR
    auto* BP=Cast<UWidgetBlueprint>(Blueprint);if(!BP||!ICGameplayLayout::EnsureGameClock(BP->WidgetTree))return false;
    if(auto* Clock=BP->WidgetTree->FindWidget(TEXT("TXT_GameClock")))
    {Clock->bIsVariable=true;BP->WidgetVariableNameToGuidMap.FindOrAdd(Clock->GetFName(),FGuid::NewGuid());}
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);return true;
#else
    return false;
#endif
}
bool UICBlueprintMaintenanceLibrary::AddAdventureHUD(UBlueprint* Blueprint)
{
#if WITH_EDITOR
    auto* BP=Cast<UWidgetBlueprint>(Blueprint);if(!BP||!BP->WidgetTree)return false;
    BP->Modify();BP->WidgetTree->Modify();
    if(!ICGameplayLayout::EnsureAdventureHUD(BP->WidgetTree))return false;
    for(const auto* Name:{TEXT("HUD_BossBar"),TEXT("BAR_BossHP"),TEXT("TXT_BossName"),TEXT("TXT_BossHP"),
        TEXT("TXT_HouseBuildHint")})
        if(auto* Widget=BP->WidgetTree->FindWidget(Name))
        {Widget->bIsVariable=true;BP->WidgetVariableNameToGuidMap.FindOrAdd(Widget->GetFName(),FGuid::NewGuid());}
    // EnsureAdventureHUD can add both named decoration widgets and unnamed
    // containers. The compiler tracks every source widget, not only variables.
    // Keep existing widget GUIDs and remove mappings for retired decorations.
    TSet<FName> CurrentNames;
    BP->WidgetTree->ForEachWidget([BP,&CurrentNames](UWidget* Widget)
    {
        CurrentNames.Add(Widget->GetFName());
        BP->WidgetVariableNameToGuidMap.FindOrAdd(Widget->GetFName(),FGuid::NewGuid());
    });
    for (auto It = BP->WidgetVariableNameToGuidMap.CreateIterator(); It; ++It)
        if (!CurrentNames.Contains(It.Key())) It.RemoveCurrent();
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);return true;
#else
    return false;
#endif
}

bool UICBlueprintMaintenanceLibrary::AddGameplayNotice(UBlueprint* Blueprint)
{
#if WITH_EDITOR
    auto* BP=Cast<UWidgetBlueprint>(Blueprint);
    if (!BP || !BP->WidgetTree) return false;
    BP->Modify();
    BP->WidgetTree->Modify();
    if (!ICGameplayLayout::EnsureGameplayNotice(BP->WidgetTree)) return false;
    BP->WidgetVariableNameToGuidMap.FindOrAdd(TEXT("HUD_GameplayNotice"),FGuid::NewGuid());
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
    return true;
#else
    return false;
#endif
}

bool UICBlueprintMaintenanceLibrary::ConfigureEditableStatusHUD(UBlueprint* Blueprint)
{
#if WITH_EDITOR
    auto* BP = Cast<UWidgetBlueprint>(Blueprint);
    if (!BP || !BP->WidgetTree || !ICFirefightHUDLayout::PlaceStatusCards(BP->WidgetTree)) return false;
    FBlueprintEditorUtils::MarkBlueprintAsModified(BP);
    return true;
#else
    return false;
#endif
}

bool UICBlueprintMaintenanceLibrary::ConfigureHUDMenuHint(UBlueprint* Blueprint)
{
#if WITH_EDITOR
    auto* BP = Cast<UWidgetBlueprint>(Blueprint);
    if (!BP || !ICFirefightHUDLayout::ConfigureMenuHint(BP->WidgetTree)) return false;
    FBlueprintEditorUtils::MarkBlueprintAsModified(BP);
    return true;
#else
    return false;
#endif
}

bool UICBlueprintMaintenanceLibrary::SetStarterItem(UDataTable* NewGame, UDataTable* Items,
    FName ItemID, int32 Count, UTexture2D* Icon)
{
#if WITH_EDITOR
    if (!NewGame || !Items || !Icon || Count <= 0) return false;
    const FName SettingsID(TEXT("CFG_NEWGAME_001"));
    auto* Rules = NewGame->FindRow<FICNewGameRow>(SettingsID, TEXT("SetStarterItem"));
    auto* Item = Items->FindRow<FICItemRow>(ItemID, TEXT("SetStarterItem"));
    if (!Rules || !Item || Item->Kind != EPlayerItemKind::Consumable) return false;

    NewGame->Modify();
    Items->Modify();
    Rules->StartingItems.Reset(1);
    auto& Grant = Rules->StartingItems.AddDefaulted_GetRef();
    Grant.ItemID = ItemID;
    Grant.Count = Count;
    Rules->StartingQuickSlots.Init(NAME_None, 4);
    Rules->StartingQuickSlots[0] = ItemID;
    Item->Icon = Icon;
    Item->HUDIcon.Reset();
    NewGame->HandleDataTableChanged(SettingsID);
    Items->HandleDataTableChanged(ItemID);
    NewGame->MarkPackageDirty();
    Items->MarkPackageDirty();
    return true;
#else
    return false;
#endif
}

bool UICBlueprintMaintenanceLibrary::AddDialogueAffinityHearts(UBlueprint* Blueprint)
{
#if WITH_EDITOR
    auto* BP = Cast<UWidgetBlueprint>(Blueprint);
    if (!BP || !BP->WidgetTree) return false;
    auto* Tree = BP->WidgetTree.Get();
    if (Tree->FindWidget(TEXT("AffinityHearts"))) return true;
    auto* Speaker = Cast<UTextBlock>(Tree->FindWidget(TEXT("SpeakerText")));
    auto* HeartsClass = LoadClass<UICAffinityHeartsWidget>(nullptr,
        TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_AffinityHearts.WBP_IC_AffinityHearts_C"));
    if (!Speaker || !Speaker->GetParent() || !HeartsClass) return false;
    BP->Modify();
    Tree->Modify();
    auto* Parent = Speaker->GetParent();
    Parent->Modify();
    const int32 Index = Parent->GetChildIndex(Speaker);
    auto* PreviousSlot = Speaker->Slot.Get();
    auto* Header = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SpeakerHeader"));
    Speaker->RemoveFromParent();
    Parent->InsertChildAt(Index, Header, PreviousSlot);
    auto* NameSlot = Header->AddChildToHorizontalBox(Speaker);
    NameSlot->SetPadding(FMargin(0, 0, 16, 0));
    NameSlot->SetVerticalAlignment(VAlign_Center);
    auto* Hearts = Tree->ConstructWidget<UICAffinityHeartsWidget>(HeartsClass, TEXT("AffinityHearts"));
    Hearts->SetVisibility(ESlateVisibility::HitTestInvisible);
    Header->AddChildToHorizontalBox(Hearts)->SetVerticalAlignment(VAlign_Center);
    for (UWidget* Child : {static_cast<UWidget*>(Header), static_cast<UWidget*>(Hearts)})
    {
        Child->bIsVariable = true;
        BP->WidgetVariableNameToGuidMap.FindOrAdd(Child->GetFName(), FGuid::NewGuid());
    }
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
    return true;
#else
    return false;
#endif
}

bool UICBlueprintMaintenanceLibrary::AddCombatFeedbackHUD(UBlueprint* Blueprint)
{
#if WITH_EDITOR
    auto* BP=Cast<UWidgetBlueprint>(Blueprint);
    auto* Tree=BP?BP->WidgetTree.Get():nullptr;
    auto* Canvas=Tree?Cast<UCanvasPanel>(Tree->RootWidget):nullptr;
    auto* Class=LoadClass<UICCombatFeedbackWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_CombatFeedback.WBP_IC_CombatFeedback_C"));
    if(!Canvas||!Class)return false;
    if(Tree->FindWidget(TEXT("HUD_CombatFeedback")))return true;
    BP->Modify();Tree->Modify();
    auto* Feedback=Tree->ConstructWidget<UICCombatFeedbackWidget>(Class,TEXT("HUD_CombatFeedback"));
    Feedback->SetVisibility(ESlateVisibility::HitTestInvisible);Feedback->bIsVariable=true;
    auto* Placement=Canvas->AddChildToCanvas(Feedback);Placement->SetAnchors(FAnchors(0,0,1,1));Placement->SetOffsets(FMargin(0));Placement->SetZOrder(5);
    BP->WidgetVariableNameToGuidMap.FindOrAdd(Feedback->GetFName(),FGuid::NewGuid());
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);return true;
#else
    return false;
#endif
}

bool UICBlueprintMaintenanceLibrary::AddMovementCooldownHUD(UBlueprint* Blueprint)
{
#if WITH_EDITOR
    auto* BP=Cast<UWidgetBlueprint>(Blueprint);
    auto* Tree=BP?BP->WidgetTree.Get():nullptr;
    auto* Canvas=Tree?Cast<UCanvasPanel>(Tree->RootWidget):nullptr;
    auto* Class=LoadClass<UICMovementCooldownWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_MovementCooldown.WBP_IC_MovementCooldown_C"));
    if(!Canvas||!Class)return false;
    BP->Modify();Tree->Modify();
    auto* Cooldown=Cast<UICMovementCooldownWidget>(Tree->FindWidget(TEXT("HUD_MovementCooldown")));
    if(!Cooldown)Cooldown=Tree->ConstructWidget<UICMovementCooldownWidget>(Class,TEXT("HUD_MovementCooldown"));
    Cooldown->SetVisibility(ESlateVisibility::HitTestInvisible);Cooldown->bIsVariable=true;
    auto* Placement=Cast<UCanvasPanelSlot>(Cooldown->Slot);
    if(!Placement)Placement=Canvas->AddChildToCanvas(Cooldown);
    Placement->SetAnchors(FAnchors(0,0));Placement->SetAlignment({.5f,.5f});
    Placement->SetPosition({0,0});Placement->SetSize(FVector2D(UICRadialCooldownBar::Diameter));
    BP->WidgetVariableNameToGuidMap.FindOrAdd(Cooldown->GetFName(),FGuid::NewGuid());
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);return true;
#else
    return false;
#endif
}

int32 UICBlueprintMaintenanceLibrary::ClearBlueprintDocumentation(UBlueprint* Blueprint)
{
    int32 Count=0;
#if WITH_EDITOR
    if(!Blueprint)return 0;
    if(!Blueprint->BlueprintDescription.IsEmpty()){Blueprint->BlueprintDescription.Empty();++Count;}
    for(auto& Variable:Blueprint->NewVariables)
        Count+=Variable.MetaDataArray.RemoveAll([](const FBPVariableMetaDataEntry& Entry)
        {return Entry.DataKey==TEXT("ToolTip")||Entry.DataKey==TEXT("ShortToolTip");});
    TArray<UEdGraph*> Graphs;
    Blueprint->GetAllGraphs(Graphs);
    for(auto* Graph:Graphs)
    {
        const auto Nodes=Graph->Nodes;
        for(UEdGraphNode* Node:Nodes)
        {
            if(!Node)continue;
            if(Node->IsA<UEdGraphNode_Comment>()){Graph->RemoveNode(Node);++Count;continue;}
            if(!Node->NodeComment.IsEmpty()||Node->bCommentBubbleVisible)
            {Node->NodeComment.Empty();Node->bCommentBubbleVisible=false;++Count;}
        }
    }
    if(Count)FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);
#endif
    return Count;
}

void UICBlueprintMaintenanceLibrary::FinishAtlasCaptureAssets()
{
#if WITH_EDITOR
    FAssetCompilingManager::Get().FinishAllCompilation();
    if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
    FlushRenderingCommands();
#endif
}

bool UICBlueprintMaintenanceLibrary::SaveExternalWorldActors(const TArray<AActor*>& Actors)
{
#if WITH_EDITOR
    if(Actors.IsEmpty())return false;
    TMap<UPackage*,FString> Paths;
    for(const auto* Actor:Actors)
    {
        auto* Package=IsValid(Actor)?Actor->GetExternalPackage():nullptr;
        FString Filename;
        if(!Package||!Package->GetName().StartsWith(TEXT("/Game/__ExternalActors__/"))||
            !FPackageName::TryConvertLongPackageNameToFilename(Package->GetName(),Filename,FPackageName::GetAssetPackageExtension()))
            return false;
        Paths.Add(Package,MoveTemp(Filename));
    }
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Standalone;
    for(const auto& Pair:Paths)
    {
        Pair.Key->MarkPackageDirty();
        if(!UPackage::SavePackage(Pair.Key,nullptr,*Pair.Value,Args))return false;
    }
    return true;
#else
    return false;
#endif
}
