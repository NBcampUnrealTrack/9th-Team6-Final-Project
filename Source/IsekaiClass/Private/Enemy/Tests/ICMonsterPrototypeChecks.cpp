// 몬스터 시험 구성이 예상한 전투 흐름으로 동작하는지 검증합니다.
// 테스트 입력으로 초기 상태와 행동 조건을 재현해 결과를 판정합니다.

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Debug/ICMonsterLayoutIDs.h"
#include "AI/Tests/ICMonsterNavFixture.h"
#include "Engine/DataTable.h"
#include "GameFramework/PlayerState.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/CanvasPanel.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/VerticalBox.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "AI/ICAIController.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Combat/GAS/ICGameplayTags.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Inventory/Rewards/ICRewardService.h"
#include "UI/Gameplay/ICCombatFeedbackWidget.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICMonsterPrototypeCheck,"IC.GAS.MonsterPrototype",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICMonsterPrototypeCheck::RunTest(const FString& Parameters)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto& Context=*GEngine->GetWorldContextFromWorld(World);auto* Viewport=NewObject<UGameViewportClient>(GEngine);
    Context.GameViewport=Viewport;Viewport->Init(Context,GI,false);World->InitializeActorsForPlay(FURL(),false);
    World->CreateAISystem(); // Authored DT blackboards require the same AI context as PIE.
    if (!ICBuildMonsterTestFloor(World,*this)) return false;
    auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();auto* Time=GI->GetSubsystem<UICTimeSubsystem>();
    // 옛 11슬롯은 배치만 재사용하고 현재 몬스터 ID를 연결한 테스트 전용 사본을 쓴다.
    FName SpawnerID(TEXT("SPN_R01_001"));
    {
        auto* Source = GetDefault<UICDefinitionSettings>()->Catalog.LoadSynchronous();
        if (!Source) return false;
        auto* Local = DuplicateObject<UICDefinitionCatalog>(Source, GetTransientPackage());
        for (auto& Binding : Local->Tables)
        {
            if (Binding.Type != EICDefinitionType::Spawner) continue;
            auto* Table = Binding.Table.LoadSynchronous();
            const auto* Old = Table ? Table->FindRow<FICSpawnerRow>(SpawnerID, TEXT("Monster layout"), false) : nullptr;
            if (!Old || !Old->bDeprecated) continue;
            FICSpawnerRow Layout = *Old;
            Layout.ID = TEXT("SPN_TEST_DRAGON_LAYOUT");
            Layout.bDeprecated = false;
            for (auto& Slot : Layout.Slots) Slot.MonsterID = ICMonsterLayout::ActiveID(Slot.MonsterID);
            auto* Copy = DuplicateObject<UDataTable>(Table, Local);
            Copy->AddRow(Layout.ID, Layout);
            Binding.Table = Copy;
            SpawnerID = Layout.ID;
            D->ConfigureCatalog(Local);
            break;
        }
    }
    auto* PC=World->SpawnActor<AICPlayerController>();FString Error;PC->SetPlayer(GI->CreateLocalPlayer(0,Error,false));
    auto* Player=World->SpawnActor<AICPlayerCharacter>();Player->EnableCombat(true,true);PC->Possess(Player);
    // 독립 월드에는 GameMode가 없으므로 일반 게임에서 자동으로 배정되는 PlayerState를 생성한다.
    if (!Player->GetPlayerState()) Player->SetPlayerState(World->SpawnActor<APlayerState>());
    TestTrue(TEXT("Fallback aggro requires a controlled player"),Player->IsPlayerControlled());
    Player->SetActorLocation({0,0,100});Player->SetActorRotation(FRotator::ZeroRotator);
    auto* Staging=NewObject<UICInventoryComponent>();Staging->BeginStaging(D,0);
    TestTrue(TEXT("Existing starter sword can be granted"),Staging->AddItem(TEXT("EQP_WPN_SWORD_001"),1,false));
    TestTrue(TEXT("Existing starter sword can be equipped"),Staging->Equip(0));
    FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("전투 테스트");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");Initial.Inventory=Staging->GetSnapshot();
    FICCharacterState P;P.CharacterId=UICWorldStateSubsystem::PlayerId();P.Kind=EICCharacterKind::Player;P.UnlockedSkillIDs.Add(Initial.FirstSkill);Initial.Characters.Add(P.CharacterId,P);
    TestTrue(TEXT("Real world state initializes"),State->RestoreState(Initial));
    TestTrue(TEXT("Player uses actual GAS state"),Player->InitializeState(P.CharacterId));Player->Inventory->BindWorldState(State);
    Time->SetRunning(true);Time->SetMenuPaused(false);
    TArray<AICEnemyBase*> Enemies;
    const TCHAR* Numbers[]={TEXT("07"),TEXT("03"),TEXT("164"),TEXT("153"),TEXT("150"),TEXT("114"),TEXT("107"),TEXT("10"),TEXT("38"),TEXT("08")};
    FICDefinitionResult R;const auto* Spawner=D->Find<FICSpawnerRow>(SpawnerID,R);
    if(TestNotNull(TEXT("Test spawner exists"),Spawner))
    {
        TestEqual(TEXT("10 normal dragons and one boss"),Spawner->Slots.Num(),11);
        for(int32 Index=0;Index<Spawner->Slots.Num();++Index)
        {
            const auto& Slot=Spawner->Slots[Index];const auto* Row=D->Find<FICMonsterRow>(Slot.MonsterID,R);
            if(!TestNotNull(TEXT("Every slot resolves a real monster definition"),Row))continue;
            auto* Type=Row->PawnClass.LoadSynchronous();
            if(!TestNotNull(TEXT("Combat-ready BP exists"),Type))continue;
            TestTrue(TEXT("BP inherits GAS enemy"),Type->IsChildOf(AICEnemyBase::StaticClass()));
            TestTrue(TEXT("Idle animation exists"),!Row->IdleAnimation.IsNull()&&Row->IdleAnimation.LoadSynchronous());
            TestTrue(TEXT("Hit animation exists"),!Row->HitAnimation.IsNull()&&Row->HitAnimation.LoadSynchronous());
            TestTrue(TEXT("Attack animation exists"),!Row->AttackAnimation.IsNull()&&Row->AttackAnimation.LoadSynchronous());
            TestTrue(TEXT("Requested hit VFX"),Row->HitVFX.ToString().Contains(TEXT("NS_Muzzle_Bullet01")));
            const auto* Default=CastChecked<AICEnemyBase>(Type->GetDefaultObject());
            TestTrue(TEXT("Dragon mesh +Y front is aligned to character +X"),
                FVector::DotProduct(Default->GetMesh()->GetRelativeRotation().RotateVector(FVector::RightVector),FVector::ForwardVector)>.999f);
            if(Index<10)
            {
                TestEqual(TEXT("Requested normal monster order"),Type->GetName(),FString::Printf(TEXT("BP_DragonSD_%s_C"),Numbers[Index]));
                TestTrue(TEXT("Each normal gets a different whimper"),Row->HitSound.ToString().Contains(FString::Printf(TEXT("WAV_SmallCreatureWimper%03d"),Index+1)));
            }
            else
            {
                TestEqual(TEXT("Regional boss kind"),Row->Kind,EICMonsterKind::RegionalBoss);
                TestTrue(TEXT("Regional boss has its current green material"),!Row->MaterialOverrides.IsEmpty() &&
                    Row->MaterialOverrides[0].GetAssetName()==TEXT("M_R01_Usurper_Green_Lit"));
                TestTrue(TEXT("Boss uses requested scream"),Row->HitSound.ToString().Contains(TEXT("WAV_DeepScream086")));
            }
            const auto* Drop=D->Find<FICDropTableRow>(Row->DropTableID,R);
            if(TestNotNull(TEXT("Drop definition"),Drop))
            {
                TestEqual(TEXT("Exactly one random item kind"),Drop->Rolls,1);
                TestEqual(TEXT("Independent atlas material roll"),Drop->Selection,EICDropSelection::IndependentProbability);
                TestTrue(TEXT("Atlas materials defined"),!Drop->Entries.IsEmpty());
                for (const auto& E: Drop->Entries)
                {
                    TestNotNull(TEXT("Loot item resolves"),D->Find<FICItemRow>(E.ItemID,R));
                    TestTrue(TEXT("One material at 20 percent"),E.MinimumCount==1 && E.MaximumCount==1 && FMath::IsNearlyEqual(double(E.Probability),.2,1.e-6));
                }
                TestTrue(TEXT("Items collect automatically"),Drop->bAutoCollectItems);
                TestTrue(TEXT("Valid gold range with luck"), Drop->MinimumGold>0 && Drop->MaximumGold>=Drop->MinimumGold && Drop->bApplyPlayerLUKToGold);
            }
            FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            const FTransform Origin(FRotator::ZeroRotator,FVector(Index?3000:120,Index*1000,100));
            auto* Enemy=World->SpawnActor<AICEnemyBase>(Type,Origin,Params);Enemies.Add(Enemy);
            TestTrue(TEXT("Monster initializes real GAS"),Enemy&&Enemy->InitializeEnemy(Spawner->ID,Slot,Origin));
            if(Enemy)
            {
                auto* Bar=Cast<UICMonsterHealthWidget>(Enemy->HealthBar->GetUserWidgetObject());
                TestTrue(TEXT("GAS requests automatic component ticks for PlayClock actions"),Enemy->GetICAbilitySystem()->GetShouldTick());
                TestTrue(TEXT("Restoring a monster enables its real component tick"),Enemy->GetICAbilitySystem()->IsComponentTickEnabled());
                if (Row->Kind==EICMonsterKind::Normal) TestNotNull(TEXT("Normal monster uses overhead health"),Bar);
                else TestNull(TEXT("Boss uses dedicated HUD instead of overhead health"),Bar);
                if(Bar)
                {
                    Bar->RefreshHealth();auto* HP=Cast<UProgressBar>(Bar->GetWidgetFromName(TEXT("BAR_MonsterHP")));
                    TestNotNull(TEXT("Head bar exists"),HP);
                    const auto Health=Enemy->GetICAbilitySystem()->Capture();
                    TestTrue(TEXT("New monster starts full"),Health.MaxHP>0 && Health.HP==Health.MaxHP);
                    if (HP && Enemy->ShouldShowHealthBar()) TestEqual(TEXT("Visible bar starts full"),HP->GetPercent(),1.f);
                }
            }
        }
    }
    auto* FeedbackClass=LoadClass<UICCombatFeedbackWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_CombatFeedback.WBP_IC_CombatFeedback_C"));
    auto* Feedback=FeedbackClass?CreateWidget<UICCombatFeedbackWidget>(PC,FeedbackClass):nullptr;
    if(TestNotNull(TEXT("Combat feedback WBP"),Feedback)&&!Enemies.IsEmpty()&&Enemies[0])
    {
        const auto Slate=Feedback->TakeWidget();
        auto* Canvas=CastChecked<UCanvasPanel>(Feedback->GetWidgetFromName(TEXT("FeedbackCanvas")));
        auto* Enemy=Enemies[0];auto* EnemyASC=Enemy->GetICAbilitySystem();auto* PlayerASC=Player->GetICAbilitySystem();auto* AI=CastChecked<AICAIController>(Enemy->GetController());
        // This legacy unit test explicitly exercises the no-tree fallback. The authored
        // tree and all eleven production bindings are covered by IC.AI.Monsters tests.
        // 패턴 몬스터의 첫 Tick이 전용 트리를 설치하므로 초기화 후에만 폴백 검사를 시작한다.
        Enemy->Tick(.01f);
        AI->StartExecution(nullptr,nullptr);
        const auto Step=[&](double Seconds){Time->AdvanceClock(Seconds,false);EnemyASC->TickComponent(Seconds,LEVELTICK_All,nullptr);PlayerASC->TickComponent(Seconds,LEVELTICK_All,nullptr);};
        const float HPBefore=PlayerASC->Capture().HP;
        AI->Tick(.3f);Enemy->Tick(.01f);
        TestTrue(TEXT("Monster faces the player before its first attack"),
            FVector::DotProduct(Enemy->GetActorForwardVector(),(Player->GetActorLocation()-Enemy->GetActorLocation()).GetSafeNormal2D())>.999f);
        TestTrue(TEXT("Nearby player triggers a real GAS attack"),EnemyASC->GetActionID().IsValid());
        Step(.3);
        TestTrue(TEXT("Monster's GAS attack damages player"),PlayerASC->Capture().HP<HPBefore);
        TestTrue(TEXT("Actual player damage adds a floating widget"),Canvas->GetChildrenCount()>0);
        EnemyASC->CancelAction();
        // Move around a stationary monster; rotation must keep following its focus
        // even while the next attack decision is waiting for the attack interval.
        const FVector OldPlayerPosition=Player->GetActorLocation();
        Player->SetActorLocation(Enemy->GetActorLocation()+FVector(0,120,0));
        AI->UpdateControlRotation(.2f,false);
        Enemy->GetCharacterMovement()->PhysicsRotation(.2f);
        TestTrue(TEXT("Stationary monster tracks a player moving to its side"),
            FVector::DotProduct(Enemy->GetActorForwardVector(),(Player->GetActorLocation()-Enemy->GetActorLocation()).GetSafeNormal2D())>.999f);
        Player->SetActorLocation(OldPlayerPosition);
        EnemyASC->CancelAction();Step(2);
        const auto Attack=EnemyASC->RequestAction(TEXT("Attack"),NAME_None,Player);
        TestTrue(TEXT("Enemy can attack again"),Attack.bSuccess);
        Player->SetActorLocation({2000,0,100});const float FarHP=PlayerASC->Capture().HP;
        Step(.3);TestEqual(TEXT("Leaving reach before impact avoids remote damage"),PlayerASC->Capture().HP,FarHP);
        Player->SetActorLocation({10000,0,100});
        // 큰 시간 점프는 전투 시계와 AI 의사결정 주기를 건너뛴다. 실제 갱신 순서로 감지 기억과 복귀 유예를 소진한다.
        Enemy->SetActorLocation(Enemy->GetOrigin()+FVector(Enemy->GetMonsterDefinition().ReturnAcceptanceRadiusCm+400.,0,0));
        for (int32 N=0; N<150 && !Enemy->IsReturning(); ++N)
        {
            World->Tick(LEVELTICK_TimeOnly,.1f);
            Step(.1);
            AI->Tick(.1f);
        }
        if (!Enemy->IsReturning()) AddInfo(AI->GetMonsterAggroDebugText());
        TestTrue(TEXT("Player leaving detection sends monster home"),Enemy->IsReturning());
        TestFalse(TEXT("Returning monster cannot attack"),EnemyASC->RequestAction(TEXT("Attack"),NAME_None,Player).bSuccess);
        Enemy->SetActorLocation(Enemy->GetOrigin());Step(.3);AI->Tick(.3f);
        TestFalse(TEXT("Arriving at original position ends return"),Enemy->IsReturning());
        Player->SetActorLocation({0,0,100});Player->SetActorRotation(FRotator::ZeroRotator);Step(1);
        const float EnemyHP=EnemyASC->Capture().HP;
        auto PlayerAttack=PlayerASC->RequestAction(TEXT("Attack"),NAME_None,Enemy);
        TestTrue(TEXT("Player's actual equipped sword activates GAS attack"),PlayerAttack.bSuccess);
        const auto* SwordClass=D->Find<FICClassRow>(TEXT("CLS_WARRIOR_001"),R);
        if(TestNotNull(TEXT("Authored sword combo definition"),SwordClass))
            Step(SwordClass->NormalAttackStages[0].Hit.StartOffsetPlaySeconds/FMath::Max(.01,PlayerASC->Stat(EICStat::AttackSpeed))+.05);
        Enemy->Tick(.01f);
        TestTrue(TEXT("Player attack damages monster"),EnemyASC->Capture().HP<EnemyHP);
        auto* Bar=Cast<UICMonsterHealthWidget>(Enemy->HealthBar->GetUserWidgetObject());
        if(Bar){Bar->RefreshHealth();auto* HP=CastChecked<UProgressBar>(Bar->GetWidgetFromName(TEXT("BAR_MonsterHP")));TestTrue(TEXT("Head bar reflects damage"),HP->GetPercent()<1);}
        PlayerASC->CancelAction();
        const int32 GoldBefore=State->ExportState().Gold;const int32 FeedBefore=Canvas->GetChildrenCount();
        FICAttackCapture Fatal;Fatal.Magnitude=99999;
        TestTrue(TEXT("GAS killing blow applies"),EnemyASC->ApplyDamage(Fatal,PlayerASC,false,false,false,true));EnemyASC->TickComponent(.01f,LEVELTICK_All,nullptr);
        const auto Awarded=State->ExportState();const int32 Gold=Awarded.Gold-GoldBefore;
        TestTrue(TEXT("R01 baseline grants 10..15 gold"),Gold>=10&&Gold<=15);
        const int32 EssenceIndex=Enemy->GetMonsterDefinition().PetCodexIndex;
        TestTrue(TEXT("Actual monster has its own codex essence index"),EssenceIndex>=0&&EssenceIndex<55);
        const int32 Essence=Awarded.Codex.PetEssence.FindRef(EssenceIndex);
        TestTrue(TEXT("Killing the monster grants 5 matching essences"),Essence==5);
        int32 ItemKinds=0,Count=0;for(const auto& Item:Awarded.Inventory.Bag.Slots)if(!Item.IsEmpty()&&Item.ItemID==TEXT("ITM_NEW_R01_M01")){++ItemKinds;Count+=Item.Count;}
        TestTrue(TEXT("Optional single atlas material"),ItemKinds==Count && Count<=1);
        TestTrue(TEXT("Actual reward adds HUD toast"),Canvas->GetChildrenCount()>FeedBefore);
        bool FoundToast=false;for(auto* Child:Canvas->GetAllChildren())if(auto* Toast=Cast<UICRewardNoticeWidget>(Child))
        {
            FoundToast=true;
            const auto* Rows=Cast<UVerticalBox>(Toast->GetWidgetFromName(TEXT("RewardRows")));
            if (TestNotNull(TEXT("Reward toast contains its vertical icon list"),Rows))
            {
                TArray<int32> Amounts{Gold};
                if(Count) Amounts.Add(Count);
                Amounts.Add(Essence);
                TestEqual(TEXT("Toast lists only awarded resources"),Rows->GetChildrenCount(),Amounts.Num());
                for (int32 Index=0;Index<Amounts.Num();++Index)
                {
                    const auto* Entry=Cast<UUserWidget>(Rows->GetChildAt(Index));
                    const auto* Amount=Entry?Cast<UTextBlock>(Entry->GetWidgetFromName(TEXT("TXT_RewardCount"))):nullptr;
                    const auto* Art=Entry?Cast<UImage>(Entry->GetWidgetFromName(TEXT("IMG_RewardIcon"))):nullptr;
                    TestTrue(TEXT("The reward shows an icon and the actual amount"),Art&&Art->GetBrush().GetResourceObject()&&Amount&&
                        Amount->GetText().ToString()==FString::Printf(TEXT("+%d"),Amounts[Index]));
                }
            }
        }
        TestTrue(TEXT("Reward uses separate reusable WBP"),FoundToast);
        Enemy->HandleZeroHP();TestEqual(TEXT("Duplicate death cannot duplicate rewards"),State->ExportState().Gold,Awarded.Gold);
        TestEqual(TEXT("Duplicate death cannot duplicate essence"),State->ExportState().Codex.PetEssence.FindRef(EssenceIndex),Essence);
        TestTrue(TEXT("Save snapshot contains reward receipt"),Awarded.CompletedTransactionIDs.Contains(Awarded.SpawnSlots.FindChecked(Enemy->GetSpawnKey()).IncarnationID));
        for(const int32 MonsterIndex:{1,10})if(Enemies.IsValidIndex(MonsterIndex)&&Enemies[MonsterIndex])
        {
            const auto* Monster=Enemies[MonsterIndex];const auto& Definition=Monster->GetMonsterDefinition();
            const auto* Table=D->Find<FICDropTableRow>(Definition.DropTableID,R);
            if(!Table || Table->Entries.Num()!=1) {AddError(TEXT("Missing atlas drop"));continue;}
            // 고정 ID로 획득과 미획득을 각각 재현한다. 실제 드롭 확률은 변경하지 않는다.
            FGuid LootSeed;
            int32 Hits=0;
            for(int32 Roll=0;Roll<32;++Roll)
            {
                auto Candidate=Initial;auto& Slot=Candidate.SpawnSlots.Add(Monster->GetSpawnKey());Slot.SpawnerID=Spawner->ID;Slot.SlotIndex=MonsterIndex;Slot.MonsterID=Definition.ID;Slot.bDefeated=true;Slot.HP=0;Slot.MaxHP=Definition.CombatStats.MaxHP;Slot.IncarnationID=FGuid(123,456,789,Roll+1);Slot.bRewardPending=true;
                FString Reason;const bool Prepared=FICRewardService::PrepareMonsterDefeat(Candidate,Monster->GetSpawnKey(),Definition,D,Time->GetClock().PlaySecond,Reason);
                TestTrue(TEXT("Random reward transaction prepares"),Prepared);
                if(!Prepared){AddError(Reason);continue;}
                const auto Rolled=Candidate.Gold-Initial.Gold;
                TestTrue(TEXT("Gold in authored range at base luck"),Rolled>=Table->MinimumGold && Rolled<=Table->MaximumGold);
                TestEqual(TEXT("First kill essence"),Candidate.Codex.PetEssence.FindRef(Definition.PetCodexIndex),MonsterIndex==10?40:5);
                const FGuid Seed=Candidate.SpawnSlots.FindChecked(Monster->GetSpawnKey()).IncarnationID;
                const bool bExpected=FRandomStream(GetTypeHash(Seed)).FRand()<Table->Entries[0].Probability;
                int32 Quantity=0;
                for(const auto& Item:Candidate.Inventory.Bag.Slots)if(Item.ItemID==Table->Entries[0].ItemID) Quantity+=Item.Count;
                TestEqual(TEXT("Material follows seeded roll"),Quantity,bExpected?1:0);
                if(bExpected){LootSeed=Seed;++Hits;}
                const auto Once=Candidate;FICRewardService::PrepareMonsterDefeat(Candidate,Monster->GetSpawnKey(),Definition,D,Time->GetClock().PlaySecond,Reason);
                TestEqual(TEXT("Receipt makes reward retry idempotent"),Candidate.Gold,Once.Gold);
                TestEqual(TEXT("Receipt makes essence retry idempotent"),Candidate.Codex.PetEssence.FindRef(Definition.PetCodexIndex),Once.Codex.PetEssence.FindRef(Definition.PetCodexIndex));
            }
            TestTrue(TEXT("Both loot outcomes exercised"),Hits>0 && Hits<32);
            auto Full=Initial;
            Full.Codex.PetEssence.Add(Definition.PetCodexIndex,MAX_int32-1);
            for(auto& Item:Full.Inventory.Bag.Slots){Item=FPlayerItemInstance();Item.ItemID=TEXT("ITM_R01_PLANT_01");Item.InstanceID=FGuid::NewGuid();Item.Count=99;}
            auto& FullSlot=Full.SpawnSlots.Add(Monster->GetSpawnKey());FullSlot.SpawnerID=Spawner->ID;FullSlot.SlotIndex=MonsterIndex;FullSlot.MonsterID=Definition.ID;FullSlot.bDefeated=true;FullSlot.HP=0;FullSlot.MaxHP=Definition.CombatStats.MaxHP;FullSlot.IncarnationID=LootSeed;FullSlot.bRewardPending=true;
            FString OverflowReason;
            TestTrue(TEXT("A full bag does not block the kill reward transaction"),FICRewardService::PrepareMonsterDefeat(Full,Monster->GetSpawnKey(),Definition,D,Time->GetClock().PlaySecond,OverflowReason));
            TestEqual(TEXT("Loot that cannot fit remains one world drop"),Full.Drops.Num(),1);
            TestEqual(TEXT("Essence counter saturates without overflow"),Full.Codex.PetEssence.FindRef(Definition.PetCodexIndex),MAX_int32);
            if(!Full.Drops.IsEmpty())TestTrue(TEXT("Overflow retains the entire rolled quantity"),Full.Drops[0].Contents.Num()==1&&Full.Drops[0].Contents[0].Count==1 && Full.Drops[0].Contents[0].ItemID==Table->Entries[0].ItemID);
            TestTrue(TEXT("Overflow snapshot remains saveable without duplicate instance IDs"),UICWorldStateSubsystem::ValidateState(Full));
        }
    }
    if(Feedback)Feedback->ReleaseSlateResources(true);
    PC->SetPawn(nullptr);Player->ReleaseForLoad();for(auto* Enemy:Enemies)if(Enemy)Enemy->ReleaseForLoad();
    GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
