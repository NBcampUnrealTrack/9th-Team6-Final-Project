// 창 크기를 기준으로 게임 내용이 그려질 사각형 영역을 계산합니다.
// 화면 비율을 적용하고 나머지 영역은 여백이 되도록 실제 그릴 위치를 구합니다.

#include "UI/Framework/ICDisplayPolicy.h"

FIntRect ICDisplayPolicy::ContentRect(FIntPoint Size)
{
    const int32 Width=FMath::Max(0,Size.X),Height=FMath::Max(0,Size.Y);
    FIntPoint Content(Width,Height);
    if(Width>Height*AspectRatio)Content.X=FMath::RoundToInt(Height*AspectRatio);
    else Content.Y=FMath::RoundToInt(Width/AspectRatio);
    const FIntPoint Origin((Width-Content.X)/2,(Height-Content.Y)/2);
    return FIntRect(Origin,Origin+Content);
}

