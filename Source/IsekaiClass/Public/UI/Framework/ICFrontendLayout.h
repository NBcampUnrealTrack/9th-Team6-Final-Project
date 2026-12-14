// 타이틀과 시작 화면에서 쓸 위젯의 배치와 공통 스타일을 구성합니다.
// 화면 요소의 크기·정렬·위치를 조정하는 코드가 모여 있습니다.

#pragma once
#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
class UWidgetTree;
namespace ICFrontendLayout
{
ISEKAICLASS_API void Build(UWidgetTree* Tree, FName Kind);
ISEKAICLASS_API FText Text(const TCHAR* Key);
ISEKAICLASS_API FSlateFontInfo Font(int32 Size, bool Bold = false);
ISEKAICLASS_API FSlateFontInfo StoryFont(int32 Size, bool Bold = false);
}
