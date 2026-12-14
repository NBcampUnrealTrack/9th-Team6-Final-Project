// 왕도 지형과 주변 배치를 에디터에서 정비합니다.
// 정해진 레벨과 영역을 대상으로 길·지형·충돌에 관련된 작업을 수행합니다.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ICRoyalCityLandscape.generated.h"

class ALandscape;
class ULevel;
class ULandscapeLayerInfoObject;
class UStaticMesh;
class UMaterialExpression;
class UInstancedStaticMeshComponent;

USTRUCT(BlueprintType)
struct FICRoyalCityParcel
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector2D> Boundary;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector GradeOrigin = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D GradeSlope = FVector2D::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double GradeBlendCm = 860;
};

UCLASS()
class ISEKAICLASS_API UICRoyalCityLandscape : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="IC|Authoring", meta=(DevelopmentOnly))
    static ULandscapeLayerInfoObject* CreateCityLayerInfo(const FString& PackagePath, FName LayerName);

    /** Register an already-authored paint target without changing existing weights or height data. */
    UFUNCTION(BlueprintCallable, Category="IC|Authoring", meta=(DevelopmentOnly))
    static bool RegisterPaintLayer(ALandscape* Landscape, ULandscapeLayerInfoObject* LayerInfo);

    /** Resolve a named reroute without altering the source material graph. */
    UFUNCTION(BlueprintCallable, Category="IC|Authoring", meta=(DevelopmentOnly))
    static UMaterialExpression* GetPaintRerouteInput(UMaterialExpression* Expression, int32& OutputIndex);

    UFUNCTION(BlueprintCallable, Category="IC|Authoring", meta=(DevelopmentOnly))
    static FString ExportTerrainSamples(ALandscape* Landscape, const FString& OutputDirectory);

    UFUNCTION(BlueprintCallable, Category="IC|Authoring", meta=(DevelopmentOnly))
    static int32 PrepareCityParcels(ALandscape* Landscape, ULandscapeLayerInfoObject* Paving, const TArray<FICRoyalCityParcel>& Parcels);

    UFUNCTION(BlueprintCallable, Category="IC|Authoring", meta=(DevelopmentOnly))
    static bool UpdateCityGrading(ALandscape* Landscape, const FString& OriginalHeightFile, const FString& GradedHeightFile,
        FName EditLayerName = NAME_None);

    UFUNCTION(BlueprintCallable, Category="IC|Authoring", meta=(DevelopmentOnly))
    static int32 UpdateCityPaving(ALandscape* Landscape, ULandscapeLayerInfoObject* Paving, const FString& PavingFile,
        const TArray<FICRoyalCityParcel>& AdditionalFoliageClearance, FName EditLayerName = NAME_None);

    UFUNCTION(BlueprintCallable, Category="IC|Authoring", meta=(DevelopmentOnly))
    static int32 AddCityTrees(ALandscape* Landscape, FName TreeMeshName, const TArray<FTransform>& Placements);

    UFUNCTION(BlueprintCallable, Category="IC|Authoring", meta=(DevelopmentOnly))
    static bool BuildCityNavigation(UWorld* World, ULevel* DistrictLevel, FVector Center, FVector Extent,
        FName VolumeName = NAME_None, FName FolderName = NAME_None, bool bRebuild = true);

    UFUNCTION(BlueprintCallable, Category="IC|Authoring", meta=(DevelopmentOnly))
    static void FinishCityAssetCompilation();

    UFUNCTION(BlueprintCallable, Category="IC|Authoring", meta=(DevelopmentOnly))
    static bool RefreshCityLandscape(ALandscape* Landscape);

    UFUNCTION(BlueprintCallable, Category="IC|Authoring", meta=(DevelopmentOnly))
    static bool FitMeadowMeshCollision(UStaticMesh* Mesh, bool bTree);

    UFUNCTION(BlueprintCallable, Category="IC|Authoring", meta=(DevelopmentOnly))
    static FString RefineMeadowCollision(ULevel* Level, const TMap<UStaticMesh*, UStaticMesh*>& Replacements);

    /** Remove only surveyed foliage instances, after checking their identity and location. Editor only. */
    UFUNCTION(BlueprintCallable, Category="IC|Authoring", meta=(DevelopmentOnly))
    static int32 RemovePlacementFoliage(UInstancedStaticMeshComponent* Component,
        const TArray<int32>& Indices, const TArray<FVector>& ExpectedWorldLocations);
};
