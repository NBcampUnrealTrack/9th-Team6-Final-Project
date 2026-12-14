// 현행 무기 목록, NPC 장착, 씨앗 획득 등 프로젝트의 중요한 연동을 확인합니다.
// 실제 데이터와 오브젝트를 불러와 표에만 있는 내용과 플레이에서 작동하는 내용을 대조합니다.

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Data/Rows/Items/ICItemRows.h"
#include "Data/Rows/Life/ICRecipeRow.h"
#include "Save/Compatibility/ICSaveDataMigration.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Engine/SkeletalMeshSocket.h"
#include "NPC/Character/ICNPCBase.h"
#include "Combat/Actors/ICWeaponActor.h"
#include "Character/Animation/ICHandGrip.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Life/World/ICLifeActor.h"
#include "Life/Production/ICLifeMasterySubsystem.h"
#include "Life/Production/ICPlayerLifeComponent.h"
#include "Animation/AnimInstance.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Core/Controller/ICPlayerController.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "UI/Map/ICMapWidget.h"

namespace
{
struct FCurrentGameFixture
{
    UGameInstance* GI=NewObject<UGameInstance>(GEngine);
    UWorld* World=nullptr;
    UICDefinitionSubsystem* Definitions=nullptr;
    UICWorldStateSubsystem* State=nullptr;
    FCurrentGameFixture()
    {
        GI->InitializeStandalone();World=GI->GetWorld();World->InitializeActorsForPlay(FURL(),false);
        Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();State=GI->GetSubsystem<UICWorldStateSubsystem>();
        FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("현재 연결 검증");Initial.FirstSkill=TEXT("SKL_NPC_R01_008");
        FICCharacterState Player;Player.CharacterId=UICWorldStateSubsystem::PlayerId();Player.Kind=EICCharacterKind::Player;
        Initial.Characters.Add(Player.CharacterId,Player);State->RestoreState(Initial);
    }
    ~FCurrentGameFixture(){GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);}
};
}

