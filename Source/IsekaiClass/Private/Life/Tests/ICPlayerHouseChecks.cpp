#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/AutomationCommon.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "PlayInEditorDataTypes.h"
#include "EngineUtils.h"
#include "AIController.h"
#include "AI/ICAIController.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Components/ComboBoxString.h"
#include "Components/Image.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMeshActor.h"
#include "FoliageInstancedStaticMeshComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Widgets/SWindow.h"
#include "Widgets/SViewport.h"
#include "Life/World/ICPlayerHouse.h"
#include "Life/World/ICPlayerHomeActors.h"
#include "Life/World/ICHouseStyleRow.h"
#include "Life/World/ICHouseWorkshopRow.h"
#include "Codex/ICPetActivityRows.h"
#include "Codex/ICPetActivitySubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "NPC/LifeObject/ICLifeObjectUserComponent.h"
#include "NPC/Character/ICNPCBase.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Save/ICSaveGame.h"
#include "Save/ICSaveSubsystem.h"
#include "UI/Gameplay/ICGameplayWidget.h"
#include "UI/Framework/ICUIRootWidget.h"
#include "UI/Life/ICPlayerHouseWidget.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"

struct FICHouseCameraTestAccess
{
    static void Frame(AICPlayerController& PC, const FVector& Target, double Yaw, double Pitch = -32, double Distance = 0)
    {
        PC.HouseCameraFocus = Target;
        PC.HouseCameraRotation = FRotator(Pitch, Yaw, 0);
        if (Distance > 0) PC.HouseCameraZoomTarget = PC.HouseCameraDistance = Distance;
        PC.UpdateHouseCamera(0);
        PC.PlayerCameraManager->UpdateCamera(0);
    }

    static double ViewDistance(const AICPlayerController& PC)
    {
        return FVector::Distance(PC.HouseCameraFocus, PC.GetViewTarget()->GetActorLocation());
    }
};

namespace
{
enum class EHousePlaythrough { Construction, Starter, Furniture };

class FVerifyPlayerHouse : public IAutomationLatentCommand
{
public:
    FVerifyPlayerHouse(FAutomationTestBase& InTest, EHousePlaythrough InMode)
        : Test(InTest), Mode(InMode)
    {
        FParse::Value(FCommandLine::Get(), TEXT("ICHouseCaptureDir="), CaptureDirectory);
    }

    bool Update() override
    {
        if (FPlatformTime::Seconds() - Started > (Mode == EHousePlaythrough::Furniture ? 720. : 220.))
        {
            Test.AddError(TEXT("House playthrough timed out"));
            return true;
        }
        UWorld* World = GEditor ? GEditor->PlayWorld.Get() : nullptr;
        auto* PC = World ? Cast<AICPlayerController>(World->GetFirstPlayerController()) : nullptr;
        if (!PC)
            return false;
        if (PC->IsMainMenuLevel())
        {
            if (!bTravelRequested && PC->Menu == TEXT("MainMenu"))
            {
                bTravelRequested = true;
                UGameplayStatics::OpenLevel(PC, TEXT("/Game/IsekaiClass/World/Maps/L_NewOpenWorld"));
            }
            return false;
        }
        if (!PC->GetPawn() || !PC->GetSaves() || !PC->GetWorldState())
            return false;
        TActorIterator<AICPlayerHouse> Houses(World);
        if (!Houses)
        {
            Test.AddError(TEXT("No construction sign in L_NewOpenWorld"));
            return true;
        }
        AICPlayerHouse& House = **Houses;
        auto& State = *PC->GetWorldState();
        if (!bCreated)
        {
            if (PC->Menu != TEXT("Create")) return false;
            const FString Prefix = TEXT("IC_Test_House_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
            if (!Test.TestTrue(TEXT("Configure isolated save slots"), PC->GetSaves()->ConfigureServices(&State, PC->GetTime(), Prefix)) ||
                !Test.TestTrue(TEXT("Create player in the actual level"), PC->DebugCreatePlayer()))
                return true;
            bCreated = true;
            return false;
        }
        if (!bOpened)
        {
            if (PC->GetSaves()->bSaving || !PC->Menu.IsEmpty()) return false;
            if (Mode == EHousePlaythrough::Starter && !bStairWalkFinished)
            {
                VerifyStarterStairWalk(House, *PC);
                return false;
            }
            PC->GetSaves()->SetAutoSaveSuspended(true);
            if (!Test.TestTrue(TEXT("Stand in front of the construction sign"),
                StandOnGround(*PC, House.GetActorLocation() - House.GetActorForwardVector() * 140))) return true;
            PC->SetControlRotation(House.GetActorRotation());
            Test.TestNotNull(TEXT("Construction sign references the original point"), House.HousePoint.Get());
            Test.TestTrue(TEXT("Sign is reachable by the normal interaction search"), PC->FindInteractionTarget() == &House);
            if (Mode != EHousePlaythrough::Starter && !ClearTestPlot(State)) return true;
            if (Mode == EHousePlaythrough::Construction)
            {
                TArray<UUserWidget*> HUDs;
                UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, HUDs, UICGameplayWidget::StaticClass(), false);
                for (auto* Widget : HUDs)
                {
                    auto* HUD = CastChecked<UICGameplayWidget>(Widget);
                    while (HUD->AdvanceControlGuide()) {}
                }
                AddPlotPlants(House);
            }
            bOpened = true;
            NextCaptureAt = FPlatformTime::Seconds() + .35;
            return false;
        }
        if (!bEnteredBuild)
        {
            if (FPlatformTime::Seconds() < NextCaptureAt) return false;
            if (Mode != EHousePlaythrough::Construction)
            {
                if (!Test.TestTrue(TEXT("Open construction via the sign interaction"), House.TryInteract_Implementation(PC))) return true;
                if (Mode == EHousePlaythrough::Starter)
                    FICHouseCameraTestAccess::Frame(*PC, CellPosition(House, {22, -11}) + FVector(0, 0, 510), 60, -29, 2400);
                NextCaptureAt = FPlatformTime::Seconds() + 1.;
                bEnteredBuild = true;
                return false;
            }
            PC->HandleInputCommand(EICInputCommand::Interact);
            if (!Test.TestEqual(TEXT("The gameplay interaction command opens construction"), PC->Menu, FString(TEXT("PlayerHouse"))))
                return true;
            Test.TestTrue(TEXT("The build view uses a separate camera"), PC->GetViewTarget() != PC->GetPawn());
            Test.TestTrue(TEXT("F starts at a low construction camera pitch"),
                FMath::IsNearlyEqual(PC->GetViewTarget()->GetActorRotation().Pitch, -16.0, .5));
            BuildAnchor = PC->GetPawn()->GetActorLocation();
            Test.TestTrue(TEXT("The player remains within reach of the sign"), FVector::Dist(BuildAnchor, House.GetActorLocation()) < 275);
            Test.TestTrue(TEXT("Player movement is disabled during construction"),
                CastChecked<AICPlayerCharacter>(PC->GetPawn())->GetCharacterMovement()->MovementMode == MOVE_None);
            Test.TestFalse(TEXT("Build mode keeps the world running"), World->IsPaused());
            Test.TestTrue(TEXT("The mouse is visible for pointing and clicking"), PC->bShowMouseCursor);
            CheckPlot(House);
            Test.TestEqual(TEXT("New construction starts at tier one"), House.GetPlotTier(), 1);
            Test.TestEqual(TEXT("Tier one opens 216 two-meter cells"), House.GetBuildBounds().Area(), 216);
            CheckPaintBounds(House, FLinearColor(3600, -2400, 7200, 0));
            if (!CaptureDirectory.IsEmpty()) Capture(*PC, TEXT("00-low-entry-tier1"));
            FICHouseCameraTestAccess::Frame(*PC, CellPosition(House, {8, 2}) + FVector(0, 0, 100), 0);
            NextCaptureAt = FPlatformTime::Seconds() + .45;
            bEnteredBuild = true;
            return false;
        }
        if (Mode == EHousePlaythrough::Furniture) return VerifyFurniture(House, *PC, State);
        if (Mode == EHousePlaythrough::Starter)
        {
            if (FPlatformTime::Seconds() < NextCaptureAt) return false;
            if (!CaptureDirectory.IsEmpty()) Capture(*PC, TEXT("00-starter-cottage"));
            CheckStarter(House, *PC, State);
            return true;
        }
        TArray<UUserWidget*> Widgets;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UICPlayerHouseWidget::StaticClass(), false);
        auto* Widget = Widgets.IsEmpty() ? nullptr : Cast<UICPlayerHouseWidget>(Widgets[0]);
        if (!Test.TestNotNull(TEXT("Construction widget exists"), Widget)) return true;
        if (!bWalked)
        {
            const FKey Keys[]{EKeys::W, EKeys::A, EKeys::S, EKeys::D};
            const FVector Directions[]{FVector::ForwardVector, -FVector::RightVector, -FVector::ForwardVector, FVector::RightVector};
            const FKey Key = Keys[WalkIndex];
            if (!bWalkPressed)
            {
                if (FPlatformTime::Seconds() < NextCaptureAt) return false;
                FSlateApplication::Get().SetUserFocus(0, Widget->TakeWidget());
                WalkStart = PC->GetViewTarget()->GetActorLocation();
                WalkStartedAt = World->GetTimeSeconds();
                SendKey(Key, true);
                bWalkPressed = true;
                return false;
            }
            if (World->GetTimeSeconds() - WalkStartedAt < .34) return false;
            SendKey(Key, false);
            const double Distance = FVector::DotProduct(PC->GetViewTarget()->GetActorLocation() - WalkStart, Directions[WalkIndex]);
            Test.TestTrue(FString::Printf(TEXT("%s pans the construction camera (%.0f cm)"), *Key.GetFName().ToString(), Distance),
                Distance > 25);
            Test.TestTrue(TEXT("Camera movement leaves the player at the sign"), PC->GetPawn()->GetActorLocation().Equals(BuildAnchor, 1));
            bWalkPressed = false;
            NextCaptureAt = FPlatformTime::Seconds() + .23;
            bWalked = ++WalkIndex == UE_ARRAY_COUNT(Keys);
            if (!bWalked) return false;
        }

        if (!bCheckedHUD)
        {
            Test.TestEqual(TEXT("Construction uses its authored WBP"), Widget->GetClass()->GetFName(),
                FName(TEXT("WBP_IC_PlayerHouse_C")));
            for (const FName Name : {FName(TEXT("HousePlotLabel")), FName(TEXT("CloseButton")), FName(TEXT("HouseCatalog")), FName(TEXT("BedPicker"))})
                Test.TestNotNull(*Name.ToString(), Widget->GetWidgetFromName(Name));
            const auto* Card = Cast<UICHouseCatalogButton>(Widget->GetWidgetFromName(TEXT("HouseCatalogCard0")));
            Test.TestTrue(TEXT("The catalogue opens on a rendered part icon"), Card && Card->Icon &&
                Card->Icon->GetBrush().GetResourceObject());
            TestHUD(*World, false);
            TestDrag(*PC, *Widget);
            TSet<FPrimitiveComponentId> Hidden;
            PC->UpdateHiddenComponents(PC->GetPawn()->GetActorLocation(), Hidden);
            Test.TestTrue(TEXT("Construction hides the possessed character in its view"),
                Hidden.Contains(CastChecked<AICPlayerCharacter>(PC->GetPawn())->GetMesh()->GetPrimitiveSceneId()));
            bCheckedHUD = true;
        }
        if (!CheckZoom(*PC, *Widget)) return false;
        if (!bCheckedFarCell)
        {
            bCheckedFarCell = true;
            const FIntPoint LockedCell(FICHouseBuildState::GridWidth / 2, 1);
            const FVector At = CellPosition(House, LockedCell) - FVector(0, 0, 25);
            AimAt(*PC, At);
            PointAt(*PC, At);
            ClickWorld(*PC);
            Test.TestTrue(TEXT("Clicking outside the first tier cannot place a floor"), State.GetPlayerHouse().Pieces.IsEmpty());
        }

