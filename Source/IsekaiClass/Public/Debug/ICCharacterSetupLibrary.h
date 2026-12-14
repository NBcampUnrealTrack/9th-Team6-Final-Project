// 캐릭터 메시와 애니메이션에 필요한 에디터 설정을 준비합니다.
// 손 소켓처럼 런타임에 참조할 기준점을 만들거나 테스트 장면에서 동작을 확인합니다.

#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "InputCoreTypes.h"
#include "ICCharacterSetupLibrary.generated.h"
class UAnimSequence;
class UAnimMontage;
class UBlendSpace1D;
class UBlendSpace;
class USkeletalMesh;
class UWorld;
class UICCharacterAnimationProfile;
class AICEnemyBase;
class AICPlayerHouse;
class UStaticMesh;

UCLASS()
class ISEKAICLASS_API UICCharacterSetupLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool SetUIReviewAnalog(UWorld* World,FKey Key,float Value);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool PrepareCharacterMesh(USkeletalMesh* Mesh);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool PrepareCharacterSwordGrip(USkeletalMesh* Mesh);
    UFUNCTION(BlueprintPure, Category="IC|Editor") static TArray<FName> GetCharacterBones(USkeletalMesh* Mesh);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static UBlendSpace1D* CreateLocomotion(const FString& Path, UAnimSequence* Idle, UAnimSequence* Walk, UAnimSequence* Run);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static UBlendSpace* CreateCombatLocomotion(const FString& Path,UAnimSequence* Idle,const TArray<UAnimSequence*>& Directions);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static UAnimMontage* CreateActionMontage(const FString& Path, UAnimSequence* Sequence, bool bCombatNotify);
    /** Reuse a draw motion without its combat weapon visibility/state notifies. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static UAnimMontage* CreateLifeDrawMontage(const FString& Path, UAnimMontage* Source);
    /** Life action montage: one DefaultSlot segment and one composite section per clip, in order.
     *  Sections link Start->Loop->...; LoopSection links to itself so the Start clip never replays while looping. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static UAnimMontage* CreateSectionedMontage(const FString& Path, const TArray<UAnimSequence*>& Sequences, const TArray<FName>& SectionNames, FName LoopSection, float BlendIn=0.2f, float BlendOut=0.25f, float PlayRate=1.f, float FirstSectionPlayRate=0.f);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static UAnimMontage* CreateNormalAttackMontage(const FString& Path,UAnimSequence* Sequence,float HitTime,bool bProjectile);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static UAnimMontage* CreateWeaponTransitionMontage(const FString& Path, UAnimSequence* Sequence, bool bDraw, float VisibilityFraction=0.55f);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool PrepareTestNavigation(UWorld* World);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static FString CaptureUIAspectSamples();
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static FString InspectCharacterPresentation(bool bApplyCalibration=false);
    /** Exercise secondary motion, pose resets and local bone lengths without saving assets. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool ReviewSecondaryMotion(const FString& Label, bool bCapture=false);
    /** Check that rear hair falls under gravity even at sustained 8 fps. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool ReviewHairDrape(const FString& Label);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static FString ConfigureKawaiiSecondaryMotion(bool bApply=false);
    /** Configure one newly imported VRM without relying on R01 asset names. Existing Kawaii tuning is preserved. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static FString ConfigureImportedNPCPhysics(USkeletalMesh* Mesh, UObject* Metadata, bool bApply=false);
    /** Resolve humanoid hand bones from VRM metadata and create weapon grip sockets. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool PrepareImportedNPCMesh(USkeletalMesh* Mesh, UObject* Metadata);
    /** Flat-ground calibration only; does not change sleep poses or beds. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool CalibrateImportedNPC(USkeletalMesh* Mesh, UICCharacterAnimationProfile* Profile);
    /** Fit this resident's sleep pose to a measured mattress and pillow, in bed-anchor space. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool CalibrateImportedNPCSleep(USkeletalMesh* Mesh, UICCharacterAnimationProfile* Profile, FVector HeadTarget, float MattressHeightCm, float AnchorHeightCm=88.f);
    /** Rebuild only navigation tiles affected by an existing-house doorway or furnishing edit. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool RebuildLocalNavigation(UWorld* World, FVector Center, FVector Extent);
    /** Start a PIE-only visual review with an isolated save namespace. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool PrepareLiveCharacterReview(UWorld* World);
    UFUNCTION(BlueprintCallable, Category="IC|Editor",meta=(DevelopmentOnly)) static AICPlayerHouse* PrepareHousingWalkthrough(UWorld* World,FName Theme);
    UFUNCTION(BlueprintPure, Category="IC|Editor",meta=(DevelopmentOnly)) static AActor* GetHousingReviewPiece(AICPlayerHouse* House,FName Kind);
    UFUNCTION(BlueprintPure, Category="IC|Editor",meta=(DevelopmentOnly)) static FVector MeasureHousingStair(UStaticMesh* Mesh);
    UFUNCTION(BlueprintCallable, Category="IC|Editor",meta=(DevelopmentOnly)) static bool PreserveHousingSourceMesh(UStaticMesh* Mesh);
    /** Spawn a normal monster at an isolated PIE review origin without saving map assets. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor",meta=(DevelopmentOnly)) static AICEnemyBase* SpawnLiveReviewEnemy(UWorld* World,FVector Origin);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool BeginMonsterTestReview();
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool CaptureMonsterTestHUD(UWorld* World,const FString& File);
    /** Set the outer PIE window size so visual comparisons use identical pixels. */
    UFUNCTION(BlueprintCallable, Category="IC|Editor",meta=(DevelopmentOnly)) static bool SetUIReviewWindowSize(UWorld* World,int32 Width,int32 Height);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static bool PressUIReviewKey(UWorld* World,FKey Key);
    UFUNCTION(BlueprintCallable,Category="IC|Editor") static bool SetUIReviewKey(UWorld* World,FKey Key,bool Pressed);
    UFUNCTION(BlueprintCallable, Category="IC|Editor") static void CaptureLiveCharacterReview(UWorld* World, const FString& Name);
};
