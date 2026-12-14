// 현재 월드의 보물상자가 정의에 맞는 장소와 보상을 사용하는지 검사합니다.
// 게임 플레이에 사용할 맵을 열어 배치, ID와 상호작용 결과를 비교합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/AutomationCommon.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "NPC/Character/ICNPCBase.h"
#include "AI/ICAIController.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "World/ICTreasureChest.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Save/ICSaveSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "NavigationSystem.h"
#include "Kismet/GameplayStatics.h"

namespace ICTreasurePlacementChecks
{
const TCHAR* ReportPath=TEXT("K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/TreasurePlacement/Playthrough.tsv");
struct FSite{FName ID;TArray<FVector> Route;FVector Approach;FString Kind;};
FVector Point(const TArray<TSharedPtr<FJsonValue>>& A){return FVector(A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber());}
class FPlay : public IAutomationLatentCommand
{
public:
    FPlay(FAutomationTestBase& T,TArray<FSite> S):Test(T),Sites(MoveTemp(S)){}
    bool Update() override
    {
        const double Now=FPlatformTime::Seconds();
        if(Now-Started>5400){Test.AddError(TEXT("Treasure walk-through exceeded 90 minutes"));Finish();return true;}
        auto* W=GEditor?GEditor->PlayWorld.Get():nullptr;
        auto* PC=W?Cast<AICPlayerController>(W->GetFirstPlayerController()):nullptr;
        auto* Player=PC?Cast<AICPlayerCharacter>(PC->GetPawn()):nullptr;
        if(!Player||!PC->GetWorldState())
        {if(Stage>=2&&Now-StageAt>15){Fail(TEXT("Player lost during approach"));StageAt=Now;}return false;}
        auto* State=PC->GetWorldState();GI=PC->GetGameInstance();
        if(Stage==0)
        {
            if(PC->Menu!=TEXT("Create")||!PC->GetSaves()->OnSaveFinished.Contains(PC,TEXT("SaveFinished")))return false;
            if(!Test.TestTrue(TEXT("Isolated treasure test save"),PC->GetSaves()->ConfigureServices(State,PC->GetTime(),TEXT("IC_TreasureWalk_")+FGuid::NewGuid().ToString(EGuidFormats::Digits))))return true;
            if(!Test.TestTrue(TEXT("Create actual new-game player"),PC->DebugCreatePlayer()))return true;
            Stage=1;return false;
        }
        if(Stage==1)
        {
            if(!PC->bCreated||PC->GetSaves()->bSaving||!PC->Menu.IsEmpty())return false;
            auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(W);
            if(Nav&&Nav->IsNavigationBuildInProgress())return false;
            PC->GetSaves()->SetAutoSaveSuspended(true);
            EmptyInventory=Player->Inventory->GetSnapshot();for(auto& I:EmptyInventory.Bag.Slots)I={};
            for(TActorIterator<AICTreasureChest> It(W);It;++It)
            {
                Test.TestFalse(TEXT("No duplicate placed treasure ID"),Chests.Contains(It->ChestID));
                Chests.Add(It->ChestID,*It);
            }
            Test.TestEqual(TEXT("All 340 actual map chests loaded"),Chests.Num(),340);
            // Accessibility test: freeze enemy decisions only in this isolated PIE world.
            // Character collision, gravity, walking speed, doors and chest interaction remain real.
            for(TActorIterator<AICEnemyBase> It(W);It;++It)
                if(auto* AI=Cast<AICAIController>(It->GetController())){AI->StopExecution();It->GetCharacterMovement()->StopMovementImmediately();}
            UGameplayStatics::SetGlobalTimeDilation(W,1.f);
            Stage=2;
        }
        // Isolate access/pickup from unrelated combat and NPC scheduling, including late spawns.
        // Keep their collision and all world geometry. No changes are saved from PIE.
        for(TActorIterator<ACharacter> It(W);It;++It)
            if(It->IsA<AICEnemyBase>()||It->IsA<AICNPCBase>())
            {
                if(auto* AI=Cast<AICAIController>(It->GetController())){AI->StopExecution();AI->SetActorTickEnabled(false);}
                It->SetActorTickEnabled(false);It->GetCharacterMovement()->StopMovementImmediately();
                TInlineComponentArray<UActorComponent*> Components(*It);
                for(auto* C:Components)C->SetComponentTickEnabled(false);
            }
        if(Index>=Sites.Num()){Finish();return true;}
        const auto& Site=Sites[Index];auto* Chest=Chests.FindRef(Site.ID).Get();
        if(!Chest){Fail(TEXT("Placed actor missing"));return false;}
        if(Stage==2)
        {
            PC->SetMenu(TEXT(""));PC->GetSaves()->SetAutoSaveSuspended(true);Player->Inventory->ApplySnapshot(EmptyInventory);
            Route=Site.Route;Route.Add(Site.Approach);
            // Begin 20 metres before the target on its checked connection to an existing activity area.
            // For interiors, retain the entire final 40 metres to exercise the doorway.
            const double Desired=Site.Kind==TEXT("house")?4000.:2000.;double Length=0;
            int32 Cut=Route.Num()-1;
            for(;Cut>0;--Cut){Length+=FVector::Dist(Route[Cut],Route[Cut-1]);if(Length>=Desired)break;}
            if(Cut>0)
            {
                const FVector End=Route[Cut],Prev=Route[Cut-1];
                const double Segment=FVector::Dist(End,Prev);
                const FVector Start=FMath::Lerp(Prev,End,FMath::Clamp((Length-Desired)/FMath::Max(1.,Segment),0.,1.));
                Route.RemoveAt(0,Cut);Route.Insert(Start,0);
            }
            if(Route.Num()<2){Fail(TEXT("No walk route"));return false;}
            Player->GetCharacterMovement()->StopMovementImmediately();
            Player->SetActorLocation(Route[0]+FVector(0,0,Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+5),false,nullptr,ETeleportType::TeleportPhysics);
            Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            Waypoint=1;StageAt=LastProgress=Now;LastLocation=Player->GetActorLocation();Walked=0;Stage=3;return false;
        }
        if(Stage==3)
        {
            if(Now-StageAt<.6)return false;
            const FVector At=Player->GetActorLocation();Walked+=FVector::Dist2D(At,LastLocation);LastLocation=At;
            FVector Delta=Route[Waypoint]-At;
            if(Delta.Size2D()<55)
            {
                if(++Waypoint<Route.Num()){LastProgress=Now;return false;}
                Player->GetCharacterMovement()->StopMovementImmediately();
                PC->SetControlRotation((Chest->GetActorLocation()-At).Rotation());
                BeforeGold=State->ExportState().Gold;BeforeCounts.Reset();
                const auto* Reward=ICAtlas::ChestReward(ICAtlas::Chest(Site.ID)->RewardID);
                for(auto I:Reward->Items)BeforeCounts.Add(I.ItemID,Player->Inventory->CountItem(I.ItemID));
                if(PC->FindInteractionTarget()!=Chest){Fail(TEXT("Normal interaction cannot select chest"));return false;}
                if(!Chest->TryInteract(PC)){Fail(TEXT("Interaction refused"));return false;}
                StageAt=Now;Stage=4;return false;
            }
            const float D=Delta.Size2D();
            if(Now-LastProgress>7||Now-StageAt>60){Fail(FString::Printf(TEXT("Walking blocked at waypoint %d distance %.0f"),Waypoint,D));return false;}
            if(Walked>ProgressDistance+20){LastProgress=Now;ProgressDistance=Walked;}
            Delta.Z=0;PC->SetControlRotation(Delta.Rotation());
            const float Step=Player->GetCharacterMovement()->MaxWalkSpeed*FMath::Max(.05f,W->GetDeltaSeconds());
            Player->AddMovementInput(Delta.GetSafeNormal(),FMath::Clamp(D/FMath::Max(220.f,Step*3.f),.08f,1.f));
            return false;
        }
        if(Stage==4)
        {
            if(!Chest->IsOpened())
            {if(Now-StageAt>6)Fail(TEXT("Opening did not award treasure"));return false;}
            bool Good=Chest->IsHidden()&&!Chest->GetActorEnableCollision()&&Walked>500;
            const auto* Reward=ICAtlas::ChestReward(ICAtlas::Chest(Site.ID)->RewardID);
            const auto After=State->ExportState();Good&=After.Gold-BeforeGold==Reward->Gold;
            for(auto I:Reward->Items)Good&=Player->Inventory->CountItem(I.ItemID)-BeforeCounts.FindRef(I.ItemID)==I.Count;
            for(FName R:Reward->UnlockRecipeIDs)Good&=After.UnlockedRecipeIDs.Contains(R);
            if(!Good){Fail(TEXT("Reward, discovery or disappearance mismatch"));return false;}
            Report.Add(FString::Printf(TEXT("%s\tPASS\twalked_cm=%.1f\tapproach=%s\tkind=%s"),*Site.ID.ToString(),Walked,*Player->GetActorLocation().ToString(),*Site.Kind));
            ++Passed;Next();
        }
        return false;
    }
private:
    FAutomationTestBase& Test;TArray<FSite> Sites;TMap<FName,TWeakObjectPtr<AICTreasureChest>> Chests;
    TWeakObjectPtr<UGameInstance> GI;FICInventoryState EmptyInventory;TArray<FVector> Route;TArray<FString> Report;
    TMap<FName,int32> BeforeCounts;int32 BeforeGold=0,Stage=0,Index=0,Waypoint=0,Passed=0;
    double Started=FPlatformTime::Seconds(),StageAt=0,LastProgress=0,Walked=0,ProgressDistance=0;FVector LastLocation;
    void Next(){++Index;Stage=2;ProgressDistance=0;FFileHelper::SaveStringArrayToFile(Report,ReportPath);if(Index%20==0)Test.AddInfo(FString::Printf(TEXT("Treasure access and pickup: %d/%d passed (%d checked)"),Passed,Sites.Num(),Index));}
    void Fail(const FString& Reason){Test.AddError(Sites[Index].ID.ToString()+TEXT(": ")+Reason);Report.Add(Sites[Index].ID.ToString()+TEXT("\tFAIL\t")+Reason);Next();}
    void Finish()
    {
        Test.TestEqual(TEXT("Every placed chest walked to and collected"),Passed,Sites.Num());
        FFileHelper::SaveStringArrayToFile(Report,ReportPath);
        if(auto* W=GEditor?GEditor->PlayWorld.Get():nullptr)UGameplayStatics::SetGlobalTimeDilation(W,1.f);
        if(GI.IsValid())if(auto* S=GI->GetSubsystem<UICSaveSubsystem>())if(!S->bSaving)S->DeleteSlot(0);
    }
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICTreasurePlacementCheck,"IC.Treasure.PlacedWorldWalkAndCollect",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICTreasurePlacementCheck::RunTest(const FString&)
{
    FString Text;TSharedPtr<FJsonObject> Plan;
    if(!FFileHelper::LoadFileToString(Text,TEXT("K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/TreasurePlacement/Placed.json"))
        ||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Plan)){AddError(TEXT("Saved placement manifest missing"));return false;}
    TArray<ICTreasurePlacementChecks::FSite> Sites;
    for(const auto& Value:Plan->GetArrayField(TEXT("chests")))
    {
        const auto& J=Value->AsObject();ICTreasurePlacementChecks::FSite S;
        S.ID=FName(*J->GetStringField(TEXT("id")));S.Kind=J->GetStringField(TEXT("kind"));S.Approach=ICTreasurePlacementChecks::Point(J->GetArrayField(TEXT("approach")));
        for(const auto& P:J->GetArrayField(TEXT("route")))S.Route.Add(ICTreasurePlacementChecks::Point(P->AsArray()));Sites.Add(S);
    }
    Sites.Sort([](const auto& A,const auto& B){return A.ID.LexicalLess(B.ID);});
    if(GEditor->PlayWorld)return false;
    const auto* EditorWorld=GEditor->GetEditorWorldContext().World();
    if((!EditorWorld||EditorWorld->GetOutermost()->GetName()!=TEXT("/Game/IsekaiClass/World/Maps/L_NewOpenWorld"))
        &&!FEditorFileUtils::LoadMap(TEXT("/Game/IsekaiClass/World/Maps/L_NewOpenWorld"),false,true))return false;
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<ICTreasurePlacementChecks::FPlay>(*this,MoveTemp(Sites)));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());return true;
}
#endif
