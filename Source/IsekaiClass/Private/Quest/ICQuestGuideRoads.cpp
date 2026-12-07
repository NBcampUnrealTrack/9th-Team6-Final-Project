#include "ICQuestGuideRoads.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "NavigationSystem.h"
#include "NavMesh/RecastNavMesh.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Components/BoxComponent.h"
#include "Misc/AutomationTest.h"
#endif

namespace ICQuestGuideRoads
{
namespace
{
    // Centimeters. Sample along the authored centerlines so players can join or leave mid-segment.
    constexpr double RoadSampleSpacing = 400.;
    constexpr double MaxRoadApproach = 3000.;
    constexpr double MaxGoalBranch = 4500.;
    constexpr double MaxBranchHeight = 450.;
    constexpr double LocalGuideDistance = 400.;
    constexpr double OffRoadCost = 4.;
    constexpr int32 MaxAttachmentQueries = 8;
    constexpr int32 MaxRouteAttempts = 4;
    constexpr TCHAR PlayMap[] = TEXT("L_NewOpenWorld");

    struct FRoadPoint
    {
        FVector Location;
        TArray<int32> Neighbors;
    };

    struct FConnector
    {
        double Length = 0.;
        TArray<FNavPathPoint> Path;
    };

    TArray<FRoadPoint> ReadRoads()
    {
        TArray<FString> Lines;
        if (GConfig) GConfig->GetArray(TEXT("IC.QuestGuideRoads.L_NewOpenWorld"), TEXT("Centerline"), Lines, GGameIni);

        TArray<FRoadPoint> Road;
        TMap<FVector, int32> Junctions;
        const auto AddPoint = [&Road](const FVector& Point) { return Road.Add({Point, {}}); };
        for (const FString& Line : Lines)
        {
            TArray<FString> Locations;
            Line.ParseIntoArray(Locations, TEXT("|"));
            int32 Previous = INDEX_NONE;
            for (const FString& Location : Locations)
            {
                FVector Point;
                if (!Point.InitFromString(Location) || Point.ContainsNaN())
                {
                    Previous = INDEX_NONE;
                    continue;
                }
                int32* Existing = Junctions.Find(Point);
                const int32 Next = Existing ? *Existing : Junctions.Add(Point, AddPoint(Point));
                if (Previous != INDEX_NONE && Previous != Next)
                {
                    const FVector From = Road[Previous].Location;
                    const int32 Steps = FMath::Max(1, FMath::CeilToInt(FVector::Distance(From, Point) / RoadSampleSpacing));
                    for (int32 Step = 1; Step <= Steps; ++Step)
                    {
                        const int32 Current = Step == Steps ? Next : AddPoint(FMath::Lerp(From, Point, double(Step) / Steps));
                        Road[Previous].Neighbors.AddUnique(Current);
                        Road[Current].Neighbors.AddUnique(Previous);
                        Previous = Current;
                    }
                }
                Previous = Next;
            }
        }
        return Road;
    }

    bool ProjectRoadPoint(const ARecastNavMesh& Mesh, const FVector& Point, FNavLocation& OnRoad)
    {
        // Keep lateral movement small so a point doesn't snap to a parallel lane or a riverbank.
        return Mesh.ProjectPoint(Point, OnRoad, FVector(175, 175, 450));
    }

    // Most distant regions have no baked NavMesh. Use collision only on surveyed
    // roads and short access legs. Stay near the surveyed height, including on bridges.
    bool TraceWalkableSegment(const APawn& Pawn, const FVector& From, const FVector& To, TArray<FNavPathPoint>& Path)
    {
        constexpr double SampleSpacing = 75.;
        const UWorld* World = Pawn.GetWorld();
        FCollisionQueryParams Query(SCENE_QUERY_STAT(QuestGuideRoadSurface), false, &Pawn);
        TArray<FNavPathPoint> Samples;
        const int32 Steps = FMath::Max(1, FMath::CeilToInt(FVector::Dist2D(From, To) / SampleSpacing));
        for (int32 Step = 0; Step <= Steps; ++Step)
        {
            const FVector At = FMath::Lerp(From, To, double(Step) / Steps);
            FHitResult Ground;
            if (!World->LineTraceSingleByObjectType(Ground, At + FVector(0, 0, 130), At - FVector(0, 0, 190),
                FCollisionObjectQueryParams(ECC_WorldStatic), Query) || Ground.ImpactNormal.Z < .68)
                return false;
            if (!Samples.IsEmpty())
            {
                const FVector Previous = Samples.Last().Location;
                FHitResult Obstacle;
                if (FMath::Abs(Previous.Z - Ground.ImpactPoint.Z) > FMath::Max(22., .75 * FVector::Dist2D(Previous, Ground.ImpactPoint))
                    || World->SweepSingleByChannel(Obstacle, Previous + FVector(0, 0, 95),
                        Ground.ImpactPoint + FVector(0, 0, 95), FQuat::Identity, ECC_Pawn,
                        FCollisionShape::MakeCapsule(28, 66), Query))
                    return false;
            }
            Samples.Emplace(Ground.ImpactPoint);
        }
        Path = MoveTemp(Samples);
        return true;
    }