        if (bReviewPlaced)
        {
            if (FPlatformTime::Seconds() < NextCaptureAt) return false;
            Capture(*PC, TEXT("02-walls-and-bed"));
            RemoveWallByInput(*PC, House, State);
            bReviewPlaced = false;
            bReviewFarm = true;
            return false;
        }

        if (bReviewFarm)
        {
            if (!FarmID.IsValid())
            {
                if (!PlaceFarm(*PC, House, State, *Widget)) return true;
                NextCaptureAt = FPlatformTime::Seconds() + .55;
                return false;
            }
            if (FPlatformTime::Seconds() < NextCaptureAt) return false;
            if (!bFarmVerified)
            {
                VerifyManualFarm(*PC, House, State, *Widget);
                bFarmVerified = true;
            }
            if (!VerifyPlotPreview(*PC, House, *Widget)) return false;
            if (!VerifyPlotExpansion(*PC, House, State)) return false;
            return Finish(*PC, House, State);
        }

        if (!bPreviewReady)
        {
            if (!Test.TestTrue(TEXT("Aim at a buildable floor cell using the cursor"), AimFloor(*PC, House)))
                return true;
            bPreviewReady = true;
            NextCaptureAt = FPlatformTime::Seconds() + .5;
            return false;
        }
        if (FPlatformTime::Seconds() < NextCaptureAt) return false;
        TInlineComponentArray<UStaticMeshComponent*> Meshes(&House);
        const auto* Ghost = Meshes.FindByPredicate([](const UStaticMeshComponent* Mesh)
        {
            return Mesh->GetFName() == TEXT("HousePlacementPreview");
        });
        auto* Material = Ghost ? (*Ghost)->GetMaterial(0) : nullptr;
        Test.TestTrue(TEXT("A visible preview is rendered for the aimed floor"), Ghost && (*Ghost)->IsVisible() &&
            Material && Material->GetBaseMaterial()->GetFName() == TEXT("M_IC_HousePreview"));
        if (!CaptureDirectory.IsEmpty()) Capture(*PC, TEXT("01-floor-preview"));
        ClickWorld(*PC);
        if (!Test.TestEqual(TEXT("Left click places the aimed floor"), State.GetPlayerHouse().Pieces.Num(), 1))
            return true;
        const FIntPoint Start = State.GetPlayerHouse().Pieces.Last().Cell;
        const FVector StartPosition = CellPosition(House, Start);
        FICHouseCameraTestAccess::Frame(*PC, StartPosition + FVector(0, 0, 55), House.GetActorRotation().Yaw - 24, -58, 1050);
        FICHousePiece Bed;
        Bed.Kind = EICHousePiece::Bed;
        Bed.Cell = Start;
        Press(EKeys::Four);
        Test.TestFalse(TEXT("A bed cannot fit on one floor"), House.CanPlace(Bed));
        FICHousePiece Floor;
        Floor.Cell = Start + FIntPoint(1, 0);
        if (!Test.TestTrue(TEXT("Place the second connected floor"), House.Place(Floor, *PC))) return true;
        Test.TestTrue(TEXT("Two adjoining floors support the bed"), House.CanPlace(Bed));
        if (!Test.TestTrue(TEXT("Aim the bed at the first floor"), PointAt(*PC, StartPosition))) return true;
        ClickWorld(*PC);
        if (!Test.TestEqual(TEXT("Left click places the bed across two floors"), State.GetPlayerHouse().Pieces.Num(), 3)) return true;
        BedID = State.GetPlayerHouse().Pieces.Last().ID;
        Bed.Variant = State.GetPlayerHouse().Pieces.Last().Variant;
        const FName NPC(TEXT("NPC_R01_001"));
        State.EnsureCharacter(NPC, EICCharacterKind::Recruitable);
        State.SetAffinity(NPC, 300);
        Test.TestTrue(TEXT("Recruit party member"), State.SetPartySlot(NPC, 0));
        Test.TestTrue(TEXT("Assign the bed to the companion"), House.AssignBed(BedID, NPC, *PC));
        BedCell = Start + FIntPoint(0, 1);
        Bed.Rotation = 1;
        Test.TestFalse(TEXT("Rotating the bed needs a floor on the new axis"), House.CanPlace(Bed, BedID));
        Floor.Cell = BedCell;
        if (!Test.TestTrue(TEXT("Place a floor for the rotated bed"), House.Place(Floor, *PC)) ||
            !Test.TestTrue(TEXT("Move and rotate a bed"), House.Place(Bed, *PC, BedID))) return true;
        Test.TestEqual(TEXT("Moving keeps the bed assignment"), State.GetPlayerHouse().Beds.FindRef(NPC), BedID);
        FICHousePiece Chair;
        Chair.Kind = EICHousePiece::Chair;
        Chair.Cell = BedCell;
        Test.TestFalse(TEXT("Furniture cannot overlap the second occupied bed cell"), House.CanPlace(Chair));
        Chair.Cell = Start + FIntPoint(1, 0);
        Test.TestTrue(TEXT("Place the NPC chair blueprint"), House.Place(Chair, *PC));
        int32 UsableFurniture = 0;
        for (TActorIterator<AICLifeObjectActor> It(World); It; ++It)
            if (It->GetOwner() == &House && It->GetSlotCount() > 0)
                ++UsableFurniture;
        Test.TestEqual(TEXT("Placed bed and chair have usable Smart Object slots"), UsableFurniture, 2);

        const FTransform Plot = House.GetPlotTransform();
        const auto EdgeDirection = [&Plot](int32 Direction)
        {
            return Plot.TransformVectorNoScale(FRotator(0, Direction * 90.0, 0).Vector());
        };
        Press(EKeys::Two);
        for (int32 Direction = 0; Direction < 4; ++Direction)
        {
            FICHousePiece Aimed;
            FVector2D Screen;
            const FVector InsideEdge = StartPosition + EdgeDirection(Direction) * 76;
            if (!Test.TestTrue(TEXT("Every edge of the furnished floor snaps without the rotate key"),
                PointAt(*PC, InsideEdge, &Screen) && House.AimPiece(*PC, Screen, EICHousePiece::Wall, 0, Aimed) &&
                Aimed.Cell == Start && Aimed.Rotation == Direction)) return true;

            // Keep the common edge between both occupied bed cells clear in the playthrough.
            const FIntPoint WallCell = Direction <= 1 ? BedCell : Start;
            const double EdgeOffset = Direction == 1 ? 115 : 76;
            if (!Test.TestTrue(TEXT("Aim at the edge of an installed floor"),
                PointAt(*PC, CellPosition(House, WallCell) + EdgeDirection(Direction) * EdgeOffset))) return true;
            const int32 Before = State.GetPlayerHouse().Pieces.Num();
            ClickWorld(*PC);
            if (!Test.TestEqual(TEXT("A click places a wall in each of the four directions"), State.GetPlayerHouse().Pieces.Num(), Before + 1))
                return true;
            const auto& Wall = State.GetPlayerHouse().Pieces.Last();
            Test.TestTrue(TEXT("Wall stores the automatically snapped edge"), Wall.Cell == WallCell && Wall.Rotation == Direction);
            if (Direction == 0) WallID = Wall.ID;
            Test.TestFalse(TEXT("Reject a duplicate wall"), House.Place(Wall, *PC));
        }

        auto* Save = NewObject<UICSaveGame>();
        Save->WorldState = State.ExportState();
        Save->Clock = PC->GetTime()->GetClock();
        TArray<uint8> Bytes;
        Test.TestTrue(TEXT("Encode house into the regular game save"), UICSaveGame::EncodeForFile(Save, Bytes));
        const auto* Restored = UICSaveGame::DecodeFile(Bytes);
        if (Test.TestNotNull(TEXT("Decode house from the regular game save"), Restored))
        {
            Test.TestEqual(TEXT("Keep all house parts in the save"), Restored->WorldState.PlayerHouse.Pieces.Num(), 9);
            Test.TestEqual(TEXT("Keep companion assignment in the save"), Restored->WorldState.PlayerHouse.Beds.FindRef(NPC), BedID);
            const auto* SavedBed = Restored->WorldState.PlayerHouse.Find(BedID);
            Test.TestTrue(TEXT("Keep the rotated two-cell bed footprint in the save"), SavedBed && SavedBed->FootprintSize() == FIntPoint(1, 2));
        }
        Press(EKeys::X);
        const FVector WallFace = CellPosition(House, BedCell) +
            EdgeDirection(0) * (FICHouseBuildState::CellSize / 2) + FVector(0, 0, 145);
        // Aim from outside this wall so the opposing wall cannot occlude the ray.
        FICHouseCameraTestAccess::Frame(*PC, WallFace, (-EdgeDirection(0)).Rotation().Yaw, -28, 1050);
        if (!Test.TestTrue(TEXT("The selected wall projects into the build viewport"), PointAt(*PC, WallFace, &WallScreen)))
            return true;
        if (!Test.TestEqual(TEXT("The cursor detects the installed wall"), House.AimExisting(*PC, WallScreen), WallID))
            return true;
        if (!CaptureDirectory.IsEmpty())
        {
            bReviewPlaced = true;
            NextCaptureAt = FPlatformTime::Seconds() + .55;
            return false;
        }
        RemoveWallByInput(*PC, House, State);
        bReviewFarm = true;
        return false;
    }

private:
    void AddPlotPlants(AICPlayerHouse& House)
    {
        auto* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
        auto* Plant = House.GetWorld()->SpawnActor<AStaticMeshActor>(CellPosition(House, {6, 0}) + FVector(0, 0, 40), FRotator::ZeroRotator);
        if (Plant)
        {
            Plant->Tags.Add(TEXT("HouseClearOnExpansion"));
            Plant->GetStaticMeshComponent()->SetStaticMesh(Mesh);
            Plant->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
            Plant->GetStaticMeshComponent()->SetVisibility(false);
            PlotTestActor = Plant;
        }
        auto* Cluster = House.GetWorld()->SpawnActor<AActor>();
        if (Cluster)
        {
            auto* Instances = NewObject<UFoliageInstancedStaticMeshComponent>(Cluster);
            Cluster->SetRootComponent(Instances);
            Instances->SetStaticMesh(Mesh);
            Instances->SetCollisionProfileName(TEXT("BlockAll"));
            Instances->SetVisibility(false);
            Instances->RegisterComponent();
            FoliageLocation = CellPosition(House, {28, 4}) + FVector(0, 0, 40);
            Instances->AddInstance(FTransform(FoliageLocation), true);
            Instances->BuildTreeIfOutdated(false, true);
            PlotTestFoliage = Instances;
        }
    }

    void CheckPlotPlants(int32 Tier)
    {
        if (Test.TestNotNull(TEXT("The test tree actor exists"), PlotTestActor.Get()))
            Test.TestTrue(TEXT("The tree's rendering and collision follow the open plot"),
                PlotTestActor->IsHidden() == (Tier == 3) && PlotTestActor->GetActorEnableCollision() == (Tier < 3));
        FTransform Location;
        Test.TestTrue(TEXT("The foliage instance clears from the surface and returns on reset"), PlotTestFoliage.IsValid() &&
            PlotTestFoliage->GetInstanceTransform(0, Location, true) &&
            Location.GetLocation().Equals(FoliageLocation + FVector(0, 0, Tier >= 2 ? -7000 : 0), 1));
    }

    void CheckPaintBounds(const AICPlayerHouse& House, const FLinearColor& Expected)
    {
        const auto* Collection = LoadObject<UMaterialParameterCollection>(nullptr,
            TEXT("/Game/IsekaiClass/World/Maps/L_NewOpenWorld_sharedassets/MPC_IC_HousePlot.MPC_IC_HousePlot"));
        if (Test.TestNotNull(TEXT("MAP1 uses the original Auto landscape material for the locked plot"), Collection))
        {
            const auto* Instance = House.GetWorld()->GetParameterCollectionInstance(Collection);
            FLinearColor Open;
            FLinearColor Full;
            Test.TestTrue(TEXT("Layer_01 matches the current build rectangle"), Instance &&
                Instance->GetVectorParameterValue(TEXT("OpenPlot"), Open) && Open.Equals(Expected, 1.f));
            Test.TestTrue(TEXT("The Auto mask stays inside the original plot"), Instance &&
                Instance->GetVectorParameterValue(TEXT("FullPlot"), Full) && Full.Equals(FLinearColor(0, -2400, 7200, 2400), 1.f));
        }
    }

