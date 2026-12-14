// 맵에서 특정 배경음악을 지정할 수 있는 구역입니다.
// 플레이어가 구역에 들어가거나 나가는 사건으로 배경음악 시스템에 상태가 전달됩니다.

#include "Audio/ICBGMZone.h"
#include "Components/BoxComponent.h"
#include "Engine/DataTable.h"
AICBGMZone::AICBGMZone()
{
    Bounds=CreateDefaultSubobject<UBoxComponent>(TEXT("MusicBounds"));RootComponent=Bounds;
    Bounds->SetBoxExtent(FVector(2000,2000,2000));Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Bounds->SetHiddenInGame(true);Bounds->ShapeColor=FColor(64,190,255);
}
bool AICBGMZone::ContainsPosition(FVector Position) const
{
    const FVector P=Bounds->GetComponentTransform().InverseTransformPosition(Position),E=Bounds->GetUnscaledBoxExtent();
    return FMath::Abs(P.X)<=E.X&&FMath::Abs(P.Y)<=E.Y&&FMath::Abs(P.Z)<=E.Z;
}
TArray<FName> AICBGMZone::GetMusicRows() const
{
    const auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/Audio/DT_IC_BGM.DT_IC_BGM"));
    return Table?Table->GetRowNames():TArray<FName>{};
}
