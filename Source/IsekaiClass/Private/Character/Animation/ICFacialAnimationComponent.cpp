// 캐릭터 얼굴의 눈 깜빡임과 표정 값을 처리합니다.
// 표정에 필요한 얼굴 변형을 찾고 현재 상태에 맞게 값을 갱신하거나 초기화합니다.

#include "Character/Animation/ICFacialAnimationComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "Algo/AllOf.h"
#include "Character/Animation/ICCharacterAnimInstance.h"
#include "Character/Base/ICCharacterBase.h"
#include "NPC/Character/ICNPCBase.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Animation/MorphTarget.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Life/Production/ICPlayerLifeComponent.h"
#include "HAL/PlatformTime.h"

namespace
{
const FName MouthTargets[] = {TEXT("Fcl_MTH_A"), TEXT("Fcl_MTH_I"), TEXT("Fcl_MTH_U"), TEXT("Fcl_MTH_E"), TEXT("Fcl_MTH_O")};
constexpr float BlinkClose = .055f, BlinkHold = .025f, BlinkOpen = .10f;
struct FExpressionPreset
{
    EICDialogueExpression Expression;
    const TCHAR* Suffix;
};
constexpr FExpressionPreset ExpressionPresets[] = {
    {EICDialogueExpression::Joy, TEXT("Joy")},
    {EICDialogueExpression::Smile, TEXT("Fun")},
    {EICDialogueExpression::Angry, TEXT("Angry")},
    {EICDialogueExpression::Sad, TEXT("Sorrow")},
    {EICDialogueExpression::Surprised, TEXT("Surprised")},
};

void UpdateVroidFaceLightDirection(USkeletalMeshComponent& Mesh)
{
    static const FName HeadBone(TEXT("J_Bip_C_Head"));
    // Matches the ICFaceLightDirection vector in the WorldReactive materials.
    constexpr int32 DirectionData = 24;
    const int32 HeadIndex = Mesh.GetBoneIndex(HeadBone);
    const auto* Asset = Mesh.GetSkeletalMeshAsset();
    if (!Asset || !Asset->GetRefBasesInvMatrix().IsValidIndex(HeadIndex)) return;

    // These VRoid meshes face +Y in their reference pose. Convert that direction
    // into head bone space so the material follows a nod or turn, even in close-ups.
    const FMatrix44f& RefToHead = Asset->GetRefBasesInvMatrix()[HeadIndex];
    const FVector4f BoneDirection4 = RefToHead.TransformVector(FVector3f(0.f, 1.f, 0.2f));
    const FVector BoneDirection(BoneDirection4.X, BoneDirection4.Y, BoneDirection4.Z);
    const FVector Direction = Mesh.GetBoneTransform(HeadIndex).TransformVectorNoScale(BoneDirection).GetSafeNormal();
    const auto& Data = Mesh.GetCustomPrimitiveData().Data;
    if (!Data.IsValidIndex(DirectionData + 3) ||
        !Direction.Equals(FVector(Data[DirectionData], Data[DirectionData + 1], Data[DirectionData + 2]), 0.002))
    {
        Mesh.SetCustomPrimitiveDataVector4(DirectionData, FVector4(Direction.X, Direction.Y, Direction.Z, 1.0));
    }
}

int32 MouthForCharacter(TCHAR Character)
{
    // Modern Hangul medial vowels, in Unicode order: a, ae, ya, yae, eo ... i.
    static constexpr int32 HangulMouth[] = {0,3,0,3,4,3,4,3,4,0,3,3,4,2,4,3,1,2,2,1,1};
    const uint32 Code = uint32(Character);
    if (Code >= 0xAC00 && Code <= 0xD7A3) return HangulMouth[((Code - 0xAC00) / 28) % 21];
    if (Code >= 0x314F && Code <= 0x3163) return HangulMouth[Code - 0x314F];
    switch (FChar::ToLower(Character))
    {
    case TEXT('a'): return 0;
    case TEXT('i'): case TEXT('y'): return 1;
    case TEXT('u'): return 2;
    case TEXT('e'): return 3;
    case TEXT('o'): return 4;
    default: return FChar::IsAlnum(Character) ? 0 : INDEX_NONE;
    }
}
}

