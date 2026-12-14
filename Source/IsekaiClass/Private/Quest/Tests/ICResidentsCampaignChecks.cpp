// 주민이 연결된 캠페인 퀘스트와 스토리의 진행을 검증합니다.
// 대화와 목표가 정해진 순서로 열리고 잘못 이어지지 않는지 확인합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "NPC/World/ICNPCStoryGate.h"
#include "Quest/ICQuestSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICResidentsCampaignQuestCheck,"IC.Campaign.Quest900RealEvents",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICResidentsCampaignQuestCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto Cleanup=[&](){GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);};
    auto* Source=LoadObject<UICDefinitionCatalog>(nullptr,TEXT("/Game/IsekaiClass/Data/DataAsset/DA_IC_DefinitionCatalog.DA_IC_DefinitionCatalog"));
    if(!TestNotNull(TEXT("Authoritative catalog"),Source)){Cleanup();return false;}
    // Final integration must exercise the same published DT assets as a new game.
    auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();D->ConfigureCatalog(Source);
    auto* S=GI->GetSubsystem<UICWorldStateSubsystem>();auto* Q=GI->GetSubsystem<UICQuestSubsystem>();
    auto* Time=GI->GetSubsystem<UICTimeSubsystem>();Q->ConfigureServices(D,S,Time);
    auto* Bag=NewObject<UICInventoryComponent>(GI);Bag->BeginStaging(D,0);
    FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("진행 검증");Initial.Gold=50000;
    Initial.FirstSkill=TEXT("SKL_NPC_R01_008");Initial.Inventory=Bag->GetSnapshot();
    FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;
    Initial.Characters.Add(Player.CharacterId,Player);
    TArray<FName> NPCs;D->GetDefinitionIDs(EICDefinitionType::NPC,NPCs);
    for(FName ID:NPCs)
    {
        FICNPCRow NPC;if(!D->GetNPC(ID,NPC).bSuccess)continue;
        FICCharacterState C;C.CharacterId=ID;C.Kind=NPC.bRecruitable?EICCharacterKind::Recruitable:EICCharacterKind::Resident;
        Initial.Characters.Add(ID,C);
    }
    if(!TestTrue(TEXT("Initial state accepted"),S->RestoreState(Initial))){Cleanup();return false;}
    Bag->BindWorldState(S);Q->RefreshAvailableQuests();
    TArray<FName> IDs;D->GetDefinitionIDs(EICDefinitionType::Quest,IDs);IDs.Sort(FNameLexicalLess());
    TestEqual(TEXT("900 campaign quests plus the explicitly requested final trial"),IDs.Num(),901);
    IDs.Remove(TEXT("QST_POSTGAME_RUINS"));
    TSet<FName> Completed;TArray<FString> Audit;int32 Main=0,Side=0,Pass=0;
    while(Completed.Num()<IDs.Num()&&Pass++<IDs.Num())
    {
        const int32 Before=Completed.Num();
        for(FName ID:IDs)
        {
            if(Completed.Contains(ID))continue;
            FICQuestRow Row;if(!D->GetQuest(ID,Row).bSuccess){AddError(ID.ToString());break;}
            const auto Snapshot=S->ExportState();bool Ready=true;
            for(FName Need:Row.PrerequisiteQuestIDs)if(!Snapshot.Quests.FindRef(Need).bCompleted)Ready=false;
            if(!Ready)continue;
            Q->RefreshAvailableQuests();
            // A newly accepted affinity/companion objective may already be true
            // due to earlier gameplay, and completes legitimately on acceptance.
            if(!S->ExportState().Quests.FindRef(ID).bCompleted)
            {
            if(!S->ExportState().Quests.FindRef(ID).bAccepted&&!Q->AcceptQuestFromNPC(ID,Row.OfferNPCID))
            {AddError(TEXT("Cannot accept ")+ID.ToString());break;}
            if(!Q->StartQuest(ID)){AddError(TEXT("Cannot track ")+ID.ToString());break;}
            TestTrue(TEXT("Quest uses NPC/item objectives without anchors"),Row.OfferAnchorID.IsNone()&&Row.TurnInAnchorID.IsNone());
            for(const auto& Group:Row.ObjectiveGroups)for(const auto& O:Group.Objectives)
            {
                TestTrue(TEXT("No guidance anchor"),O.GuidanceAnchorID.IsNone());
                if(O.Type==EICQuestObjectiveType::Affinity||O.Type==EICQuestObjectiveType::Companion)
                {
                    auto C=S->ExportState().Characters.FindChecked(O.Target.ID);
                    C.Affinity=FMath::Max(C.Affinity,int32(O.Type==EICQuestObjectiveType::Companion?300:O.RequiredValue));
                    if(O.Type==EICQuestObjectiveType::Companion)
                    {
                        for(const auto& Pair:S->ExportState().Characters)if(Pair.Value.PartySlot==0)
                        {auto Previous=Pair.Value;Previous.PartySlot=INDEX_NONE;Previous.Mode=EICCharacterMode::Scheduled;S->SetCharacterState(Previous);}
                        C.PartySlot=0;C.Mode=EICCharacterMode::Companion;
                    }
                    if(!S->SetCharacterState(C))AddError(TEXT("Character update ")+ID.ToString());
                }
                else if(O.Type==EICQuestObjectiveType::DeliverItem||O.Type==EICQuestObjectiveType::PossessItem)
                {
                    if(!Bag->AddItem(O.Target.ID,O.RequiredCount,false))AddError(TEXT("Inventory acquisition ")+ID.ToString());
                }
                else
                {
                    const FGuid Event=FGuid::NewGuid();
                    if(O.Type==EICQuestObjectiveType::Talk)
                        TestFalse(TEXT("Wrong dialogue cannot complete quest"),Q->ReportObjectiveEvent(O.Type,O.Target.ID,O.RequiredCount,FGuid::NewGuid(),O.LifeActivity,O.OutputItemID,TEXT("DLG_WRONG")));
                    if(!Q->ReportObjectiveEvent(O.Type,O.Target.ID,O.RequiredCount,Event,O.LifeActivity,O.OutputItemID,O.DialogueID))
                        AddError(TEXT("Gameplay event rejected ")+ID.ToString()+TEXT(" ")+O.ObjectiveID.ToString());
                    TestFalse(TEXT("Duplicate event cannot reward twice"),Q->ReportObjectiveEvent(O.Type,O.Target.ID,O.RequiredCount,Event,O.LifeActivity,O.OutputItemID,O.DialogueID));
                }
            }
            if(Row.CompletionMode==EICQuestCompletionMode::NPCInteraction)
            {
                TestFalse(TEXT("Wrong NPC cannot take delivery"),Q->TurnInQuest(ID,TEXT("NPC_WRONG")));
                if(!Q->TurnInQuest(ID,Row.TurnInNPCID))AddError(TEXT("Delivery rejected ")+ID.ToString());
            }
            }
            const auto Done=S->ExportState().Quests.FindRef(ID);
            if(!Done.bCompleted||!Done.bRewardClaimed||Done.CompletionCount!=1)
            {AddError(TEXT("Not completed/rewarded exactly once ")+ID.ToString());break;}
            if(Row.QuestType==EICQuestType::Main)++Main;else ++Side;
            Completed.Add(ID);Audit.Add(ID.ToString());
            if(ID==TEXT("QST_MAIN_400"))
            {
                TestTrue(TEXT("Ending flag committed"),S->ExportState().bEndingCleared);
                FICNPCRow Friend;D->GetNPC(TEXT("NPC_R05_222"),Friend);
                TestFalse(TEXT("Ending alone does not activate epilogue routines"),ICNPCStoryGate::CanRunRoutine(Friend,S->ExportState()));
            }
            if(ID==TEXT("QST_SIDE_EPILOGUE_05"))
            {
                FICNPCRow Friend;D->GetNPC(TEXT("NPC_R05_222"),Friend);
                TestTrue(TEXT("Completed reunion activates residential life"),ICNPCStoryGate::CanRunRoutine(Friend,S->ExportState()));
            }
            if(HasAnyErrors())break;
        }
        if(HasAnyErrors()||Completed.Num()==Before)break;
    }
    TestEqual(TEXT("All main quests completed via gameplay events"),Main,400);
    TestEqual(TEXT("All side quests completed via gameplay events"),Side,500);
    TArray<FName> Classmates;
    for(FName ID:NPCs){FICNPCRow NPC;if(D->GetNPC(ID,NPC).bSuccess&&NPC.bClassmate&&!NPC.bDeprecated)Classmates.Add(ID);}
    TestEqual(TEXT("All ten classmates participate in the true ending gate"),Classmates.Num(),10);
    for(FName ID:Classmates)S->SetAffinity(ID,499);
    Q->RefreshAvailableQuests();
    TestFalse(TEXT("The cleanup quest is hidden below maximum affinity"),S->GetQuestStates().FindRef(TEXT("QST_POSTGAME_RUINS")).bAccepted);
    for(int32 I=0;I<Classmates.Num()-1;++I)S->SetAffinity(Classmates[I],500);
    TestFalse(TEXT("Nine classmates at maximum is not enough"),S->GetQuestStates().FindRef(TEXT("QST_POSTGAME_RUINS")).bAccepted);
    if(!Classmates.IsEmpty())S->SetAffinity(Classmates.Last(),500);
    TestTrue(TEXT("Last maximum-affinity event automatically creates the cleanup quest"),S->GetQuestStates().FindRef(TEXT("QST_POSTGAME_RUINS")).bAccepted);
    Q->RefreshAvailableQuests();
    TestFalse(TEXT("Automatic creation does not mark a true ending clear"),S->GetQuestStates().FindRef(TEXT("QST_POSTGAME_RUINS")).bCompleted);
    FFileHelper::SaveStringArrayToFile(Audit,TEXT("K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/QuestExecutionOrder.txt"));
    Cleanup();return !HasAnyErrors();
}
#endif
