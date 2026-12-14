// NPC가 정해진 지점까지 움직이고 멈추는지 검사합니다.
// 이동 경로와 도착 상태를 추적해 목적지나 길찾기 문제를 찾습니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "Tests/AutomationEditorCommon.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "Navigation/PathFollowingComponent.h"
#include "AI/ICAIController.h"
#include "Core/Controller/ICPlayerController.h"
#include "NPC/Character/ICNPCBase.h"
#include "NPC/LifeObject/ICLifeObjectUserComponent.h"
#include "NPC/LifeObject/ICLifeObjectActor.h"
#include "World/Spawn/ICSpawnSubsystem.h"
#include "Save/ICSaveSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
class FResidentMovementCheck : public IAutomationLatentCommand
{
public:
    explicit FResidentMovementCheck(FAutomationTestBase& InTest):Test(InTest){}
    bool Update() override
    {
        auto* World=GEditor?GEditor->PlayWorld.Get():nullptr;
        auto* PC=World?Cast<AICPlayerController>(World->GetFirstPlayerController()):nullptr;
        if(!PC||!PC->GetPawn()||!PC->GetWorldState())return false;
        const double Now=FPlatformTime::Seconds();
        auto* Time=PC->GetTime();auto* Spawns=World->GetSubsystem<UICSpawnSubsystem>();
        if(Stage==0)
        {
            if(PC->Menu!=TEXT("Create")||!PC->GetSaves()->OnSaveFinished.Contains(PC,TEXT("SaveFinished")))return false;
            if(!Test.TestTrue(TEXT("Isolated movement-check save"),PC->GetSaves()->ConfigureServices(PC->GetWorldState(),Time,TEXT("IC_ResidentMove_")+FGuid::NewGuid().ToString(EGuidFormats::Digits))))return true;
            if(!Test.TestTrue(TEXT("Create actual player"),PC->DebugCreatePlayer()))return true;
            Stage=1;return false;
        }
        if(Stage==1)
        {
            if(!PC->bCreated||PC->GetSaves()->bSaving||!PC->Menu.IsEmpty())return false;
            if(auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);Nav&&Nav->IsNavigationBuildInProgress())return false;
            PC->GetSaves()->SetAutoSaveSuspended(true);
            // Preserve geometry and every NPC's collision. Keep unrelated AI from consuming the test budget.
            for(TActorIterator<AICNPCBase> It(World);It;++It)
                if(!IDs.Contains(It->GetCharacterID()))
                    if(auto* AI=Cast<AICAIController>(It->GetController()))AI->StopExecution();
            StartStage(2,630,Now,*Time,*Spawns);return false;
        }
        TArray<FString> Lines;
        for(FName ID:IDs)
        {
            auto* NPC=Cast<AICNPCBase>(Spawns->FindCharacter(ID));
            auto* User=NPC?NPC->GetLifeObjectUser():nullptr;
            auto* Object=User?User->GetClaimedObject():nullptr;
            auto* AI=NPC?Cast<AICAIController>(NPC->GetController()):nullptr;
            if(!NPC||!User){Lines.Add(ID.ToString()+TEXT(" MISSING"));continue;}
            const FVector At=NPC->GetActorLocation();
            const double Step=FVector::Dist2D(At,LastPosition.FindRef(ID));
            if(LastPosition.Contains(ID))Distance.FindOrAdd(ID)+=Step;
            LastPosition.Add(ID,At);
            const bool Ready=User->IsUsing()&&Object&&(Stage==3?User->IsSleeping():!User->IsSleeping());
            if(Ready)Reached.Add(ID);
            FTransform Slot;const bool HasSlot=User->GetClaimTransform(Slot);
            Lines.Add(FString::Printf(TEXT("phase=%d\t%s\treached=%d\tusing=%d\tsleep=%d\twalked=%.1f\tposition=%s\tslot=%s\tobject=%s\tmove=%d\tmode=%d\tspeed=%.1f\tfailures=%d\tanchor=%s"),
                Stage,*ID.ToString(),Reached.Contains(ID),User->IsUsing(),User->IsSleeping(),Distance.FindRef(ID),*At.ToString(),
                HasSlot?*Slot.GetLocation().ToString():TEXT("NONE"),Object?*Object->ObjectID.ToString():TEXT("NONE"),
                AI?static_cast<int32>(AI->GetMoveStatus()):-1,static_cast<int32>(NPC->GetCharacterMovement()->MovementMode),
                NPC->GetCharacterMovement()->MaxWalkSpeed,User->GetMoveFailureCount(),*User->GetRoutineRef().DestinationAnchorID.ToString()));
        }
        if(Now-LastReport>5)
        {
            LastReport=Now;
            FFileHelper::SaveStringArrayToFile(Lines,TEXT("K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/NPCMovement/Live.tsv"));
        }
        if(Reached.Num()<IDs.Num()&&Now-StageAt<90)return false;
        Report.Append(Lines);
        for(FName ID:IDs)Test.TestTrue(FString::Printf(TEXT("Phase %d %s reaches and uses scheduled furniture"),Stage,*ID.ToString()),Reached.Contains(ID));
        if(Stage==2){StartStage(3,1500,Now,*Time,*Spawns);return false;}
        if(Stage==3){StartStage(4,2070,Now,*Time,*Spawns);return false;}
        for(FName ID:IDs)Test.TestTrue(ID.ToString()+TEXT(" physically changed position across routine phases"),Distance.FindRef(ID)>20);
        FFileHelper::SaveStringArrayToFile(Report,TEXT("K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/NPCMovement/Result.tsv"));
        if(!PC->GetSaves()->bSaving)PC->GetSaves()->DeleteSlot(0);
        return true;
    }
private:
    FAutomationTestBase& Test;
    TArray<FName> IDs={TEXT("NPC_R01_002"),TEXT("NPC_R03_202"),TEXT("NPC_R04_205"),TEXT("NPC_R04_208"),TEXT("NPC_R04_209")};
    TSet<FName> Reached;TMap<FName,FVector> LastPosition;TMap<FName,double> Distance;TArray<FString> Report;
    int32 Stage=0;double StageAt=0,LastReport=0;
    void StartStage(int32 Next,double Minute,double Now,UICTimeSubsystem& Time,UICSpawnSubsystem& Spawns)
    {
        Stage=Next;StageAt=Now;LastReport=0;Reached.Reset();
        for(FName ID:IDs)if(auto* NPC=Spawns.FindCharacter(ID))LastPosition.Add(ID,NPC->GetActorLocation());
        // Change the clock without OnTimeJumped: residents must choose and walk to their new routine.
        // JumpGameMinutes would teleport them first and invalidate a movement assertion.
        auto Clock=Time.GetClock();Clock.GameMinute=Minute;Time.RestoreClock(Clock);
    }
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICResidentMovementCheck,"IC.NPC.FocusedResidentMovement",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICResidentMovementCheck::RunTest(const FString&)
{
    if(GEditor->PlayWorld){AddError(TEXT("Close PIE before the movement check"));return false;}
    const auto* World=GEditor->GetEditorWorldContext().World();
    if((!World||World->GetOutermost()->GetName()!=TEXT("/Game/IsekaiClass/World/Maps/L_NewOpenWorld"))
        &&!FEditorFileUtils::LoadMap(TEXT("/Game/IsekaiClass/World/Maps/L_NewOpenWorld"),false,true))return false;
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FResidentMovementCheck>(*this));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());return true;
}
#endif
