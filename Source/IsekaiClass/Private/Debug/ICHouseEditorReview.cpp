// 건축과 가구 배치 동작을 에디터에서 검토합니다.
// 일반 게임을 계속 진행하지 않아도 배치 위치·외형을 확인할 장면을 준비합니다.

#include "Debug/ICBlueprintMaintenanceLibrary.h"
#if WITH_EDITOR
#include "Life/World/ICPlayerHouse.h"
#include "Life/World/ICHouseStyleRow.h"
#include "UI/Life/ICPlayerHouseWidget.h"
#include "Blueprint/WidgetTree.h"
#include "WidgetBlueprint.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextureRenderTarget2D.h"
#include "AssetCompilingManager.h"
#include "Slate/WidgetRenderer.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "RenderingThread.h"
#endif

TArray<AActor*> UICBlueprintMaintenanceLibrary::BuildFurnitureEditorPreview(AICPlayerHouse* House)
{
    TArray<AActor*> Actors;
#if WITH_EDITOR
    if (!House || House->GetWorld()->WorldType != EWorldType::Editor) return Actors;
    FICHouseBuildState Layout;
    if (!Layout.SetStarterLayout()) return Actors;
    const auto Add = [&](EICHousePiece Kind, FName Variant, FVector Position, uint8 Rotation=0, FGuid Support=FGuid())
    {
        FICHousePiece Piece;
        Piece.ID=FGuid::NewGuid(); Piece.Kind=Kind; Piece.Variant=Variant; Piece.Rotation=Rotation;
        Piece.SetPlacementSize(); Piece.bFreePlacement=true; Piece.SupportPieceID=Support;
        Piece.Cell={FMath::FloorToInt32(Position.X/200.),FMath::FloorToInt32(Position.Y/200.)};
        const auto Size=Piece.FootprintSize();
        Piece.PlacementOffset=Position-FVector((Piece.Cell.X+Size.X*.5)*200.,(Piece.Cell.Y+Size.Y*.5)*200.,0);
        if (!Layout.CanPlace(Piece)) return FICHousePiece();
        Layout.Pieces.Add(Piece);
        return Piece;
    };
    Add(EICHousePiece::Bed,TEXT("BASE_Bed_01"),{6907,-1553,0},1);
    const auto Desk=Add(EICHousePiece::Desk,TEXT("BASE_Desk_01"),{6473,-1559,0});
    Add(EICHousePiece::Chair,TEXT("BASE_Chair_01"),{6461,-1687,0},2);
    Add(EICHousePiece::Bookcase,TEXT("BASE_Bookcase_01"),{7027,-1129,0});
    Add(EICHousePiece::Dresser,TEXT("BASE_Dresser_01"),{6773,-1149,0});
    Add(EICHousePiece::Sofa,TEXT("House01Country_Sofa"),{6191,-1297,0},1);
    if (auto* Mesh=House->GetPieceMesh(Desk); Desk.ID.IsValid() && Mesh)
    {
        const FBox Bounds=Mesh->GetBoundingBox().TransformBy(House->MeshTransform(Desk,*Mesh));
        const double Top=Bounds.Max.Z-House->GetPlotTransform().GetLocation().Z;
        Add(EICHousePiece::Decor,TEXT("BASE_Decor_01"),{6481,-1551,Top},0,Desk.ID);
    }
    if (!Layout.IsValid()) return Actors;
    for (const auto& Piece : Layout.Pieces)
    {
        // Cutaway: omit roof and the two camera-facing walls only in this temporary review scene.
        if (Piece.Storey>0 || Piece.Kind==EICHousePiece::Roof || Piece.Kind==EICHousePiece::CeilingLamp ||
            (Piece.IsWall() && (Piece.Cell.X==30 || Piece.Cell.Y==-9))) continue;
        auto* Mesh=House->GetPieceMesh(Piece);
        if (!Mesh) continue;
        FActorSpawnParameters Spawn; Spawn.ObjectFlags=RF_Transient;
        auto* Actor=House->GetWorld()->SpawnActor<AStaticMeshActor>(Spawn);
        auto* Shape=Actor->GetStaticMeshComponent();
        Shape->SetMobility(EComponentMobility::Movable); Shape->SetStaticMesh(Mesh);
        Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if (const auto* Style=FICHouseStyleRow::Find(Piece))
            if (auto* Finish=Style->Finish.LoadSynchronous()) Shape->SetMaterial(0,Finish);
        Actor->SetActorTransform(House->MeshTransform(Piece,*Mesh));
        Actor->SetActorLabel(FString::Printf(TEXT("Review_%s_%s"),*Piece.Variant.ToString(),*Piece.ID.ToString()));
        Actor->Tags.Add(Piece.bFreePlacement?TEXT("FreeFurnitureReview"):TEXT("HouseCutawayReview"));
        Actors.Add(Actor);
    }
#endif
    return Actors;
}