    bool VerifyPlotPreview(AICPlayerController& PC, AICPlayerHouse& House, UUserWidget& Widget)
    {
        if (PlotPreviewPhase == 5) return true;
        if (House.IsActorTickEnabled() || FPlatformTime::Seconds() < NextCaptureAt) return false;
        if (PlotPreviewPhase == 4)
        {
            CheckPaintBounds(House, FLinearColor(3600, -2400, 7200, 0));
            CheckPlotPlants(1);
            PlotPreviewPhase = 5;
            return true;
        }
        if (PlotPreviewPhase == 0)
        {
            FICHouseCameraTestAccess::Frame(PC, CellPosition(House, {16, -2}), House.GetActorRotation().Yaw, -52, 4050);
            NextCaptureAt = FPlatformTime::Seconds() + .35;
            ++PlotPreviewPhase;
            return false;
        }

        const FLinearColor Bounds[] = {{3600, -2400, 7200, 0}, {3600, -2400, 7200, 2400}, {0, -2400, 7200, 2400}};
        const TCHAR* Captures[] = {TEXT("06-preview-tier1"), TEXT("07-preview-tier2"), TEXT("08-preview-tier3")};
        const TCHAR* Buttons[] = {TEXT("PreviewTierTwoButton"), TEXT("PreviewTierThreeButton"), TEXT("ActualPlotButton")};
        const int32 Targets[] = {2, 3, 1};
        const int32 Index = PlotPreviewPhase - 1;
        CheckPaintBounds(House, Bounds[Index]);
        CheckPlotPlants(PlotPreviewPhase);
        Test.TestEqual(TEXT("Button preview keeps the saved plot at tier one"), House.GetPlotTier(), 1);
        FICHousePiece Floor;
        Floor.Cell = {28, 4};
        Test.TestFalse(TEXT("Previewed land stays locked for permanent construction"), House.CanPlace(Floor));
        if (!CaptureDirectory.IsEmpty()) Capture(PC, Captures[Index]);

        auto* Button = Widget.GetWidgetFromName(FName(Buttons[Index]));
        if (!Test.TestNotNull(TEXT("The construction widget contains the preview button"), Button))
        {
            PlotPreviewPhase = 5;
            return true;
        }
        const FGeometry Geometry = Button->GetCachedGeometry();
        MovePointer(Geometry.LocalToAbsolute(Geometry.GetLocalSize() * .5));
        ClickWorld(PC);
        Test.TestEqual(TEXT("Click sets the displayed plot tier"), House.GetDisplayedPlotTier(), Targets[Index]);
        Test.TestTrue(TEXT("Click animates the landscape and outline"), House.IsActorTickEnabled());
        ++PlotPreviewPhase;
        return false;
    }

    bool VerifyPlotExpansion(AICPlayerController& PC, AICPlayerHouse& House, UICWorldStateSubsystem& State)
    {
        if (ExpansionPhase > 0 && House.IsActorTickEnabled()) return false;
        if (ExpansionPhase == 0)
        {
            Test.TestTrue(TEXT("The future upgrade opens tier two"), House.AdvancePlotTier());
            ExpansionPhase = 1;
            NextCaptureAt = FPlatformTime::Seconds() + 1.05;
            return false;
        }
        if (ExpansionPhase == 1)
        {
            Test.TestEqual(TEXT("Tier two opens exactly half the plot"), House.GetBuildBounds().Area(), 432);
            CheckPaintBounds(House, FLinearColor(3600, -2400, 7200, 2400));
            CheckPlotPlants(2);
            FICHousePiece NewFloor;
            NewFloor.Cell = {28, 4};
            Test.TestTrue(TEXT("The foliage cell is buildable at tier two"), House.CanPlace(NewFloor));
            NewFloor.Cell = {6, 0};
            Test.TestFalse(TEXT("The tree cell still requires tier three"), House.CanPlace(NewFloor));
            if (!CaptureDirectory.IsEmpty()) Capture(PC, TEXT("05-tier2-auto"));
            Test.TestTrue(TEXT("The next upgrade opens tier three"), House.AdvancePlotTier());
            ExpansionPhase = 2;
            NextCaptureAt = FPlatformTime::Seconds() + 1.05;
            return false;
        }

        Test.TestEqual(TEXT("Tier three opens the full 864 cells"), House.GetBuildBounds().Area(), 864);
        CheckPaintBounds(House, FLinearColor(0, -2400, 7200, 2400));
        CheckPlotPlants(3);
        Test.TestFalse(TEXT("There is no tier beyond the original plot"), House.AdvancePlotTier());
        const FIntPoint FarCell(6, 0);
        const FVector At = CellPosition(House, FarCell) - FVector(0, 0, 25);
        Press(EKeys::One);
        AimAt(PC, At);
        PointAt(PC, At);
        ClickWorld(PC);
        const auto* Piece = State.GetPlayerHouse().Pieces.FindByPredicate([FarCell](const FICHousePiece& Entry)
        {
            return Entry.Kind == EICHousePiece::Floor && Entry.Cell == FarCell;
        });
        if (Test.TestNotNull(TEXT("The far edge becomes usable at tier three"), Piece))
            Test.TestTrue(TEXT("Remove the test floor on the far edge"), House.Demolish(Piece->ID, PC));
        Test.TestTrue(TEXT("The player remains at the sign through the expansion"), PC.GetPawn()->GetActorLocation().Equals(BuildAnchor, 1));
        auto* Save = NewObject<UICSaveGame>();
        Save->WorldState = State.ExportState();
        Save->Clock = PC.GetTime()->GetClock();
        TArray<uint8> Bytes;
        if (Test.TestTrue(TEXT("Encode the plot expansion"), UICSaveGame::EncodeForFile(Save, Bytes)))
        {
            const auto* Restored = UICSaveGame::DecodeFile(Bytes);
            Test.TestTrue(TEXT("The expanded tier survives a save round trip"), Restored && Restored->WorldState.PlayerHouse.PlotTier == 3);
        }
        return true;
    }

    bool CheckZoom(AICPlayerController& PC, UUserWidget& Widget)
    {
        if (ZoomPhase == 3) return true;
        if (FPlatformTime::Seconds() < NextCaptureAt) return false;
        const double Distance = FICHouseCameraTestAccess::ViewDistance(PC);
        if (ZoomPhase < 2)
        {
            const auto Geometry = Widget.GetCachedGeometry();
            const FVector2D At = Geometry.LocalToAbsolute(Geometry.GetLocalSize() * FVector2D(.64, .43));
            MovePointer(At);
            const FPointerEvent Wheel(0, At, At, TSet<FKey>{}, EKeys::Invalid, ZoomPhase == 0 ? -1.f : 1.f, FModifierKeysState());
            if (ZoomPhase == 1) Test.TestTrue(TEXT("Wheel down zooms out with the build UI open"), Distance > PreviousZoom + 65);
            PreviousZoom = Distance;
            FSlateApplication::Get().ProcessMouseWheelOrGestureEvent(Wheel, nullptr);
            NextCaptureAt = FPlatformTime::Seconds() + .55;
            ++ZoomPhase;
            return false;
        }
        Test.TestTrue(TEXT("Wheel up zooms in with the build UI open"), Distance < PreviousZoom - 65);
        ++ZoomPhase;
        return true;
    }

    void VerifyManualFarm(AICPlayerController& PC, AICPlayerHouse& House, UICWorldStateSubsystem& State, UICPlayerHouseWidget& Widget)
    {
        const auto* Tools = Cast<UComboBoxString>(Widget.GetWidgetFromName(TEXT("ToolPicker")));
        Test.TestTrue(TEXT("The five construction tools include finish editing and no farm assignment"),
            Tools && Tools->GetOptionCount() == 5);
        AICFarmPlot* Plot = nullptr;
        const FName FarmPoint(*FString::Printf(TEXT("HOUSE_FIELD_%s"), *FarmID.ToString(EGuidFormats::Digits)));
        for (TActorIterator<AICFarmPlot> It(PC.GetWorld()); It; ++It)
            if (It->GetOwner() == &House && It->PointID == FarmPoint) { Plot = *It; break; }
        if (!Test.TestNotNull(TEXT("The installed farm plot still exists"), Plot)) return;

        const auto* Soil = Plot->Soil->GetMaterial(0);
        Test.TestTrue(TEXT("The installed plot uses the textured tilled soil"), Soil && Soil->GetFName() == TEXT("M_IC_TilledSoil"));
        if (!CaptureDirectory.IsEmpty()) Capture(PC, TEXT("03-farm-plot"));
        if (!Test.TestTrue(TEXT("Provide a seed for manual planting"), PC.GetInventory()->AddItem(TEXT("ITM_R01_SEED_01"), 1))) return;

        FText Failure;
        const FName CropID(TEXT("CRP_R01_01"));
        if (!Test.TestTrue(TEXT("The player can still plant their own crop"), Plot->CompletePlayerAction(&PC, CropID, Failure))) return;
        const auto* Crop = State.GetCropAt(Plot->PointID);
        if (!Test.TestNotNull(TEXT("Manual planting persists the crop"), Crop)) return;
        Test.TestFalse(TEXT("Demolition preserves a planted crop"), House.CanDemolish(FarmID));
        PC.GetTime()->JumpGameMinutes(FMath::Max(0.0, Crop->HarvestableAtGameMinute - PC.GetTime()->GetClock().GameMinute) + 1.0);
        Test.TestTrue(TEXT("The player can still harvest the mature crop"), Plot->CompletePlayerAction(&PC, NAME_None, Failure));
        Test.TestTrue(TEXT("Harvest frees the farm plot"), House.CanDemolish(FarmID));
    }

    bool PlaceFarm(AICPlayerController& PC, AICPlayerHouse& House, UICWorldStateSubsystem& State, UUserWidget& Widget)
    {
        Press(EKeys::Seven);
        const auto* Picker = Cast<UTextBlock>(Widget.GetWidgetFromName(TEXT("HouseCatalogSelection")));
        if (!Test.TestTrue(TEXT("The real 7 key selects the farm tool"), Picker && !Picker->GetText().IsEmpty())) return false;
        FICHousePiece Plot;
        bool bAimed = false;
        for (const FIntPoint Cell : {FIntPoint(20, -6), FIntPoint(22, -6), FIntPoint(20, -4), FIntPoint(22, -4), FIntPoint(22, -10)})
        {
            const FVector At = CellPosition(House, Cell) - FVector(0, 0, 25);
            AimAt(PC, At);
            FVector2D Screen;
            if (PointAt(PC, At, &Screen) && House.AimPiece(PC, Screen, EICHousePiece::FarmPlot, 0, Plot) &&
                Plot.Cell == Cell && House.CanPlace(Plot))
            {
                bAimed = true;
                break;
            }
        }
        if (!Test.TestTrue(TEXT("A separate ground cell is aimed for the farm plot"), bAimed)) return false;
        ClickWorld(PC);
        const auto* Placed = State.GetPlayerHouse().Pieces.FindByPredicate([&Plot](const FICHousePiece& Piece)
        {
            return Piece.Kind == Plot.Kind && Piece.Cell == Plot.Cell;
        });
        if (!Test.TestNotNull(TEXT("Keyboard selection and click place a working farm plot"), Placed)) return false;
        FarmID = Placed->ID;
        const auto FarmPoint = FName(*FString::Printf(TEXT("HOUSE_FIELD_%s"), *FarmID.ToString(EGuidFormats::Digits)));
        for (TActorIterator<AICFarmPlot> It(PC.GetWorld()); It; ++It)
            if (It->GetOwner() == &House && It->PointID == FarmPoint)
            {
                Test.TestTrue(TEXT("The placed soil is 1.86 meters wide in its two-meter cell"),
                    FMath::IsNearlyEqual(It->Soil->GetComponentScale().X, 1.86, .01));
                break;
            }
        Plot.Kind = EICHousePiece::Floor;
        Test.TestFalse(TEXT("A farm plot cannot overlap a house floor"), House.CanPlace(Plot));
        auto* Save = NewObject<UICSaveGame>();
        Save->WorldState = State.ExportState();
        Save->Clock = PC.GetTime()->GetClock();
        TArray<uint8> Bytes;
        Test.TestTrue(TEXT("Save a newly installed crop plot"), UICSaveGame::EncodeForFile(Save, Bytes));
        const auto* Restored = UICSaveGame::DecodeFile(Bytes);
        Test.TestTrue(TEXT("Keep the plot identity across a save"), Restored && Restored->WorldState.PlayerHouse.Find(FarmID));
        return true;
    }

