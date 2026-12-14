// 현행 맵에서 주민들이 실제 일정대로 생활하는지 확인합니다.
// 정해진 시간 동안 주민의 이동과 행동을 기록해 정의만 있는 상태와 구분합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/AutomationCommon.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "Core/Controller/ICPlayerController.h"
#include "NPC/Character/ICNPCBase.h"
#include "NPC/LifeObject/ICLifeObjectUserComponent.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "NPC/World/ICNPCContainerActor.h"
#include "World/Spawn/ICSpawnSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Save/ICSaveSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "NavigationSystem.h"

namespace
{
class FPublishedResidentLife : public IAutomationLatentCommand
{
public:
    explicit FPublishedResidentLife(FAutomationTestBase& InTest):Test(InTest){}
    bool Update() override
    {
        const double Now=FPlatformTime::Seconds();
        if(Now-Started>1000){Test.AddError(TEXT("Published resident playthrough timed out"));Finish();return true;}
        auto* World=GEditor?GEditor->PlayWorld.Get():nullptr;
        auto* PC=World?Cast<AICPlayerController>(World->GetFirstPlayerController()):nullptr;
        if(!PC||!PC->GetPawn()||!PC->GetWorldState())return false;
        GI=PC->GetGameInstance();
        auto* State=PC->GetWorldState();auto* Time=PC->GetTime();
        auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();auto* Spawns=World->GetSubsystem<UICSpawnSubsystem>();
        if(Stage==0)
        {
            if(PC->Menu!=TEXT("Create")||!PC->GetSaves()->OnSaveFinished.Contains(PC,TEXT("SaveFinished")))return false;
            if(!Test.TestTrue(TEXT("Isolated fresh-game save"),PC->GetSaves()->ConfigureServices(State,Time,TEXT("IC_ResidentLife_")+FGuid::NewGuid().ToString(EGuidFormats::Digits))))return true;
            if(!Test.TestTrue(TEXT("Create fresh player in the actual world"),PC->DebugCreatePlayer()))return true;
            Stage=1;return false;
        }
        if(Stage==1)
        {
            if(!PC->bCreated||PC->GetSaves()->bSaving||!PC->Menu.IsEmpty())return false;
            auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
            if(Nav&&Nav->IsNavigationBuildInProgress())return false;
            PC->GetSaves()->SetAutoSaveSuspended(true);
            D->GetDefinitionIDs(EICDefinitionType::NPC,IDs);IDs.Sort(FNameLexicalLess());
            Test.TestEqual(TEXT("Published resident count"),IDs.Num(),86);
            for(FName ID:IDs){FICNPCRow Row;D->GetNPC(ID,Row);if(Row.SpawnAfterQuestID.IsNone())InitialIDs.Add(ID);else EpilogueIDs.Add(ID);}
            Test.TestEqual(TEXT("Residents visible before ending"),InitialIDs.Num(),84);
            for(FName ID:EpilogueIDs)Test.TestNull(TEXT("Epilogue resident stays hidden before ending"),Spawns->FindCharacter(ID));
            JumpTo(*Time,630);Spawns->RefreshSpawns();StartStage(2,Now,*Spawns,InitialIDs);return false;
        }
        const TArray<FName>& Expected=Stage<4?InitialIDs:IDs;
        int32 Ready=0;TArray<FString> Details;
        for(FName ID:Expected)
        {
            auto* NPC=Cast<AICNPCBase>(Spawns->FindCharacter(ID));auto* User=NPC?NPC->GetLifeObjectUser():nullptr;
            auto* Object=User?User->GetClaimedObject():nullptr;
            bool Good=User&&User->IsUsing()&&Object;
            if(Stage==3)Good=Good&&User->IsSleeping()&&Object->ObjectType==EICLifeObjectType::Bed;
            else Good=Good&&!User->IsSleeping();
            if(Good)++Ready;
            if(NPC&&LastPositions.Contains(ID))
            {
                WalkDistance.FindOrAdd(ID)+=FVector::Dist2D(NPC->GetActorLocation(),LastPositions[ID]);
                LastPositions[ID]=NPC->GetActorLocation();
            }
            const auto Routine=User?User->GetRoutine():FICLifeRoutine();
            Details.Add(FString::Printf(TEXT("%d\t%s\tready=%d\tposition=%s\tobject=%s\troutine=%s\tusing=%d\tsleep=%d\twalked=%.1f"),
                Stage,*ID.ToString(),Good,NPC?*NPC->GetActorLocation().ToString():TEXT("MISSING"),
                Object?*Object->ObjectID.ToString():TEXT("NONE"),*Routine.DestinationAnchorID.ToString(),User&&User->IsUsing(),User&&User->IsSleeping(),WalkDistance.FindRef(ID)));
        }
        if(Now-LastReport>20)
        {
            LastReport=Now;Test.AddInfo(FString::Printf(TEXT("Resident phase %d: %d/%d using their objects; %.0f seconds"),Stage,Ready,Expected.Num(),Now-StageAt));
            FFileHelper::SaveStringArrayToFile(Details,TEXT("K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/ResidentLifeLive.tsv"));
        }
        if((Ready!=Expected.Num()||Now-StageAt<5)&&Now-StageAt<240)return false;
        Test.TestEqual(FString::Printf(TEXT("Phase %d all residents actually reach/use their furniture"),Stage),Ready,Expected.Num());
        Report.Append(Details);
        if(Stage==2)
        {
            VerifyContainers(*World,*PC);
            JumpTo(*Time,60);StartStage(3,Now,*Spawns,InitialIDs);return false;
        }
        if(Stage==3)
        {
            auto Candidate=State->ExportState();
            Candidate.bEndingCleared=true;
            Candidate.EndingKind=TEXT("Ending.Normal");
            auto& MainEnding=Candidate.Quests.FindOrAdd(TEXT("QST_MAIN_400"));
            MainEnding.bAccepted=true;MainEnding.bStarted=false;MainEnding.bCompleted=true;
            Test.TestTrue(TEXT("Apply isolated ending state"),State->ApplyWorldProgress(Candidate));
            Spawns->RefreshSpawns();
            for(FName ID:EpilogueIDs)
            {
                auto* NPC=Cast<AICNPCBase>(Spawns->FindCharacter(ID));
                Test.TestNotNull(TEXT("Ending makes reunion resident discoverable"),NPC);
                if(NPC)Test.TestFalse(TEXT("Discovery alone cannot start life"),NPC->IsRoutineUnlocked());
            }
            Candidate=State->ExportState();auto& Reunion=Candidate.Quests.FindOrAdd(TEXT("QST_SIDE_EPILOGUE_05"));
            Reunion.bAccepted=true;Reunion.bStarted=false;Reunion.bCompleted=true;Reunion.CompletedAtGameMinute=Time->GetClock().GameMinute;
            Test.TestTrue(TEXT("Apply isolated completed reunion state"),State->ApplyWorldProgress(Candidate));
            JumpTo(*Time,630);StartStage(4,Now,*Spawns,IDs);return false;
        }
        for(FName ID:IDs)if(auto* NPC=Cast<AICNPCBase>(Spawns->FindCharacter(ID)))
        {
            Test.TestTrue(*FString::Printf(TEXT("%s routine active after reunion"),*ID.ToString()),NPC->IsRoutineUnlocked());
            Test.TestTrue(*FString::Printf(TEXT("%s moved between sleep and daytime locations"),*ID.ToString()),WalkDistance.FindRef(ID)>20);
        }
        Finish();return true;
    }
private:
    FAutomationTestBase& Test;TWeakObjectPtr<UGameInstance> GI;
    TArray<FName> IDs,InitialIDs,EpilogueIDs;TArray<FString> Report;
    TMap<FName,FVector> LastPositions;TMap<FName,double> WalkDistance;
    int32 Stage=0;double Started=FPlatformTime::Seconds(),StageAt=0,LastReport=0;
    void JumpTo(UICTimeSubsystem& Time,double Minute)
    {double Delta=Minute-FMath::Fmod(Time.GetClock().GameMinute,1440.);if(Delta<0)Delta+=1440.;Time.JumpGameMinutes(Delta);}
    void StartStage(int32 Next,double Now,UICSpawnSubsystem& Spawns,const TArray<FName>& Residents)
    {
        Stage=Next;StageAt=Now;LastReport=0;LastPositions.Reset();WalkDistance.Reset();
        for(FName ID:Residents)if(auto* NPC=Spawns.FindCharacter(ID))LastPositions.Add(ID,NPC->GetActorLocation());
    }
    void VerifyContainers(UWorld& World,AICPlayerController& PC)
    {
        int32 Count=0;auto* State=PC.GetWorldState();
        for(TActorIterator<AICNPCContainerActor> It(&World);It;++It)
        {
            if(!InitialIDs.Contains(It->OwnerNPCID))continue;
            const int32 Before=State->GetSnapshot(It->OwnerNPCID).Affinity;
            State->SetAffinity(It->OwnerNPCID,199);
            Test.TestFalse(TEXT("Actual resident container rejects affinity 199"),It->CanAccessContainer(&PC));
            State->SetAffinity(It->OwnerNPCID,200);
            Test.TestTrue(TEXT("Actual resident container accepts affinity 200"),It->CanAccessContainer(&PC));
            State->SetAffinity(It->OwnerNPCID,Before);++Count;
        }
        Test.TestTrue(TEXT("Actual map includes all original and added resident containers"),Count>=84);
    }
    void Finish()
    {
        FFileHelper::SaveStringArrayToFile(Report,TEXT("K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/ResidentLifePlaythrough.tsv"));
        if(GI.IsValid())if(auto* Saves=GI->GetSubsystem<UICSaveSubsystem>())if(!Saves->bSaving)Saves->DeleteSlot(0);
    }
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPublishedResidentLifeCheck,"IC.Campaign.PublishedResidentLife",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICPublishedResidentLifeCheck::RunTest(const FString&)
{
    if(GEditor->PlayWorld){AddError(TEXT("Close PIE before the resident check"));return false;}
    if(!FEditorFileUtils::LoadMap(TEXT("/Game/IsekaiClass/World/Maps/L_NewOpenWorld"),false,true))return false;
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FPublishedResidentLife>(*this));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());return true;
}
#endif
