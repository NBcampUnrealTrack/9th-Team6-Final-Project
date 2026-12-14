#include "World/ICNavigationSurface.h"
#include "AI/NavigationSystemHelpers.h"

UICNavigationSurface::UICNavigationSurface()
{
    LocalBox.Init();
    SetMobility(EComponentMobility::Static);
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetGenerateOverlapEvents(false);
    SetCanEverAffectNavigation(true);
    // 렌더링과 물리 충돌이 없는 컴포넌트도 길찾기 시스템에는 등록합니다.
    SetCustomNavigableGeometry(EHasCustomNavigableGeometry::EvenIfNotCollidable);
}

FBoxSphereBounds UICNavigationSurface::CalcBounds(const FTransform& Transform) const
{
    return FBoxSphereBounds(LocalBox).TransformBy(Transform);
}

bool UICNavigationSurface::DoCustomNavigableGeometryExport(FNavigableGeometryExport& Export) const
{
    if (!Faces.IsEmpty())
        Export.ExportCustomMesh(Points.GetData(), Points.Num(), Faces.GetData(), Faces.Num(), GetComponentTransform());
    return false; // 기본 충돌을 한 번 더 내보내지 않습니다.
}