    TMap<int32, FConnector> FindConnectors(const APawn& Pawn, UNavigationSystemV1* Navigation,
        const ARecastNavMesh* Mesh, const TArray<FRoadPoint>& Road, const FVector& Location,
        double MaxDistance, bool bToGoal)
    {
        TArray<int32> Nearby;
        for (int32 Index = 0; Index < Road.Num(); ++Index)
        {
            if (FMath::Abs(Road[Index].Location.Z - Location.Z) <= MaxBranchHeight
                && FVector::DistSquared(Road[Index].Location, Location) <= FMath::Square(MaxDistance))
                Nearby.Add(Index);
        }
        Nearby.StableSort([&](int32 A, int32 B)
        {
            return FVector::DistSquared(Road[A].Location, Location) < FVector::DistSquared(Road[B].Location, Location);
        });

        TMap<int32, FConnector> Connectors;
        TArray<FVector> Tried;
        for (int32 Node : Nearby)
        {
            if (Tried.Num() >= MaxAttachmentQueries) break;
            FNavLocation OnRoad, Endpoint;
            const FVector& Center = Road[Node].Location;
            const bool bUseNav = Navigation && Mesh && ProjectRoadPoint(*Mesh, Center, OnRoad)
                && Mesh->ProjectPoint(Location, Endpoint, FVector(100, 100, 200));
            const FVector RoadLocation = bUseNav ? OnRoad.Location : Center;
            if (Tried.ContainsByPredicate([&](const FVector& Other)
                { return FVector::DistSquared(Other, RoadLocation) < FMath::Square(RoadSampleSpacing); })) continue;
            Tried.Add(RoadLocation);
            if (!bUseNav)
            {
                // Ground probes are a local connection to a marked road, not a general pathfinder.
                if (FVector::DistSquared2D(Location, Center) > FMath::Square(1200.)) continue;
                FConnector Connector;
                const FVector& From = bToGoal ? Center : Location;
                const FVector& To = bToGoal ? Location : Center;
                if (!TraceWalkableSegment(Pawn, From, To, Connector.Path)) continue;
                Connector.Length = FVector::Distance(Location, Center);
                Connectors.Add(Node, MoveTemp(Connector));
                continue;
            }
            if (Endpoint.Location.Equals(OnRoad.Location, 1.))
            {
                Connectors.FindOrAdd(Node).Path.Emplace(OnRoad.Location);
                continue;
            }
            FPathFindingQuery Query(&Pawn, *Mesh, bToGoal ? OnRoad.Location : Endpoint.Location,
                bToGoal ? Endpoint.Location : OnRoad.Location);
            Query.SetAllowPartialPaths(false);
            const FPathFindingResult Result = Navigation->FindPathSync(Query);
            if (!Result.IsSuccessful() || !Result.Path.IsValid() || Result.Path->IsPartial()) continue;
            const double Length = Result.Path->GetLength();
            if (Length <= MaxDistance)
                Connectors.Add(Node, {Length, Result.Path->GetPathPoints()});
        }
        return Connectors;
    }

    struct FRoadSearch
    {
        double Cost = TNumericLimits<double>::Max();
        int32 Next = INDEX_NONE;
    };

    struct FRoadVisit
    {
        int32 Node;
        double Cost;
        bool operator<(const FRoadVisit& Other) const { return Cost < Other.Cost; }
    };

    FIntPoint RoadEdge(int32 A, int32 B)
    {
        return FIntPoint(FMath::Min(A, B), FMath::Max(A, B));
    }