UICFacialAnimationComponent::UICFacialAnimationComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UICFacialAnimationComponent::InitializeFace(USkeletalMeshComponent* Mesh)
{
    ResetFace();
    if (FaceMesh) FaceMesh->RemoveTickPrerequisiteComponent(this);
    FaceMesh = Mesh;
    BoundMesh = Mesh ? Mesh->GetSkeletalMeshAsset() : nullptr;
    BlinkTargets.Reset();
    ExpressionMorphs.Reset();
    bFaceReady = false; bSpeechReady = false;
    if (const auto* Asset = BoundMesh.Get())
    {
        if (Asset->FindMorphTarget(TEXT("Fcl_EYE_Close"))) BlinkTargets.Add(TEXT("Fcl_EYE_Close"));
        else for (FName Name : {FName(TEXT("Fcl_EYE_Close_L")), FName(TEXT("Fcl_EYE_Close_R"))})
            if (Asset->FindMorphTarget(Name)) BlinkTargets.Add(Name);
        bFaceReady = !BlinkTargets.IsEmpty();
        bSpeechReady = Cast<AICCharacterBase>(GetOwner()) != nullptr;
        for (FName Name : MouthTargets) bSpeechReady &= Asset->FindMorphTarget(Name) != nullptr;
        const TPair<const TCHAR*, EExpressionPart> Parts[] = {
            {TEXT("BRW"), EExpressionPart::Brow},
            {TEXT("EYE"), EExpressionPart::Eye},
            {TEXT("MTH"), EExpressionPart::Mouth},
        };
        for (const auto& Preset : ExpressionPresets)
            for (const auto& Part : Parts)
            {
                const FName Name(*FString::Printf(TEXT("Fcl_%s_%s"), Part.Key, Preset.Suffix));
                const auto* Morph = Asset->FindMorphTarget(Name);
                if (Morph && Morph->HasDataForLOD(0))
                    ExpressionMorphs.Add({Name, Preset.Expression, Part.Value});
            }
    }
    const bool bCanAnimate = bFaceReady || bSpeechReady || !ExpressionMorphs.IsEmpty();
    if (FaceMesh && bCanAnimate)
    {
        UpdateVroidFaceLightDirection(*FaceMesh);
        // Feed component overrides before the skeletal mesh evaluates its existing post-process graph.
        FaceMesh->AddTickPrerequisiteComponent(this);
        AddTickPrerequisiteActor(GetOwner());
    }
    BlinkRandom.Initialize(int32(FPlatformTime::Cycles()) ^ GetTypeHash(GetOwner()->GetFName()));
    BlinkWait = BlinkRandom.FRandRange(1.f, 3.f);
    SetComponentTickEnabled(bCanAnimate);
}

void UICFacialAnimationComponent::PlayDialogueLine(const FText& Line, FName SpeakerID)
{
    StopDialogue();
    const auto* Speaker = Cast<AICCharacterBase>(GetOwner());
    if (!bSpeechReady || !Speaker || SpeakerID.IsNone() || SpeakerID != Speaker->GetCharacterID()) return;
    float End = 0.f;
    for (TCHAR Character : Line.ToString())
    {
        const int32 Mouth = MouthForCharacter(Character);
        const float Duration = FChar::IsWhitespace(Character) ? .065f
            : Character == TEXT(',') || Character == TEXT(';') || Character == TEXT(':') ? .18f
            : Mouth == INDEX_NONE ? .28f : .14f;
        Speech.Add({Mouth, End, End + Duration});
        End += Duration;
    }
}

bool UICFacialAnimationComponent::IsSpeaking() const
{
    return bSpeechReady && Speech.IsValidIndex(SpeechIndex);
}

void UICFacialAnimationComponent::StopDialogue()
{
    Speech.Reset(); SpeechIndex = 0; SpeechSeconds = 0.f;
    bool bChanged = false;
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(MouthTargets); ++Index)
    {
        if (MouthWeights[Index] <= 0.f) continue;
        MouthWeights[Index] = 0.f;
        if (FaceMesh) FaceMesh->SetMorphTarget(MouthTargets[Index], 0.f);
        bChanged = true;
    }
    if (bChanged) RefreshRenderedFace();
}

