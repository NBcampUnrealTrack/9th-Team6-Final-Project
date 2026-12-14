// 스킬에 연결되는 애니메이션·효과 등 연출 정보를 에디터에서 구성합니다.
// 타격이나 스킬 시작 시 올바른 연출 에셋을 찾도록 데이터 연결을 맞춥니다.

#include "Debug/ICSkillPresentationSetupLibrary.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#if WITH_EDITOR
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#endif

bool UICSkillPresentationSetupLibrary::BakeSkillMotion(UAnimSequence* Output,
    USkeletalMesh* PreviewMesh, const TArray<FICSkillMontageClip>& Clips)
{
#if WITH_EDITOR
    if (!Output || !PreviewMesh || Clips.Num()<2) return false;
    USkeleton* Skeleton=PreviewMesh->GetSkeleton();
    if (!Skeleton) return false;
    const FReferenceSkeleton& Reference=Skeleton->GetReferenceSkeleton();
    const FFrameRate Rate(30,1);
    struct FPart
    {
        const IAnimationDataModel* Model=nullptr;
        TSet<FName> Tracks;
        FFrameTime Start;
        FFrameTime End;
        int32 Frames=0;
    };
    TArray<FPart> Parts;
    TSet<FName> Bones;
    int32 Total=0;
    for (const auto& Clip:Clips)
    {
        auto* Sequence=Cast<UAnimSequence>(Clip.Animation);
        if (!Sequence || Sequence==Output || Sequence->GetSkeleton()!=Skeleton
            || Clip.Duration<=0 || Clip.SourceStart<0 || Clip.SourceEnd<=Clip.SourceStart
            || Clip.SourceEnd>Sequence->GetPlayLength()+KINDA_SMALL_NUMBER) return false;
        const IAnimationDataModel* Model=Sequence->GetDataModel();
        if (!Model) return false;
        auto& Part=Parts.AddDefaulted_GetRef();
        Part.Model=Model;
        Part.Start=Model->GetFrameRate().AsFrameTime(Clip.SourceStart);
        Part.End=Model->GetFrameRate().AsFrameTime(Clip.SourceEnd);
        Part.Frames=FMath::Max(1,Rate.AsFrameTime(Clip.Duration).RoundToFrame().Value);
        TArray<FName> TrackNames;
        Model->GetBoneTrackNames(TrackNames);
        for (FName Name:TrackNames) { Part.Tracks.Add(Name); Bones.Add(Name); }
        Total+=Part.Frames;
    }
    if (Bones.IsEmpty()) return false;

    Output->Modify();
    Output->SetSkeleton(Skeleton);
    Output->SetPreviewMesh(PreviewMesh);
    Output->RateScale=1.f;
    Output->bEnableRootMotion=false;
    auto& Controller=Output->GetController();
    Controller.OpenBracket(FText::FromString(TEXT("Blend authored skill poses")),false);
    Controller.ResetModel(false);
    Controller.SetFrameRate(Rate,false);
    Controller.SetNumberOfFrames(FFrameNumber(Total),false);
    bool bWritten=true;
    for (int32 BoneIndex=0;BoneIndex<Reference.GetNum();++BoneIndex)
    {
        const FName Name=Reference.GetBoneName(BoneIndex);
        if (!Bones.Contains(Name)) continue;
        const FTransform Rest=Reference.GetRefBonePose()[BoneIndex];
        TArray<FVector3f> Translation, Scale;
        TArray<FQuat4f> Rotation;
        Translation.Reserve(Total+1);
        Scale.Reserve(Total+1);
        Rotation.Reserve(Total+1);
        FTransform PreviousPose=Rest;
        for (int32 Index=0;Index<Parts.Num();++Index)
        {
            const auto& Part=Parts[Index];
            const FTransform Beginning=Part.Tracks.Contains(Name)
                ? Part.Model->EvaluateBoneTrackTransform(Name,Part.Start,EAnimInterpolationType::Linear) : Rest;
            FTransform LastPose=PreviousPose;
            const int32 BlendFrames=Index>0 ? FMath::Min(4,Part.Frames/3) : 0;
            const int32 Count=Part.Frames+(Index==Parts.Num()-1 ? 1 : 0);
            for (int32 Frame=0;Frame<Count;++Frame)
            {
                const double SourceTime=FMath::Lerp(Part.Start.AsDecimal(),Part.End.AsDecimal(),
                    double(Frame)/Part.Frames);
                FTransform Pose=Part.Tracks.Contains(Name) ? Part.Model->EvaluateBoneTrackTransform(Name,
                    FFrameTime::FromDecimal(SourceTime),EAnimInterpolationType::Linear) : Rest;
                if (BoneIndex==0)
                {
                    // The gameplay capsule owns planar position and facing. Preserve a clip's vertical lift.
                    const FVector Base=Rest.GetTranslation();
                    Pose.SetTranslation(FVector(Base.X,Base.Y,Base.Z+Pose.GetTranslation().Z-Beginning.GetTranslation().Z));
                    Pose.SetRotation((Rest.GetRotation()*Beginning.GetRotation().Inverse()*Pose.GetRotation()).GetNormalized());
                }
                if (Frame<BlendFrames)
                {
                    const float Weight=FMath::SmoothStep(0.f,1.f,float(Frame+1)/float(BlendFrames+1));
                    FTransform Blended;
                    Blended.Blend(PreviousPose,Pose,Weight);
                    Pose=Blended;
                }
                Pose.NormalizeRotation();
                Translation.Add(FVector3f(Pose.GetTranslation()));
                Rotation.Add(FQuat4f(Pose.GetRotation()));
                Scale.Add(FVector3f(Pose.GetScale3D()));
                LastPose=Pose;
            }
            PreviousPose=LastPose;
        }
        bWritten &= Controller.AddBoneCurve(Name,false);
        bWritten &= Controller.SetBoneTrackKeys(Name,Translation,Rotation,Scale,false);
    }
    Controller.NotifyPopulated();
    Controller.CloseBracket(false);
    Output->MarkPackageDirty();
    return bWritten;
#else
    return false;
#endif
}

