// 해상도와 렌더링 등 화면 관련 옵션의 값을 다룹니다.
// 게임 옵션에서 적용하는 값과 엔진 화면 설정의 관계를 정리합니다.

#pragma once
#include "CoreMinimal.h"

struct FICDisplayMode
{
    int32 Width=0,Height=0,Hz=0;
    bool operator==(const FICDisplayMode& Other) const {return Width==Other.Width&&Height==Other.Height&&Hz==Other.Hz;}
};
struct FICMonitor
{
    FString Device,Label;
    FIntPoint Position;
    FICDisplayMode Current;
    bool bPrimary=false;
};
namespace ICDisplaySettings
{
    TArray<FICMonitor> Monitors();
    TArray<FICDisplayMode> Modes(const FString& Device);
    bool Apply(const FString& Device,const FICDisplayMode& Mode,FString& Error);
    void MoveGameWindow(const FICMonitor& Monitor);
}
