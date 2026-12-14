// 몬스터 전투를 검토할 시험 맵의 배치와 조건을 구성합니다.
// 테스트 대상을 실제 월드 진행과 분리해 비교할 수 있는 위치를 사용합니다.

#include "Debug/ICMonsterTestLayout.h"
#include "Debug/ICMonsterLayoutIDs.h"
#include "Engine/DataTable.h"
#include "Components/SceneComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "Components/CapsuleComponent.h"
#include "World/Anchors/ICWorldAnchor.h"
#include "World/Spawn/ICSpawnSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameInstance.h"

AICMonsterTestLayout::AICMonsterTestLayout()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("MonsterRowOrigin"));
    PrimaryActorTick.bCanEverTick=false;
}
FTransform AICMonsterTestLayout::OriginTransform(int32 Index) const
{
    // The layout faces the player; the row extends to the player's right (+Y).
    FVector Local(0,-Index*SpacingCm-(Index>=10?600:0),96);
    auto* D=GetGameInstance()?GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>():nullptr;
    FICDefinitionResult R;
    const auto* Spawner=D?D->Find<FICSpawnerRow>(SpawnerID,R):nullptr;
    if(Spawner&&Spawner->Slots.IsValidIndex(Index))
        if(const auto* Monster=D->Find<FICMonsterRow>(Spawner->Slots[Index].MonsterID,R))
            if(auto* Type=Monster->PawnClass.LoadSynchronous())
                if(const auto* Enemy=Cast<AICEnemyBase>(Type->GetDefaultObject()))Local.Z=Enemy->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2;
    return FTransform(GetActorQuat(),GetActorTransform().TransformPositionNoScale(Local));
}
void AICMonsterTestLayout::BeginPlay()
{
    Super::BeginPlay();
    auto* D=GetGameInstance()?GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>():nullptr;
    auto* Spawns=GetWorld()->GetSubsystem<UICSpawnSubsystem>();
    FICDefinitionResult R;
    // 구 테스트 맵에서만 기존 11개 앵커를 사용합니다. 월드에 배포되는 원본 표는 건드리지 않습니다.
    if (D && SpawnerID==TEXT("SPN_R01_001") && UGameplayStatics::GetCurrentLevelName(this,true)==TEXT("L_TestMap"))
    {
        auto* Source = GetDefault<UICDefinitionSettings>()->Catalog.LoadSynchronous();
        if (!Source) return;
        auto* Local = DuplicateObject<UICDefinitionCatalog>(Source, GetTransientPackage());
        for (auto& Binding : Local->Tables)
        {
            if (Binding.Type != EICDefinitionType::Spawner) continue;
            auto* Table = Binding.Table.LoadSynchronous();
            const auto* Old = Table ? Table->FindRow<FICSpawnerRow>(SpawnerID, TEXT("Monster layout"), false) : nullptr;
            if (!Old || !Old->bDeprecated) continue;
            FICSpawnerRow Layout = *Old;
            Layout.ID = TEXT("SPN_TEST_DRAGON_LAYOUT");
            Layout.bDeprecated = false;
            for (auto& Slot : Layout.Slots) Slot.MonsterID = ICMonsterLayout::ActiveID(Slot.MonsterID);
            auto* Copy = DuplicateObject<UDataTable>(Table, Local);
            Copy->AddRow(Layout.ID, Layout);
            Binding.Table = Copy;
            SpawnerID = Layout.ID;
            D->ConfigureCatalog(Local);
            break;
        }
    }
    const auto* Spawner=D?D->Find<FICSpawnerRow>(SpawnerID,R):nullptr;
    if(!Spawner||!Spawns)return;
    for(int32 Index=0;Index<Spawner->Slots.Num();++Index)
    {
        const auto& Definition=Spawner->Slots[Index];FTransform Existing;
        if(Spawns->ResolveLoadedAnchor(Definition.OriginAnchorID,Existing))continue;
        const auto Transform=OriginTransform(Index);
        auto* Anchor=GetWorld()->SpawnActorDeferred<AICWorldAnchor>(AICWorldAnchor::StaticClass(),Transform,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if(!Anchor)continue;
        Anchor->AnchorID=Definition.OriginAnchorID;
        UGameplayStatics::FinishSpawningActor(Anchor,Transform);
        Anchor->AttachToActor(this,FAttachmentTransformRules::KeepWorldTransform);
        GeneratedAnchors.Add(Anchor);
    }
}
void AICMonsterTestLayout::EndPlay(const EEndPlayReason::Type Reason)
{
    for(AICWorldAnchor* Anchor:GeneratedAnchors)if(IsValid(Anchor))Anchor->Destroy();
    if (SpawnerID==TEXT("SPN_TEST_DRAGON_LAYOUT") && GetGameInstance())
        if (auto* D = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>())
            D->ConfigureCatalog(GetDefault<UICDefinitionSettings>()->Catalog.Get());
    GeneratedAnchors.Reset();Super::EndPlay(Reason);
}
