#include "NPC/Schedule/ICNPCScheduleLibrary.h"

const FICScheduleSegment* UICNPCScheduleLibrary::FindActiveSegment(const FICScheduleRow& Schedule, double GameMinute)
{
    if (!FMath::IsFinite(GameMinute)) return nullptr;

    const int64 Day = FMath::FloorToInt64(FMath::Max(0.0, GameMinute) / 1440.0);
    const int32 Variant = Day == 0 ? 0 : (Day % 3 + FMath::Clamp(Schedule.DayVariantOffset, 0, 2)) % 3;
    const auto& Segments = Variant == 1 && !Schedule.SegmentsB.IsEmpty() ? Schedule.SegmentsB
        : Variant == 2 && !Schedule.SegmentsC.IsEmpty() ? Schedule.SegmentsC : Schedule.Segments;
    const int32 Minute = (FMath::FloorToInt(FMath::Fmod(GameMinute, 1440.0)) + 1440) % 1440;
    return Segments.FindByPredicate([Minute](const FICScheduleSegment& Segment)
    {
        return Minute >= Segment.StartGameMinute && Minute < Segment.EndGameMinute;
    });
}

FICNPCScheduleResolution UICNPCScheduleLibrary::ResolveSchedule(const FICScheduleRow& Schedule, double GameMinute)
{
    FICNPCScheduleResolution Result;
    if (!FMath::IsFinite(GameMinute)) return Result;

    Result.GameMinuteOfDay = (FMath::FloorToInt(FMath::Fmod(GameMinute, 1440.0)) + 1440) % 1440;
    const FICScheduleSegment* Segment = FindActiveSegment(Schedule, GameMinute);
    if (!Segment) return Result;

    Result.bFound = true;
    Result.SegmentID = Segment->SegmentID;
    Result.Activity = Segment->Activity;
    Result.DepartureAnchorID = Segment->DepartureAnchorID;
    Result.DestinationAnchorID = Segment->DestinationAnchorID;
    Result.ActivityTag = Segment->ActivityTag;
    Result.StartGameMinute = Segment->StartGameMinute;
    Result.EndGameMinute = Segment->EndGameMinute;
    return Result;
}