// 활성 장비와 현재 제작식의 결과를 모아 사용자 승인 목록과 비교하는 테스트입니다.
// 같은 무기 40종이 제작·장착 양쪽에 있고 옛 저장이 호환되는지 확인합니다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICApprovedWeaponRosterCheck,"IC.CurrentGame.WeaponRoster",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICApprovedWeaponRosterCheck::RunTest(const FString&)
{
    FCurrentGameFixture F;
    TSet<FName> Expected;
    for (int32 Index = 1; Index <= 10; ++Index)
    {
        for (const TCHAR* Family : {TEXT("SWORD"), TEXT("BOW"), TEXT("STAFF")})
            Expected.Add(FName(FString::Printf(TEXT("EQP_WPN_%s_%03d"), Family, Index)));
        Expected.Add(FName(FString::Printf(TEXT("EQP_NEW_WAND_%02d"), Index)));
    }
    TArray<FName> IDs;
    FICDefinitionResult Lookup;
    TSet<FName> Equippable, Craftable;
    F.Definitions->GetDefinitionIDs(EICDefinitionType::Equipment, IDs);
    for (FName ID : IDs)
    {
        const auto* Equipment = F.Definitions->Find<FICEquipmentRow>(ID, Lookup);
        if (!Equipment || Equipment->Slot != EPlayerEquipSlot::Weapon) continue;
        const auto* Item = F.Definitions->Find<FICItemRow>(Equipment->ItemID, Lookup);
        if (!TestNotNull(ID.ToString() + TEXT(" has an active item"), Item)) continue;
        TestEqual(ID.ToString() + TEXT(" resolves back to its equipment definition"), Item->EquipmentID, ID);
        TestTrue(ID.ToString() + TEXT(" has the approved world and equipment mesh"),
            !Equipment->WeaponMesh.IsNull() && Item->WorldMesh == Equipment->WeaponMesh && Item->EquipmentMesh == Equipment->WeaponMesh);
        TestTrue(ID.ToString() + TEXT(" has its own saved watercolor texture"),
            Item->Icon.ToSoftObjectPath().GetAssetName() == TEXT("T_IC_WC_Production_") + Equipment->ItemID.ToString()
            && Item->Icon.LoadSynchronous() != nullptr);
        Equippable.Add(Equipment->ItemID);
    }
    F.Definitions->GetDefinitionIDs(EICDefinitionType::Recipe, IDs);
    for (FName ID : IDs)
    {
        const auto* Recipe = F.Definitions->Find<FICRecipeRow>(ID, Lookup);
        if (!Recipe) continue;
        for (const auto& Output : Recipe->Results)
        {
            if (!Output.ItemID.ToString().StartsWith(TEXT("EQP_"))) continue;
            const auto* Item = F.Definitions->Find<FICItemRow>(Output.ItemID, Lookup);
            if (!Item || Item->EquipSlot != EPlayerEquipSlot::Weapon)
            {
                if (Output.ItemID.ToString().StartsWith(TEXT("EQP_WPN_")) ||
                    Output.ItemID.ToString().StartsWith(TEXT("EQP_NEW_")))
                    AddError(ID.ToString() + TEXT(" has a missing weapon output."));
                continue;
            }
            TestFalse(ID.ToString() + TEXT(" is the only live recipe for its weapon"), Craftable.Contains(Output.ItemID));
            Craftable.Add(Output.ItemID);
        }
    }
    TestEqual(TEXT("Only forty current weapons are equippable"), Equippable.Num(), Expected.Num());
    TestEqual(TEXT("Only forty current weapons are craftable"), Craftable.Num(), Expected.Num());
    for (const FName ID : Expected)
    {
        TestTrue(ID.ToString() + TEXT(" is craftable"), Craftable.Contains(ID));
        TestTrue(ID.ToString() + TEXT(" is equippable"), Equippable.Contains(ID));
    }
    FICWorldState Saved;
    auto& OldWand = Saved.Inventory.Bag.Slots.AddDefaulted_GetRef();
    OldWand.ItemID = TEXT("EQP_WPN_WAND_009");
    OldWand.Upgrade = 6;
    auto& OldStarter = Saved.Inventory.Equipment.AddDefaulted_GetRef();
    OldStarter.ItemID = TEXT("EQP_NEW_STAFF_01");
    ICSaveDataMigration::NormalizeInventoryIDs(Saved);
    TestEqual(TEXT("Old tier-six wand is replaced by its approved counterpart"),
        Saved.Inventory.Bag.Slots.Last().ItemID, FName(TEXT("EQP_NEW_WAND_06")));
    TestEqual(TEXT("Migrated weapon keeps its upgrade"), Saved.Inventory.Bag.Slots.Last().Upgrade, 6);
    TestEqual(TEXT("Old staff starter is replaced without discarding the equipped item"),
        Saved.Inventory.Equipment.Last().ItemID, FName(TEXT("EQP_WPN_STAFF_001")));
    return !HasAnyErrors();
}

