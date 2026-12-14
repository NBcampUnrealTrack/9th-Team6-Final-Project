// 맵에서 여러 시스템이 공통으로 찾을 수 있는 기준 위치입니다.
// ID를 붙여 퀘스트나 이동 코드가 수치 좌표를 직접 반복 입력하지 않게 합니다.

#include "World/Anchors/ICWorldAnchor.h"
#include "World/Spawn/ICSpawnSubsystem.h"
#include "Components/SceneComponent.h"
#include "Debug/ICLog.h"
AICWorldAnchor::AICWorldAnchor() { IC_TRACE_FUNCTION();RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("AnchorRoot")); }
void AICWorldAnchor::BeginPlay() { IC_TRACE_FUNCTION();Super::BeginPlay();if(auto* S=GetWorld()->GetSubsystem<UICSpawnSubsystem>())S->RegisterAnchor(this); }
void AICWorldAnchor::EndPlay(const EEndPlayReason::Type Reason) { IC_TRACE_FUNCTION();if(auto* S=GetWorld()->GetSubsystem<UICSpawnSubsystem>())S->UnregisterAnchor(this);Super::EndPlay(Reason); }