void UICFacialAnimationComponent::RefreshRenderedFace()
{
    // A menu can pause before the next mesh tick.
    if (FaceMesh && FaceMesh->IsRegistered())
    {
        FaceMesh->HandleExistingParallelEvaluationTask(true, true);
        FaceMesh->RefreshBoneTransforms();
        FaceMesh->HandleExistingParallelEvaluationTask(true, true);
        FaceMesh->MarkRenderDynamicDataDirty();
    }
}

void UICFacialAnimationComponent::SetDialogueExpression(EICDialogueExpression Expression, float Strength)
{
    DialogueExpression = Expression;
    ExpressionStrength = FMath::IsFinite(Strength) ? FMath::Clamp(Strength, 0.f, 1.f) : 0.f;
}

void UICFacialAnimationComponent::ClearDialogueExpression()
{
    SetDialogueExpression(EICDialogueExpression::Neutral, 0.f);
    bool bChanged = false;
    for (auto& Morph : ExpressionMorphs)
    {
        if (Morph.Weight <= 0.f) continue;
        Morph.Weight = 0.f;
        if (FaceMesh) FaceMesh->SetMorphTarget(Morph.Name, 0.f);
        bChanged = true;
    }
    if (bChanged) RefreshRenderedFace();
}

void UICFacialAnimationComponent::UpdateExpression(float DeltaSeconds)
{
    const float Blend = 1.f - FMath::Exp(-16.f * DeltaSeconds);
    float SpeechOpening = 0.f;
    for (float Weight : MouthWeights) SpeechOpening = FMath::Max(SpeechOpening, Weight);
    for (auto& Morph : ExpressionMorphs)
    {
        const float Target = Morph.Expression == DialogueExpression ? ExpressionStrength : 0.f;
        if (Target == 0.f && Morph.Weight == 0.f) continue;
        Morph.Weight = FMath::Lerp(Morph.Weight, Target, Blend);
        if (Morph.Weight < .001f) Morph.Weight = 0.f;
        float Weight = Morph.Weight;
        if (Morph.Part == EExpressionPart::Eye) Weight *= 1.f - BlinkWeight;
        if (Morph.Part == EExpressionPart::Mouth) Weight *= 1.f - SpeechOpening;
        FaceMesh->SetMorphTarget(Morph.Name, Weight);
    }
}

void UICFacialAnimationComponent::SetBlink(float Weight)
{
    BlinkWeight = Weight;
    if (FaceMesh) for (FName Name : BlinkTargets) FaceMesh->SetMorphTarget(Name, Weight);
}

void UICFacialAnimationComponent::ResetFace()
{
    StopDialogue(); SetBlink(0.f); ClearDialogueExpression();
    BlinkSeconds = -1.f; BlinkWait = BlinkRandom.FRandRange(2.5f, 5.5f);
}

void UICFacialAnimationComponent::UpdateBlink(float DeltaSeconds)
{
    if (BlinkSeconds < 0.f)
    {
        BlinkWait -= DeltaSeconds;
        if (BlinkWait > 0.f) return;
        BlinkSeconds = 0.f;
    }
    // Preserve a visible closed-eye sample when a slow frame spans the whole blink.
    BlinkSeconds += FMath::Min(DeltaSeconds, BlinkClose + BlinkHold);
    if (BlinkSeconds >= BlinkClose + BlinkHold + BlinkOpen)
    {
        SetBlink(0.f); BlinkSeconds = -1.f; BlinkWait = BlinkRandom.FRandRange(2.5f, 5.5f);
        return;
    }
    const float Weight = BlinkSeconds < BlinkClose ? FMath::SmoothStep(0.f, BlinkClose, BlinkSeconds)
        : 1.f - FMath::SmoothStep(BlinkClose + BlinkHold, BlinkClose + BlinkHold + BlinkOpen, BlinkSeconds);
    SetBlink(Weight);
}

