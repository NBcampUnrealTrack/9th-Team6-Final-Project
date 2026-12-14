// 플레이어 집의 건축 편집과 건물·가구 구성 상태를 관리합니다.
// 배치할 품목과 위치가 유효한지 확인한 뒤 실제 오브젝트와 저장된 구조를 맞춥니다.

#pragma once

#include "CoreMinimal.h"
#include "Interaction/ICInteractionActor.h"
#include "Life/World/ICHouseBuildTypes.h"
#include "ICPlayerHouse.generated.h"

class AAIController;
class AICAIController;
class AICFarmPlot;
class AICLifeObjectActor;
class AICNPCBase;
class UAnimMontage;
class UICWorldStateSubsystem;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialParameterCollection;
class UInstancedStaticMeshComponent;
class ULevel;

UCLASS()
class ISEKAICLASS_API AICPlayerHouse : public AICInteractionActor
{
    GENERATED_BODY()

public:
    AICPlayerHouse();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual bool TryInteract_Implementation(AICPlayerController* Controller) override;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="House") TObjectPtr<AActor> HousePoint;
    UPROPERTY(EditAnywhere, Category="House") FVector PlotOffset = FVector(500, -1200, 0);
    UPROPERTY(EditAnywhere, Category="House") TObjectPtr<UStaticMesh> FloorMesh;
    UPROPERTY(EditAnywhere, Category="House") TObjectPtr<UStaticMesh> WallMesh;
    UPROPERTY(EditAnywhere, Category="House") TObjectPtr<UStaticMesh> DoorwayMesh;
    UPROPERTY(EditAnywhere, Category="House") TSubclassOf<AICLifeObjectActor> BedClass;
    UPROPERTY(EditAnywhere, Category="House") TSubclassOf<AICLifeObjectActor> ChairClass;
    UPROPERTY(EditAnywhere, Category="House") TSubclassOf<AICLifeObjectActor> KitchenClass;
    UPROPERTY(EditAnywhere, Category="House") TSubclassOf<AICFarmPlot> FarmPlotClass;

    const FICHouseBuildState* GetHouseState() const;
    FTransform GetPlotTransform() const;
    double GetCottageFloorZ() const { return GridOrigin().Z + CottageFloorOffset; }
    int32 GetPlotTier() const;
    int32 GetDisplayedPlotTier() const;
    FIntRect GetBuildBounds() const;
    bool CanOpenFrom(const FVector& Position) const;
    virtual FText GetInteractionText() const override;
    UFUNCTION(BlueprintCallable, Category="House") bool AdvancePlotTier();
    bool PurchasePlotTier(AICPlayerController& Player, int32 ExpectedTier = INDEX_NONE);
    static constexpr int32 PlotExpansionGold = 100000;
    bool PreviewPlotTier(AICPlayerController& Controller, int32 Tier);
    bool BeginEditing(AICPlayerController& Controller);
    void EndEditing(AICPlayerController& Controller);
    void SetBuildCutaway(int32 Storey);
    UStaticMesh* GetPieceMesh(const FICHousePiece& Piece) const;
    bool AimPiece(AICPlayerController& Controller, const FVector2D& Screen, EICHousePiece Kind, uint8 Rotation, FICHousePiece& Out) const;
    FGuid AimExisting(AICPlayerController& Controller, const FVector2D& Screen, bool bPreferFoundation = false) const;
    bool CanPlace(const FICHousePiece& Piece, FGuid Moving = FGuid()) const;
    bool CanDemolish(FGuid ID) const;
    bool Place(FICHousePiece Piece, AICPlayerController& Controller, FGuid Moving = FGuid());
    bool Demolish(FGuid ID, AICPlayerController& Controller);
    bool ReplaceWall(FGuid ID, EICHousePiece Kind, FName Variant, AICPlayerController& Controller);
    bool AssignBed(FGuid ID, FName NPC, AICPlayerController& Controller);
    bool SetLightEnabled(FGuid ID, bool bEnabled, AICPlayerController& Controller);
    void Preview(const FICHousePiece* Piece, FLinearColor Tint = FLinearColor::White, bool bHighlightExisting = false);
    bool TryCompanionRoutine(AICNPCBase& NPC, AAIController& AI, const APawn& Player, bool bAllowRest);

