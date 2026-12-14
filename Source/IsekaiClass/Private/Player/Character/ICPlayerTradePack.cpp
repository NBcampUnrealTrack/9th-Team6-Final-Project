// 플레이어가 운반하는 짐의 외형과 표시 상태를 관리합니다.
// 거래 관련 상태를 읽어 등에 붙는 짐 메시를 보이거나 정리합니다.

#include "Player/Character/ICPlayerCharacter.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Quest/ICQuestSubsystem.h"

void AICPlayerCharacter::RefreshTradePack()
{
    auto* Quests = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICQuestSubsystem>() : nullptr;
    const TSoftObjectPtr<UStaticMesh> Cargo = Quests ? Quests->GetActiveTradeCargo() : TSoftObjectPtr<UStaticMesh>();
    auto* Body = GetMesh();
    const auto* BodyAsset = Body->GetSkeletalMeshAsset();
    UStaticMesh* Pack = Cargo.IsNull() ? nullptr : Cargo.LoadSynchronous();
    if (!Pack || !BodyAsset)
    {
        TradePack->SetHiddenInGame(true);
        TradePack->SetStaticMesh(nullptr);
        return;
    }

    const FReferenceSkeleton& Skeleton = BodyAsset->GetRefSkeleton();
    const FName ChestNames[] = {
        TEXT("J_Bip_C_Chest"), TEXT("J_Bip_C_UpperChest"), TEXT("spine_03"),
        TEXT("spine_02"), TEXT("Chest"), TEXT("J_Bip_C_Spine")
    };
    int32 ChestIndex = INDEX_NONE;
    for (FName Bone : ChestNames)
    {
        ChestIndex = Skeleton.FindBoneIndex(Bone);
        if (ChestIndex != INDEX_NONE) break;
    }
    if (ChestIndex == INDEX_NONE)
    {
        TradePack->SetHiddenInGame(true);
        return;
    }

    // Convert the actor-aligned fit to the bone's reference space. Attachment then follows the
    // animation pose, even on VRoids with different chest bone axes or mesh component yaw.
    const TArray<FTransform>& Reference = Skeleton.GetRefBonePose();
    FTransform RefChest = Reference[ChestIndex];
    for (int32 Parent = Skeleton.GetParentIndex(ChestIndex); Parent != INDEX_NONE; Parent = Skeleton.GetParentIndex(Parent))
        RefChest *= Reference[Parent];
    RefChest *= Body->GetRelativeTransform();

    const FBoxSphereBounds Bounds = Pack->GetBounds();
    const FVector SourceSize = Bounds.BoxExtent * 2;
    if (SourceSize.GetMin() <= KINDA_SMALL_NUMBER)
    {
        TradePack->SetHiddenInGame(true);
        return;
    }
    const bool bDepthAlongY = SourceSize.Y < SourceSize.X;
    const FVector Size = bDepthAlongY ? FVector(32, 16, 42) : FVector(16, 32, 42);
    const FVector Scale = Size / SourceSize;
    const FQuat Orientation = FRotator(0, bDepthAlongY ? 90.f : 180.f, 0).Quaternion();
    const FVector Center = RefChest.GetLocation() + FVector(-21, 0, 13);
    const FTransform Fit(Orientation, Center - Orientation.RotateVector(Scale * Bounds.Origin), Scale);
    const FName ChestBone = Skeleton.GetBoneName(ChestIndex);
    TradePack->SetStaticMesh(Pack);
    TradePack->AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform, ChestBone);
    TradePack->SetRelativeTransform(Fit.GetRelativeTransform(RefChest));
    TradePack->SetHiddenInGame(false);
}
