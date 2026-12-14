// 집 안의 수족관과 물고기 표시를 관리합니다.
// 저장된 배치 정보를 읽어 수족관을 플레이 화면에 보여 주는 역할입니다.

#include "Life/World/ICAquarium.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "World/State/ICWorldStateSubsystem.h"

AICAquarium::AICAquarium()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    InteractionText = NSLOCTEXT("ICAquarium","CycleFish","어항 · 물고기 바꾸기");
    Glass = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glass"));
    Glass->SetupAttachment(Shape);
    Glass->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Fish = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Fish"));
    Fish->SetupAttachment(Shape);
    Fish->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Fish->SetVisibility(false);
}

FString AICAquarium::Prefix() const
{
    return TEXT("Aquarium.") + (PieceID.IsValid() ? PieceID.ToString(EGuidFormats::Digits) : GetName()) + TEXT(".");
}

void AICAquarium::BeginPlay()
{
    Super::BeginPlay();
    if (auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>())
        State->OnWorldRestored.AddUniqueDynamic(this,&ThisClass::RefreshFish);
    RefreshFish();
}

bool AICAquarium::TryInteract_Implementation(AICPlayerController* Controller)
{
    auto* State = Controller ? Controller->GetWorldState() : nullptr;
    auto* Inventory = Controller ? Controller->GetInventory() : nullptr;
    if (!State || !Inventory || !Controller->bCreated || Controller->IsDead() || !Controller->Menu.IsEmpty()
        || Controller->bInCombat || Controller->bInDialogue || Controller->bInEvent || !State->FlushParticipants()) return false;
    auto* Definitions = Inventory->GetDefinitions();
    TArray<FName> IDs;
    if (!Definitions || !Definitions->GetDefinitionIDs(EICDefinitionType::Fish,IDs).bSuccess) return false;
    auto Next = State->ExportState();
    IDs.RemoveAll([&](FName ID) {
        FICDefinitionResult Result;
        const auto* Row = Definitions->Find<FICFishRow>(ID,Result);
        return !Row || Row->SkeletalMesh.IsNull() || Inventory->CountItem(Row->ItemID) == 0;
    });
    if (IDs.IsEmpty())
    {
        Controller->ShowLocalized(NSLOCTEXT("ICAquarium","NeedFish","가방에 낚아 온 물고기가 필요합니다."));
        return false;
    }
    IDs.Sort(FNameLexicalLess());
    const int32 Index = (IDs.IndexOfByKey(SelectedFish)+1)%IDs.Num();
    const FString KeyPrefix = Prefix();
    for (auto It=Next.Flags.CreateIterator();It;++It)
        if (It.Key().ToString().StartsWith(KeyPrefix)) It.RemoveCurrent();
    Next.Flags.Add(FName(*(KeyPrefix + IDs[Index].ToString())),true);
    if (!State->CommitGameplayTransaction(Next,FGuid::NewGuid())) return false;
    RefreshFish();
    return true;
}

void AICAquarium::RefreshFish()
{
    auto* State = GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    auto* Definitions = GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();
    SelectedFish = NAME_None;
    if (State)
    {
        const FString KeyPrefix = Prefix();
        for (const auto& Flag:State->ExportState().Flags)
        {
            const FString Key = Flag.Key.ToString();
            if (Flag.Value && Key.StartsWith(KeyPrefix))
            {
                SelectedFish = FName(*Key.RightChop(KeyPrefix.Len()));
                break;
            }
        }
    }
    FICDefinitionResult Result;
    const auto* Row = Definitions && !SelectedFish.IsNone() ? Definitions->Find<FICFishRow>(SelectedFish,Result) : nullptr;
    auto* Mesh = Row ? Row->SkeletalMesh.LoadSynchronous() : nullptr;
    Fish->SetSkeletalMesh(Mesh);
    Fish->SetVisibility(Mesh!=nullptr);
    SetActorTickEnabled(Mesh!=nullptr);
    if (!Mesh) return;
    const FVector Extents = Mesh->GetBounds().BoxExtent;
    const double Scale = 16.0/FMath::Max(1.0,Extents.GetMax());
    Fish->SetRelativeScale3D(FVector(Scale));
    if (auto* Animation = Row->AnimationClass.LoadSynchronous()) Fish->SetAnimInstanceClass(Animation);
    SwimTime = 0;
}

void AICAquarium::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const auto* Container = Glass->GetStaticMesh().Get();
    if (!Container) return;
    const FBox Box = Container->GetBoundingBox();
    const FVector Size = Box.GetExtent();
    SwimTime = FMath::Fmod(SwimTime + DeltaSeconds*.68f,2*UE_HALF_PI*2);
    const FVector Offset(Size.X*.58*FMath::Cos(SwimTime),Size.Y*.58*FMath::Sin(SwimTime),
        Size.Z*.23*FMath::Sin(SwimTime*2));
    const FVector Direction(-Size.X*.58*FMath::Sin(SwimTime), Size.Y*.58*FMath::Cos(SwimTime),0);
    Fish->SetRelativeLocationAndRotation(Box.GetCenter()+Offset,Direction.Rotation());
}
