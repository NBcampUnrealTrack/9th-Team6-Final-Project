// 여러 Unreal 블루프린트와 관련 에셋의 설정을 에디터에서 정비합니다.
// 각 도구의 실행 조건에 지정된 프로젝트 에셋을 읽거나 업데이트합니다.

#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ICBlueprintMaintenanceLibrary.generated.h"

class UBlueprint;
class UDataTable;
class UStringTable;
class UFont;
class AICLifeObjectActor;
class AICPlayerHouse;
class USmartObjectDefinition;
class UTextureRenderTarget2D;
class UTexture2D;
class UMaterialInterface;

UCLASS()
class ISEKAICLASS_API UICBlueprintMaintenanceLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static void FinishAtlasCaptureAssets();
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static int32 CopyFurnitureAppearance(UBlueprint* Destination,UBlueprint* Source,float MaxFootprint=0.f);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool PrepareManagedWidget(UBlueprint* Blueprint,FName Kind);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static int32 ClearBlueprintDocumentation(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool BuildFrontendWidget(UBlueprint* Blueprint,FName Kind);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static int32 RefreshRegionalBossVisuals(UWorld* World);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool PrepareHousePlot(AICPlayerHouse* House, FName PavingLayer);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static TArray<AActor*> BuildStarterHouseEditorPreview(AICPlayerHouse* House);
    /** Transient furniture sample, using the same placement transforms as construction. Never saves a level. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static TArray<AActor*> BuildFurnitureEditorPreview(AICPlayerHouse* House);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool RenderHouseEditorPreview(AICPlayerHouse* House, UTextureRenderTarget2D* Background, const FString& File);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool SmoothHousePlotEdges(AICPlayerHouse* House);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool ClearDedicatedHousePlotLayer(AICPlayerHouse* House);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool RestoreLandscapeLawn(AICPlayerHouse* House,
        FVector Center, FVector2D HalfExtent, double EdgeBlend, FName GrassLayer, bool bFlattenGround = true);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool ApplyFrontendTheme(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool AddDialogueAffinityHearts(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool AddCombatFeedbackHUD(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool AddMovementCooldownHUD(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static bool AddGameClockHUD(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static bool AddAdventureHUD(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static bool AddGameplayNotice(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static bool ConfigureEditableStatusHUD(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static bool ConfigureHUDMenuHint(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static bool SetStarterItem(UDataTable* NewGame, UDataTable* Items,
        FName ItemID, int32 Count, UTexture2D* Icon);
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static bool SetLifeObjectDefinition(AICLifeObjectActor* Object,USmartObjectDefinition* Definition);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool ImportUIStrings(UStringTable* Table,const FString& File);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static FString ExportUIStrings(UStringTable* Table);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool SaveExternalWorldActors(const TArray<AActor*>& Actors);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static UFont* CreateFrontendFont(const FString& RegularFile,const FString& BoldFile);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static UFont* CreateStoryFont(const FString& RegularFile,const FString& BoldFile);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static UFont* CreateDialogueFont(const FString& RegularFile, const FString& BoldFile);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static UFont* CreateQuestObjectiveFont(const FString& RegularFile, const FString& BoldFile);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static int32 ApplyStoryFont(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool SetTitleLogo(UBlueprint* Blueprint,UTexture2D* Logo);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool SetTitleLogoMaterial(UBlueprint* Blueprint,UMaterialInterface* Material);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool EnsureFrontendFontFallback();
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static TArray<FName> GetFrontendWidgetNames(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static FString InspectFrontendWidget(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool RenderFrontendPreview(UBlueprint* Blueprint,const FString& File,int32 Width,int32 Height,int32 Question=-1,bool bDesignerPreview=false);
};