// 현재 NPC 에셋을 실제로 생성해서 손에 붙은 무기, 올바른 손과 손가락 자세를 검사합니다.
// 표에 ID가 있다는 사실만으로 장착 성공이라고 판단하지 않는 테스트입니다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCurrentNPCWeaponsCheck,"IC.CurrentGame.NPCRegionalWeapons",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICCurrentNPCWeaponsCheck::RunTest(const FString&)
{
    FCurrentGameFixture F;TArray<FName> IDs;F.Definitions->GetDefinitionIDs(EICDefinitionType::NPC,IDs);IDs.Sort(FNameLexicalLess());
    const int32 Tiers[]={1,2,2,3,4,4,4,5,5,6,6,6,7,7,8,8,10};
    TSet<EICWeaponFamily> VisualFamilies;int32 Count=0;
    for(FName ID:IDs)
    {
        FICDefinitionResult Lookup;const auto* NPC=F.Definitions->Find<FICNPCRow>(ID,Lookup);
        if(!NPC||!NPC->bRecruitable)continue;
        const auto* Recruit=F.Definitions->Find<FICRecruitCombatRow>(NPC->RecruitCombatID,Lookup);
        if(!TestNotNull(ID.ToString()+TEXT(" recruit data"),Recruit))continue;
        FICCharacterState State;
        if(!TestTrue(ID.ToString()+TEXT(" builds a real initial state"),UICWorldStateSubsystem::BuildInitialNPCState(ID,F.Definitions,State)))continue;
        TestEqual(TEXT("Authored NPC STR is not inflated to bypass player equipment rules"),State.MainStats.STR,Recruit->InitialBaseStats.STR);
        TestEqual(TEXT("Authored NPC INT is preserved"),State.MainStats.INT,Recruit->InitialBaseStats.INT);
        if(!TestEqual(TEXT("One initial weapon"),State.Equipment.Num(),1))continue;
        const auto* Item=F.Definitions->Find<FICItemRow>(State.Equipment[0].ItemID,Lookup);
        const auto* Gear=Item?F.Definitions->Find<FICEquipmentRow>(Item->EquipmentID,Lookup):nullptr;
        if(!TestNotNull(TEXT("Initial equipment resolves through the current item row"),Gear))continue;
        const int32 Region=FCString::Atoi(*NPC->RegionID.ToString().Mid(1));
        TestTrue(TEXT("Region has an equipment tier"),Region>=1&&Region<=17);
        if(Region>=1&&Region<=17)TestEqual(ID.ToString()+TEXT(" actual atlas tier"),Gear->WeaponTier,Tiers[Region-1]);
        TestEqual(TEXT("Weapon family matches profession"),Gear->WeaponFamily,Recruit->WeaponFamily);
        TestNotNull(TEXT("Actual atlas mesh exists"),Gear->WeaponMesh.LoadSynchronous());++Count;
        {
            // This isolated world tests the real appearance pipeline, without
            // village SmartObjects/navigation required by the separate life tests.
            auto* MutableNPC=const_cast<FICNPCRow*>(NPC);
            const auto Routine=MutableNPC->ScheduleStateTree;
            MutableNPC->ScheduleStateTree.Reset();
            UClass* ActorClass=NPC->ActorClass.LoadSynchronous();
            if(!TestNotNull(TEXT("The actual NPC Blueprint loads"),ActorClass))
            {MutableNPC->ScheduleStateTree=Routine;continue;}
            auto* Actor=F.World->SpawnActor<AICNPCBase>(ActorClass);
            if(TestTrue(TEXT("NPC initializes its runtime appearance"),Actor->InitializeNPC(ID)))
            {
                auto* Weapon=Actor->EquippedWeaponActor.Get();
                if(TestNotNull(TEXT("NPC spawns a weapon actor"),Weapon))
                {
                    TestEqual(TEXT("Current equipment overrides the old Blueprint mesh"),Weapon->Visual->GetStaticMesh().Get(),Gear->WeaponMesh.LoadSynchronous());
                    TestEqual(TEXT("Weapon is attached to this NPC"),Weapon->GetAttachParentActor(),static_cast<AActor*>(Actor));
                    TestTrue(TEXT("The authored hand socket exists"),Actor->GetMesh()->DoesSocketExist(Gear->AttachSocket));
                    auto* Body = Actor->GetMesh();
                    Body->TickAnimation(.085f, false);
                    Body->RefreshBoneTransforms();
                    const FName Hand = Gear->WeaponFamily == EICWeaponFamily::Bow ? TEXT("J_Bip_L_Hand") : TEXT("J_Bip_R_Hand");
                    const FName GripSocket = Weapon->GetAttachParentSocketName();
                    const auto* Socket = Body->GetSocketByName(GripSocket);
                    TestTrue(ID.ToString() + TEXT(" uses the correct hand bone"), Socket && Socket->BoneName == Hand);
                    const FTransform Palm = Body->GetSocketTransform(GripSocket);
                    const FName Finger = Gear->WeaponFamily == EICWeaponFamily::Bow ? TEXT("J_Bip_L_Middle2") : TEXT("J_Bip_R_Middle2");
                    const double GripToFinger = FVector::Dist(Palm.GetLocation(), Body->GetSocketLocation(Finger));
                    TestTrue(FString::Printf(TEXT("%s has the grip inside the palm (%.2f cm from middle finger)"),
                        *ID.ToString(), GripToFinger), GripToFinger < 6.);
                    const int32 FingerIndex = Body->GetBoneIndex(Finger);
                    const auto GripFingers = ICHandGrip::Fingers(Body->GetSkeletalMeshAsset()->GetRefSkeleton());
                    const auto* Joint = GripFingers.FindByPredicate([FingerIndex](const auto& Entry) { return Entry.MeshIndex == FingerIndex; });
                    TestTrue(ID.ToString() + TEXT(" curls the correct fingers around the handle"), Joint &&
                        Body->GetBoneSpaceTransforms()[FingerIndex].GetRotation().AngularDistance(Joint->Closed) < .2);
                    const FTransform Visual = Weapon->Visual->GetComponentTransform();
                    const FVector Shaft = Visual.TransformVectorNoScale(Weapon->LengthAxis).GetSafeNormal();
                    TestTrue(ID.ToString() + TEXT(" seats the weapon in its hand"),
                        Weapon->GetActorLocation().Equals(Palm.GetLocation(), .1));
                    TestTrue(ID.ToString() + TEXT(" aligns the shaft with the hand"),
                        FVector::DotProduct(Shaft, Palm.GetUnitAxis(EAxis::Z)) > .98);
                    if (Gear->WeaponFamily == EICWeaponFamily::Bow)
                        TestTrue(ID.ToString() + TEXT(" faces the bowstring toward its archer"), FVector::DotProduct(
                            Visual.TransformPosition(Gear->BowStringAnchor) - Palm.GetLocation(), Palm.GetUnitAxis(EAxis::Y)) > 0.);
                    TArray<AActor*> Attached;Actor->GetAttachedActors(Attached);
                    TestEqual(TEXT("Only the selected weapon actor remains attached"),
                        Attached.FilterByPredicate([](AActor* A){return A->IsA<AICWeaponActor>();}).Num(),1);
                }
            }
            Actor->ReleaseForLoad();Actor->Destroy();MutableNPC->ScheduleStateTree=Routine;
            VisualFamilies.Add(Gear->WeaponFamily);
        }
    }
    TestEqual(TEXT("All 85 combat NPCs checked"),Count,85);
    TestEqual(TEXT("All four weapon families checked on runtime NPCs"),VisualFamilies.Num(),4);
    return !HasAnyErrors();
}