    bool Finish(AICPlayerController& Controller, AICPlayerHouse& House, UICWorldStateSubsystem& State)
    {
        auto* PC = &Controller;
        UWorld* World = PC->GetWorld();
        const FName NPC(TEXT("NPC_R01_001"));
        AICNPCBase* Companion = nullptr;
        for (TActorIterator<AICNPCBase> It(World); It; ++It)
            if (It->GetCharacterID() == NPC)
            {
                Companion = *It;
                break;
            }
        if (!Companion)
        {
            Companion = World->SpawnActor<AICNPCBase>();
            if (Companion) Companion->InitializeNPC(NPC);
        }
        if (Test.TestNotNull(TEXT("Spawn a real companion character"), Companion))
        {
            TSet<FPrimitiveComponentId> Hidden;
            PC->UpdateHiddenComponents(PC->GetPawn()->GetActorLocation(), Hidden);
            Test.TestTrue(TEXT("Construction hides the recruited companion in its view"),
                Hidden.Contains(Companion->GetMesh()->GetPrimitiveSceneId()));
            Companion->SpawnDefaultController();
            auto* AI = Cast<AAIController>(Companion->GetController());
            auto* User = Companion->GetLifeObjectUser();
            for (TActorIterator<AICLifeObjectActor> It(World); It; ++It)
                if (It->GetOwner() == &House && It->ObjectType == EICLifeObjectType::Bed)
                {
                    FTransform Slot;
                    if (Test.TestTrue(TEXT("Bed exposes a live smart slot"), It->GetSlotTransform(0, Slot)) &&
                        Test.TestNotNull(TEXT("Companion has an AI controller"), AI) && User)
                    {
                        PC->GetTime()->JumpGameMinutes(1320 - FMath::Fmod(PC->GetTime()->GetClock().GameMinute, 1440));
                        const FVector BedPosition = Slot.GetLocation() + FVector(0, 0, 88);
                        PC->GetPawn()->SetActorLocation(BedPosition + FVector(0, 120, 0));
                        Companion->SetActorLocation(BedPosition);
                        Test.TestTrue(TEXT("Companion reserves the assigned bed at night"), House.TryCompanionRoutine(*Companion, *AI, *PC->GetPawn(), true));
                        Test.TestTrue(TEXT("Companion uses the assigned bed"), House.TryCompanionRoutine(*Companion, *AI, *PC->GetPawn(), true));
                        Test.TestTrue(TEXT("Bed use enters sleeping state"), User->IsSleeping());
                        PC->GetPawn()->SetActorLocation(House.GetActorLocation() - House.GetActorForwardVector() * 140 + FVector(0,0,88));
                        Test.TestFalse(TEXT("Companion releases the bed when leaving"), House.TryCompanionRoutine(*Companion, *AI, *PC->GetPawn(), true));
                        Test.TestFalse(TEXT("Released bed is free"), User->HasClaim());
                        Companion->SetActorLocation(PC->GetPawn()->GetActorLocation() - FVector(150, 0, 0));
                    }
                    break;
                }
        }
        const auto* BedFloor = State.GetPlayerHouse().Pieces.FindByPredicate([&](const FICHousePiece& Part)
        {
            return Part.Kind == EICHousePiece::Floor && Part.Cell == BedCell;
        });
        Test.TestTrue(TEXT("Demolishing an unoccupied floor succeeds"), BedFloor && House.Demolish(BedFloor->ID, *PC));
        Test.TestFalse(TEXT("Demolishing a floor recalls its furniture"), State.GetPlayerHouse().Find(BedID) != nullptr);
        Test.TestFalse(TEXT("Recalling a bed clears its assignment"), State.GetPlayerHouse().Beds.Contains(NPC));
        PC->GetPawn()->SetActorLocation(BuildAnchor);
        Test.TestTrue(TEXT("Start a temporary preview before closing"), House.PreviewPlotTier(*PC, 2));
        Press(EKeys::Escape);
        Test.TestTrue(TEXT("Esc exits construction"), PC->Menu.IsEmpty());
        Test.TestEqual(TEXT("Closing discards the temporary preview"), House.GetDisplayedPlotTier(), 3);
        CheckPaintBounds(House, FLinearColor(0, -2400, 7200, 2400));
        Test.TestTrue(TEXT("Closing keeps the player camera"), PC->GetViewTarget() == PC->GetPawn());
        Test.TestTrue(TEXT("Closing restores player movement at the same sign"), PC->GetPawn()->GetActorLocation().Equals(BuildAnchor, 1) &&
            CastChecked<AICPlayerCharacter>(PC->GetPawn())->GetCharacterMovement()->MovementMode != MOVE_None);
        TSet<FPrimitiveComponentId> Hidden;
        PC->UpdateHiddenComponents(PC->GetPawn()->GetActorLocation(), Hidden);
        Test.TestTrue(TEXT("Closing removes construction visibility overrides"), Hidden.IsEmpty());
        TestHUD(*World, true);
        return true;
    }

    void Capture(AICPlayerController& PC, const TCHAR* Name)
    {
        auto* Client = PC.GetLocalPlayer() ? PC.GetLocalPlayer()->ViewportClient.Get() : nullptr;
        const auto Window = Client ? Client->GetWindow() : nullptr;
        TArray<FColor> Pixels;
        FIntVector Size = FIntVector::ZeroValue;
        if (!Test.TestTrue(TEXT("Capture the real game window"),
            Window && FSlateApplication::Get().TakeScreenshot(Window.ToSharedRef(), Pixels, Size) && !Pixels.IsEmpty()))
            return;
        IFileManager::Get().MakeDirectory(*CaptureDirectory, true);
        for (auto& Pixel : Pixels) Pixel.A = 255;
        TArray64<uint8> PNG;
        FImageUtils::PNGCompressImageArray(Size.X, Size.Y, Pixels, PNG);
        const FString Path = CaptureDirectory / (FString(Name) + TEXT(".png"));
        Test.TestTrue(TEXT("Write the game capture"), FFileHelper::SaveArrayToFile(PNG, *Path));
    }

    void TestHUD(UWorld& World, bool bVisible)
    {
        TArray<UUserWidget*> Widgets;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(&World, Widgets, UICUIRootWidget::StaticClass(), true);
        const auto* Layer = Widgets.IsEmpty() ? nullptr : Widgets[0]->GetWidgetFromName(TEXT("Layer_HUD"));
        Test.TestTrue(bVisible ? TEXT("The gameplay HUD returns after closing") : TEXT("The gameplay HUD is hidden during construction"),
            Layer && Layer->IsVisible() == bVisible);
    }

    static void SendKey(const FKey& Key, bool bPressed)
    {
        auto& Slate = FSlateApplication::Get();
        const FKeyEvent Event(Key, FModifierKeysState(), 0, false, 0, 0);
        if (bPressed)
            Slate.ProcessKeyDownEvent(Event);
        else
            Slate.ProcessKeyUpEvent(Event);
    }

    static void Press(const FKey& Key)
    {
        SendKey(Key, true);
        SendKey(Key, false);
    }

    static FVector CellPosition(const AICPlayerHouse& House, FIntPoint Index)
    {
        const double Size = FICHouseBuildState::CellSize;
        return House.GetPlotTransform().TransformPosition(FVector((Index.X + .5) * Size, (Index.Y + .5) * Size, 0));
    }

    void CheckPlot(const AICPlayerHouse& House)
    {
        int32 VisibleEdges = 0;
        for (const auto* Edge : TInlineComponentArray<UStaticMeshComponent*>(&House))
            if (Edge->GetName().StartsWith(TEXT("BuildPlotEdge")) && Edge->IsVisible())
                ++VisibleEdges;
        Test.TestEqual(TEXT("F shows small corner markers"), VisibleEdges, 4);
        const auto* World = House.GetWorld();
        FCollisionQueryParams GroundQuery(SCENE_QUERY_STAT(ICPlotCheck), false, &House);
        if (House.HousePoint) GroundQuery.AddIgnoredActor(House.HousePoint.Get());
        if (PlotTestActor.IsValid()) GroundQuery.AddIgnoredActor(PlotTestActor.Get());
        if (PlotTestFoliage.IsValid()) GroundQuery.AddIgnoredActor(PlotTestFoliage->GetOwner());
        int32 FlatCells = 0;
        for (int32 X = 0; X < FICHouseBuildState::GridWidth; ++X)
            for (int32 Y = FICHouseBuildState::FirstRow; Y < FICHouseBuildState::LastRow; ++Y)
            {
                const FVector Center = CellPosition(House, {X, Y});
                FHitResult Hit;
                if (World->LineTraceSingleByObjectType(Hit, Center + FVector(0, 0, 60), Center - FVector(0, 0, 150),
                    FCollisionObjectQueryParams(ECC_WorldStatic), GroundQuery) &&
                    FMath::Abs(Hit.ImpactPoint.Z - (Center.Z - 25)) < 3)
                    ++FlatCells;
            }
        Test.TestEqual(TEXT("Every cell in the full plot has level ground collision"), FlatCells,
            FICHouseBuildState::GetBuildBoundsForTier(FICHouseBuildState::MaxPlotTier).Area());
    }

