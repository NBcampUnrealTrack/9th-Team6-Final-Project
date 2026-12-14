// 여러 지역 주민의 하루 일과와 이동을 한꺼번에 검사합니다.
// 월드에 NPC를 배치하고 실제 시간과 이동 결과를 추적해 완료를 판정합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "Tests/AutomationEditorCommon.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "Core/Controller/ICPlayerController.h"
#include "NPC/Character/ICNPCBase.h"
#include "NPC/LifeObject/ICLifeObjectUserComponent.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "NPC/Schedule/ICNPCScheduleLibrary.h"
#include "NPC/World/ICNPCContainerActor.h"
#include "NPC/World/ICNPCStorageProductionSubsystem.h"
#include "World/Spawn/ICSpawnSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Save/ICSaveSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "NavigationSystem.h"
#include "AIController.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
const TCHAR* AllResidentOutput = TEXT("K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/NPCAll/20261207_01/");
class FAllResidentLife : public IAutomationLatentCommand
{
public:
    explicit FAllResidentLife(FAutomationTestBase& InTest): Test(InTest) {}
    bool Update() override
    {
        const double Now=FPlatformTime::Seconds();
        if(Now-Started>1600){Test.AddError(TEXT("All-resident live check timed out"));Finish();return true;}
        auto* World=GEditor?GEditor->PlayWorld.Get():nullptr;
        auto* PC=World?Cast<AICPlayerController>(World->GetFirstPlayerController()):nullptr;
        if(!PC||!PC->GetPawn()||!PC->GetWorldState())return false;
        GI=PC->GetGameInstance();
        auto* State=PC->GetWorldState();auto* Time=PC->GetTime();
        auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();auto* Spawns=World->GetSubsystem<UICSpawnSubsystem>();
        if(Stage==0)
        {
            if(PC->Menu!=TEXT("Create")||!PC->GetSaves()->OnSaveFinished.Contains(PC,TEXT("SaveFinished")))return false;
            Isolated=PC->GetSaves()->ConfigureServices(State,Time,TEXT("IC_AllResident_")+FGuid::NewGuid().ToString(EGuidFormats::Digits));
            if(!Test.TestTrue(TEXT("Use isolated test save only"),Isolated))return true;
            if(!Test.TestTrue(TEXT("Create fresh-game player"),PC->DebugCreatePlayer())){Finish();return true;}
            Stage=1;return false;
        }
        if(Stage==1)
        {
            if(!PC->bCreated||PC->GetSaves()->bSaving||!PC->Menu.IsEmpty())return false;
            if(auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);Nav&&Nav->IsNavigationBuildInProgress())return false;
            PC->GetSaves()->SetAutoSaveSuspended(true);
            D->GetDefinitionIDs(EICDefinitionType::NPC,IDs);IDs.Sort(FNameLexicalLess());
            Test.TestEqual(TEXT("All published residents"),IDs.Num(),86);
            for(FName ID:IDs)
            {
                FICNPCRow Row;D->GetNPC(ID,Row);
                if(Row.SpawnAfterQuestID.IsNone())InitialIDs.Add(ID);else EpilogueIDs.Add(ID);
                FICScheduleRow Schedule;D->GetSchedule(Row.ScheduleID,Schedule);
                // Check every minute in every weekday variant, including loaded anchors.
                TSet<FName> Anchors;int32 Gaps=0;
                for(int32 Minute=0;Minute<5760;++Minute)
                {
                    const auto R=UICNPCScheduleLibrary::ResolveSchedule(Schedule,Minute);
                    if(!R.bFound||R.DestinationAnchorID.IsNone())++Gaps;
                    else Anchors.Add(R.DestinationAnchorID);
                }
                Test.TestEqual(ID.ToString()+TEXT(" schedule has no uncovered minute"),Gaps,0);
                for(FName Anchor:Anchors){FTransform T;Test.TestTrue(ID.ToString()+TEXT(" loaded schedule anchor ")+Anchor.ToString(),Spawns->ResolveLoadedAnchor(Anchor,T));}
            }
            Test.TestEqual(TEXT("Normal residents before ending"),InitialIDs.Num(),84);
            for(FName ID:EpilogueIDs)Test.TestNull(ID.ToString()+TEXT(" hidden before ending"),Spawns->FindCharacter(ID));
            StartPhase(2,630,Now,*Time,*Spawns);return false;
        }
        // Hold the time of day, not physics/PlaySecond. Otherwise slow headless frames
        // let the clock advance into lunch/rest before all 86 paths are observed.
        auto Clock=Time->GetClock();Clock.GameMinute=PhaseMinute;Time->RestoreClock(Clock);
        const auto& ExpectedIDs=Stage<4?InitialIDs:IDs;
        TArray<FString> Lines;
        for(FName ID:ExpectedIDs)
        {
            auto* NPC=Cast<AICNPCBase>(Spawns->FindCharacter(ID));
            auto* User=NPC?NPC->GetLifeObjectUser():nullptr;auto* Object=User?User->GetClaimedObject():nullptr;
            FICNPCRow Row;D->GetNPC(ID,Row);FICScheduleRow Schedule;D->GetSchedule(Row.ScheduleID,Schedule);
            const auto Expected=UICNPCScheduleLibrary::ResolveSchedule(Schedule,PhaseMinute);
            const auto R=User?User->GetRoutine():FICLifeRoutine();
            bool Ready=NPC&&User&&NPC->IsRoutineUnlocked()&&R.bValid&&R.SegmentID==Expected.SegmentID&&R.DestinationAnchorID==Expected.DestinationAnchorID;
            FTransform Destination;const bool HasAnchor=Spawns->ResolveLoadedAnchor(Expected.DestinationAnchorID,Destination);
            const double AnchorDistance=NPC&&HasAnchor?FVector::Dist2D(NPC->GetActorLocation(),Destination.GetLocation()):-1;
            if(Expected.Activity==EICScheduleActivity::Sleep)
                Ready&=User&&User->IsSleeping()&&User->IsUsing()&&Object&&Object->ObjectType==EICLifeObjectType::Bed&&Object->OwnerNPCID==ID;
            else if(Expected.Activity==EICScheduleActivity::Work)
                Ready&=User&&User->IsUsing()&&!User->IsSleeping()&&Object&&(Object->OwnerNPCID.IsNone()||Object->OwnerNPCID==ID);
            else Ready&=User&&!User->IsSleeping()&&((User->IsUsing()&&Object)||(AnchorDistance>=0&&AnchorDistance<180));
            if(NPC)
            {
                const auto At=NPC->GetActorLocation();
                if(LastPosition.Contains(ID))Distance.FindOrAdd(ID)+=FVector::Dist2D(At,LastPosition[ID]);
                LastPosition.Add(ID,At);
            }
            if(Ready)Reached.Add(ID);
            auto* AI=NPC?Cast<AAIController>(NPC->GetController()):nullptr;
            Lines.Add(FString::Printf(TEXT("phase=%d\t%s\treached=%d\tready=%d\texpected=%s\tactual=%s\tanchor=%s\tanchor_cm=%.1f\tusing=%d\tsleep=%d\tobject=%s\tposition=%s\tmove=%d\tfailures=%d\twalked=%.1f"),
                Stage,*ID.ToString(),Reached.Contains(ID),Ready,*Expected.SegmentID.ToString(),*R.SegmentID.ToString(),*R.DestinationAnchorID.ToString(),AnchorDistance,
                User&&User->IsUsing(),User&&User->IsSleeping(),Object?*Object->ObjectID.ToString():TEXT("NONE"),NPC?*NPC->GetActorLocation().ToString():TEXT("MISSING"),
                AI?static_cast<int32>(AI->GetMoveStatus()):-1,User?User->GetMoveFailureCount():-1,Distance.FindRef(ID)));
        }
        if(Now-LastReport>10)
        {
            LastReport=Now;FFileHelper::SaveStringArrayToFile(Lines,*(FString(AllResidentOutput)+TEXT("Live.tsv")));
            Test.AddInfo(FString::Printf(TEXT("All residents phase %d: %d/%d reached; %.0fs"),Stage,Reached.Num(),ExpectedIDs.Num(),Now-StageAt));
        }
        if((Reached.Num()<ExpectedIDs.Num()||Now-StageAt<8)&&Now-StageAt<140)return false;
        Report.Append(Lines);
        FFileHelper::SaveStringArrayToFile(Report,*(FString(AllResidentOutput)+TEXT("Result.tsv")));
        for(FName ID:ExpectedIDs)Test.TestTrue(FString::Printf(TEXT("Phase %d %s reaches scheduled activity"),Stage,*ID.ToString()),Reached.Contains(ID));
        if(Stage==2){StartPhase(3,1500,Now,*Time,*Spawns);return false;}
        if(Stage==3)
        {
            auto Candidate=State->ExportState();
            for(FName ID:EpilogueIDs)
            {
                FICNPCRow Row;D->GetNPC(ID,Row);auto& Q=Candidate.Quests.FindOrAdd(Row.SpawnAfterQuestID);
                Q.bAccepted=true;Q.bStarted=false;Q.bCompleted=true;Q.CompletedAtGameMinute=PhaseMinute;
            }
            Test.TestTrue(TEXT("Isolated ending checkpoint"),State->ApplyWorldProgress(Candidate));Spawns->RefreshSpawns();
            for(FName ID:EpilogueIDs)
            {
                auto* NPC=Cast<AICNPCBase>(Spawns->FindCharacter(ID));
                Test.TestNotNull(ID.ToString()+TEXT(" appears at reunion"),NPC);
                if(NPC)Test.TestFalse(ID.ToString()+TEXT(" waits until reunion completes"),NPC->IsRoutineUnlocked());
            }
            Candidate=State->ExportState();
            for(FName ID:EpilogueIDs)
            {
                FICNPCRow Row;D->GetNPC(ID,Row);auto& Q=Candidate.Quests.FindOrAdd(Row.RoutineUnlockQuestID);
                Q.bAccepted=true;Q.bStarted=false;Q.bCompleted=true;Q.CompletedAtGameMinute=PhaseMinute;
            }
            Test.TestTrue(TEXT("Isolated completed reunion checkpoint"),State->ApplyWorldProgress(Candidate));Spawns->RefreshSpawns();
            StartPhase(4,2070,Now,*Time,*Spawns);return false;
        }
        if(Stage==4){StartPhase(5,2940,Now,*Time,*Spawns);return false;}
        if(Stage==5){StartPhase(6,3510,Now,*Time,*Spawns);return false;}
        if(Stage==6){StartPhase(7,4380,Now,*Time,*Spawns);return false;}
        if(Stage==7){StartPhase(8,4950,Now,*Time,*Spawns);return false;}
        VerifyContainers(*World,*PC);
        for(FName ID:IDs)Test.TestTrue(ID.ToString()+TEXT(" moved between day and night"),Distance.FindRef(ID)>20);
        Finish();return true;
    }