// 현행 무기를 각 플레이어 프리셋에 실제로 하나씩 장착하는 테스트입니다.
// 무기가 올바른 손과 축을 사용하고 손가락 가까이 위치하는지 확인합니다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICPlayerWeaponGripCheck, "IC.CurrentGame.PlayerWeaponGrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICPlayerWeaponGripCheck::RunTest(const FString&)
{
    FCurrentGameFixture F;
    TArray<FName> IDs;
    F.Definitions->GetDefinitionIDs(EICDefinitionType::Equipment, IDs);
    int32 Count = 0;
    for (int32 Preset = 0; Preset < 2; ++Preset)
    {
        auto* Player = F.World->SpawnActor<AICPlayerCharacter>();
        Player->InitializeState(UICWorldStateSubsystem::PlayerId());
        Player->Inventory->BindWorldState(F.State);
        Player->ApplyPreset(Preset);
        auto* Body = Player->GetMesh();
        for (const FName ID : IDs)
        {
            FICDefinitionResult Lookup;
            const auto* Gear = F.Definitions->Find<FICEquipmentRow>(ID, Lookup);
            if (!Gear || Gear->Slot != EPlayerEquipSlot::Weapon) continue;
            const FString Case = FString::Printf(TEXT("Preset %d, %s"), Preset, *Gear->ItemID.ToString());
            FICInventoryState Equipped = Player->Inventory->GetSnapshot();
            auto& Item = Equipped.Equipment[0];
            Item.ItemID = Gear->ItemID;
            Item.InstanceID = FGuid::NewGuid();
            Item.Count = 1;
            if (!TestTrue(Case + TEXT(" restores equipped"), Player->Inventory->ApplySnapshot(Equipped))) continue;
            Player->RefreshWeaponAppearance();
            Body->TickAnimation(.085f, false);
            Body->RefreshBoneTransforms();
            const auto* Weapon = Player->EquippedWeaponActor.Get();
            if (!TestNotNull(Case + TEXT(" has a held model"), Weapon)) continue;
            ++Count;

            const bool bBow = Gear->WeaponFamily == EICWeaponFamily::Bow;
            const FName Hand = bBow ? TEXT("J_Bip_L_Hand") : TEXT("J_Bip_R_Hand");
            const FName MiddleFinger = bBow ? TEXT("J_Bip_L_Middle2") : TEXT("J_Bip_R_Middle2");
            const FName SocketName = Weapon->GetAttachParentSocketName();
            const auto* Socket = Body->GetSocketByName(SocketName);
            TestTrue(Case + TEXT(" uses its correct hand"), Socket && Socket->BoneName == Hand);
            const auto Palm = Body->GetSocketTransform(SocketName);
            const double GripToFinger = FVector::Dist(Palm.GetLocation(), Body->GetSocketLocation(MiddleFinger));
            TestTrue(FString::Printf(TEXT("%s socket %s is inside the palm (%.2f cm from middle finger)"),
                *Case, *SocketName.ToString(), GripToFinger), GripToFinger < 6.);
            TestTrue(Case + TEXT(" grip is seated on that socket"),
                Weapon->GetActorLocation().Equals(Palm.GetLocation(), .1));
            const FTransform Visual = Weapon->Visual->GetComponentTransform();
            const FVector Shaft = Visual.TransformVectorNoScale(Weapon->LengthAxis).GetSafeNormal();
            TestTrue(Case + TEXT(" configured shaft follows the grip axis"),
                FVector::DotProduct(Shaft, Palm.GetUnitAxis(EAxis::Z)) > .98);
            if (bBow)
            {
                FVector ArrowRest;
                TestTrue(Case + TEXT(" has a calibrated arrow rest"), Weapon->TryGetArrowRest(ArrowRest));
                TestTrue(Case + TEXT(" string faces the inner side of the grip"),
                    FVector::DotProduct(Weapon->GetBowStringCenter() - Palm.GetLocation(), Palm.GetUnitAxis(EAxis::Y)) > 0.);
            }
            else if (Gear->ItemID == TEXT("EQP_WPN_SWORD_004") || Gear->ItemID == TEXT("EQP_WPN_SWORD_006"))
            {
                const FVector Hilt = Gear->ItemID == TEXT("EQP_WPN_SWORD_004") ? FVector(.28, 0, -6) : FVector(0, 0, -4);
                TestTrue(Case + TEXT(" measured hilt sits in the palm"),
                    Visual.TransformPosition(Hilt).Equals(Palm.GetLocation(), .1));
                TestTrue(Case + TEXT(" the blade extends past the index finger"),
                    FVector::DotProduct(Visual.TransformVectorNoScale(FVector::UpVector), Palm.GetUnitAxis(EAxis::Z)) > .98);
            }
        }
        Player->ReleaseForLoad();
        Player->Destroy();
    }
    TestEqual(TEXT("Forty weapons checked on both playable presets"), Count, 80);
    return !HasAnyErrors();
}