private:
    friend class UICCharacterSetupLibrary;
    friend class UICBlueprintMaintenanceLibrary;
    friend struct FICHouseRuntimeChecks;
    struct FHomeVisit
    {
        FGuid PieceID;
        double Deadline = 0;
        double RetryAt = 0;
        uint8 NextActivity = 0;
    };
    struct FPlotPlant
    {
        TWeakObjectPtr<AActor> Actor;
        FVector2D PlotPosition = FVector2D::ZeroVector;
        bool bWasHidden = false;
        bool bHadCollision = false;
        bool bCleared = false;
    };
    struct FPlotFoliageInstance
    {
        TWeakObjectPtr<UInstancedStaticMeshComponent> Component;
        int32 Index = INDEX_NONE;
        FTransform Original;
        FVector2D PlotPosition = FVector2D::ZeroVector;
        bool bCleared = false;
    };

    UFUNCTION() void RestorePlot();
    void Rebuild();
    void EnsureStarterRanch();
    UICWorldStateSubsystem* WorldState() const;
    FVector GridOrigin() const;
    double MeasureCottageFloorOffset(const FTransform& Plot) const;
    FVector PieceCenter(const FICHousePiece& Piece) const;
    bool GroundSupports(const FICHousePiece& Piece, double* GroundZ = nullptr) const;
    bool IsInPlot(const FVector& Position, double Margin = 0) const;
    FTransform PieceTransform(const FICHousePiece& Piece) const;
    FTransform PlacedTransform(const FICHousePiece& Piece, const UStaticMesh& Mesh) const;
    FTransform MeshTransform(const FICHousePiece& Piece, const UStaticMesh& Mesh) const;
    TSubclassOf<AICLifeObjectActor> GetFurnitureClass(EICHousePiece Kind) const;
    AActor* SpawnPiece(const FICHousePiece& Piece);
    bool Apply(const FICHouseBuildState& Next, AICPlayerController& Controller);
    bool TraceAim(const AICPlayerController& Controller, const FVector2D& Screen, FHitResult& Hit) const;
    void UpdatePlotDisplay(const FBox2D& Bounds);
    void ShowPlotOutline(const FBox2D& Bounds);
    static FBox2D GetPlotSizeCm(int32 Tier);
    void AnimatePlotDisplayFrom(const FBox2D& Previous);
    void ResetPlotDisplay();
    void FindPlotPlants(ULevel* Level, UWorld* World);
    void UpdatePlotPlants(const FBox2D& OpenBounds, bool bRestoreAll = false);
    void LeaveHome(AICNPCBase& NPC);

    UPROPERTY() TMap<FGuid, TObjectPtr<AActor>> Placed;
    UPROPERTY(Transient) TObjectPtr<AActor> StarterRanch;
    UPROPERTY() TMap<FGuid, FICHousePiece> RenderedPieces;
    FTransform RenderedPlot;
    double CottageFloorOffset = 0.;
    TWeakObjectPtr<AICPlayerController> Builder;
    int32 BuildCutaway = INDEX_NONE;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Ghost;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> PlotOutline;
    UPROPERTY() TObjectPtr<UMaterialParameterCollection> PlotLandscapeParameters;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> FloorOutline;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> GhostMaterial;
    FBox2D DisplayedBuildBounds;
    FBox2D ExpansionStart;
    float ExpansionElapsed = 0;
    int32 PreviewTier = 0;
    TArray<FPlotPlant> PlotPlants;
    TArray<FPlotFoliageInstance> PlotFoliage;
    TMap<FName, FHomeVisit> Visits;
};