bool UICBlueprintMaintenanceLibrary::RenderHouseEditorPreview(AICPlayerHouse* House, UTextureRenderTarget2D* Background, const FString& File)
{
#if WITH_EDITOR
    if (!House || House->GetWorld()->WorldType!=EWorldType::Editor) return false;
    auto* BP=LoadObject<UWidgetBlueprint>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_PlayerHouse.WBP_IC_PlayerHouse"));
    if (!BP || !BP->GeneratedClass) return false;
    auto* Widget=NewObject<UICPlayerHouseWidget>(House,BP->GeneratedClass);
    Widget->Initialize();
    // Editor previews have no LocalPlayer, so Initialize deliberately skips OnInitialized.
    if (Widget->Catalog.IsEmpty()) Widget->NativeOnInitialized();
    Widget->Configure(House);
    Widget->SetIsEnabled(true);
    Widget->Theme=TEXT("Original");
    Widget->SelectCategory(1);
    if (Widget->ThemePicker) Widget->ThemePicker->SetSelectedIndex(Widget->ThemeOptions.IndexOfByKey(TEXT("Original")));
    auto* Root=Cast<UCanvasPanel>(Widget->WidgetTree->RootWidget);
    if (!Root) return false;
    if (Background)
    {
        auto* Image=Widget->WidgetTree->ConstructWidget<UImage>();
        Image->SetBrushResourceObject(Background);
        auto* Slot=Root->AddChildToCanvas(Image);
        Slot->SetAnchors(FAnchors(0,0,1,1)); Slot->SetOffsets(FMargin(0)); Slot->SetZOrder(-100);
    }
    for (int32 Index : Widget->FilteredCatalog)
    {
        if (!Widget->Catalog.IsValidIndex(Index)) continue;
        FICHousePiece Piece; Piece.Kind=Widget->Catalog[Index].Kind; Piece.Variant=Widget->Catalog[Index].Variant;
        House->GetPieceMesh(Piece);
    }
    FinishAtlasCaptureAssets();
    auto Surface=Widget->TakeWidget();
    for (int32 Index=0;Index<Widget->CatalogButtons.Num();++Index) Widget->RenderCatalogIcon();
    FlushRenderingCommands();
    FWidgetRenderer Renderer(false);
    const FVector2D Size(1920,1080);
    auto* Target=Renderer.DrawWidget(Surface,Size);
    if (!Target) return false;
    Renderer.DrawWidget(Target,Surface,Size,.1f); FlushRenderingCommands();
    TArray<FColor> Pixels; FReadSurfaceDataFlags Flags(RCM_UNorm); Flags.SetLinearToGamma(false);
    const bool Read=Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,Flags);
    Widget->NativeDestruct();
    if (!Read) return false;
    TArray64<uint8> PNG; FImageUtils::PNGCompressImageArray(1920,1080,Pixels,PNG);
    return FFileHelper::SaveArrayToFile(PNG,*File);
#else
    return false;
#endif
}