    TArray<FRoadSearch> FindRoadToGoal(const TArray<FRoadPoint>& Road, const TMap<int32, FConnector>& Exits,
        const TSet<FIntPoint>& Blocked)
    {
        TArray<FRoadSearch> Search;
        Search.SetNum(Road.Num());
        TArray<FRoadVisit> Pending;
        for (const auto& Exit : Exits)
        {
            // Prefer leaving the road close to the goal, including when a straight shortcut exists.
            Search[Exit.Key].Cost = Exit.Value.Length * OffRoadCost;
            Pending.HeapPush(FRoadVisit{Exit.Key, Search[Exit.Key].Cost});
        }
        while (!Pending.IsEmpty())
        {
            FRoadVisit Visit;
            Pending.HeapPop(Visit, EAllowShrinking::No);
            if (Visit.Cost > Search[Visit.Node].Cost) continue;
            for (int32 Neighbor : Road[Visit.Node].Neighbors)
            {
                if (Blocked.Contains(RoadEdge(Visit.Node, Neighbor))) continue;
                const double Distance = FVector::Distance(Road[Visit.Node].Location, Road[Neighbor].Location);
                const double Cost = Visit.Cost + Distance;
                if (Cost >= Search[Neighbor].Cost) continue;
                Search[Neighbor] = {Cost, Visit.Node};
                Pending.HeapPush(FRoadVisit{Neighbor, Cost});
            }
        }
        return Search;
    }
bool BuildRoadRoute(const TArray<FRoadPoint>& Road, const APawn& Pawn, UNavigationSystemV1* Navigation,
    const ARecastNavMesh* Mesh, const FVector& Start, const FVector& Goal,
    double DirectLength, double VisibleDistance, TArray<FVector>& Points)
{
    if (Road.IsEmpty()) return false;
    const TMap<int32, FConnector> Exits = FindConnectors(Pawn, Navigation, Mesh, Road, Goal, MaxGoalBranch, true);
    if (Exits.IsEmpty()) return false;
    const TMap<int32, FConnector> Entrances = FindConnectors(Pawn, Navigation, Mesh, Road, Start, MaxRoadApproach, false);
    if (Entrances.IsEmpty()) return false;
    TArray<int32> Candidates;
    Entrances.GetKeys(Candidates);
    TSet<FIntPoint> Blocked;
    for (int32 Attempt = 0; Attempt < MaxRouteAttempts; ++Attempt)
    {
        const TArray<FRoadSearch> Search = FindRoadToGoal(Road, Exits, Blocked);
        const auto RouteCost = [&](int32 Node) { return Search[Node].Cost + Entrances[Node].Length * OffRoadCost; };
        Candidates.Sort([&](int32 A, int32 B)
        {
            const double CostA = RouteCost(A), CostB = RouteCost(B);
            return CostA == CostB ? A < B : CostA < CostB;
        });
        bool bFoundBlockedEdge = false;
        for (int32 Entry : Candidates)
        {
            if (Search[Entry].Next == INDEX_NONE) continue;
            int32 Exit = Entry;
            double RoadLength = 0.;
            while (Search[Exit].Next != INDEX_NONE)
            {
                const int32 Next = Search[Exit].Next;
                RoadLength += FVector::Distance(Road[Exit].Location, Road[Next].Location);
                Exit = Next;
            }
            const FConnector& Approach = Entrances[Entry];
            const FConnector& Branch = Exits[Exit];
            const double OffRoadLength = Branch.Length + Approach.Length;
            if (RoadLength < RoadSampleSpacing || (DirectLength > 0. &&
                (DirectLength <= OffRoadLength || OffRoadLength + RoadLength > DirectLength * 2.5 + RoadSampleSpacing))) continue;

            TArray<FVector> Route;
            const auto AppendPoint = [&Route](const FVector& Point)
            {
                if (Route.IsEmpty() || !Route.Last().Equals(Point, 1.)) Route.Add(Point);
            };
            for (const FNavPathPoint& Point : Approach.Path) AppendPoint(Point.Location);
            if (Route.IsEmpty()) continue;
            int32 Previous = Entry;
            double CheckedLength = Approach.Length;
            for (int32 Node = Search[Entry].Next; Node != INDEX_NONE; Node = Search[Node].Next)
            {
                const FIntPoint Edge = RoadEdge(Previous, Node);
                FNavLocation OnRoad, FromNav;
                FVector Hit;
                const bool bUseNav = Mesh && ProjectRoadPoint(*Mesh, Road[Node].Location, OnRoad)
                    && ProjectRoadPoint(*Mesh, Route.Last(), FromNav);
                TArray<FNavPathPoint> GroundPath;
                if (Blocked.Contains(Edge) || (bUseNav
                    ? ARecastNavMesh::NavMeshRaycast(Mesh, FromNav.Location, OnRoad.Location, Hit, Mesh->GetDefaultQueryFilter(), &Pawn)
                    : !TraceWalkableSegment(Pawn, Route.Last(), Road[Node].Location, GroundPath)))
                {
                    bFoundBlockedEdge |= !Blocked.Contains(Edge);
                    Blocked.Add(Edge);
                    Route.Reset();
                    break;
                }
                if (bUseNav) AppendPoint(OnRoad.Location);
                else for (const FNavPathPoint& Point : GroundPath) AppendPoint(Point.Location);
                CheckedLength += FVector::Distance(Road[Previous].Location, Road[Node].Location);
                // The pulse only shows a short stretch. Recheck the next stretch
                // when the player advances so unloaded or changed terrain is never drawn through.
                if (CheckedLength >= VisibleDistance + RoadSampleSpacing)
                {
                    Points = MoveTemp(Route);
                    return true;
                }
                Previous = Node;
            }
            if (Route.IsEmpty()) continue;
            for (const FNavPathPoint& Point : Branch.Path) AppendPoint(Point.Location);
            if (Route.Num() < 2) continue;
            Points = MoveTemp(Route);
            return true;
        }
        if (!bFoundBlockedEdge) break;
    }
    return false;
}
}

bool BuildPath(const APawn& Pawn, UNavigationSystemV1* Navigation, const ARecastNavMesh* Mesh,
    const FVector& Start, const FVector& Goal, double DirectLength, double VisibleDistance, TArray<FVector>& Points)
{
    if ((DirectLength > 0. && DirectLength <= LocalGuideDistance)
        || (UGameplayStatics::GetCurrentLevelName(&Pawn) != PlayMap
            && UGameplayStatics::GetCurrentLevelName(&Pawn) != TEXT("L_NewOpenWorld_WP"))) return false;
    static const TArray<FRoadPoint> Road = ReadRoads();
    return BuildRoadRoute(Road, Pawn, Navigation, Mesh, Start, Goal, DirectLength, VisibleDistance, Points);
}
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FICQuestGuideRoadCenterCheck, "IC.Runtime.QuestGuideRoadCenter",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FICQuestGuideRoadCenterCheck::RunTest(const FString&)
{
    using namespace ICQuestGuideRoads;
    const TArray<FRoadPoint> AuthoredRoads = ReadRoads();
    TestTrue(TEXT("The playable map has surveyed roads and junctions"), AuthoredRoads.Num() > 100
        && AuthoredRoads.ContainsByPredicate([](const FRoadPoint& Point) { return Point.Neighbors.Num() >= 3; }));

    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    APawn* Pawn = World->SpawnActor<APawn>();
    AActor* Floor = World->SpawnActor<AActor>();
    UBoxComponent* Surface = NewObject<UBoxComponent>(Floor);
    Floor->SetRootComponent(Surface);
    Surface->SetBoxExtent(FVector(5000, 5000, 25));
    Surface->SetCollisionProfileName(TEXT("BlockAll"));
    Surface->RegisterComponentWithWorld(World);
    Floor->SetActorLocation(FVector(0, 0, -25));

    const FVector Start(0, 0, 0), Corner(2200, 0, 0), Goal(2200, 2200, 0);
    const TArray<FRoadPoint> Road = {{Start, {1}}, {Corner, {0, 2}}, {Goal, {1}}};
    TArray<FVector> Route;
    TestTrue(TEXT("A surveyed road can guide across collision outside NavMesh bounds"),
        BuildRoadRoute(Road, *Pawn, nullptr, nullptr, Start, Goal, FVector::Distance(Start, Goal), 5000, Route));
    TestTrue(TEXT("The pulse follows the road bend instead of the diagonal shortcut"),
        !Route.IsEmpty() && Route.Last().Equals(Goal, 1.) && Route.ContainsByPredicate(
            [&](const FVector& Point) { return Point.Equals(Corner, 1.); }));
    Surface->SetBoxExtent(FVector(600, 600, 25));
    Route.Reset();
    TestFalse(TEXT("Without walkable floor the marked road cannot produce a pulse"),
        BuildRoadRoute(Road, *Pawn, nullptr, nullptr, Start, Goal, 0, 5000, Route));
    World->DestroyWorld(false);
    return !HasAnyErrors();
}
#endif
