// 수채화 테마의 저장·불러오기 화면 배치를 구성합니다.
// 슬롯 카드나 미리보기가 해당 화면에 들어갈 위치와 스타일을 준비합니다.

#pragma once

#include "CoreMinimal.h"

class UWidgetTree;

namespace ICWatercolorSaveLayout
{
void BuildScreen(UWidgetTree* Tree);
void BuildCard(UWidgetTree* Tree);
}