    static bool StandOnGround(AICPlayerController& PC, const FVector& At)
    {
        auto* Pawn = Cast<AICPlayerCharacter>(PC.GetPawn());
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(ICBuildReviewStand), false, Pawn);
        if (FHitResult Ground; Pawn && PC.GetWorld()->LineTraceSingleByObjectType(Ground,
            At + FVector(0, 0, 350), At - FVector(0, 0, 400), FCollisionObjectQueryParams(ECC_WorldStatic), Query))
        {
            return Pawn->SetActorLocation(Ground.ImpactPoint + FVector(0, 0,
                Pawn->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3), false, nullptr, ETeleportType::TeleportPhysics);
        }
        return false;
    }

    static void AimAt(AICPlayerController& PC, const FVector& Target)
    {
        FICHouseCameraTestAccess::Frame(PC, Target + FVector(0, 0, 90), 0);
    }

    static void MovePointer(const FVector2D& Position, const TSet<FKey>& Buttons = {})
    {
        auto& Slate = FSlateApplication::Get();
        const FVector2D Previous = Slate.GetCursorPos();
        Slate.SetCursorPos(Position);
        Slate.ProcessMouseMoveEvent(FPointerEvent(0, Position, Previous, Buttons, EKeys::Invalid, 0, FModifierKeysState()));
    }

    static void PointerButton(AICPlayerController& PC, const FKey& Key, bool bPressed)
    {
        auto& Slate = FSlateApplication::Get();
        const FVector2D At = Slate.GetCursorPos();
        const FPointerEvent Event(0, At, At, bPressed ? TSet<FKey>{Key} : TSet<FKey>{},
            Key, 0, FModifierKeysState());
        if (bPressed)
            Slate.ProcessMouseButtonDownEvent(PC.GetLocalPlayer()->ViewportClient->GetWindow()->GetNativeWindow(), Event);
        else
            Slate.ProcessMouseButtonUpEvent(Event);
    }

    static void ClickWorld(AICPlayerController& PC)
    {
        PointerButton(PC, EKeys::LeftMouseButton, true);
        PointerButton(PC, EKeys::LeftMouseButton, false);
    }

    void TestDrag(AICPlayerController& PC, UUserWidget& Widget)
    {
        const FGeometry Geometry = Widget.GetCachedGeometry();
        const FVector2D Size = Geometry.GetLocalSize();
        const FRotator Before = PC.GetViewTarget()->GetActorRotation();
        MovePointer(Geometry.LocalToAbsolute(Size * FVector2D(.62, .46)));
        Test.TestTrue(TEXT("Free cursor movement leaves the camera fixed"), PC.GetViewTarget()->GetActorRotation().Equals(Before));
        PointerButton(PC, EKeys::RightMouseButton, true);
        MovePointer(Geometry.LocalToAbsolute(Size * FVector2D(.70, .57)), {EKeys::RightMouseButton});
        PointerButton(PC, EKeys::RightMouseButton, false);
        const FRotator After = PC.GetViewTarget()->GetActorRotation();
        Test.TestTrue(TEXT("Right-drag changes vertical and horizontal camera angle"),
            FMath::Abs(FRotator::NormalizeAxis(After.Pitch - Before.Pitch)) > 1 &&
            FMath::Abs(FRotator::NormalizeAxis(After.Yaw - Before.Yaw)) > 1);
        MovePointer(Geometry.LocalToAbsolute(Size * FVector2D(.64, .43)));
        Test.TestTrue(TEXT("Releasing right click holds the new camera angle"), PC.GetViewTarget()->GetActorRotation().Equals(After));
    }

    static bool PointAt(AICPlayerController& PC, const FVector& Target, FVector2D* OutScreen = nullptr)
    {
        FVector2D Screen;
        int32 Width = 0;
        int32 Height = 0;
        PC.GetViewportSize(Width, Height);
        if (Width < 1 || Height < 1 || !PC.ProjectWorldLocationToScreen(Target, Screen) ||
            Screen.X < 0 || Screen.X >= Width || Screen.Y < 0 || Screen.Y >= Height)
            return false;
        const auto Geometry = UWidgetLayoutLibrary::GetViewportWidgetGeometry(&PC);
        MovePointer(Geometry.LocalToAbsolute(Geometry.GetLocalSize() * FVector2D(Screen.X / Width, Screen.Y / Height)));
        if (OutScreen) *OutScreen = Screen;
        return true;
    }

    static bool AimFloor(AICPlayerController& PC, const AICPlayerHouse& House)
    {
        for (const FIntPoint Cell : {FIntPoint(18, -8), FIntPoint(18, -6), FIntPoint(20, -8), FIntPoint(20, -6)})
        {
            AimAt(PC, CellPosition(House, Cell));
            FICHousePiece Part;
            FVector2D Screen;
            if (PointAt(PC, CellPosition(House, Cell), &Screen) &&
                House.AimPiece(PC, Screen, EICHousePiece::Floor, 0, Part) && Part.Cell == Cell && House.CanPlace(Part))
                return true;
        }
        return false;
    }

    void RemoveWallByInput(AICPlayerController& PC, AICPlayerHouse& House, UICWorldStateSubsystem& State)
    {
        Test.TestEqual(TEXT("The aimed target remains the visible wall"), House.AimExisting(PC, WallScreen), WallID);
        ClickWorld(PC);
        Test.TestNull(TEXT("Left click in demolition mode removes the wall"), State.GetPlayerHouse().Find(WallID));
    }

    FAutomationTestBase& Test;
    double Started = FPlatformTime::Seconds();
    bool bCreated = false;
    bool bTravelRequested = false;
    bool bOpened = false;
    bool bEnteredBuild = false;
    FString CaptureDirectory;
    bool bWalked = false;
    bool bCheckedFarCell = false;
    bool bWalkPressed = false;
    int32 WalkIndex = 0;
    double WalkStartedAt = 0;
    bool bCheckedHUD = false;
    double NextCaptureAt = 0;
    bool bPreviewReady = false;
    bool bReviewPlaced = false;
    bool bReviewFarm = false;
    bool bFarmVerified = false;
    int32 PlotPreviewPhase = 0;
    TWeakObjectPtr<AStaticMeshActor> PlotTestActor;
    TWeakObjectPtr<UFoliageInstancedStaticMeshComponent> PlotTestFoliage;
    FVector FoliageLocation = FVector::ZeroVector;
    int32 ExpansionPhase = 0;
    FVector WalkStart = FVector::ZeroVector;
    FVector BuildAnchor = FVector::ZeroVector;
    int32 StairWalkPhase = 0;
    double StairWalkStarted = 0;
    bool bStairWalkFinished = false;

    void VerifyStarterStairWalk(AICPlayerHouse& House, AICPlayerController& PC)
    {
        auto* Player = CastChecked<AICPlayerCharacter>(PC.GetPawn());
        const FTransform Plot = House.GetPlotTransform();
        constexpr double StartX = 21 * FICHouseBuildState::CellSize - 75;
        constexpr double EndX = 24 * FICHouseBuildState::CellSize + 80;
        constexpr double CenterY = -6.5 * FICHouseBuildState::CellSize;
        const double HalfHeight = Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        if (StairWalkPhase == 0)
        {
            Player->GetCharacterMovement()->StopMovementImmediately();
            Player->SetActorLocationAndRotation(Plot.TransformPosition(FVector(StartX, CenterY, HalfHeight + 3)),
                Plot.Rotator(), false, nullptr, ETeleportType::TeleportPhysics);
            PC.SetControlRotation(Plot.Rotator());
            StairWalkStarted = FPlatformTime::Seconds();
            StairWalkPhase = 1;
        }
        const FVector Local = Plot.InverseTransformPosition(Player->GetActorLocation());
        if (StairWalkPhase == 1 && Local.X >= EndX && Local.Z - HalfHeight >= FICHouseBuildState::StoreyHeight - 8)
        {
            Player->GetCharacterMovement()->StopMovementImmediately();
            StairWalkPhase = 2;
            StairWalkStarted = FPlatformTime::Seconds();
        }
        if (StairWalkPhase == 2 && Local.X <= StartX + 80 && Local.Z - HalfHeight < 35)
        {
            Player->GetCharacterMovement()->StopMovementImmediately();
            bStairWalkFinished = true;
            return;
        }
        if (FPlatformTime::Seconds() - StairWalkStarted > 20)
        {
            Test.AddError(FString::Printf(TEXT("Starter stair %s stalled at %s"),
                StairWalkPhase == 1 ? TEXT("ascent") : TEXT("descent"), *Local.ToCompactString()));
            Player->GetCharacterMovement()->StopMovementImmediately();
            bStairWalkFinished = true;
            return;
        }
        Player->AddMovementInput(Plot.GetUnitAxis(EAxis::X), StairWalkPhase == 1 ? 1.f : -1.f);
    }

    bool CheckStarter(AICPlayerHouse& House, AICPlayerController& PC, UICWorldStateSubsystem& State)
    {
        const auto Layout = State.GetPlayerHouse();
        const auto* Roof = Layout.Pieces.FindByPredicate([](const FICHousePiece& Piece) { return Piece.Kind == EICHousePiece::Roof; });
        const auto* Stairs = Layout.Pieces.FindByPredicate([](const FICHousePiece& Piece) { return Piece.Kind == EICHousePiece::Stairs; });
        if (!Test.TestNotNull(TEXT("New players receive a gabled roof"), Roof) ||
            !Test.TestNotNull(TEXT("New players receive stairs"), Stairs) ||
            !Test.TestEqual(TEXT("The starter house and garden have editable pieces"), Layout.Pieces.Num(), 80)) return false;
        int32 TilledPlots = 0;
        for (TActorIterator<AICFarmPlot> It(PC.GetWorld()); It; ++It)
            if (It->GetOwner() == &House && It->GetTilledSoilMesh() && It->Soil->GetStaticMesh() == It->GetTilledSoilMesh())
                ++TilledPlots;
        Test.TestEqual(TEXT("New players receive four planting plots with textured ridges"), TilledPlots, 4);
        const auto* Foundation = Layout.Pieces.FindByPredicate([](const FICHousePiece& Piece)
        {
            return Piece.Kind == EICHousePiece::Foundation;
        });
        if (Test.TestNotNull(TEXT("The starter house has independent foundations"), Foundation))
        {
            Test.TestTrue(TEXT("The thin floor can stay when a foundation is demolished"), House.Demolish(Foundation->ID, PC) &&
                State.GetPlayerHouse().HasFloor(Foundation->Cell, 0));
            Test.TestTrue(TEXT("A foundation fits under the existing thin floor"), House.Place(*Foundation, PC));
            auto Upstairs = *Foundation;
            Upstairs.Storey = 1;
            Test.TestFalse(TEXT("A foundation belongs on the ground storey"), House.CanPlace(Upstairs));
        }
        Test.TestEqual(TEXT("Stairs start on the third row from the entrance"), Stairs->Cell, FIntPoint(21,-7));
        Test.TestEqual(TEXT("Every roof section is independently stored"), Layout.Pieces.FilterByPredicate(
            [](const FICHousePiece& Piece) { return Piece.IsRoofSection(); }).Num(), 6);
        Test.TestEqual(TEXT("Each corner has independent trim on both floors"), Layout.Pieces.FilterByPredicate(
            [](const FICHousePiece& Piece) { return Piece.Kind == EICHousePiece::CornerPost; }).Num(), 8);
        int32 RoofActors = 0;
        int32 IndependentLights = 0;
        const auto* RoofStyle = FICHouseStyleRow::Find(*Roof);
        const auto* StairStyle = FICHouseStyleRow::Find(*Stairs);
        FICHousePiece WindowPart;
        WindowPart.Kind = EICHousePiece::Window;
        WindowPart.Variant = TEXT("STARTER_CottageWindow");
        const auto* WindowStyle = FICHouseStyleRow::Find(WindowPart);
        const UStaticMeshComponent* LowerWindow = nullptr;
        const UStaticMeshComponent* UpperWindow = nullptr;
        AActor* RoofActor = nullptr;
        AActor* StairActor = nullptr;
        for (TActorIterator<AActor> It(House.GetWorld()); It; ++It)
            if (It->GetOwner() == &House)
                if (const auto* Mesh = It->FindComponentByClass<UStaticMeshComponent>())
                {
                    if (const auto* Light = It->FindComponentByClass<UPointLightComponent>(); Light && Light->IsVisible())
                        ++IndependentLights;
                    if (RoofStyle && Mesh->GetStaticMesh() == RoofStyle->Mesh.Get()) { ++RoofActors; RoofActor = *It; }
                    else if (StairStyle && Mesh->GetStaticMesh() == StairStyle->Mesh.Get()) StairActor = *It;
                    else if (WindowStyle && Mesh->GetStaticMesh() == WindowStyle->Mesh.Get())
                    {
                        const double Height = Mesh->Bounds.Origin.Z - House.GetPlotTransform().GetLocation().Z;
                        if (Height < FICHouseBuildState::StoreyHeight) LowerWindow = Mesh;
                        else UpperWindow = Mesh;
                    }
                }
        Test.TestEqual(TEXT("The original gabled roof mesh is spawned"), RoofActors, 1);
        if (Test.TestNotNull(TEXT("The lower-storey window wall is spawned"), LowerWindow) &&
            Test.TestNotNull(TEXT("The upper-storey window wall is spawned"), UpperWindow))
        {
            Test.TestTrue(TEXT("The two storeys meet without a vertical gap"),
                LowerWindow->Bounds.GetBox().Max.Z >= UpperWindow->Bounds.GetBox().Min.Z - 1.);
            const auto* RoofMesh = RoofActor ? RoofActor->FindComponentByClass<UStaticMeshComponent>() : nullptr;
            Test.TestTrue(TEXT("The roof overlaps the top of the upper-storey walls"), RoofMesh &&
                RoofMesh->Bounds.GetBox().Min.Z <= UpperWindow->Bounds.GetBox().Max.Z);
        }
        Test.TestEqual(TEXT("The starter cottage has eight independent lamps"), IndependentLights, 8);
        Test.TestTrue(TEXT("The roof section has no built-in light"), RoofActor && !RoofActor->FindComponentByClass<UPointLightComponent>());
        const auto* Lamp = Layout.Pieces.FindByPredicate([](const FICHousePiece& Piece)
        {
            return Piece.Kind == EICHousePiece::CeilingLamp && Piece.Storey == 1;
        });
        if (Test.TestNotNull(TEXT("The ceiling lamp is stored separately"), Lamp))
        {
            Test.TestTrue(TEXT("Switching a ceiling lamp updates the save state"), House.SetLightEnabled(Lamp->ID, false, PC));
            const auto* Updated = State.GetPlayerHouse().Find(Lamp->ID);
            Test.TestTrue(TEXT("The ceiling light switch is saved"), Updated && Updated->bLightOff);
            Test.TestTrue(TEXT("Demolish a ceiling lamp without removing its roof"), House.Demolish(Lamp->ID, PC));
            Test.TestNotNull(TEXT("The roof above the lamp remains installed"), State.GetPlayerHouse().Find(Roof->ID));
            Test.TestTrue(TEXT("Install a new ceiling lamp without items"), House.Place(*Lamp, PC));
        }
        Test.TestTrue(TEXT("Change one roof section's finish"),
            House.ReplaceWall(Roof->ID, EICHousePiece::Roof, TEXT("STARTER_Roof_11_Slate"), PC));
        RoofActor = nullptr;
        for (TActorIterator<AActor> It(House.GetWorld()); It; ++It)
            if (It->GetOwner() == &House)
                if (const auto* Mesh = It->FindComponentByClass<UStaticMeshComponent>();
                    Mesh && RoofStyle && Mesh->GetStaticMesh() == RoofStyle->Mesh.Get()) RoofActor = *It;
        if (Test.TestNotNull(TEXT("The starter staircase is spawned"), StairActor))
        {
            TArray<UBoxComponent*> Steps;
            StairActor->GetComponents(Steps);
            Test.TestEqual(TEXT("The staircase uses twenty walkable collision steps"), Steps.Num(), 20);
            Test.TestTrue(TEXT("Each step is below the player's maximum step height"),
                FICHouseBuildState::StoreyHeight / 20. < CastChecked<AICPlayerCharacter>(PC.GetPawn())->GetCharacterMovement()->MaxStepHeight);
        }
        Test.TestTrue(TEXT("Demolish the starter roof"), House.Demolish(Roof->ID, PC));
        Test.TestFalse(TEXT("Demolition removes the selected roof section"), IsValid(RoofActor));
        Test.TestTrue(TEXT("Reinstall the starter roof"), House.Place(*Roof, PC));
        Test.TestEqual(TEXT("Replacing the section restores all roof parts"), State.GetPlayerHouse().Pieces.FilterByPredicate(
            [](const FICHousePiece& Piece) { return Piece.IsRoofSection(); }).Num(), 6);
        Test.TestTrue(TEXT("Demolish the staircase"), House.Demolish(Stairs->ID, PC));
        Test.TestFalse(TEXT("Demolition removes the original stair collision"), IsValid(StairActor));
        Test.TestTrue(TEXT("Reinstall the staircase"), House.Place(*Stairs, PC));
        AActor* RebuiltStairs = nullptr;
        for (TActorIterator<AActor> It(House.GetWorld()); It; ++It)
            if (It->GetOwner() == &House)
                if (const auto* Mesh = It->FindComponentByClass<UStaticMeshComponent>();
                    Mesh && StairStyle && Mesh->GetStaticMesh() == StairStyle->Mesh.Get()) RebuiltStairs = *It;
        TArray<UBoxComponent*> RebuiltSteps;
        if (RebuiltStairs) RebuiltStairs->GetComponents(RebuiltSteps);
        Test.TestEqual(TEXT("Replacing the stairs restores all walking collisions"), RebuiltSteps.Num(), 20);

        const auto* UpperFloor = Layout.Pieces.FindByPredicate([](const FICHousePiece& Piece)
        {
            return Piece.Kind == EICHousePiece::Floor && Piece.Storey == 1 && Piece.Cell == FIntPoint(22, -8);
        });
        if (Test.TestNotNull(TEXT("The upper-floor tile exists"), UpperFloor))
        {
            Test.TestTrue(TEXT("Demolish an upper-floor tile"), House.Demolish(UpperFloor->ID, PC));
            Test.TestTrue(TEXT("Reinstall the upper-floor tile"), House.Place(*UpperFloor, PC));
        }
        const auto* UpperWall = Layout.Pieces.FindByPredicate([](const FICHousePiece& Piece)
        {
            return Piece.Variant == TEXT("STARTER_CottageWindow") && Piece.Storey == 1;
        });
        if (Test.TestNotNull(TEXT("The upper-storey wall exists"), UpperWall))
        {
            Test.TestTrue(TEXT("Demolish an upper-storey wall"), House.Demolish(UpperWall->ID, PC));
            Test.TestTrue(TEXT("Reinstall the upper-storey wall"), House.Place(*UpperWall, PC));
        }

        FICHousePiece Extension;
        Extension.Kind = EICHousePiece::Floor;
        Extension.Cell = FIntPoint(26, -8);
        Test.TestTrue(TEXT("Extend the original house with an adjoining foundation"), House.Place(Extension, PC));

        FICHousePiece Tree;
        Tree.Kind = EICHousePiece::GardenTree;
        Tree.Variant = TEXT("GARDEN_Tree_R01");
        Tree.SetPlacementSize();
        const auto* TreeStyle = FICHouseStyleRow::Find(Tree);
        if (!Test.TestNotNull(TEXT("Regional garden furniture resolves"), TreeStyle) ||
            !Test.TestTrue(TEXT("The garden tree item is available"), PC.GetInventory()->AddItem(TreeStyle->ItemID, 1, false)))
            return false;
        TArray<FIntPoint> GardenCells;
        for (int32 Y = -11; Y < -1 && GardenCells.Num() < 2; Y += 2)
            for (int32 X = 28; X < 35 && GardenCells.Num() < 2; X += 2)
            {
                Tree.Cell = FIntPoint(X, Y);
                if (House.CanPlace(Tree)) GardenCells.Add(Tree.Cell);
            }
        if (!Test.TestEqual(TEXT("The garden has two unobstructed tree placements"), GardenCells.Num(), 2)) return false;
        Tree.Cell = GardenCells[0];
        if (!Test.TestTrue(TEXT("Plant a decorative tree without a floor"), House.Place(Tree, PC))) return false;
        const auto Planted = State.GetPlayerHouse().Pieces.Last();
        bool bFoundDecorative = false;
        for (TActorIterator<AActor> It(House.GetWorld()); It; ++It)
            if (It->GetOwner() == &House)
                if (const auto* Mesh = It->FindComponentByClass<UStaticMeshComponent>();
                    Mesh && Mesh->GetStaticMesh() == TreeStyle->Mesh.Get()) bFoundDecorative = !It->IsA<AICInteractionActor>();
        Test.TestTrue(TEXT("The tree is a non-interactive garden prop"), bFoundDecorative);
        Tree.Cell = GardenCells[1];
        Test.TestTrue(TEXT("Move the tree without another item"), House.Place(Tree, PC, Planted.ID));
        auto* Save = NewObject<UICSaveGame>();
        Save->WorldState = State.ExportState();
        Save->Clock = PC.GetTime()->GetClock();
        TArray<uint8> Bytes;
        if (Test.TestTrue(TEXT("Save the remodelled starter house and garden"), UICSaveGame::EncodeForFile(Save, Bytes)))
        {
            const auto* Restored = UICSaveGame::DecodeFile(Bytes);
            const auto* SavedTree = Restored ? Restored->WorldState.PlayerHouse.Find(Planted.ID) : nullptr;
            Test.TestTrue(TEXT("The tree position survives encoding and decoding"), SavedTree && SavedTree->Cell == Tree.Cell);
        }
        Test.TestTrue(TEXT("Recover the tree"), House.Demolish(Planted.ID, PC));
        return true;
    }

    bool ClearTestPlot(UICWorldStateSubsystem& State)
    {
        if (!Test.TestTrue(TEXT("Flush the real in-game participants"), State.FlushParticipants())) return false;
        auto World = State.ExportState();
        World.PlayerHouse = FICHouseBuildState();
        return Test.TestTrue(TEXT("Restore an empty test plot for the remaining construction checks"), State.RestoreState(World));
    }

    struct FPlacementCase
    {
        FName Name;
        EICHousePiece Kind;
        FName Style;
        FName Item;
    };

    bool PrepareFurniture(AICPlayerHouse& House, AICPlayerController& PC, UICWorldStateSubsystem& State)
    {
        const auto* Styles = FICHouseStyleRow::GetTable();
        const auto* Workshops = LoadObject<UDataTable>(nullptr, TEXT("/Game/IsekaiClass/Data/DataTable/Life/DT_IC_HouseWorkshop.DT_IC_HouseWorkshop"));
        const auto* PetRules = UICPetActivitySubsystem::Rules(TEXT("R01"));
        if (!Test.TestNotNull(TEXT("Furniture styles load"), Styles) || !Test.TestNotNull(TEXT("Workshop definitions load"), Workshops) ||
            !Test.TestNotNull(TEXT("Fence definition loads"), PetRules) || !State.FlushParticipants()) return false;

        FICHousePiece Fence;
        Fence.Kind = EICHousePiece::PetFence;
        Fence.Cell = FIntPoint(28,-4);
        if (!Test.TestFalse(TEXT("The starter plot cannot install a pet fence"), House.CanPlace(Fence)) ||
            !Test.TestTrue(TEXT("The first expansion unlocks pet fences"), House.AdvancePlotTier() && House.CanPlace(Fence)))
            return false;

        for (FName Name : Styles->GetRowNames())
        {
            const auto* Style = Styles->FindRow<FICHouseStyleRow>(Name, TEXT("Test furniture catalog"));
            if (!Style) continue;
            FICHousePiece Piece;
            Piece.Kind = Style->Kind;
            if (!Piece.IsFurniture() && Piece.Kind != EICHousePiece::Foundation &&
                Name != TEXT("BASE_FloorFlat") && !Name.ToString().EndsWith(TEXT("_Floor2"))) continue;
            FurnitureCases.Add({Name, Piece.Kind, Name, Style->ItemID});
        }
        for (FName Name : Workshops->GetRowNames())
            if (const auto* Row = Workshops->FindRow<FICHouseWorkshopRow>(Name, TEXT("Test workshop catalog")))
                FurnitureCases.Add({Name, Row->Piece, NAME_None, Row->ItemID});
        FurnitureCases.Add({TEXT("Kitchen"), EICHousePiece::Kitchen, NAME_None, NAME_None});
        FurnitureCases.Add({TEXT("FarmPlot"), EICHousePiece::FarmPlot, NAME_None, NAME_None});
        FurnitureCases.Add({TEXT("PetFence"), EICHousePiece::PetFence, NAME_None, PetRules->FenceItem});
        FurnitureCases.Add({TEXT("StorageChest"), EICHousePiece::StorageChest, NAME_None, NAME_None});
        FurnitureCases.Sort([](const FPlacementCase& A, const FPlacementCase& B) { return FNameLexicalLess()(A.Name, B.Name); });

        for (int32 X = 28; X <= 33; ++X)
            for (int32 Y = -10; Y <= -7; ++Y)
            {
                FICHousePiece Floor;
                Floor.Cell = FIntPoint(X,Y);
                if (!Test.TestTrue(TEXT("Build the furniture test floor in the actual plot"), House.Place(Floor, PC))) return false;
            }
        for (const auto Cell : {FIntPoint(28,-9), FIntPoint(33,-8)})
        {
            FICHousePiece Window;
            Window.Kind = EICHousePiece::Window;
            Window.Cell = Cell;
            Window.Rotation = Cell.X == 28 ? 2 : 0;
            Window.Variant = TEXT("BASE_Window_01");
            if (!Test.TestTrue(TEXT("Install a window for the curtain cases"), House.Place(Window, PC))) return false;
        }
        for (const auto Cell : {FIntPoint(28,-10), FIntPoint(31,-8)})
        {
            FICHousePiece Wall;
            Wall.Kind = EICHousePiece::Wall;
            Wall.Cell = Cell;
            Wall.Rotation = 2;
            FICHousePiece Roof;
            Roof.Kind = EICHousePiece::Roof;
            Roof.Variant = TEXT("BASE_Roof_01");
            Roof.Cell = Cell;
            if (!Test.TestTrue(TEXT("Install the support for wall and ceiling lights"),
                House.Place(Wall, PC) && House.Place(Roof, PC))) return false;
        }
        FICHousePiece ExistingBed;
        ExistingBed.Kind = EICHousePiece::Bed;
        ExistingBed.Variant = TEXT("BASE_Bed_01");
        ExistingBed.Cell = FIntPoint(28,-7);
        if (!PC.GetInventory()->AddItem(TEXT("ITM_NEW_BUILD_BED"),1,false) ||
            !Test.TestTrue(TEXT("Install a bed alongside the catalog test cases"), House.Place(ExistingBed, PC))) return false;
        FICHousePiece ExistingBench;
        ExistingBench.Kind = EICHousePiece::Workbench1;
        ExistingBench.Cell = FIntPoint(32,-7);
        if (!PC.GetInventory()->AddItem(TEXT("ITM_NEW_STATION_CRAFT_01"),1,false) ||
            !Test.TestTrue(TEXT("Install a workbench alongside the catalog test cases"), House.Place(ExistingBench, PC))) return false;
        FurnitureFixture = State.GetPlayerHouse();
        return !FurnitureCases.IsEmpty();
    }

    bool VerifyFurniture(AICPlayerHouse& House, AICPlayerController& PC, UICWorldStateSubsystem& State)
    {
        if (FurnitureCases.IsEmpty() && !PrepareFurniture(House, PC, State)) return true;
        const double FrameStart = FPlatformTime::Seconds();
        do
        {
            const auto& Entry = FurnitureCases[FurnitureIndex++];
            if (CheckFurnitureCase(Entry, House, PC, State)) ++FurniturePassed;
            else
            {
                if (!State.FlushParticipants()) return true;
                auto World = State.ExportState();
                World.PlayerHouse = FurnitureFixture;
                if (!Test.TestTrue(TEXT("Return to the furniture test fixture after a failure"), State.RestoreState(World)) ||
                    !Test.TestTrue(TEXT("Reopen construction after restoring the fixture"), House.TryInteract_Implementation(&PC))) return true;
            }
        } while (FurnitureIndex < FurnitureCases.Num() && FPlatformTime::Seconds()-FrameStart < .04);
        if (FurnitureIndex < FurnitureCases.Num()) return false;
        Test.AddInfo(FString::Printf(TEXT("Furniture catalog playthrough passed %d/%d placement cases"), FurniturePassed, FurnitureCases.Num()));
        return true;
    }

    bool CheckFurnitureCase(const FPlacementCase& Entry, AICPlayerHouse& House, AICPlayerController& PC, UICWorldStateSubsystem& State)
    {
        const FString Name = Entry.Name.ToString();
        const auto Check = [this, &Name](const TCHAR* Step, bool bResult)
        { return Test.TestTrue(FString::Printf(TEXT("%s %s"), *Name, Step), bResult); };
        auto& Inventory = *PC.GetInventory();
        const int32 InitialCount = Entry.Item.IsNone() ? 0 : Inventory.CountItem(Entry.Item);

        FICHousePiece Piece;
        Piece.Kind = Entry.Kind;
        Piece.Variant = Entry.Style;
        Piece.Cell = Piece.OccupiesGround() ? FIntPoint(28,-4) : FIntPoint(28,-10);
        if (Piece.Kind == EICHousePiece::Curtain) Piece.Cell = FIntPoint(28,-9);
        if (Piece.IsWallMounted()) Piece.Rotation = 2;
        const auto Owned = [&House]()
        {
            TSet<AActor*> Result;
            for (TActorIterator<AActor> It(House.GetWorld()); It; ++It)
                if (It->GetOwner() == &House) Result.Add(*It);
            return Result;
        };
        const auto InitialActors = Owned();
        if (!Check(TEXT("places on its required support without inventory or a plan"), House.Place(Piece, PC))) return false;
        const FGuid ID = State.GetPlayerHouse().Pieces.Last().ID;
        const auto Added = Owned().Difference(InitialActors);
        const auto* Style = FICHouseStyleRow::Find(Piece);
        bool bVisibleMesh = false;
        for (const auto* Actor : Added)
            for (const auto* Component : TInlineComponentArray<UStaticMeshComponent*>(Actor, true))
                if (Component->IsVisible() && Component->GetStaticMesh() &&
                    (!Style || Style->Mesh.Get() == Component->GetStaticMesh())) bVisibleMesh = true;
        bool bGood = Check(TEXT("spawns its visible mesh"), bVisibleMesh);
        if (!Entry.Item.IsNone())
            bGood &= Check(TEXT("places without consuming inventory"), Inventory.CountItem(Entry.Item)==InitialCount);

        if (Piece.IsFurniture())
        {
            Piece.Cell = Piece.OccupiesGround() ? FIntPoint(31,-4) : FIntPoint(31,-8);
            if (Piece.Kind == EICHousePiece::Curtain)
            {
                Piece.Cell = FIntPoint(33,-8);
                Piece.Rotation = 0;
            }
            bGood &= Check(TEXT("moves with the same piece ID"), House.Place(Piece, PC, ID));
            const auto* Moved = State.GetPlayerHouse().Find(ID);
            bGood &= Check(TEXT("stores the moved cell"), Moved && Moved->Cell==Piece.Cell);
        }
        bGood &= Check(TEXT("can be removed"), House.Demolish(ID, PC));
        const auto RemainingActors = Owned();
        bGood &= Check(TEXT("removes only the selected piece and keeps the other furniture in place"),
            !State.GetPlayerHouse().Find(ID) && RemainingActors.Num()==InitialActors.Num() && RemainingActors.Difference(InitialActors).IsEmpty());
        if (!Entry.Item.IsNone())
            bGood &= Check(TEXT("demolishes without changing inventory"), Inventory.CountItem(Entry.Item)==InitialCount);
        return bGood;
    }

    EHousePlaythrough Mode;
    FICHouseBuildState FurnitureFixture;
    TArray<FPlacementCase> FurnitureCases;
    int32 FurnitureIndex = 0;
    int32 FurniturePassed = 0;
    int32 ZoomPhase = 0;
    double PreviousZoom = 0;
    FGuid BedID;
    FGuid WallID;
    FGuid FarmID;
    FVector2D WallScreen = FVector2D::ZeroVector;
    FIntPoint BedCell;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPlayerHouseCheck, "IC.House.ConstructionAndSave",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

