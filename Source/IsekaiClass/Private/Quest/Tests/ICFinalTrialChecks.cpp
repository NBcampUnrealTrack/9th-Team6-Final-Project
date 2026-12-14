// 최종 시련의 승리 또는 실패 경로를 자동으로 검사합니다.
// 실제 플레이 흐름에 필요한 상태를 준비하고 최종 결과와 후속 처리를 확인합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "Tests/AutomationEditorCommon.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Core/Controller/ICPlayerController.h"
#include "Core/Flow/ICGameFlowSubsystem.h"
#include "Quest/ICFinalTrial.h"
#include "UI/Dialogue/ICStoryTextWidget.h"
#include "Components/TextBlock.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Save/ICSaveSubsystem.h"
#include "Time/ICTimeSubsystem.h"

namespace
{
class FFinalTrialPlay : public IAutomationLatentCommand
{
public:
    FFinalTrialPlay(FAutomationTestBase& InTest,bool InWin):Test(InTest),bWin(InWin){}
    bool Update() override
    {
        if(FPlatformTime::Seconds()-Start>120){Test.AddError(TEXT("Final trial runtime timed out"));return true;}
        auto* W=GEditor->PlayWorld.Get();auto* PC=W?Cast<AICPlayerController>(W->GetFirstPlayerController()):nullptr;
        if(!PC||!PC->GetWorldState()||(Stage!=3&&!PC->GetInventory()))return false;
        auto* GI=PC->GetGameInstance();auto* State=PC->GetWorldState();auto* Saves=PC->GetSaves();auto* Trial=GI->GetSubsystem<UICFinalTrialSubsystem>();
        if(Stage==3)
        {
            if(!PC->IsMainMenuLevel())return false;
            Test.TestFalse(TEXT("Title is outside the final battle"),Trial->IsArena());
            for(int32 I=0;I<Paths.Num();++I)
            {
                const bool Exists=IFileManager::Get().FileExists(*Paths[I]);
                Test.TestEqual(TEXT("No save slot was created or removed"),Exists,Existed[I]);
                TArray<uint8> After;if(Exists)FFileHelper::LoadFileToArray(After,*Paths[I]);
                Test.TestTrue(TEXT("Ending and title travel preserve existing saves byte-for-byte"),Before[I]==After);
            }
            return true;
        }
        if(Stage==0)
        {
            if(PC->Menu!=TEXT("Create"))return false;
            for(int32 I=0;I<5;++I){Paths.Add(Saves->GetSlotPath(I));Existed.Add(IFileManager::Get().FileExists(*Paths.Last()));TArray<uint8> Bytes;if(Existed.Last())FFileHelper::LoadFileToArray(Bytes,*Paths.Last());Before.Add(Bytes);}
            auto* Bag=NewObject<UICInventoryComponent>(GI);Bag->BeginStaging(GI->GetSubsystem<UICDefinitionSubsystem>(),0);
            FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("Trial check");Initial.Gold=321;Initial.FirstSkill=TEXT("SKL_NPC_R01_008");Initial.Inventory=Bag->GetSnapshot();
            Initial.bEndingCleared=true;Initial.EndingKind=TEXT("Ending.Normal");Initial.Flags.Add(TEXT("Story.FirstEndingRead"),true);
            auto& Cleanup=Initial.Quests.FindOrAdd(TEXT("QST_POSTGAME_RUINS"));Cleanup.bAccepted=true;Cleanup.bStarted=true;
            FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;Initial.Characters.Add(Player.CharacterId,Player);
            Test.TestTrue(TEXT("Prepare an existing player, without creating a save inside the arena"),State->RestoreState(Initial));
            GI->GetSubsystem<UICGameFlowSubsystem>()->CompleteNewGame();PC->SetMenu(TEXT(""));
            Test.TestTrue(TEXT("Actual final map activates the no-save rule"),Trial->IsArena());
            Test.TestFalse(TEXT("Manual save blocked"),Saves->SaveSlot(1));
            Test.TestFalse(TEXT("Synchronous save blocked"),Saves->SaveSlotSynchronously(1));
            Saves->RequestAutoSave(TEXT("FinalTrialCheck"));Saves->PollAutoSave();
            Test.TestFalse(TEXT("Autosave blocked"),Saves->bSaving);
            Test.TestFalse(TEXT("Loading cannot escape the encounter"),Saves->LoadSlot(1));
            Test.TestFalse(TEXT("No return-to-village path during combat"),Trial->CanLeaveSession());
            Stage=1;return false;
        }
        if(Stage==1)
        {
            AICEnemyBase* Enemy=nullptr;int32 Count=0;
            for(TActorIterator<AICEnemyBase> It(W);It;++It){Enemy=*It;++Count;}
            if(!Enemy||!Enemy->HasInitializedEnemy())return false;
            Test.TestEqual(TEXT("Exactly one dragon in the actual trial map"),Count,1);
            Test.TestTrue(TEXT("The real dragon has a controller and combat attributes"),Enemy->GetController()&&Enemy->GetICAbilitySystem()->IsAlive());
            Gold=State->ExportState().Gold;Bosses=State->ExportState().DefeatedBosses.Num();
            if(bWin){Enemy->GetICAbilitySystem()->SetVitals(0,0,0);Enemy->HandleZeroHP();}
            else PC->PlayerDied();
            Stage=2;return false;
        }
        TArray<UUserWidget*> Widgets;UWidgetBlueprintLibrary::GetAllWidgetsOfClass(W,Widgets,UICStoryTextWidget::StaticClass(),false);
        if(Widgets.IsEmpty())return false;
        Test.TestEqual(TEXT("One ending/game-over fullscreen UI"),Widgets.Num(),1);
        auto* Body=Cast<UTextBlock>(Widgets[0]->GetWidgetFromName(TEXT("StoryBody")));
        Test.TestTrue(TEXT("Localized ending text is visible"),Body&&!Body->GetText().IsEmpty());
        Test.TestEqual(TEXT("No final-boss gold reward is recorded"),State->ExportState().Gold,Gold);
        Test.TestEqual(TEXT("No defeated-boss clear record"),State->ExportState().DefeatedBosses.Num(),Bosses);
        Test.TestEqual(TEXT("Only the pre-existing first ending remains recorded"),State->ExportState().EndingKind,FName(TEXT("Ending.Normal")));
        Test.TestFalse(TEXT("Final quest clear is deliberately not recorded"),State->GetQuestStates().FindRef(TEXT("QST_POSTGAME_RUINS")).bCompleted);
        Test.TestTrue(TEXT("Only a finished encounter may leave to title"),Trial->CanLeaveSession());
        auto* Screen=Cast<UICStoryTextWidget>(Widgets[0]);Stage=3;
        const int32 Pages=bWin?Trial->GetDefinition()->EndingTextKeys.Num():1;
        for(int32 I=0;I<Pages;++I)Screen->OnAdvance.Broadcast();
        return false;
    }
private:
    FAutomationTestBase& Test;bool bWin;int32 Stage=0,Gold=0,Bosses=0;double Start=FPlatformTime::Seconds();
    TArray<FString> Paths;TArray<TArray<uint8>> Before;TArray<bool> Existed;
};
}
IMPLEMENT_COMPLEX_AUTOMATION_TEST(FICFinalTrialCheck,"IC.Campaign.FinalTrial",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
void FICFinalTrialCheck::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{Names.Add(TEXT("VictoryNoSave"));Commands.Add(TEXT("Win"));Names.Add(TEXT("DeathNoSave"));Commands.Add(TEXT("Death"));}
bool FICFinalTrialCheck::RunTest(const FString& Parameter)
{
    if(GEditor->PlayWorld){AddError(TEXT("PIE already running"));return false;}
    if(!FEditorFileUtils::LoadMap(TEXT("/Game/IsekaiClass/World/Maps/L_FinalTrial_Placeholder"),false,true))return false;
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFinalTrialPlay>(*this,Parameter==TEXT("Win")));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());return true;
}
#endif
