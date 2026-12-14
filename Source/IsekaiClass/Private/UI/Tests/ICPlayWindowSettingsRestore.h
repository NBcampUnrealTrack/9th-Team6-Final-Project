// 에디터에서 플레이를 시험한 뒤 창 관련 설정을 복원하는 보조 코드입니다.
// 임시로 적용한 창 상태가 다른 작업에 이어지지 않도록 정리합니다.

#pragma once
#include "Misc/AutomationTest.h"
#include "Settings/LevelEditorPlaySettings.h"

// EndPlayMap persists custom PIE window sizes. Restore the user's launch size afterwards.
class FICPlayWindowSettingsRestore : public IAutomationLatentCommand
{
public:
    FICPlayWindowSettingsRestore()
    {
        const auto* Settings=GetDefault<ULevelEditorPlaySettings>();
        Width=Settings->NewWindowWidth;Height=Settings->NewWindowHeight;LastSize=Settings->LastSize;
        Position=Settings->NewWindowPosition;
    }
    bool Update() override
    {
        auto* Settings=GetMutableDefault<ULevelEditorPlaySettings>();
        Settings->NewWindowWidth=Width;Settings->NewWindowHeight=Height;
        Settings->LastSize=LastSize;Settings->NewWindowPosition=Position;Settings->SaveConfig();return true;
    }
private:
    int32 Width,Height;
    FIntPoint LastSize,Position;
};
