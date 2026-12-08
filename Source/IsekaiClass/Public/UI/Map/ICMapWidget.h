#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/Rows/World/ICMapRow.h"
#include "Data/Rows/Presentation/ICMapPresentationRow.h"
#include "ICMapWidget.generated.h"

class AICWarpStone;
class UICAtlasMapView;
class AActor;
class UTextBlock;
class UWidgetTree;
class UTexture2D;
class IInputProcessor;

UCLASS(Blueprintable)
class ISEKAICLASS_API UICMapWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Map") bool bMinimap=false;
    /** How much of the map the HUD minimap magnifies around the player. */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Map|Minimap",meta=(ClampMin="1.0",ClampMax="8.0")) float MinimapZoom=4.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Map") TSoftObjectPtr<UDataTable> MapTable;
    /** Optional map projections keyed by level name (without the PIE prefix). */
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Map") TSoftObjectPtr<UDataTable> LevelMapTable = TSoftObjectPtr<UDataTable>(FSoftObjectPath(TEXT("/Game/IsekaiClass/UI/Map/DT_IC_LevelMap.DT_IC_LevelMap")));
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Map") TSoftObjectPtr<UDataTable> PresentationTable;
    UFUNCTION(BlueprintCallable,Category="Map") bool RequestTravel(FName WarpID);
    void SetSourcePortal(FName ID, bool bRevealDiscovery=false) { SourcePortal = ID; bRevealSourcePortal = bRevealDiscovery; }
    UFUNCTION(BlueprintPure,Category="Map") bool IsTraveling() const{return bTraveling;}
    UFUNCTION(BlueprintPure,Category="Map") bool IsConfirmingTravel() const{return bConfirming;}
    UFUNCTION(BlueprintPure,Category="Map") FVector2D WorldToMapUV(FVector Position) const;
    UFUNCTION(BlueprintPure,Category="Map|Minimap") int32 GetTrackedBuildingCount() const;
    UFUNCTION(BlueprintPure,Category="Map|Minimap") int32 GetTrackedNPCCount() const;
    UFUNCTION(BlueprintPure,Category="Map|Minimap") int32 GetTrackedMonsterCount() const;
    static int32 FindTerrainLayer(const TArray<FICMapLayerDefinition>& Layers, FVector2D Position, double ViewWidthCm);
    /** Alt + wheel is consumed by the HUD before camera/interaction input. */
    bool HandleMinimapWheel(const FPointerEvent& Event);
    bool HandleVillageMapShortcut(const FKeyEvent& Event);
    static UICMapWidget* CreateVillageMap(APlayerController* PC);
    static void BuildLayout(UWidgetTree* Tree,bool Mini);
    static float MinimapOpacity(FVector2D UV);
    static FVector2D MinimapDisplayUV(FVector2D MapUV,FVector2D CenterUV,float Zoom);
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& Geometry,float Delta) override;
    virtual FReply NativeOnMouseMove(const FGeometry&,const FPointerEvent&) override;
    virtual FReply NativeOnMouseButtonUp(const FGeometry&,const FPointerEvent&) override;
    virtual void NativeOnMouseCaptureLost(const FCaptureLostEvent&) override;
    virtual FReply NativeOnMouseWheel(const FGeometry&,const FPointerEvent&) override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry&,const FKeyEvent&) override;
private:
    UPROPERTY(Transient) TObjectPtr<UTexture2D> MapTexture;
    UPROPERTY(Transient) TMap<FName,TObjectPtr<UUserWidget>> PortalMarkers;
    UPROPERTY(Transient) TObjectPtr<UWidget> PlayerMarker;
    UPROPERTY(Transient) TMap<TObjectPtr<AActor>,TObjectPtr<UTextBlock>> WorldActorMarkers;
    FICMapLayerDefinition Layer;
    TArray<FICMapLayerDefinition> TerrainLayers;
    FICMapPresentationRow Rules;
    UPROPERTY(Transient) TObjectPtr<UICAtlasMapView> AtlasView;
    FName SourcePortal;
    bool bRevealSourcePortal=false;
    void MountAtlasView();
    void ChooseAtlasPortal(FName ID);
    FVector2D MinimapCenterUV=FVector2D(.5,.5);
    double MapMinimumZoom=1.,MapMaximumZoom=4.;
    TArray<TWeakObjectPtr<AICWarpStone>> Portals;
    /** Authored roots use IC.Map.Building; known environment-kit building cores are also detected automatically. */
    TArray<TWeakObjectPtr<AActor>> Buildings;
    TArray<TWeakObjectPtr<AActor>> NPCs;
    TArray<TWeakObjectPtr<AActor>> Monsters;
    TArray<TWeakObjectPtr<AActor>> TreasureChests;
    bool bTraveling=false,bMoved=false,bRegistered=false,bConfirming=false,bConfirmSelected=true;
    float TravelElapsed=0,RefreshElapsed=1;
    int32 SelectedPortal=0;
    FName PendingWarp;
    FText Status;
    FName ActiveLevelMap;
    bool bVillageMap=false;
    double VillageZoom=1.;
    bool bDraggingVillageMap=false;
    int32 VillageDragUser=0;
    FVector2D VillageDragLastScreen=FVector2D::ZeroVector;
    void ClampVillageCenter();
    void EndVillageDrag();
    FVector2D VillageCenterUV=FVector2D(.5,.5);
    TSharedPtr<IInputProcessor> MinimapWheelInput;
    void RefreshMap();
    void RefreshMinimapMonsters();
    void RefreshMinimap();
    void RefreshVisuals(const FGeometry& Geometry);
    FVector2D DisplayUV(FVector Position) const;
    FSlateRect ImageRect(const FGeometry&) const;
    FVector2D MarkerPosition(const FSlateRect&,FVector) const;
    void RefreshLabels();
    FText DestinationName(FName WarpID) const;
    static bool IsAutomaticBuildingMeshPath(const FString& AssetPath);
    UFUNCTION() void CloseMap();
    UFUNCTION() void ConfirmTravel();
    UFUNCTION() void CancelTravelConfirmation();
    bool BeginTravel(FName WarpID);
    void ChoosePortal(int32 Index);
    UFUNCTION() void Portal0();
    UFUNCTION() void Portal1();
    UFUNCTION() void Portal2();
    UFUNCTION() void Portal3();
#if WITH_DEV_AUTOMATION_TESTS
    friend class FICMinimapWorldMarkerCheck;
    friend class FICWarpRequestCheck;
    friend class FICStaticMapProjectionCheck;
    friend class FICMinimapWheelCheck;
    friend class FICVillageMapCheck;
#endif
};
