// 프로젝트 화면에서 사용할 WBP 자산과 기본 템플릿의 연결을 돕습니다.
// 게임 코드는 기능과 상태를 처리하고 에디터에서 만든 위젯이 필요한 배치를 제공합니다.

#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"

/** Runtime instances always use saved WBP designs; C++ supplies only data and behavior. */
namespace ICWidgetTemplates
{
    template<class T=UUserWidget> T* Create(UUserWidget* Owner,const TCHAR* Asset,FName Name=NAME_None)
    {
        const auto Path=FString::Printf(TEXT("/Game/IsekaiClass/UI/Widget/%s.%s_C"),Asset,Asset);
        auto* Type=LoadClass<T>(nullptr,*Path);
        if(!ensureMsgf(Type,TEXT("Required WBP is missing: %s"),*Path))return nullptr;
        return CreateWidget<T>(Owner,Type,Name);
    }
    inline UUserWidget* Text(UUserWidget* Owner,const FText& Value,const TCHAR* Asset=TEXT("WBP_IC_TextLine"))
    {
        auto* Row=Create(Owner,Asset);
        if(Row)if(auto* Label=Cast<UTextBlock>(Row->GetWidgetFromName(TEXT("TXT_Label"))))Label->SetText(Value);
        return Row;
    }
}
