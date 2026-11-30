#include "Debug/ICSkillPresentationSetupLibrary.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"

bool UICSkillPresentationSetupLibrary::AuthorSkillMontage(UAnimMontage* Montage, USkeletalMesh* PreviewMesh,
    const TArray<FICSkillMontageClip>& Clips, const TArray<FICSkillPresentationBeat>& Beats)
{
#if WITH_EDITOR
    if (!Montage || Clips.IsEmpty() || !Clips[0].Animation || Beats.IsEmpty()) return false;
    USkeleton* Skeleton = Clips[0].Animation->GetSkeleton();
    if (!Skeleton || !PreviewMesh || PreviewMesh->GetSkeleton()!=Skeleton) return false;

    FSlotAnimationTrack Slot;
    Slot.SlotName = TEXT("DefaultSlot");
    float Length = 0.f;
    for (const auto& Clip : Clips)
    {
        if (!Clip.Animation || Clip.Animation->GetSkeleton() != Skeleton || Clip.Duration <= 0.f
            || Clip.SourceStart < 0.f || Clip.SourceEnd <= Clip.SourceStart
            || Clip.SourceEnd > Clip.Animation->GetPlayLength() + KINDA_SMALL_NUMBER) return false;
        auto& Segment = Slot.AnimTrack.AnimSegments.AddDefaulted_GetRef();
        Segment.SetAnimReference(Clip.Animation, true);
        Segment.StartPos = Length;
        Segment.AnimStartTime = Clip.SourceStart;
        Segment.AnimEndTime = Clip.SourceEnd;
        Segment.AnimPlayRate = (Clip.SourceEnd - Clip.SourceStart) / (Clip.Duration * Clip.Animation->RateScale);
        Length += Segment.GetLength();
    }
    for (const auto& Beat : Beats)
        if (Beat.Time < 0.f || Beat.Time >= Length || Beat.Label.IsNone()) return false;

    Montage->Modify();
    Montage->SetSkeleton(Skeleton);
    Montage->SetPreviewMesh(PreviewMesh);
    Montage->RateScale = 1.f;
    Montage->BlendIn.SetBlendTime(.09f);
    Montage->BlendOut.SetBlendTime(.12f);
    Montage->SlotAnimTracks = {MoveTemp(Slot)};
    Montage->SetCompositeLength(Length);
    Montage->CompositeSections.Reset();
    Montage->AddAnimCompositeSection(TEXT("Default"), 0.f);
    Montage->Notifies.Reset();
    Montage->AnimNotifyTracks.Reset();
    Montage->AnimNotifyTracks.Emplace(TEXT("VFX and SFX"), FLinearColor(.3f, .8f, 1.f));
    for (const auto& Beat : Beats)
    {
        auto* Notify = NewObject<UICAnimNotifySkillPresentation>(Montage, NAME_None, RF_Transactional);
        Notify->Beat = Beat;
        auto& Event = Montage->Notifies.AddDefaulted_GetRef();
        Event.NotifyName = Beat.Label;
        Event.Notify = Notify;
        Event.TrackIndex = 0;
        Event.Link(Montage, Beat.Time);
        Event.Guid = FGuid::NewGuid();
    }
    Montage->SortNotifies();
    Montage->RefreshCacheData();
    Montage->MarkPackageDirty();
    return true;
#else
    return false;
#endif
}