private:
    FAutomationTestBase& Test;TWeakObjectPtr<UGameInstance> GI;bool Isolated=false;
    TArray<FName> IDs,InitialIDs,EpilogueIDs;TArray<FString> Report;
    TSet<FName> Reached;TMap<FName,FVector> LastPosition;TMap<FName,double> Distance;
    int32 Stage=0;double Started=FPlatformTime::Seconds(),StageAt=0,LastReport=0,PhaseMinute=0;
    void StartPhase(int32 Next,double Minute,double Now,UICTimeSubsystem& Time,UICSpawnSubsystem& Spawns)
    {
        Stage=Next;PhaseMinute=Minute;StageAt=Now;LastReport=0;Reached.Reset();
        for(FName ID:IDs)if(auto* NPC=Spawns.FindCharacter(ID))LastPosition.Add(ID,NPC->GetActorLocation());
        auto Clock=Time.GetClock();Clock.GameMinute=Minute;Time.RestoreClock(Clock);
    }
    void VerifyContainers(UWorld& World,AICPlayerController& PC)
    {
        auto* State=PC.GetWorldState();TMap<FName,int32> Boxes;TSet<FName> ContainerIDs;TArray<FString> StockReport;
        for(TActorIterator<AICNPCContainerActor> It(&World);It;++It)
        {
            if(!IDs.Contains(It->OwnerNPCID)||It->bPickupOnly)continue;
            // Wardrobes/bookshelves also derive from this actor and remain separate furniture.
            if(It->ContainerID.ToString().EndsWith(TEXT("_CHEST")))++Boxes.FindOrAdd(It->OwnerNPCID);
            ContainerIDs.Add(It->ContainerID);
            const int32 Before=State->GetSnapshot(It->OwnerNPCID).Affinity;
            State->SetAffinity(It->OwnerNPCID,199);Test.TestFalse(It->OwnerNPCID.ToString()+TEXT(" chest locked at 199"),It->CanAccessContainer(&PC));
            State->SetAffinity(It->OwnerNPCID,200);Test.TestTrue(It->OwnerNPCID.ToString()+TEXT(" chest accessible at 200"),It->CanAccessContainer(&PC));
            State->SetAffinity(It->OwnerNPCID,Before);
        }
        for(FName ID:IDs)Test.TestEqual(ID.ToString()+TEXT(" has exactly one personal stock container"),Boxes.FindRef(ID),1);
        auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/Data/DataTable/NPC/DT_IC_NPCStorageProduction.DT_IC_NPCStorageProduction"));
        if(!Test.TestNotNull(TEXT("Actual production DT loaded"),Table))return;
        // Empty only the isolated save's boxes, then cross a full daily production cycle.
        auto Inventory=State->GetInventorySnapshot();for(FName Box:ContainerIDs)Inventory.Storage.Remove(Box);
        const int64 Minute=FMath::Max(FMath::FloorToInt64(PC.GetTime()->GetClock().GameMinute),State->GetNPCStorageSettledMinute()+1);
        Test.TestTrue(TEXT("Empty isolated stock for production check"),State->CommitNPCStorageProduction(MoveTemp(Inventory),Minute,true));
        TMap<FName,TMap<FName,int32>> Expected;
        for(const auto& Entry:Table->GetRowMap())
        {
            const auto& R=*reinterpret_cast<const FICNPCStorageProductionRow*>(Entry.Value);
            Test.TestTrue(Entry.Key.ToString()+TEXT(" maps to an actual NPC box"),ContainerIDs.Contains(R.ContainerID));
            auto& N=Expected.FindOrAdd(R.ContainerID).FindOrAdd(R.ItemID);N=FMath::Min(R.MaxStoredCount,N+R.Count);
        }
        auto Clock=PC.GetTime()->GetClock();Clock.GameMinute=Minute+1440;PC.GetTime()->RestoreClock(Clock);
        GI->GetSubsystem<UICNPCStorageProductionSubsystem>()->SettleCurrentMinute();
        const auto After=State->GetInventorySnapshot();
        for(const auto& Box:Expected)for(const auto& Item:Box.Value)
        {
            int32 Count=0;if(const auto* Stored=After.Storage.Find(Box.Key))for(const auto& Slot:Stored->Slots)if(Slot.ItemID==Item.Key)Count+=Slot.Count;
            Test.TestEqual(Box.Key.ToString()+TEXT(" daily production ")+Item.Key.ToString(),Count,Item.Value);
            StockReport.Add(FString::Printf(TEXT("%s\t%s\texpected=%d\tactual=%d"),*Box.Key.ToString(),*Item.Key.ToString(),Item.Value,Count));
        }
        FFileHelper::SaveStringArrayToFile(StockReport,*(FString(AllResidentOutput)+TEXT("Production.tsv")));
    }
    void Finish()
    {
        FFileHelper::SaveStringArrayToFile(Report,*(FString(AllResidentOutput)+TEXT("Result.tsv")));
        if(Isolated&&GI.IsValid())if(auto* Saves=GI->GetSubsystem<UICSaveSubsystem>())if(!Saves->bSaving)Saves->DeleteSlot(0);
    }
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICAllResidentLifeCheck,"IC.NPC.AllResidentLife",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICAllResidentLifeCheck::RunTest(const FString&)
{
    if(GEditor->PlayWorld){AddError(TEXT("Close PIE before the resident check"));return false;}
    const auto* World=GEditor->GetEditorWorldContext().World();
    if((!World||World->GetOutermost()->GetName()!=TEXT("/Game/IsekaiClass/World/Maps/L_NewOpenWorld"))
        &&!FEditorFileUtils::LoadMap(TEXT("/Game/IsekaiClass/World/Maps/L_NewOpenWorld"),false,true))return false;
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FAllResidentLife>(*this));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());return true;
}
#endif