namespace
{
bool RunHousePlaythrough(FAutomationTestBase& Test, EHousePlaythrough Mode)
{
    if (!FEditorFileUtils::LoadMap(TEXT("/Game/IsekaiClass/World/Maps/L_Title"), false, true))
        return false;
    FRequestPlaySessionParams Params;
    auto Window = SNew(SWindow).ClientSize(FVector2D(1280,720)).UseOSWindowBorder(false).CreateTitleBar(false);
    FSlateApplication::Get().AddWindow(Window);
    Params.CustomPIEWindow = Window;
    Params.bAllowOnlineSubsystem = false;
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIEForAutomationCommand(Params));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FVerifyPlayerHouse>(Test, Mode));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
}

bool FICPlayerHouseCheck::RunTest(const FString&)
{
    return RunHousePlaythrough(*this, EHousePlaythrough::Construction);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICStarterCottageCheck, "IC.House.StarterAndGarden",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FICStarterCottageCheck::RunTest(const FString&)
{
    return RunHousePlaythrough(*this, EHousePlaythrough::Starter);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICFurnitureCatalogCheck, "IC.House.FurnitureCatalog",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FICFurnitureCatalogCheck::RunTest(const FString&)
{
    return RunHousePlaythrough(*this, EHousePlaythrough::Furniture);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICHouseGridCompatibilityCheck, "IC.House.HalfCellGrid",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FICHouseGridCompatibilityCheck::RunTest(const FString&)
{
    auto* Save = NewObject<UICSaveGame>();
    auto& Old = Save->WorldState.PlayerHouse;
    Old.PlotTier = 3;
    const auto Add = [&Old](FIntPoint Cell, EICHousePiece Kind)
    {
        auto& Piece = Old.Pieces.AddDefaulted_GetRef();
        Piece.ID = FGuid::NewGuid();
        Piece.Cell = Cell;
        Piece.Kind = Kind;
        return Piece.ID;
    };
    const auto FloorID = Add({10, -4}, EICHousePiece::Floor);
    const auto WallID = Add({10, -4}, EICHousePiece::Wall);
    const auto BedID = Add({10, -4}, EICHousePiece::Bed);
    const auto FarmID = Add({12, -4}, EICHousePiece::FarmPlot);
    const auto RecentFloorID = Add({28, -6}, EICHousePiece::Floor);
    Old.Pieces.Last().FootprintCells = 1;
    const auto RecentBedID = Add({28, -6}, EICHousePiece::Bed);
    Old.Pieces.Last().FootprintCells = 1;
    Old.Beds.Add(TEXT("NPC_R01_001"), BedID);
    Old.FarmWorkers.Add(FarmID, TEXT("NPC_R01_002"));
    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("Old unversioned cells serialize"), UICSaveGame::EncodeForFile(Save, Bytes))) return false;
    auto* Loaded = UICSaveGame::DecodeFile(Bytes);
    if (!TestNotNull(TEXT("An existing save loads on the new grid"), Loaded)) return false;
    auto& Plot = Loaded->WorldState.PlayerHouse;
    const auto* Floor = Plot.Find(FloorID);
    const auto* Wall = Plot.Find(WallID);
    const auto* Farm = Plot.Find(FarmID);
    if (!Floor || !Wall || !Farm) return false;
    TestEqual(TEXT("Old parts preserve their world-space footprint"), Floor->Footprint().Width() * FICHouseBuildState::CellSize, 400.);
    TestEqual(TEXT("Legacy cell origin is exactly preserved"), Floor->Cell, FIntPoint(20, -8));
    TestEqual(TEXT("Legacy floor supports furniture anywhere over its original footprint"), Plot.HasFloor({21, -7}), true);
    TestEqual(TEXT("Legacy farm still has its original large footprint"), Farm->Span(), 2);
    TestEqual(TEXT("Bed assignment keeps the original piece ID"), Plot.Beds.FindRef(TEXT("NPC_R01_001")), BedID);
    TestTrue(TEXT("The most recent saves retain beds placed on one floor"), Plot.Find(RecentBedID) &&
        Plot.Find(RecentFloorID) && Plot.Find(RecentBedID)->FootprintSize() == FIntPoint(1, 1));
    TestEqual(TEXT("Farm assignment keeps the original piece ID"), Plot.FarmWorkers.FindRef(FarmID), FName(TEXT("NPC_R01_002")));
    TestTrue(TEXT("The migration is idempotent"), Plot.UpgradeLegacyCells() && Plot.Find(FloorID)->Cell == FIntPoint(20, -8));

    FICHousePiece NewFloor;
    NewFloor.ID = FGuid::NewGuid();
    NewFloor.Cell = {21, -7};
    NewFloor.FootprintCells = 1;
    TestFalse(TEXT("A new small tile cannot overlap any quadrant of a legacy tile"), Plot.CanPlace(NewFloor));
    NewFloor.Cell = {22, -7};
    TestTrue(TEXT("A small tile snaps immediately beside a legacy floor"), Plot.CanPlace(NewFloor));
    Plot.Pieces.Add(NewFloor);
    FICHousePiece OppositeWall = NewFloor;
    OppositeWall.Kind = EICHousePiece::Wall;
    OppositeWall.Rotation = 2;
    TestFalse(TEXT("An opposite wall recognizes the matching half of an older wall"), Plot.CanPlace(OppositeWall));
    Plot.Remove(FloorID);
    TestTrue(TEXT("Demolition removes attached walls and beds while retaining the neighboring tile and field"),
        !Plot.Find(WallID) && !Plot.Find(BedID) && Plot.Find(FarmID) && Plot.Find(NewFloor.ID) && Plot.IsValid());
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICHouseUpperFloorCheck, "IC.House.UpperFloorAndFinishes",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FICHouseUpperFloorCheck::RunTest(const FString&)
{
    auto* Save = NewObject<UICSaveGame>();
    auto& House = Save->WorldState.PlayerHouse;
    House.PlotTier = 3;
    const auto Piece = [](EICHousePiece Kind, FIntPoint Cell, uint8 Storey = 0, uint8 Rotation = 0)
    {
        FICHousePiece Part;
        Part.ID = FGuid::NewGuid();
        Part.Kind = Kind;
        Part.Cell = Cell;
        Part.Storey = Storey;
        Part.Rotation = Rotation;
        Part.SetPlacementSize();
        return Part;
    };
    const auto Add = [this,&House](const FICHousePiece& Part)
    {
        if (!TestTrue(TEXT("Piece snaps into a valid grid location"),House.CanPlace(Part))) return;
        House.Pieces.Add(Part);
    };
    const auto Upper = Piece(EICHousePiece::Floor,{24,-8},1);
    TestFalse(TEXT("Second storey requires a solid edge below"),House.CanPlace(Upper));
    for (int32 Column = 20; Column <= 24; ++Column)
        Add(Piece(EICHousePiece::Floor,{Column,-8}));
    const auto Stairs = Piece(EICHousePiece::Stairs,{21,-8});
    Add(Stairs);
    const auto Support = Piece(EICHousePiece::Wall,{24,-8},0,1);
    Add(Support);
    Add(Upper);
    auto Window = Piece(EICHousePiece::Window,{24,-8},1,0);
    Window.Variant = TEXT("House01Country_Window");
    Window.WallFinish = TEXT("House01Country_Wall");
    Add(Window);
    Add(Piece(EICHousePiece::Curtain,{24,-8},1,0));
    Add(Piece(EICHousePiece::Railing,{24,-8},1,1));
    TestFalse(TEXT("Railings and walls cannot share an edge"),
        House.CanPlace(Piece(EICHousePiece::Railing,{24,-8},1,0)));
    TestFalse(TEXT("Railings cannot support a second storey"),
        House.CanPlace(Piece(EICHousePiece::Floor,{23,-8},1)));
    auto AfterRemoval = House;
    AfterRemoval.Remove(Support.ID);
    TestTrue(TEXT("Removing the only support clears the dependent parts"), AfterRemoval.IsValid() && !AfterRemoval.Find(Upper.ID));
    TestTrue(TEXT("The assembled house is valid"), House.IsValid());
    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("The assembled house can be saved"), UICSaveGame::EncodeForFile(Save,Bytes))) return false;
    const auto* Loaded = UICSaveGame::DecodeFile(Bytes);
    if (!TestNotNull(TEXT("The assembled house loads"),Loaded)) return false;
    const auto* LoadedWindow = Loaded->WorldState.PlayerHouse.Find(Window.ID);
    if (!TestNotNull(TEXT("The upstairs window remains installed"),LoadedWindow)) return false;
    TestEqual(TEXT("The upstairs window retains the selected exterior"),LoadedWindow->Variant,Window.Variant);
    TestEqual(TEXT("The upstairs window retains the interior finish"),LoadedWindow->WallFinish,Window.WallFinish);
    TestEqual(TEXT("The upstairs window retains its level"),LoadedWindow->Storey,uint8(1));
    return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICHouseBuildWorkflowV7Check, "IC.House.BuildWorkflowV7",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICHouseBuildWorkflowV7Check::RunTest(const FString&)
{
    const FVector Purple(6600,-1400,90), GreenOnly(5800,1400,90), BlackOnly(1000,-1400,90);
    const auto Initial=FICHouseBuildState::GetBuildBoundsForTier(1);
    const auto Second=FICHouseBuildState::GetBuildBoundsForTier(2);
    TestEqual(TEXT("Initial plot is exactly one quarter of tier two"),Initial.Area()*4,Second.Area());
    TestEqual(TEXT("Initial plot occupies the northern half of tier two"),Initial.Width()*2,Second.Width());
    TestEqual(TEXT("Initial plot occupies the western half of tier two"),Initial.Height()*2,Second.Height());
    for (int32 Tier=1; Tier<=3; ++Tier)
    {
        const auto Bounds=FICHouseBuildState::GetBuildBoundsForTier(Tier);
        TestTrue(TEXT("Red house position is accessible from the beginning"), FICHouseBuildState::ContainsBuildPositionForTier(Tier,Purple));
        TestEqual(TEXT("Green-only area unlocks at tier two"), FICHouseBuildState::ContainsBuildPositionForTier(Tier,GreenOnly), Tier>=2);
        TestEqual(TEXT("Former blue location unlocks only with the full plot"), FICHouseBuildState::ContainsBuildPositionForTier(Tier,BlackOnly), Tier==3);
        for (double X : {double(Bounds.Min.X)*200, double(Bounds.Max.X)*200})
            for (double Y : {double(Bounds.Min.Y)*200, double(Bounds.Max.Y)*200})
                TestTrue(TEXT("Every unlocked corner is included"), FICHouseBuildState::ContainsBuildPositionForTier(Tier,{X,Y,90}));
        for (const FVector Outside : {FVector(Bounds.Min.X*200-.1,Bounds.Min.Y*200,90),
            FVector(Bounds.Max.X*200+.1,Bounds.Min.Y*200,90),FVector(Bounds.Min.X*200,Bounds.Min.Y*200-.1,90),
            FVector(Bounds.Min.X*200,Bounds.Max.Y*200+.1,90)})
            TestFalse(TEXT("HUD/shortcut has no extra margin beyond the purchased border"), FICHouseBuildState::ContainsBuildPositionForTier(Tier,Outside));
    }
    FICHouseBuildState House;
    TestTrue(TEXT("Empty house migration succeeds"),House.UpgradeLegacyCells());
    TestTrue(TEXT("Empty migration cannot insert orphan farms"),House.Pieces.IsEmpty());
    if (!TestTrue(TEXT("Complete starter cottage is valid"), House.SetStarterLayout())) return false;
    TestEqual(TEXT("Six starter fields"), House.PlacedFarmCount(), 6);
    TestTrue(TEXT("Starter lies entirely inside unlocked plot"), !House.Pieces.ContainsByPredicate([&House](const auto& P)
        { return !House.GetBuildBounds().Contains(P.Cell) || !House.GetBuildBounds().Contains(P.Footprint().Max-FIntPoint(1,1)); }));
    TestEqual(TEXT("Every tier one production station is installed downstairs"),House.Pieces.FilterByPredicate([](const auto& P)
        {return P.Storey==0 && P.Variant.ToString().StartsWith(TEXT("ATLAS_STATION_"));}).Num(),9);
    TestTrue(TEXT("The growth desk is downstairs"),House.Pieces.ContainsByPredicate([](const auto& P)
        {return P.Storey==0 && P.Variant==TEXT("ATLAS_GROWTH_DESK");}));
    for (const auto Kind:{EICHousePiece::Bed,EICHousePiece::StorageChest})
        TestEqual(TEXT("Exactly one bed and one chest are upstairs"),House.Pieces.FilterByPredicate([Kind](const auto& P)
            {return P.Kind==Kind && P.Storey==1;}).Num(),1);
    TestTrue(TEXT("Stairs occupy row four"),House.Pieces.ContainsByPredicate([](const auto& P)
        {return P.Kind==EICHousePiece::Stairs && P.Cell==FIntPoint(31,-6);}));
    for(int32 X=31;X<=33;++X)
    {
        TestFalse(TEXT("Stairs have headroom in row four"),House.HasFloor({X,-6},1));
        TestTrue(TEXT("Former opening is closed in row three"),House.HasFloor({X,-7},1));
    }
    TestFalse(TEXT("Second row is a continuous walking aisle"),House.Pieces.ContainsByPredicate([](const auto& P)
        {return P.Storey==0 && P.OccupiesFurnitureSpace() && P.Footprint().Contains(FIntPoint(32,-8));}));
    auto Legacy=House;Legacy.LayoutVersion=6;
    Legacy.Pieces.RemoveAll([](const auto& P){return P.Variant.ToString().StartsWith(TEXT("ATLAS_STATION_")) ||
        P.Variant==TEXT("ATLAS_GROWTH_DESK") || P.Kind==EICHousePiece::Bed || P.Kind==EICHousePiece::StorageChest ||
        (P.Kind==EICHousePiece::FarmPlot && P.Cell.Y==-3);});
    for(auto& P:Legacy.Pieces)
    {
        if(P.Kind==EICHousePiece::Stairs) --P.Cell.Y;
        if(P.Storey==1 && P.Variant==TEXT("STARTER_CottageFloorTile") && P.Cell.Y==-7 && P.Cell.X>=31 && P.Cell.X<=33) ++P.Cell.Y;
        if(P.Variant==TEXT("STARTER_CeilingLantern") && P.Cell.Y==-7) ++P.Cell.Y;
    }
    Legacy.ConstructionStock.Add(TEXT("ATLAS_STATION_CRAFT_01"),1);
    const auto* Farm=Legacy.Pieces.FindByPredicate([](const auto& P){return P.Kind==EICHousePiece::FarmPlot;});
    const FGuid FarmID=Farm->ID;const FIntPoint FarmCell=Farm->Cell;
    Legacy.FarmWorkers.Add(FarmID,TEXT("NPC_R01_001"));
    TestTrue(TEXT("Version six fixture is a valid original layout"),Legacy.IsValid());
    TestTrue(TEXT("Existing house is furnished and stair opening moved"),Legacy.UpgradeLegacyCells());
    TestEqual(TEXT("All six farms exist after upgrade"),Legacy.PlacedFarmCount(),6);
    TestEqual(TEXT("Migration keeps original planted plot identity and location"),Legacy.Find(FarmID)->Cell,FarmCell);
    TestEqual(TEXT("Migration keeps farm worker assignment"),Legacy.FarmWorkers.FindRef(FarmID),FName(TEXT("NPC_R01_001")));
    TestEqual(TEXT("The supplied first workbench is installed instead of duplicated in stock"),Legacy.ConstructionStock.FindRef(TEXT("ATLAS_STATION_CRAFT_01")),0);
    TestEqual(TEXT("Upgrade reaches current layout"),Legacy.LayoutVersion,FICHouseBuildState::CurrentLayoutVersion);
    const int32 Count=Legacy.Pieces.Num();
    TestTrue(TEXT("Upgrade is repeat safe"),Legacy.UpgradeLegacyCells() && Legacy.Pieces.Num()==Count);

    FICHouseBuildState Free;
    Free.LayoutVersion = FICHouseBuildState::CurrentLayoutVersion;
    FICHousePiece Table;
    Table.ID = FGuid::NewGuid(); Table.Kind = EICHousePiece::Desk; Table.Cell = {30,-11};
    Table.SetPlacementSize(); Table.bFreePlacement = true; Table.PlacementOffset = FVector(13,-24,-25);
    TestTrue(TEXT("Furniture can stand on terrain without grid floor"), Free.CanPlace(Table));
    Free.Pieces.Add(Table);
    FICHousePiece Ornament = Table;
    Ornament.ID = FGuid::NewGuid(); Ornament.Kind = EICHousePiece::Decor;
    Ornament.SupportPieceID = Table.ID; Ornament.PlacementOffset.Z = 80;
    TestTrue(TEXT("Small object can rest on furniture"), Free.CanPlace(Ornament));
    Free.Pieces.Add(Ornament);
    TestTrue(TEXT("Exact offsets form a valid saved layout"), Free.IsValid());
    auto Cycle = Free; Cycle.Pieces[0].SupportPieceID = Ornament.ID;
    TestFalse(TEXT("Support cycles are rejected"), Cycle.IsValid());
    Free.Remove(Table.ID);
    TestTrue(TEXT("Removing a support also returns supported objects"), Free.Pieces.IsEmpty());
    auto* Save = NewObject<UICSaveGame>();
    Save->WorldState.PlayerHouse = House;
    TArray<uint8> Bytes;
    TestTrue(TEXT("Starter state serializes"), UICSaveGame::EncodeForFile(Save, Bytes));
    const auto* Loaded = UICSaveGame::DecodeFile(Bytes);
    TestTrue(TEXT("Starter and six farms survive save/load"), Loaded && Loaded->WorldState.PlayerHouse.IsValid() &&
        Loaded->WorldState.PlayerHouse.PlacedFarmCount() == 6);
    return !HasAnyErrors();
}

#endif
