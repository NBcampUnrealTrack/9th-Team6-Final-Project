// 캐릭터가 장비를 실제로 잡고 보이는지 자동으로 검사합니다.
// 장착 메시의 길이와 손잡이 위치, 활의 조준·발사 동작을 실제 캐릭터나 무기로 검증합니다.

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Combat/Actors/ICWeaponActor.h"
#include "Character/Animation/ICCharacterAnimationProfile.h"
#include "Character/Animation/ICCharacterAnimInstance.h"
#include "Character/Animation/ICHandGrip.h"
#include "NPC/Character/ICNPCBase.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Core/Controller/ICPlayerController.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Debug/ICCharacterSetupLibrary.h"

namespace
{
UWorld* TestWorld()
{
    const auto Init=UWorld::InitializationValues().AllowAudioPlayback(false).CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false);
    auto* World=UWorld::CreateWorld(EWorldType::EditorPreview,false,NAME_None,nullptr,true,ERHIFeatureLevel::Num,&Init);
    return World;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICWeaponGeometryCheck,"IC.Characters.WeaponScaleAndMuzzle",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICWeaponGeometryCheck::RunTest(const FString&)
{
    auto* World=TestWorld();auto* Weapon=World->SpawnActor<AICWeaponActor>();
    Weapon->Visual->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Weapon->Visual->SetRelativeScale3D(FVector(1,1,2));
    const float Length=Weapon->GetScaledLengthCm();
    TestTrue(TEXT("Length includes mesh scale"),FMath::IsNearlyEqual(Length,200.f,1.f));
    Weapon->SetActorScale3D(FVector(2));
    TestTrue(TEXT("Length includes actor scale"),FMath::IsNearlyEqual(Weapon->GetScaledLengthCm(),Length*2,.1f));
    FVector Start,End;Weapon->GetBladeTrace(Start,End);
    TestTrue(TEXT("Trace excludes handle"),FMath::IsNearlyEqual(float(FVector::Distance(Start,End)),Length*2*(1-Weapon->HandleFraction),.1f));
    TestTrue(TEXT("Auto muzzle follows resized tip"),Weapon->GetMuzzleLocation().Equals(End,.01));
    World->DestroyWorld(false);return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICGiftTransactionCheck,"IC.Characters.GiftTransaction",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICGiftTransactionCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);GI->InitializeStandalone();auto* World=GI->GetWorld();
    auto* Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();
    auto* Staging=NewObject<UICInventoryComponent>();Staging->BeginStaging(Definitions,0);
    TestTrue(TEXT("Gift item is a valid inventory item"),Staging->AddItem(TEXT("ITM_R01_FOOD_15"),3,false));
    FICWorldState Initial;Initial.bPlayerCreated=true;Initial.PlayerName=TEXT("선물 검증");Initial.FirstSkill=TEXT("SKL_NPC_R01_002");Initial.Inventory=Staging->GetSnapshot();
    FICCharacterState PlayerState;PlayerState.CharacterId=UICWorldStateSubsystem::PlayerId();PlayerState.Kind=EICCharacterKind::Player;
    PlayerState.UnlockedSkillIDs.Add(Initial.FirstSkill);Initial.Characters.Add(PlayerState.CharacterId,PlayerState);
    TestTrue(TEXT("Initial world restored"),State->RestoreState(Initial));
    World->InitializeActorsForPlay(FURL(),false);
    auto* Player=World->SpawnActor<AICPlayerCharacter>();Player->Inventory->BindWorldState(State);Player->InitializeState(PlayerState.CharacterId);
    auto* Controller=World->SpawnActor<AICPlayerController>();Controller->Possess(Player);
    auto* NPC=World->SpawnActor<AICNPCBase>();TestTrue(TEXT("NPC definition initialized"),NPC->InitializeNPC(TEXT("NPC_R01_004")));
    if(TestNotNull(TEXT("Equipment restoration creates weapon actor after mesh is ready"),NPC->EquippedWeaponActor.Get()))
        TestEqual(TEXT("Bow attaches to configured hand socket"),NPC->EquippedWeaponActor->GetRootComponent()->GetAttachSocketName(),FName(TEXT("weapon_l")));
    NPC->SetActorLocation(Player->GetActorLocation()+FVector(100,0,0));
    TestTrue(TEXT("Preferred gift succeeds"),NPC->TryGiveGift(Controller,TEXT("ITM_R01_FOOD_15")));
    TestEqual(TEXT("Gift adds 20 affinity"),State->GetSnapshot(TEXT("NPC_R01_004")).Affinity,20);
    TestEqual(TEXT("Gift consumes exactly one item"),Player->Inventory->CountItem(TEXT("ITM_R01_FOOD_15")),2);
    State->SetAffinity(TEXT("NPC_R01_004"),480);
    TestTrue(TEXT("Gift reaches upper bound"),NPC->TryGiveGift(Controller,TEXT("ITM_R01_FOOD_15")));
    TestFalse(TEXT("No-effect gift at 500 rejected"),NPC->TryGiveGift(Controller,TEXT("ITM_R01_FOOD_15")));
    TestEqual(TEXT("Rejected gift does not consume"),Player->Inventory->CountItem(TEXT("ITM_R01_FOOD_15")),1);
    State->SetAffinity(TEXT("NPC_R01_004"),80);
    TestTrue(TEXT("Last item reaches skill threshold"),NPC->TryGiveGift(Controller,TEXT("ITM_R01_FOOD_15")));
    TestTrue(TEXT("100 affinity unlocks NPC skill"),State->GetSnapshot(PlayerState.CharacterId).UnlockedSkillIDs.Contains(TEXT("SKL_NPC_R01_004")));
    TestFalse(TEXT("Insufficient gift rejected"),NPC->TryGiveGift(Controller,TEXT("ITM_R01_FOOD_15")));
    TestEqual(TEXT("Failed gift preserves affinity"),State->GetSnapshot(TEXT("NPC_R01_004")).Affinity,100);
    Player->ReleaseForLoad();NPC->ReleaseForLoad();GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICHeroSwordGripCheck,"IC.Characters.HeroSwordGrip",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICHeroSwordGripCheck::RunTest(const FString&)
{
    auto* GI=NewObject<UGameInstance>(GEngine);
    GI->InitializeStandalone();
    auto* World=GI->GetWorld();
    World->InitializeActorsForPlay(FURL(),false);
    auto* Hero=World->SpawnActor<AICNPCBase>();
    Hero->AIControllerClass=nullptr;
    if (TestTrue(TEXT("The regional hero initializes from the NPC definition"),Hero->InitializeNPC(TEXT("NPC_R01_008"))))
    {
        auto* Weapon=Hero->EquippedWeaponActor.Get();
        if (TestNotNull(TEXT("The hero has his starting sword equipped"),Weapon))
        {
            const auto* AuthoredSword=Weapon->GetClass()->GetDefaultObject<AICWeaponActor>();
            const FName Socket(TEXT("weapon_grip_sword"));
            auto* Mesh=Hero->GetMesh();
            TestEqual(TEXT("Equipped sword follows the calibrated right hand"),Weapon->GetAttachParentSocketName(),Socket);
            TestTrue(TEXT("Sword uses the authored position, rotation and scale"),
                Weapon->Visual->GetRelativeTransform().Equals(AuthoredSword->Visual->GetRelativeTransform(),.01));
            TestTrue(TEXT("Sword preserves the authored blade axis"),Weapon->LengthAxis.Equals(AuthoredSword->LengthAxis));

            for (int32 Frame=0;Frame<12;++Frame)
            {
                Mesh->TickAnimation(.05f,false);
                Mesh->RefreshBoneTransforms();
            }
            const int32 Finger=Mesh->GetBoneIndex(TEXT("J_Bip_R_Middle2"));
            const auto GripFingers=ICHandGrip::Fingers(Mesh->GetSkeletalMeshAsset()->GetRefSkeleton());
            const auto* Joint=GripFingers.FindByPredicate([&](const auto& Bone){return Bone.MeshIndex==Finger;});
            if (TestNotNull(TEXT("The right hand rig has its middle finger grip"),Joint))
                TestTrue(TEXT("The fingers curl around the visible sword"),
                    Mesh->GetBoneSpaceTransforms()[Finger].GetRotation().AngularDistance(Joint->Closed)<.15);
            const FVector Grip=Mesh->GetSocketLocation(Socket);
            TestTrue(TEXT("The hilt stays inside the hand"),FVector::Dist(Grip,Mesh->GetSocketLocation(TEXT("J_Bip_R_Middle2")))<4.5);
            const FVector BladeDirection=Weapon->Visual->GetComponentTransform().TransformVectorNoScale(Weapon->LengthAxis).GetSafeNormal();
            const FVector GripAxis=Mesh->GetSocketTransform(Socket).GetUnitAxis(EAxis::Z);
            TestTrue(TEXT("The blade points along the grip axis toward the index finger"),
                FVector::DotProduct(BladeDirection,GripAxis)>.9);
        }
    }
    Hero->ReleaseForLoad();
    GI->Shutdown();
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICCharacterPoseCheck,"IC.Characters.NativeGraphAndProfiles",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICCharacterPoseCheck::RunTest(const FString&)
{
    auto* World=TestWorld();auto* NPC=World->SpawnActor<AICNPCBase>();auto* Component=NPC->GetMesh();
    for(int32 Index=0;Index<13;++Index)
    {
        const bool Player=Index<2;const FString ID=Player?(Index==0?TEXT("PLAYER_M"):TEXT("PLAYER_F")):FString::Printf(TEXT("NPC_R01_%03d"),Index-1);
        const FString Folder=Player?FString::Printf(TEXT("/Game/IsekaiClass/Animation/Player/Main%s"),Index==0?TEXT("Male"):TEXT("Female")):TEXT("/Game/IsekaiClass/Animation/NPC/")+ID;
        const FString MeshPath=Player?FString::Printf(TEXT("/Game/IsekaiClass/Player/SamplePlayer/%s/SK_Player_%s"),Index==0?TEXT("Male"):TEXT("Female"),Index==0?TEXT("M"):TEXT("F")):FString::Printf(TEXT("/Game/IsekaiClass/NPC/SampleNPC/R01/%s/SK_R01_%d"),*ID,Index-1);
        auto* Profile=LoadObject<UICCharacterAnimationProfile>(nullptr,*(Folder+TEXT("/DA_ANIM_")+ID));
        auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*MeshPath);
        if(!TestNotNull(*ID,Profile)||!TestNotNull(TEXT("Target mesh"),Mesh))continue;
        TestEqual(TEXT("Expected family count"),Profile->WeaponSets.Num(),Player?4:1);
        auto* Working=DuplicateObject<UICCharacterAnimationProfile>(Profile,GetTransientPackage());
        for(const auto& Pair:Profile->WeaponSets)
        {
            Working->DefaultFamily=Pair.Key;NPC->AnimationProfile=Working;
            Component->SetSkeletalMesh(Mesh);Component->SetAnimInstanceClass(UICCharacterAnimInstance::StaticClass());
            auto* Anim=Cast<UICCharacterAnimInstance>(Component->GetAnimInstance());
            if(!TestNotNull(TEXT("Native anim instance"),Anim))continue;
            for(int32 Frame=0;Frame<10;++Frame){Component->TickAnimation(.1f,false);Component->RefreshBoneTransforms();}
            TestNotNull(TEXT("Locomotion set selected"),Anim->Locomotion.Get());
            const auto& Pose=Component->GetBoneSpaceTransforms();const auto& Reference=Mesh->GetRefSkeleton();
            float Difference=0;
            for(const FName Bone:{FName(TEXT("J_Bip_L_UpperArm")),FName(TEXT("J_Bip_R_UpperArm")),FName(TEXT("J_Bip_C_Spine"))})
            {const int32 B=Reference.FindBoneIndex(Bone);if(Pose.IsValidIndex(B))Difference+=Pose[B].GetRotation().AngularDistance(Reference.GetRefBonePose()[B].GetRotation());}
            TestTrue(*(ID+TEXT(" produces an animated body pose")),Difference>.02f);
            TestNotNull(TEXT("Attack montage"),Pair.Value.Attack.Get());TestNotNull(TEXT("Skill montage"),Pair.Value.Skill.Get());TestNotNull(TEXT("Hit montage"),Pair.Value.Hit.Get());
            TestTrue(TEXT("Target montage plays in native slot graph"),Anim->Montage_Play(Pair.Value.Attack)>0);
            Anim->Montage_Stop(0);
        }
    }
    World->DestroyWorld(false);return true;
}
#if WITH_EDITOR
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICSecondaryMotionCheck,"IC.Characters.SecondaryMotionResetAndLengths",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICSecondaryMotionCheck::RunTest(const FString&)
{
    return TestTrue(TEXT("13 character meshes retain bone lengths, remain stable at rest, and reset to the current pose at 30/60/120/144 Hz"),
        UICCharacterSetupLibrary::ReviewSecondaryMotion(TEXT("Regression"),false));
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICHairDrapeCheck,"IC.Characters.HairGravityAndLowFrameRate",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FICHairDrapeCheck::RunTest(const FString&)
{
    return TestTrue(TEXT("Female rear hair falls under world gravity at 8/30/60/120 Hz without changing bone lengths"),
        UICCharacterSetupLibrary::ReviewHairDrape(TEXT("Regression")));
}
#endif
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Combat/Actors/ICWeaponActor.h"
#include "Player/Character/ICPlayerCharacter.h"
#include "Character/Animation/ICCharacterAnimationProfile.h"
#include "Character/Animation/ICCharacterAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/Rows/Items/ICItemRows.h"
#include "Engine/DataTable.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICBowStringCheck, "IC.Characters.BowStringDrawRelease", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FICBowStringCheck::RunTest(const FString&)
{
    const auto Init = UWorld::InitializationValues().AllowAudioPlayback(false).CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false);
    auto* World = UWorld::CreateWorld(EWorldType::EditorPreview, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Init);
    auto* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/IsekaiClass/Data/DataTable/Equipment/DT_IC_Equipment.DT_IC_Equipment"));
    if (!TestNotNull(TEXT("Equipment definitions"), Table)) { World->DestroyWorld(false); return false; }
    for (int32 Gender = 0; Gender < 2; ++Gender)
    {
        const FString Folder = Gender == 0 ? TEXT("Male") : TEXT("Female");
        const FString Code = Gender == 0 ? TEXT("M") : TEXT("F");
        auto* Player = World->SpawnActor<AICPlayerCharacter>();
        Player->AnimationProfile = LoadObject<UICCharacterAnimationProfile>(nullptr, *FString::Printf(TEXT("/Game/IsekaiClass/Animation/Player/Main%s/DA_ANIM_PLAYER_%s"), *Folder, *Code));
        auto* Mesh = Player->GetMesh();
        Mesh->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/IsekaiClass/Player/SamplePlayer/%s/SK_Player_%s"), *Folder, *Code)));
        Mesh->SetAnimInstanceClass(UICCharacterAnimInstance::StaticClass());
        auto* Anim = Mesh->GetAnimInstance();
        auto* Profile = Player->GetAnimationProfile();
        if (!TestNotNull(TEXT("Animation instance"), Anim) || !TestNotNull(TEXT("Player animation profile"), Profile)) continue;
        const auto* Set = Profile->FindSet(EICWeaponFamily::Bow);
        if (!TestNotNull(TEXT("Archer animation set"), Set)) continue;
        for (int32 Index = 1; Index <= 10; ++Index)
        {
            const FName ID(*FString::Printf(TEXT("EQU_WPN_BOW_%03d"), Index));
            const auto* Gear = Table->FindRow<FICEquipmentRow>(ID, TEXT("Bow presentation"));
            if (!TestNotNull(TEXT("Bow definition"), Gear)) continue;
            FActorSpawnParameters Params; Params.Owner = Player;
            auto* Bow = World->SpawnActor<AICWeaponActor>(Gear->WeaponActorClass.LoadSynchronous(), FTransform::Identity, Params);
            if (!TestNotNull(TEXT("Bow actor"), Bow)) continue;
            Bow->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("weapon_grip_bow"));
            Bow->Configure(*Gear);
            TestTrue(ID.ToString() + TEXT(" tracks the player's grip through the shot"), Bow->IsActorTickEnabled());
            const auto* Calibration = Bow->BowStrings.Find(Bow->Visual->GetStaticMesh());
            const bool bSkinnedString = Calibration && Calibration->Material;
            const FVector LocalHandle = Gear->WeaponVisualTransform.InverseTransformPosition(FVector::ZeroVector);
            auto Rest = [&]() { return Bow->Visual->GetComponentTransform().TransformPosition(Gear->BowStringAnchor); };
            auto HandleSeated = [&]() {
                return Bow->Visual->GetComponentTransform().TransformPosition(LocalHandle)
                    .Equals(Mesh->GetSocketLocation(TEXT("weapon_grip_bow")), .1);
            };
            TestTrue(TEXT("Visible handle sits in the left grip on equip"), HandleSeated());
            TArray<UAnimMontage*> Actions;
            for (const auto& Montage : Set->AttackCombo) Actions.Add(Montage.Get());
            Actions.Add(Set->Skill);
            for (auto* Montage : Actions)
            {
                TestTrue(TEXT("Archer action starts"), Anim->Montage_Play(Montage) > 0);
                // Advance the actual slot graph, including its blend-in, to the draw pose.
                for (int32 Frame = 0; Frame < 12; ++Frame) { Mesh->TickAnimation(.016f, false); Mesh->RefreshBoneTransforms(); }
                Bow->Tick(.016f);
                const FVector Fingers = (Mesh->GetSocketLocation(TEXT("J_Bip_R_Index2")) + Mesh->GetSocketLocation(TEXT("J_Bip_R_Middle2"))) * .5;
                const FVector Grip = Bow->Visual->GetComponentTransform().TransformPosition(LocalHandle);
                const FVector StringDirection = FVector::VectorPlaneProject(Rest() - Grip, Player->GetActorUpVector()).GetSafeNormal();
                TestTrue(TEXT("Drawing does not twist the bow away from the shot heading"), FVector::DotProduct(StringDirection, -Player->GetActorForwardVector()) > .999);
                TestTrue(TEXT("Bow limbs stay upright while drawing"), FVector::DotProduct(Bow->Visual->GetComponentTransform().TransformVector(Bow->LengthAxis).GetSafeNormal(), Player->GetActorUpVector()) > .91);
                TestTrue(TEXT("Shaft is inside the curled left fingers"), FVector::Distance(Grip, Mesh->GetSocketLocation(TEXT("J_Bip_L_Middle2"))) < 4.0);
                if (bSkinnedString)
                    TestTrue(TEXT("Drawn string center follows right fingers"), Bow->GetBowStringCenter().Equals(Fingers, .5));
                Bow->ReleaseBowString(); Bow->Tick(.1f);
                TestTrue(TEXT("Arrow release restores the resting string"), Bow->GetBowStringCenter().Equals(Rest(), .1));
                Bow->Tick(.016f);
                TestTrue(TEXT("The firing montage cannot redraw after release"), Bow->GetBowStringCenter().Equals(Rest(), .1));
                Anim->Montage_Stop(0);
                Anim->Montage_Play(Montage);
                for (int32 Frame = 0; Frame < 12; ++Frame) { Mesh->TickAnimation(.016f, false); Mesh->RefreshBoneTransforms(); }
                Bow->Tick(.016f);
                if (bSkinnedString)
                    TestTrue(TEXT("Replaying the same montage can draw again"), FVector::Distance(Bow->GetBowStringCenter(), Rest()) > 1.);
                Anim->Montage_Stop(0); Bow->Tick(.1f);
                for (int32 Frame = 0; Frame < 30; ++Frame) Bow->Tick(.016f);
                const FVector CarryLimb = Bow->Visual->GetComponentTransform().TransformVector(Bow->LengthAxis).GetSafeNormal();
                const FVector AcrossHand = Mesh->GetSocketLocation(TEXT("J_Bip_L_Index1")) - Mesh->GetSocketLocation(TEXT("J_Bip_L_Little1"));
                TestTrue(TEXT("Recovery aligns the handle with the curled hand"), FVector::DotProduct(CarryLimb, AcrossHand.GetSafeNormal()) > .99);
                const FVector Handle = Bow->Visual->GetComponentTransform().TransformPosition(LocalHandle);
                const FVector InnerSide = FVector::VectorPlaneProject(Player->GetActorLocation() - Handle, Player->GetActorUpVector());
                TestTrue(TEXT("Resting string faces the body"), FVector::DotProduct(FVector::VectorPlaneProject(Rest() - Handle, CarryLimb), InnerSide) > 0.);
                TestTrue(TEXT("Cancellation restores the string"), Bow->GetBowStringCenter().Equals(Rest(), .1));
            }
            Bow->Destroy();
        }
        Player->Destroy();
    }
    World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
