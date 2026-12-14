// 공격과 스킬에서 사용하는 시각 효과를 찾아 재생합니다.
// 연출 데이터가 지정한 위치·방향과 캐릭터 실제 위치를 연결합니다.

#include "Combat/VFX/ICCombatVFX.h"
#include "NiagaraComponent.h"
#include "Combat/VFX/ICCombatAssetCache.h"
#include "NiagaraSystem.h"
#include "Components/SplineComponent.h"
#include "Engine/World.h"
#include "Misc/App.h"

const FICCombatVFXRow* ICCombatVFX::Resolve(const FICCombatPresentation& Presentation)
{
    return Presentation.Visuals.IsNull()?nullptr:Presentation.Visuals.GetRow<FICCombatVFXRow>(TEXT("Combat VFX"));
}
bool ICCombatVFX::UsesAuthoredSpline(const UNiagaraSystem* System)
{
    return System && System->GetName().EndsWith(TEXT("_Path"))
        && System->GetPathName().Contains(TEXT("/New_Skill/Library/"));
}

UNiagaraComponent* ICCombatVFX::Attach(AActor* Owner,USceneComponent* Parent,const FICNiagaraEffect& Style,
    float DefaultDuration,float Radius,float Angle,float Floor,float Slope)
{
    if(!IsValid(Owner)||Owner->IsActorBeingDestroyed()||!IsValid(Parent)||!Style.bEnabled||Owner->GetNetMode()==NM_DedicatedServer)return nullptr;
    if(!Owner->GetWorld()||Owner->GetWorld()->bIsTearingDown||Owner->GetWorld()->IsCleanedUp())return nullptr;
    auto* System=Style.System.LoadSynchronous();if(!System)return nullptr;
    // Imported systems can queue activation until their GPU scripts are ready.
    // Rejecting the first activation dropped their hit effects entirely.
    // The original procedural effects retain their existing mesh fallback.
    if(FApp::CanEverRender()&&!System->IsReadyToRun()&&!Style.bUseComponentScale)return nullptr;
    auto* Component=NewObject<UNiagaraComponent>(Owner);
    Owner->AddInstanceComponent(Component);Component->SetAutoActivate(false);Component->SetAutoDestroy(false);
    Component->SetupAttachment(Parent);Component->SetAsset(System);
    Component->SetRelativeLocationAndRotation(Style.Offset,Style.Rotation);
    if(UsesAuthoredSpline(System))
    {
        auto* Spline=NewObject<USplineComponent>(Owner);
        Owner->AddInstanceComponent(Spline);
        Spline->SetupAttachment(Parent);
        Spline->SetRelativeLocationAndRotation(Style.Offset,Style.Rotation);
        const float Span=FMath::Max(100.f,Radius*1.6f);
        const float Rise=FMath::Clamp(Style.Scale.Z*84.f,24.f,120.f);
        const TArray<FVector> Curve={{0.,-Span*.32,4.},{Span*.26,-Span*.30,Rise*.56},
            {Span*.48,0.,Rise},{Span*.64,Span*.24,Rise*.45},{Span*.80,Span*.36,7.}};
        Spline->SetSplinePoints(Curve,ESplineCoordinateSpace::Local);
        Spline->RegisterComponent();
        Component->SetVariableFloat(TEXT("User.Progress"),1.f);
    }
    const float Duration=Style.Duration>0?Style.Duration:DefaultDuration;
    const float SimulationDuration=Style.ReferenceDuration>0&&Duration>0?Style.ReferenceDuration:Duration;
    if(Style.ReferenceDuration>0&&Duration>0)Component->SetCustomTimeDilation(Style.ReferenceDuration/Duration);
    Component->SetVariableLinearColor(TEXT("User.IC_Color"),Style.Color*FMath::Max(0.f,Style.Intensity));
    Component->SetVariableVec3(TEXT("User.IC_Scale"),Style.Scale.GetAbs());
    if(Style.bUseComponentScale||Style.ReferenceDuration>0)Component->SetRelativeScale3D(Style.Scale.GetAbs());
    Component->SetVariableFloat(TEXT("User.IC_Duration"),SimulationDuration>0?SimulationDuration:100000.f);
    Component->SetVariableFloat(TEXT("User.IC_Radius"),Radius);Component->SetVariableFloat(TEXT("User.IC_Angle"),Angle);
    Component->SetVariableFloat(TEXT("User.IC_Floor"),Floor);Component->SetVariableFloat(TEXT("User.IC_Slope"),Slope);
    Component->SetVariableFloat(TEXT("User.IC_Width"),FMath::Max(.01f,Style.WidthCm));
    Component->RegisterComponent();Component->Activate(true);return Component;
}
void ICCombatVFX::Spawn(UWorld* World,const FTransform& Transform,const FICNiagaraEffect& Style,float DefaultDuration,USceneComponent* Follow)
{
    if(!IsValid(World)||World->bIsTearingDown||World->IsCleanedUp()||!Style.bEnabled||Style.System.IsNull()||World->GetNetMode()==NM_DedicatedServer)return;
    // 적중 판정은 이미 끝났습니다. 첫 표시만 로딩 완료 뒤로 미루고 게임 스레드는 즉시 돌려줍니다.
    if (!Style.System.IsValid() && World->IsGameWorld())
    {
        const TWeakObjectPtr<USceneComponent> Target(Follow);
        const FTransform Relative = Follow ? Transform.GetRelativeTransform(Follow->GetComponentTransform()) : Transform;
        UICCombatAssetCache::Request(World, {Style.System.ToSoftObjectPath()},
            [World, Style, Relative, DefaultDuration, Target, bFollowing=Follow!=nullptr]()
            {
                auto* Live = Target.Get();
                if (!Style.System.IsValid() || (bFollowing && (!Live || Live->GetWorld()!=World))) return;
                Spawn(World, Live ? Relative * Live->GetComponentTransform() : Relative, Style, DefaultDuration, Live);
            });
        return;
    }
    // 순수 Niagara 연출은 위치를 보관할 루트만 필요합니다. 궤적용 메시가 달린 액터를 만들지 않습니다.
    const bool bSpline = UsesAuthoredSpline(Style.System.Get());
    {
        auto* Actor=World->SpawnActor<AActor>();
        if(!Actor)return;
        auto* Root=NewObject<USceneComponent>(Actor);
        Actor->SetRootComponent(Root);
        Actor->AddInstanceComponent(Root);
        Root->RegisterComponent();
        Actor->SetActorTransform(Transform);
        if(Follow) Actor->AttachToComponent(Follow,FAttachmentTransformRules::KeepWorldTransform);
        Actor->SetLifeSpan(FMath::Max(bSpline ? .05f : .01f,Style.Duration>0?Style.Duration:DefaultDuration)+.05f);
        if(!Attach(Actor,Root,Style,DefaultDuration))Actor->Destroy();
    }
}
