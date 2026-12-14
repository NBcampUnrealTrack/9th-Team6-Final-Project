#pragma once
#include "CoreMinimal.h"
#include "Components/PrimitiveComponent.h"
#include "ICNavigationSurface.generated.h"

// 건물의 길찾기 전용 표면입니다. 플레이어 충돌과 화면에는 원래 메시를 사용합니다.
// 원본을 교체하면 ICWorldSurface 명령으로 이 표면도 다시 구워 주세요.
UCLASS()
class ISEKAICLASS_API UICNavigationSurface final : public UPrimitiveComponent
{
    GENERATED_BODY()
public:
    UICNavigationSurface();
    UPROPERTY() TArray<FVector> Points;
    UPROPERTY() TArray<int32> Faces;
    UPROPERTY() FBox LocalBox;
    virtual FBoxSphereBounds CalcBounds(const FTransform& Transform) const override;
    virtual bool DoCustomNavigableGeometryExport(FNavigableGeometryExport& Export) const override;
};