void UICFacialAnimationComponent::UpdateSpeech(float DeltaSeconds)
{
    if (Speech.IsEmpty() && Algo::AllOf(MouthWeights, [](float Weight) { return Weight == 0.f; })) return;
    SpeechSeconds += DeltaSeconds;
    while (Speech.IsValidIndex(SpeechIndex) && SpeechSeconds >= Speech[SpeechIndex].End) ++SpeechIndex;
    const FSpeechCue* Cue = Speech.IsValidIndex(SpeechIndex) ? &Speech[SpeechIndex] : nullptr;
    const float Progress = Cue ? (SpeechSeconds - Cue->Start) / (Cue->End - Cue->Start) : 0.f;
    // Modest opening with smooth transitions; spaces and punctuation return to a closed mouth.
    const float Opening = .65f * (.35f + .65f * FMath::Sin(PI * Progress));
    const float Blend = 1.f - FMath::Exp(-24.f * DeltaSeconds);
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(MouthTargets); ++Index)
    {
        const float Previous = MouthWeights[Index];
        MouthWeights[Index] = FMath::Lerp(Previous, Cue && Cue->Mouth == Index ? Opening : 0.f, Blend);
        if (MouthWeights[Index] < .001f) MouthWeights[Index] = 0.f;
        if (Previous > 0.f || MouthWeights[Index] > 0.f)
            FaceMesh->SetMorphTarget(MouthTargets[Index], MouthWeights[Index]);
    }
    if (!Cue && Speech.Num()) { Speech.Reset(); SpeechIndex = 0; SpeechSeconds = 0.f; }
}

void UICFacialAnimationComponent::TickComponent(float DeltaSeconds, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaSeconds, TickType, ThisTickFunction);
    if (ThisTickFunction) AdvanceDialogueFace(DeltaSeconds);
    else UpdateFace(DeltaSeconds);
}

void UICFacialAnimationComponent::AdvanceDialogueFace(float DeltaSeconds, bool bRefreshMorphTargets)
{
    if (LastFaceUpdateFrame == GFrameCounter) return;
    LastFaceUpdateFrame = GFrameCounter;
    UpdateFace(DeltaSeconds);
    if (bRefreshMorphTargets) RefreshRenderedFace();
}

void UICFacialAnimationComponent::UpdateFace(float DeltaSeconds)
{
    if (!FaceMesh) return;
    if (BoundMesh.Get() != FaceMesh->GetSkeletalMeshAsset()) { InitializeFace(FaceMesh); return; }
    // 눈과 입의 시간은 계속 진행합니다. 얼굴 조명 방향만 화면에 보이거나 대화 중일 때 계산합니다.
    const bool bTalking = IsSpeaking();
    if (bTalking || FaceMesh->WasRecentlyRendered(.25f))
    {
        // 멀리 보이는 인물의 얼굴 조명만 네 프레임에 나눕니다. 대화와 눈·입 애니메이션은 그대로 진행합니다.
        const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
        if (bTalking || !Player || ((GFrameCounter + GetUniqueID()) % 4) == 0 ||
            FVector::DistSquared(Player->GetActorLocation(), FaceMesh->GetComponentLocation()) <= FMath::Square(3000.))
            UpdateVroidFaceLightDirection(*FaceMesh);
    }
    const auto* NPC = Cast<AICNPCBase>(GetOwner());
    const auto* Character = Cast<AICCharacterBase>(GetOwner());
    const auto* Ability = Character ? Character->GetICAbilitySystem() : nullptr;
    const auto* Anim = Cast<UICCharacterAnimInstance>(FaceMesh->GetAnimInstance());
    const auto* Life = GetOwner()->FindComponentByClass<UICPlayerLifeComponent>();
    const bool bSleeping = (Anim && Anim->bSleeping) || (NPC && NPC->IsSleepingForInteraction()) || (Life && Life->IsSleeping());
    if (bSleeping || (Ability && !Ability->IsAlive()))
    { ResetFace(); return; }
    const float Step = FMath::Max(0.f, DeltaSeconds);
    if (bFaceReady) UpdateBlink(Step);
    if (bSpeechReady) UpdateSpeech(Step);
    UpdateExpression(Step);
}

void UICFacialAnimationComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    ResetFace();
    if (FaceMesh) FaceMesh->RemoveTickPrerequisiteComponent(this);
    Super::EndPlay(Reason);
}
