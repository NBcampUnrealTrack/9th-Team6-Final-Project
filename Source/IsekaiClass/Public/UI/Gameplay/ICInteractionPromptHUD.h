// 플레이 화면에 현재 가능한 상호작용 안내를 표시합니다.
// 가까운 대상과 사용 입력을 바탕으로 채집·대화 같은 동작의 표시를 갱신합니다.

#pragma once

class UWidgetTree;

namespace ICInteractionPromptHUD
{
    void BuildRow(UWidgetTree& Tree);
    bool AddToHUD(UWidgetTree& Tree);
}