// 실제 벌목 동작을 남녀 프리셋에서 프레임별로 진행하는 테스트입니다.
// 도끼가 손에서 미끄러지지 않고 타격 구간에 날이 나무를 향하는지 측정합니다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICAxeStrikeCheck, "IC.CurrentGame.AxeStrike",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICAxeStrikeCheck::RunTest(const FString&)
{
    FCurrentGameFixture F;
    FICDefinitionResult Lookup;
    const auto* Work = F.Definitions->Find<FICProductionRow>(TEXT("PRD_NEW_TREE_R01"), Lookup);
    if (!TestNotNull(TEXT("Active woodcutting production"), Work)) return false;
    auto* AxeClass = Work->WorkToolClass.LoadSynchronous();
    if (!TestNotNull(TEXT("Active axe actor"), AxeClass)) return false;
    for (int32 Preset = 0; Preset < 2; ++Preset)
    {
        auto* Player = F.World->SpawnActor<AICPlayerCharacter>();
        Player->ApplyPreset(Preset);
        auto* Target = F.World->SpawnActor<AActor>();
        Target->SetRootComponent(NewObject<USceneComponent>(Target));
        Target->GetRootComponent()->RegisterComponent();
        Target->SetActorLocation(FVector(152, 0, 0));
        if (TestTrue(TEXT("Start the playable woodcutting montage"),
            Player->LifeActions->BeginWork(EICLifeActivity::Woodcutting, Work, Target)))
        {
            TArray<AActor*> Attached;
            Player->GetAttachedActors(Attached);
            auto** Held = Attached.FindByPredicate([AxeClass](auto* Actor) { return Actor->IsA(AxeClass); });
            auto* Body = Player->GetMesh();
            auto* Anim = Body->GetAnimInstance();
            if (TestTrue(TEXT("The character has a live montage and the held axe"), Held && Anim))
            {
                double LeastImpactAlignment = 1.;
                double WorstGripDistance = 0.;
                int32 ImpactFrames = 0;
                for (int32 Frame = 0; Frame < 90; ++Frame)
                {
                    Body->TickAnimation(.016f, false);
                    Body->RefreshBoneTransforms();
                    Player->LifeActions->TickComponent(.016f, LEVELTICK_All, nullptr);
                    const auto* Montage = Anim->GetCurrentActiveMontage();
                    if (!Montage) continue;
                    const float Time = Anim->Montage_GetPosition(Montage);
                    if (Time >= 1.04f && Time <= 1.17f)
                    {
                        // The mesh edge extends along -X from the shaft at these impact frames.
                        const auto* Axe = CastChecked<AICWeaponActor>(*Held);
                        const FVector Edge = -Axe->Visual->GetForwardVector();
                        const FVector ToTree = (Target->GetActorLocation() - Player->GetActorLocation()).GetSafeNormal2D();
                        LeastImpactAlignment = FMath::Min(LeastImpactAlignment, FVector::DotProduct(Edge, ToTree));
                        ++ImpactFrames;
                    }
                    const FVector Palm = Body->GetSocketLocation((*Held)->GetAttachParentSocketName());
                    WorstGripDistance = FMath::Max(WorstGripDistance, FVector::Dist((*Held)->GetActorLocation(), Palm));
                }
                TestTrue(TEXT("Sample the impact phase"), ImpactFrames >= 6);
                TestTrue(TEXT("The cutting edge faces the tree at impact"), LeastImpactAlignment > .8);
                TestTrue(TEXT("Rolling the axe keeps its shaft in the right palm"), WorstGripDistance < 1.);
                AddInfo(FString::Printf(TEXT("Axe preset %d: minimum impact edge alignment %.3f; maximum grip gap %.3f cm"),
                    Preset, LeastImpactAlignment, WorstGripDistance));
            }
            Player->LifeActions->EndWork();
        }
        Player->Destroy();
        Target->Destroy();
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCurrentGatherSeedsCheck,"IC.CurrentGame.GatherCropSeeds",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICCurrentGatherSeedsCheck::RunTest(const FString&)
{
    FCurrentGameFixture F;TArray<FName> IDs;F.Definitions->GetDefinitionIDs(EICDefinitionType::Resource,IDs);
    int32 Count=0;FICDefinitionResult Lookup;
    for(FName ID:IDs)
    {
        const auto* Resource=F.Definitions->Find<FICResourceRow>(ID,Lookup);
        if(!Resource||Resource->bDeprecated||Resource->Activity!=EICLifeActivity::Gathering)continue;
        const auto* Seed=F.Definitions->Find<FICItemRow>(Resource->RareYield.ItemID,Lookup);
        if(!Seed||Seed->CropID.IsNone())continue;
        const auto* Crop=F.Definitions->Find<FICCropRow>(Seed->CropID,Lookup);
        if(!TestNotNull(TEXT("Seed plants an existing crop"),Crop))continue;
        TestTrue(TEXT("Seed's crop yields the gathered item"),Crop->HarvestYields.ContainsByPredicate([Resource](const FICItemAmount& Y){return Resource->Yields.ContainsByPredicate([&Y](const FICItemAmount& R){return R.ItemID==Y.ItemID;});}));
        TestTrue(TEXT("Bonus seed does not replace gathered produce"),Resource->bAddRareYield);
        TestTrue(TEXT("Restored seed chance follows the previous rule"),FMath::IsNearlyEqual(Resource->RareChance,FMath::Min(1.,FMath::Max(Crop->SeedDropChance,Crop->NextGradeSeedChance)+.10),1.e-6));
        ++Count;
    }
    TestEqual(TEXT("Every current crop-gathering overlap is connected"),Count,64);
    auto* PC=F.World->SpawnActor<AICPlayerController>();auto* Player=F.World->SpawnActor<AICPlayerCharacter>();
    PC->Possess(Player);Player->InitializeState(UICWorldStateSubsystem::PlayerId());Player->Inventory->BindWorldState(F.State);
    auto* Resource=const_cast<FICResourceRow*>(F.Definitions->Find<FICResourceRow>(TEXT("RES_NEW_R01_CROP_01"),Lookup));
    if(TestNotNull(TEXT("Real village crop resource"),Resource))
    {
        const double OriginalChance=Resource->RareChance;
        for(int32 Trial=0;Trial<2;++Trial)
        {
            Resource->RareChance=Trial==0?0.:1.;
            auto* Wild=F.World->SpawnActor<AICLifeActor>();Wild->LifeType=EICDefinitionType::Resource;Wild->DefinitionID=Resource->ID;
            Wild->PointID=FName(*FString::Printf(TEXT("TEST_SEED_DROP_%d"),Trial));
            const int32 Before=Player->Inventory->CountItem(Resource->RareYield.ItemID),Produce=Player->Inventory->CountItem(Resource->Yields[0].ItemID);
            const float SPBefore = F.State->GetSnapshot(UICWorldStateSubsystem::PlayerId()).SP;
            FText Failure;TestTrue(TEXT("Real gathering completion succeeds"),Wild->CompletePlayerAction(PC,NAME_None,Failure));
            TestEqual(TEXT("Gathering wild levee wheat charges exactly four SP"),
                SPBefore - F.State->GetSnapshot(UICWorldStateSubsystem::PlayerId()).SP, 4.f);
            TestEqual(TEXT("Guaranteed and excluded seed branches pay correctly"),Player->Inventory->CountItem(Resource->RareYield.ItemID),Before+Trial);
            TestTrue(TEXT("Produce is retained in both branches"),Player->Inventory->CountItem(Resource->Yields[0].ItemID)>Produce);
            Wild->Destroy();
        }
        Resource->RareChance=OriginalChance;
    }
    const TPair<FName, double> ExpectedResourceCosts[] = {
        {TEXT("RES_NEW_R02_CROP_01"), 4.0},
        {TEXT("RES_NEW_R17_CROP_03"), 10.0},
        {TEXT("RES_R01_GATHER_07"), 0.0},
        {TEXT("RES_NEW_R01_M01"), 6.0},
        {TEXT("RES_NEW_TREE_R01"), 7.0},
    };
    for (const auto& [ResourceID, ExpectedSP] : ExpectedResourceCosts)
    {
        auto* Site = F.World->SpawnActor<AICLifeActor>();
        Site->LifeType = EICDefinitionType::Resource;
        Site->DefinitionID = ResourceID;
        Site->PointID = FName(*FString::Printf(TEXT("TEST_COST_%s"), *ResourceID.ToString()));
        const double SPBefore = F.State->GetSnapshot(UICWorldStateSubsystem::PlayerId()).SP;
        FText Failure;
        TestTrue(FString::Printf(TEXT("%s can be collected"), *ResourceID.ToString()),
            Site->CompletePlayerAction(PC, NAME_None, Failure));
        const double Spent = SPBefore - F.State->GetSnapshot(UICWorldStateSubsystem::PlayerId()).SP;
        TestTrue(FString::Printf(TEXT("%s charges %.2f SP (actual %.4f)"), *ResourceID.ToString(), ExpectedSP, Spent),
            FMath::IsNearlyEqual(Spent, ExpectedSP, 0.001));
        Site->Destroy();
    }
    const auto* FarmCrop = F.Definitions->Find<FICCropRow>(TEXT("CRP_NEW_R01_01_C"), Lookup);
    if (TestNotNull(TEXT("Cultivated levee wheat crop"), FarmCrop))
    {
        const auto* Harvest = F.Definitions->Find<FICProductionRow>(FarmCrop->HarvestProductionID, Lookup);
        if (TestNotNull(TEXT("Cultivated wheat harvest production"), Harvest))
            TestEqual(TEXT("Cultivated wheat has its original harvest cost"), Harvest->SPCost, 3.0);
    }
    auto Preview = F.State->ExportState();
    auto& Effects = Preview.Characters.FindChecked(UICWorldStateSubsystem::PlayerId()).Combat.Effects;
    auto* Mastery = F.GI->GetSubsystem<UICLifeMasterySubsystem>();
    auto& GatherDiscount = Effects.AddDefaulted_GetRef();
    GatherDiscount.EffectID = TEXT("STE_ATLAS_LIFE_BOOST_01");
    GatherDiscount.ExpiresAtPlaySecond = 10.0;
    double Cost = 4.0, Duration = 1.0;
    Mastery->ConsumeActionBonus(Preview, TEXT("gather"), 0.0, Cost, Duration);
    TestEqual(TEXT("A 20 percent discount rounds gathering's 3.2 SP charge to 3"), Cost, 3.0);

    auto& MiningDiscount = Effects.AddDefaulted_GetRef();
    MiningDiscount.EffectID = TEXT("STE_ATLAS_LIFE_BOOST_04");
    MiningDiscount.ExpiresAtPlaySecond = 10.0;
    Cost = 6.0;
    Mastery->ConsumeActionBonus(Preview, TEXT("mine"), 0.0, Cost, Duration);
    TestEqual(TEXT("A 25 percent discount keeps mining's 4.5 SP charge"), Cost, 4.5);
    Player->ReleaseForLoad();return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCurrentMinimapTerrainCheck,"IC.CurrentGame.MinimapTerrain",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICCurrentMinimapTerrainCheck::RunTest(const FString&)
{
    auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/IsekaiClass/UI/Map/DT_IC_MinimapLevelMap.DT_IC_MinimapLevelMap"));
    if(!TestNotNull(TEXT("Minimap-specific map table"),Table))return false;
    const auto* Row=Table->FindRow<FICMapRow>(TEXT("L_NewOpenWorld"),TEXT("Current terrain"));
    if(!TestNotNull(TEXT("Current actual level is mapped"),Row))return false;
    TestEqual(TEXT("World overview plus 17 regional captures"),Row->Layers.Num(),18);
    UClass* WidgetClass=LoadClass<UICMapWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_Minimap.WBP_IC_Minimap_C"));
    if(TestNotNull(TEXT("Actual minimap Blueprint loads"),WidgetClass))
        TestEqual(TEXT("Actual widget uses the new terrain table"),WidgetClass->GetDefaultObject<UICMapWidget>()->LevelMapTable.Get(),Table);
    for(int32 I=0;I<Row->Layers.Num();++I)
    {
        auto* Texture=Row->Layers[I].MapTexture.LoadSynchronous();
        if(TestNotNull(TEXT("Saved terrain source exists"),Texture))
        {
            TestEqual(TEXT("Terrain source width"),int32(Texture->Source.GetSizeX()),I==0?8192:4096);
            TestEqual(TEXT("Terrain source height"),int32(Texture->Source.GetSizeY()),I==0?5461:4096);
        }
    }
    for(int32 I=1;I<Row->Layers.Num();++I)
    {
        const auto& L=Row->Layers[I];const FVector2D Center=(L.WorldBoundsMinCm+L.WorldBoundsMaxCm)*.5;
        const int32 Pick=UICMapWidget::FindTerrainLayer(Row->Layers,Center,16250.);
        TestTrue(TEXT("Regional terrain is selected instead of the overview"),Pick>0);
        TestTrue(TEXT("Capture uses the world Y/-X axes"),L.WorldAxisU.Equals({0,1})&&L.WorldAxisV.Equals({-1,0}));
        TestNotNull(TEXT("Captured terrain texture loads"),L.MapTexture.LoadSynchronous());
    }
    TArray<FICMapLayerDefinition> Layers;
    FICMapLayerDefinition World=Row->Layers[0];World.WorldBoundsMinCm={-10000,-10000};World.WorldBoundsMaxCm={10000,10000};World.WorldCmPerUV={20000,20000};Layers.Add(World);
    auto Local=World;Local.WorldBoundsMinCm={-1000,-1000};Local.WorldBoundsMaxCm={1000,1000};Local.WorldCmPerUV={2000,2000};Layers.Add(Local);
    TestEqual(TEXT("Close view uses detailed local image"),UICMapWidget::FindTerrainLayer(Layers,{0,0},1000),1);
    TestEqual(TEXT("Crossing a tile border falls back without empty terrain"),UICMapWidget::FindTerrainLayer(Layers,{900,0},1000),0);
    TestEqual(TEXT("Zooming out beyond a tile uses the overview"),UICMapWidget::FindTerrainLayer(Layers,{0,0},4000),0);
    return !HasAnyErrors();
}
#endif
