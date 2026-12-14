// 공격과 스킬에서 사용하는 시각 효과를 찾아 재생합니다.
// 연출 데이터가 지정한 위치·방향과 캐릭터 실제 위치를 연결합니다.

#pragma once
#include "CoreMinimal.h"
#include "Data/Rows/Combat/ICCombatTypes.h"
class UNiagaraComponent;
class UNiagaraSystem;
class USceneComponent;
namespace ICCombatVFX
{
    ISEKAICLASS_API const FICCombatVFXRow* Resolve(const FICCombatPresentation& Presentation);
    ISEKAICLASS_API bool UsesAuthoredSpline(const UNiagaraSystem* System);
    ISEKAICLASS_API UNiagaraComponent* Attach(AActor* Owner,USceneComponent* Parent,const FICNiagaraEffect& Style,
        float DefaultDuration=0,float Radius=220,float Angle=90,float Floor=-83,float Slope=.22f);
    ISEKAICLASS_API void Spawn(UWorld* World,const FTransform& Transform,const FICNiagaraEffect& Style,float DefaultDuration=.5f,USceneComponent* Follow=nullptr);
}