bool UICSkillPresentationSetupLibrary::AddBossBoneMotion(UAnimSequence* Output,
    const TArray<FICBossBoneMotion>& Motions)
{
#if WITH_EDITOR
    if (!Output || Motions.IsEmpty()) return false;
    const IAnimationDataModel* Model=Output->GetDataModel();
    if (!Model) return false;
    const int32 Frames=Model->GetNumberOfFrames();
    if (Frames<1) return false;
    TArray<FName> TrackNames;
    Model->GetBoneTrackNames(TrackNames);
    TSet<FName> Unique;
    for (const auto& Motion : Motions)
    {
        if (Motion.Bone.IsNone() || !TrackNames.Contains(Motion.Bone) || Unique.Contains(Motion.Bone)
            || Motion.Rotation.ContainsNaN() || !FMath::IsFinite(Motion.PhaseRadians)) return false;
        Unique.Add(Motion.Bone);
    }
    auto& Controller=Output->GetController();
    Controller.OpenBracket(FText::FromString(TEXT("Author boss bone motion")),false);
    bool bWritten=true;
    for (const auto& Motion : Motions)
    {
        TArray<FVector3f> Translations,Scales;
        TArray<FQuat4f> Rotations;
        Translations.Reserve(Frames+1); Scales.Reserve(Frames+1); Rotations.Reserve(Frames+1);
        for (int32 Frame=0; Frame<=Frames; ++Frame)
        {
            FTransform Pose=Model->EvaluateBoneTrackTransform(Motion.Bone,FFrameTime(Frame),EAnimInterpolationType::Linear);
            const float Alpha=float(Frame)/float(Frames);
            const float Envelope=Motion.bSingleStroke ? FMath::Sin(PI*Alpha)
                : FMath::Sin(PI*Alpha)*FMath::Sin(2.f*PI*Alpha+Motion.PhaseRadians);
            const FQuat Adjustment=(Motion.Rotation*Envelope).Quaternion();
            Pose.SetRotation((Pose.GetRotation()*Adjustment).GetNormalized());
            Translations.Add(FVector3f(Pose.GetTranslation()));
            Rotations.Add(FQuat4f(Pose.GetRotation()));
            Scales.Add(FVector3f(Pose.GetScale3D()));
        }
        bWritten &= Controller.SetBoneTrackKeys(Motion.Bone,Translations,Rotations,Scales,false);
    }
    Controller.NotifyPopulated();
    Controller.CloseBracket(false);
    Output->MarkPackageDirty();
    return bWritten;
#else
    return false;
#endif
}

bool UICSkillPresentationSetupLibrary::SetBossPreviewTime(USkeletalMeshComponent* Component, float TimeSeconds)
{
#if WITH_EDITOR
    if (!Component || !FMath::IsFinite(TimeSeconds) || TimeSeconds < 0.f) return false;
    Component->SetPosition(TimeSeconds,false);
    Component->TickAnimation(0.f,false);
    Component->RefreshBoneTransforms();
    Component->FinalizeBoneTransform();
    Component->MarkRenderTransformDirty();
    Component->MarkRenderDynamicDataDirty();
    return true;
#else
    return false;
#endif
}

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
