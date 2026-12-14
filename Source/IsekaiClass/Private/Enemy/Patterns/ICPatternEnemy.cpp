// 행동 패턴을 가진 적이 공격을 선택하고 실행하도록 합니다.
// 개별 패턴의 데이터와 실제 공격 진행 상태를 적 캐릭터에 연결합니다.

#include "Enemy/Patterns/ICPatternEnemy.h"
#include "Enemy/Patterns/ICPatternBT.h"
#include "AI/ICAIController.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Combat/GAS/ICGameplayTags.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BTCompositeNode.h"
#include "Engine/Engine.h"
#include "DrawDebugHelpers.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/DecalComponent.h"
#include "Components/CapsuleComponent.h"
#include "Data/Rows/Combat/ICSkillRows.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraSystem.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace {
void PatchLocalTree(UBTCompositeNode* Node,UBehaviorTree* Tree)
{
 if (!Node) return;
 for (auto& Service:Node->Services)
  if (Service && Service->IsA<UBTService_ICMonsterState>()) Service=NewObject<UBTService_ICPatternState>(Tree);
 for(auto& Child:Node->Children)
 {
  if(Child.ChildTask && Child.ChildTask->IsA<UBTTask_ICMonsterAttack>()) Child.ChildTask=NewObject<UBTTask_ICPatternAttack>(Tree);
  PatchLocalTree(Child.ChildComposite,Tree);
 }
}
}
AICPatternEnemy::AICPatternEnemy()
{
 TelegraphDecal=CreateDefaultSubobject<UDecalComponent>(TEXT("AttackTelegraph"));
 TelegraphDecal->SetupAttachment(GetRootComponent());
 TelegraphDecal->SetRelativeRotation(FRotator(-90,0,0));
 TelegraphDecal->SetVisibility(false);
 TelegraphMaterial=TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/IsekaiClass/Enemy/Materials/M_AttackTelegraph.M_AttackTelegraph")));
 TelegraphConeMaterial=TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/IsekaiClass/Enemy/Materials/M_AttackTelegraphCone.M_AttackTelegraphCone")));
 TelegraphRectMaterial=TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/IsekaiClass/Enemy/Materials/M_AttackTelegraphRect.M_AttackTelegraphRect")));
 // 범위 표시 데칼이 보스 자신의 몸에 투영되지 않게 한다.
 if (GetMesh()) GetMesh()->SetReceivesDecals(false);
}
void AICPatternEnemy::Tick(float DeltaSeconds)
{
 Super::Tick(DeltaSeconds);
 if (IsReturning())
 {
  CancelPatternWindup();
  ActivePattern=INDEX_NONE;
  StepIndex=0;
  NextStepAt=0;
  if (bRegionalBossProfile) RegionalScheduler.Reset();
 }
 auto* TelegraphASC=GetICAbilitySystem();
 if (bAwaitingTelegraph && (IsReturning() || !TelegraphASC || !TelegraphASC->IsAlive())) CancelPatternWindup();
 const bool bTelegraph=bAwaitingTelegraph && TelegraphASC && TelegraphASC->IsAlive();
 if (TelegraphDecal)
 {
  if (bTelegraph)
  {
   if (!TelegraphCircleMaterial) TelegraphCircleMaterial=TelegraphMaterial.LoadSynchronous();
   // 부채꼴 기술이면 부채꼴 머티리얼(반각 파라미터), 아니면 원형.
   UMaterialInterface* Wanted=TelegraphCircleMaterial;
   const bool bRect=TelegraphRectLengthCm>0;
   if (bRect)
   {
    if (!TelegraphRectLoaded) TelegraphRectLoaded=TelegraphRectMaterial.LoadSynchronous();
    if (TelegraphRectLoaded) Wanted=TelegraphRectLoaded;
   }
   else if (TelegraphConeHalfAngle>0)
   {
    if (!TelegraphConeInstance)
     if (auto* Cone=TelegraphConeMaterial.LoadSynchronous()) TelegraphConeInstance=UMaterialInstanceDynamic::Create(Cone,this);
    if (TelegraphConeInstance)
    {
     TelegraphConeInstance->SetScalarParameterValue(TEXT("IC_ConeHalfAngle"),TelegraphConeHalfAngle);
     Wanted=TelegraphConeInstance;
    }
   }
   if (TelegraphDecal->GetDecalMaterial()!=Wanted) TelegraphDecal->SetDecalMaterial(Wanted);
   FHitResult Floor;
   FCollisionQueryParams Query;Query.AddIgnoredActor(this);
   // 직사각형은 보스 앞쪽 경로의 가운데에 놓는다.
   const FVector Location=bRect?GetActorLocation()+GetActorForwardVector().GetSafeNormal2D()*TelegraphRectLengthCm*.5f:GetActorLocation();
   // 바닥(정적 지형)에 붙인다. 범위가 넓으면 경사 지형에서 가장자리가 땅속/공중으로 빠져 안 보이므로,
   // 투영 두께를 반경에 비례해 키운다(작은 범위는 기존처럼 얇게 해서 벽을 타고 오르지 않게).
   const bool bFloor=GetWorld()->LineTraceSingleByObjectType(Floor,Location+FVector(0,0,100),Location-FVector(0,0,2000),FCollisionObjectQueryParams(ECC_WorldStatic),Query);
   const float ProjectionDepth=FMath::Clamp(TelegraphRadiusCm*.35f,40.f,450.f);
   // 데칼을 아래로 눕히면(Pitch -90) 데칼 Z 축이 보스 정면, Y 축이 옆이 된다.
   TelegraphDecal->DecalSize=bRect?FVector(FMath::Clamp(TelegraphRectLengthCm*.25f,80.f,450.f),TelegraphRectHalfWidthCm,TelegraphRectLengthCm*.5f)
       :FVector(ProjectionDepth,TelegraphRadiusCm,TelegraphRadiusCm);
   TelegraphDecal->SetWorldLocation(bFloor?Floor.ImpactPoint:Location);
   // 부채꼴은 보스 정면을 향하게 돌린다(원형은 방향 무관).
   TelegraphDecal->SetWorldRotation(FRotator(-90,(TelegraphConeHalfAngle>0||bRect)?GetActorRotation().Yaw:0.,0));
   TelegraphDecal->SetVisibility(bFloor && TelegraphDecal->GetDecalMaterial()!=nullptr);
   if (TelegraphEndsAt<0 && TelegraphDecal->IsVisible())
   {
    // 지역 보스는 범위가 넓어 피할 시간이 더 필요하다.
    TelegraphEndsAt=TelegraphASC->PlaySecond()+FMath::Max(bRegionalBossProfile?.9f:.1f,TelegraphLeadSeconds);
    UE_LOG(LogTemp,Log,TEXT("[MonsterPattern.TelegraphShown] Actor=%s ReleaseAt=%.3f"),*GetName(),TelegraphEndsAt);
   }
  }
  else TelegraphDecal->SetVisibility(false);
 }
 if (!HasInitializedEnemy()) return;
 if (!bProfileLoaded)
 {
  bProfileLoaded = true;
  if (TelegraphDecal && !TelegraphDecal->GetDecalMaterial()) TelegraphDecal->SetDecalMaterial(TelegraphMaterial.LoadSynchronous());
  // 블루프린트 기본값이 덮어썼어도 런타임에 한 번 더 막는다.
  if (GetMesh()) GetMesh()->SetReceivesDecals(false);
  // The new profile is opt-in per monster ID. Existing enemies keep
  // their original profiles if the new table or a matching row is absent.
  const FString MonsterDefinitionID = GetMonsterDefinition().ID.ToString();
  const FString Prefix = TEXT("MON_R");
  const bool bRegionalID = MonsterDefinitionID.StartsWith(Prefix) && MonsterDefinitionID.EndsWith(TEXT("_BOSS_001")) &&
      MonsterDefinitionID.Len() == 16 && FCString::Atoi(*MonsterDefinitionID.Mid(5,2)) >= 1 && FCString::Atoi(*MonsterDefinitionID.Mid(5,2)) <= 17;
  if (bRegionalID && !bRegionalProfileChecked)
  {
   // An absent optional table must not be loaded again every tick.
   bRegionalProfileChecked = true;
   if (auto* RegionalTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_RegionalBossPatterns.DT_IC_RegionalBossPatterns")))
    // 지역별 별도 패턴은 선택 사항입니다. 미등록 보스는 원래 단계별 전투를 유지합니다.
    if (RegionalTable->GetRowMap().Contains(GetMonsterDefinition().ID))
    if (const auto* Regional = RegionalTable->FindRow<FICMonsterPatternProfileRow>(GetMonsterDefinition().ID, TEXT("Regional boss profile"));
        Regional && Regional->Patterns.Num() == FICRegionalBossScheduler::SkillCount)
    {
     AttackPatterns = Regional->Patterns;
     bRegionalBossProfile = true;
     bUseAttackPatterns = true;
    }
  }
  if (!bRegionalBossProfile && !bUseAttackPatterns)
  {
   // Preserve the old lazy-load behavior if a Blueprint enables patterns later.
   bProfileLoaded = false;
   return;
  }
  if (!bRegionalBossProfile && bUseAttackPatterns && PatternProfile.DataTable)
  {
   const auto* Profile = PatternProfile.GetRow<FICMonsterPatternProfileRow>(TEXT("Local monster patterns"));
   AttackPatterns = Profile ? Profile->Patterns : TArray<FICAttackPatternDefinition>();
   UE_LOG(LogTemp,Log,TEXT("[MonsterPattern.Profile] Actor=%s Row=%s Patterns=%d"),*GetName(),*PatternProfile.RowName.ToString(),AttackPatterns.Num());
  }
  if (bUseAttackPatterns) if (auto* ASC=GetICAbilitySystem())
   for (const auto& Pattern:AttackPatterns)
    for (FName SkillID:Pattern.SkillSequence)
    {
     if (SkillID.IsNone()) continue;
     FICDefinitionResult Lookup;
     const auto* Skill=ASC->Definitions()->Find<FICSkillRow>(SkillID,Lookup);
     if (!Skill) continue;
     for (const auto& Reference:{Skill->Presentation.CastVFX,Skill->Presentation.ImpactVFX})
      if (auto* System=Reference.LoadSynchronous())
      {
       PreparedPatternVFX.AddUnique(System);
#if WITH_EDITOR
       if (!System->IsReadyToRun()) { System->RequestCompile(false); System->WaitForCompilationComplete(true,false); }
#endif
      }
    }
 }
 if (!bUseAttackPatterns) return;
 auto* AI=Cast<AICAIController>(GetController());
 if (bRegionalBossProfile && AI && AI->GetAttackTarget() && !IsReturning() && !RegionalScheduler.IsActive())
 {
  TArray<FICRegionalBossSkillTiming> Timing;
  for (const auto& Pattern : AttackPatterns)
   Timing.Add({Pattern.InitialDelaySeconds, Pattern.CooldownSeconds, Pattern.MaxHPRatio});
  if (auto* ASC=GetICAbilitySystem()) RegionalScheduler.Begin(ASC->PlaySecond(), Timing);
 }
 if (!AI || LocalBehavior) return;
 auto* Original=GetMonsterDefinition().BehaviorTree.LoadSynchronous();
 if (!Original) return;
 LocalBehavior=DuplicateObject<UBehaviorTree>(Original,this);
 PatchLocalTree(LocalBehavior->RootNode,LocalBehavior);
 AI->StartExecution(nullptr,LocalBehavior);
 UE_LOG(LogTemp,Log,TEXT("[MonsterPattern.Integrated] %s"),*GetName());
}
double AICPatternEnemy::GetPatternChaseLimit() const
{
 const auto* ASC=GetICAbilitySystem();
 return FMath::Max(50.,GetMonsterDefinition().ChaseLimitCm)*(bUseAttackPatterns&&ASC&&ASC->HasRecentCombat()?FMath::Max(1.f,CombatReturnDistanceMultiplier):1.f);
}
bool AICPatternEnemy::IsOutsidePatternLeash(const FVector& Location) const
{
 const auto* ASC=GetICAbilitySystem();
 const double Radius=FMath::Max(50.,PlacedLeashRadiusCm)*(bUseAttackPatterns&&ASC&&ASC->HasRecentCombat()?FMath::Max(1.f,CombatReturnDistanceMultiplier):1.f);
 return FVector::DistSquared(Location,GetOrigin())>FMath::Square(Radius);
}
bool AICPatternEnemy::IsHeavyAttackCommitted() const
{
 const auto* ASC=GetICAbilitySystem();
 return ASC && ASC->IsAlive() && !IsReturning() && (bAwaitingTelegraph || (CommittedHeavyAction.IsValid() && ASC->GetActionID()==CommittedHeavyAction));
}
bool AICPatternEnemy::TryAttackPattern(AICCharacterBase* Target)
{
 if (!bUseAttackPatterns) return false;
 auto* ASC=GetICAbilitySystem();
 auto* AI=Cast<AICAIController>(GetController());
 if (!ASC||!AI||!Target||IsReturning()||!ASC->IsAlive()||!Target->GetICAbilitySystem()||!Target->GetICAbilitySystem()->IsAlive())
 { ActivePattern=INDEX_NONE; return false; }
    const double Now = ASC->PlaySecond();
    // 보스가 크게 휘청이는 동안은 예고·연속기를 끊고 다음 패턴을 잠시 보류한다.
    if (bRegionalBossProfile && IsHitStaggered())
    {
        CancelPatternWindup();
        if (TelegraphDecal) TelegraphDecal->SetVisibility(false);
        ActivePattern = INDEX_NONE;
        StepIndex = 0;
        AI->StopMovement();
        return true;
    }
    // GAS가 경직 중 거절할 요청은 보내지 않는다. 진행 중인 일반 연속기는 같은 단계에서 대기한다.
    // 위의 지역 보스 경직 취소 규칙은 먼저 실행해야 예고 표시가 남지 않는다.
    if (ASC->HasMatchingGameplayTag(ICTags::Staggered)) return true;
    if (ASC->GetActionID().IsValid() || Now < NextStepAt) return true;
    const auto Snapshot = ASC->Capture();
    const float HP = Snapshot.MaxHP > 0 ? Snapshot.HP / Snapshot.MaxHP : 0.f;
    const float Distance = FVector::Dist(GetActorLocation(),Target->GetActorLocation());
    if (!AttackPatterns.IsValidIndex(ActivePattern))
    {
        ActivePattern = INDEX_NONE;
        TArray<bool> RegionalEligible;
        for (int32 Index=0; Index<AttackPatterns.Num(); ++Index)
        {
            const auto& Pattern = AttackPatterns[Index];
            const bool bEligible = !(!Pattern.bEnabled || Pattern.SkillSequence.IsEmpty() || Pattern.MinHPRatio>Pattern.MaxHPRatio || Pattern.MinDistanceCm>Pattern.MaxDistanceCm
                || HP<Pattern.MinHPRatio || HP>Pattern.MaxHPRatio || Distance<Pattern.MinDistanceCm || Distance>Pattern.MaxDistanceCm
                || (!bRegionalBossProfile && Now<ReadyAt.FindRef(Index)) || (Pattern.bRequireLineOfSight&&!AI->LineOfSightTo(Target))
                || !ASC->Conditions(Pattern.Conditions,Target->GetICAbilitySystem()));
            if (bRegionalBossProfile) { RegionalEligible.Add(bEligible); continue; }
            if (!bEligible) continue;
            if (ActivePattern==INDEX_NONE || Pattern.Priority>AttackPatterns[ActivePattern].Priority) ActivePattern=Index;
        }
        if (bRegionalBossProfile)
        {
            if (!RegionalScheduler.IsActive())
            {
                TArray<FICRegionalBossSkillTiming> Timing;
                for (const auto& Pattern : AttackPatterns)
                    Timing.Add({Pattern.InitialDelaySeconds, Pattern.CooldownSeconds, Pattern.MaxHPRatio});
                RegionalScheduler.Begin(Now, Timing);
            }
            ActivePattern = RegionalScheduler.Select(Now, HP, RegionalEligible);
            if (ActivePattern != INDEX_NONE && !RegionalScheduler.Commit(ActivePattern, Now)) ActivePattern = INDEX_NONE;
        }
        StepIndex=0;
    }
    if (!AttackPatterns.IsValidIndex(ActivePattern)) return false;
    const auto& Pattern=AttackPatterns[ActivePattern];
    if (!Pattern.SkillSequence.IsValidIndex(StepIndex)) { ActivePattern=INDEX_NONE; return true; }
    const FRotator Facing=(Target->GetActorLocation()-GetActorLocation()).Rotation();
    SetActorRotation(FRotator(0,Facing.Yaw,0));
    if (GetMonsterDefinition().ID==TEXT("MON_R17_BOSS_001")) AI->SetControlRotation(FRotator(0,Facing.Yaw,0));
    const FName SkillID = Pattern.SkillSequence[StepIndex];
    AI->StopMovement();
    GetCharacterMovement()->StopMovementImmediately();
    const bool bReleasingTelegraph=bAwaitingTelegraph;
    if (bAwaitingTelegraph)
    {
        if (TelegraphEndsAt<0 || Now<TelegraphEndsAt) return true;
        bAwaitingTelegraph=false;
        TelegraphDecal->SetVisibility(false);
        TelegraphRectLengthCm=TelegraphRectHalfWidthCm=0;
        UE_LOG(LogTemp,Log,TEXT("[MonsterPattern.TelegraphRelease] Actor=%s Time=%.3f"),*GetName(),Now);
    }
    else if (!SkillID.IsNone())
    {
        FICDefinitionResult Lookup;
        // 돌진(이동 효과 + 몸통 판정) 스킬은 지역 보스에서 직사각형 경로로 미리 보여준다.
        if (const auto* Skill=ASC->Definitions()->Find<FICSkillRow>(SkillID,Lookup); Skill && bRegionalBossProfile && !TelegraphRectMaterial.IsNull())
        {
            double DashCm=0,BodyRadiusCm=0;
            for (const auto& Hit : Skill->Hits)
            {
                FICDefinitionResult EffectLookup;
                if (const auto* Effect=ASC->Definitions()->Find<FICSkillEffectRow>(Hit.EffectID,EffectLookup);
                    Effect && Effect->Kind==EICSkillEffectKind::Movement) DashCm=FMath::Max(DashCm,Effect->MovementDistanceCm);
                else if (Hit.Shape==EICHitShape::Sphere) BodyRadiusCm=FMath::Max(BodyRadiusCm,Hit.RadiusCm);
            }
            if (DashCm>0)
            {
                const double HalfWidth=FMath::Max(150.,BodyRadiusCm>0?BodyRadiusCm:GetCapsuleComponent()->GetScaledCapsuleRadius());
                TelegraphRectLengthCm=static_cast<float>(DashCm+HalfWidth);
                TelegraphRectHalfWidthCm=static_cast<float>(HalfWidth);
                TelegraphRadiusCm=TelegraphRectLengthCm*.5f;
                TelegraphConeHalfAngle=0;
                TelegraphEndsAt=-1;
                CommittedTarget=Target;
                bTelegraphNeedsTarget=Skill->TargetRules.bRequiresTarget;
                bAwaitingTelegraph=true;
                return true;
            }
        }
        if (const auto* Skill=ASC->Definitions()->Find<FICSkillRow>(SkillID,Lookup); Skill && !Skill->Hits.IsEmpty()
            && (Skill->Hits[0].Shape==EICHitShape::Sphere
                || (Skill->Hits[0].Shape==EICHitShape::Cone && bRegionalBossProfile && !TelegraphConeMaterial.IsNull())))
        {
            TelegraphRadiusCm=Skill->Hits[0].RadiusCm;
            TelegraphConeHalfAngle=Skill->Hits[0].Shape==EICHitShape::Cone?FMath::Clamp(Skill->Hits[0].ConeAngleDegrees*.5f,1.f,180.f):0.f;
            TelegraphRectLengthCm=TelegraphRectHalfWidthCm=0;
            TelegraphEndsAt=-1;
            CommittedTarget=Target;
            bTelegraphNeedsTarget=Skill->TargetRules.bRequiresTarget;
            bAwaitingTelegraph=true;
            return true;
        }
    }
    AICCharacterBase* ActionTarget=bReleasingTelegraph&&!bTelegraphNeedsTarget?nullptr:Target;
    if (bRegionalBossProfile && !SkillID.IsNone())
    {
        FICDefinitionResult Lookup;
        if (const auto* Skill=ASC->Definitions()->Find<FICSkillRow>(SkillID,Lookup); Skill && Skill->TargetRules.Target==EICCombatTarget::Self)
            ActionTarget=this;
    }
    const auto Result=ASC->RequestAction(SkillID.IsNone() ? FName(TEXT("Attack")) : FName(TEXT("Skill")),SkillID,ActionTarget);
    if (!Result.bSuccess)
    {
        if (bShowAttackLog && GEngine)
            GEngine->AddOnScreenDebugMessage(INDEX_NONE, 3.f, FColor::Orange,
                FString::Printf(TEXT("[%s] 공격 요청 실패 | 패턴: %s | 단계: %d | 공격: %s"),
                    *GetName(), *Pattern.PatternID.ToString(), StepIndex + 1,
                    SkillID.IsNone() ? TEXT("일반공격") : *SkillID.ToString()));
        UE_LOG(LogTemp,Warning,TEXT("[MonsterPattern.Rejected] Actor=%s Pattern=%s Step=%d Action=%s Skill=%s Target=%s DistanceCm=%.1f Reason=%s"),
            *GetName(), *Pattern.PatternID.ToString(), StepIndex + 1, SkillID.IsNone() ? TEXT("Attack") : TEXT("Skill"),
            *SkillID.ToString(), *GetNameSafe(ActionTarget), Distance, *Result.Reason);
        ReadyAt.Add(ActivePattern,Now+FMath::Max(1.f,Pattern.CooldownSeconds));
        ActivePattern=INDEX_NONE;
        return true;
    }
    UE_LOG(LogTemp,Log,TEXT("[MonsterPattern.Step] Pattern=%s Step=%d"),*Pattern.PatternID.ToString(),StepIndex);
    if (bReleasingTelegraph) CommittedHeavyAction=Result.ActionID;
    if (bShowAttackLog && GEngine)
        GEngine->AddOnScreenDebugMessage(INDEX_NONE, 4.f, FColor::Green,
            FString::Printf(TEXT("[%s] 공격 시작 | 패턴: %s | 단계: %d/%d | 공격: %s"),
                *GetName(), *Pattern.PatternID.ToString(), StepIndex + 1, Pattern.SkillSequence.Num(),
                SkillID.IsNone() ? TEXT("일반공격") : *SkillID.ToString()));
    NextStepAt=Now+FMath::Max(0.f,Pattern.StepIntervalSeconds);
    if (++StepIndex>=Pattern.SkillSequence.Num())
    { ReadyAt.Add(ActivePattern,Now+FMath::Max(0.f,Pattern.CooldownSeconds)); ActivePattern=INDEX_NONE; }
    return true;
}


