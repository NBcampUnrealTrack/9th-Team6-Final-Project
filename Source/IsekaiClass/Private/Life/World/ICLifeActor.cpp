// 월드에 배치된 생활 오브젝트의 상호작용을 연결합니다.
// 자원이나 낚시 지점의 ID를 읽어 해당 생활 작업을 시작하거나 조건에 맞는 안내를 반환합니다.

#include "Life/World/ICLifeActor.h"
#include "Life/World/ICFishingCatch.h"
#include "Life/Production/ICLifeMasterySubsystem.h"
#include "Life/Production/ICLifeSkillBonuses.h"
#include "Life/Production/ICAtlasAchievementLibrary.h"
#include "Life/World/ICLifeTargetSubsystem.h"
#include "Life/Production/ICGatheringSubsystem.h"
#include "UI/Life/ICLifeWidgets.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "Core/Controller/ICPlayerController.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/TextBlock.h"
#include "Blueprint/UserWidget.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "GeometryCollection/GeometryCollectionObject.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"
#include "UI/Framework/ICText.h"
#include "Data/Text/ICTextLibrary.h"
#include "Internationalization/StringTable.h"
#include "Quest/ICQuestSubsystem.h"
#include "Misc/Crc.h"
#include "ProfilingDebugging/CsvProfiler.h"

namespace
{
void ReportCollectedActivity(UGameInstance* GI, const TArray<FICItemAmount>& Items,
    EICLifeActivity Activity, const FGuid& Receipt)
{
    auto* Quests = GI ? GI->GetSubsystem<UICQuestSubsystem>() : nullptr;
    if (!Quests) return;
    TMap<FName, int32> Counts;
    for (const auto& Item : Items) Counts.FindOrAdd(Item.ItemID) += Item.Count;
    for (const auto& Item : Counts)
    {
        const FGuid Event = FGuid::NewDeterministicGuid(Receipt.ToString() + TEXT(":collect:") + Item.Key.ToString());
        Quests->ReportObjectiveEvent(EICQuestObjectiveType::Collect, Item.Key, Item.Value,
            Event, Activity, Item.Key, NAME_None, true);
    }
}

bool PayLifeAction(UGameInstance* GI,FICWorldState& Next,const FICProductionRow* Production,FName Track,FText& Failure)
{
    if(!Production)return false;
    double Cost=Production->SPCost,Duration=Production->DurationPlaySeconds;
    if(!FMath::IsFinite(Cost)||Cost<0)return false;
    if(auto* Mastery=GI->GetSubsystem<UICLifeMasterySubsystem>())Mastery->ConsumeActionBonus(Next,Track,GI->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond,Cost,Duration);
    auto* Player=Next.Characters.Find(UICWorldStateSubsystem::PlayerId());
    if(!Player||Player->HP<=0||Player->IsDowned())return false;
    if(Player->SP<Cost){Failure=ICText::Get(TEXT("AtlasLifeNeedSP"));return false;}
    Player->SP-=Cost;return true;
}
}

AICLifeActor::AICLifeActor()
{
    Shape->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Shape->SetVisibility(false,false);Shape->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
    Shape->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);Shape->SetWorldScale3D(FVector(.6f));
    Label->SetVisibility(false);
    LifeLabel=CreateDefaultSubobject<UWidgetComponent>(TEXT("LifeLabel"));LifeLabel->SetupAttachment(Shape);
    LifeLabel->SetWidgetSpace(EWidgetSpace::Screen);LifeLabel->SetDrawSize(FVector2D(320,60));
    LifeLabel->SetRelativeLocation(FVector(0,0,220));LifeLabel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    VisualMesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMesh"));VisualMesh->SetupAttachment(Shape);
    VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);VisualMesh->SetAbsolute(false,false,true);
    AnimalMesh=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("AnimalMesh"));AnimalMesh->SetupAttachment(Shape);
    AnimalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);AnimalMesh->SetAbsolute(false,false,true);
    OreMesh=CreateDefaultSubobject<UGeometryCollectionComponent>(TEXT("OreMesh"));OreMesh->SetupAttachment(Shape);
    OreMesh->SetSimulatePhysics(false);OreMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);OreMesh->SetAbsolute(false,false,true);
}
FName AICLifeActor::PointKey() const { return PointID.IsNone()?GetFName():PointID; }
void AICLifeActor::BeginPlay()
{
    Super::BeginPlay();
    GetWorld()->GetSubsystem<UICLifeTargetSubsystem>()->Register(this);
    if(GetGameInstance())
    {
        GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->OnTimeJumped.AddUniqueDynamic(this,&ThisClass::GameTimeJumped);
        GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->OnWorldRestored.AddUniqueDynamic(this,&ThisClass::RefreshLife);
    }
    LifeLabel->SetVisibility(bShowLifeLabel);
    RefreshLife();
    if(bShowLifeLabel)
        if(auto* Type=LoadClass<UUserWidget>(nullptr,TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_LifeLabel.WBP_IC_LifeLabel_C")))
        {
            LifeLabel->SetWidgetClass(Type);LifeLabel->InitWidget();
            if(auto* Widget=LifeLabel->GetUserWidgetObject())
                if(auto* Text=Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("LifeLabelText"))))Text->SetText(GetInteractionText());
        }
    // 같은 셀에서 수백 개가 시작해도 상태 확인이 한 프레임에 몰리지 않도록 분산합니다.
    // 시작 상태는 위에서 즉시 반영하고, 이후 확인 간격은 기존 0.25초입니다.
    if (LifeType == EICDefinitionType::Resource || LifeType == EICDefinitionType::Crop)
    {
        constexpr float RefreshInterval = .25f;
        constexpr uint32 PhaseCount = 16;
        const uint32 Phase = FCrc::StrCrc32(*PointKey().ToString()) % PhaseCount;
        const float FirstDelay = RefreshInterval * (Phase + 1) / PhaseCount;
        GetWorldTimerManager().SetTimer(RefreshTimer, this, &ThisClass::RefreshScheduledLife, RefreshInterval,
            FTimerManagerTimerParameters{.bLoop = true, .bMaxOncePerFrame = true, .FirstDelay = FirstDelay});
    }
}
void AICLifeActor::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* Targets=GetWorld()->GetSubsystem<UICLifeTargetSubsystem>()) Targets->Unregister(this);
    GetWorldTimerManager().ClearTimer(RefreshTimer);
    GetWorldTimerManager().ClearTimer(TreeFallTimer);
    if(GetGameInstance())
    {
        GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->OnTimeJumped.RemoveDynamic(this,&ThisClass::GameTimeJumped);
        GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->OnWorldRestored.RemoveDynamic(this,&ThisClass::RefreshLife);
    }
    Super::EndPlay(Reason);
}
void AICLifeActor::GameTimeJumped(double From,double To){RefreshLife();}
int32 AICLifeActor::ResolveGrowthStage(const FICCropRow& Crop,double ElapsedMinutes)
{
    if(Crop.GrowthStages.IsEmpty())return INDEX_NONE;
    double Elapsed=FMath::Max(0.,ElapsedMinutes);
    for(int32 Index=0;Index<Crop.GrowthStages.Num()-1;++Index)
    {
        if(Elapsed<Crop.GrowthStages[Index].DurationGameMinutes)return Index;
        Elapsed-=Crop.GrowthStages[Index].DurationGameMinutes;
    }
    return Crop.GrowthStages.Num()-1;
}
int32 AICLifeActor::GetGrowthStage() const
{
    auto* GI=GetGameInstance();if(!GI||LifeType!=EICDefinitionType::Crop)return INDEX_NONE;
    const auto* Saved=GI->GetSubsystem<UICWorldStateSubsystem>()->GetCropAt(PointKey());
    FICDefinitionResult R;const auto* Crop=GI->GetSubsystem<UICDefinitionSubsystem>()->Find<FICCropRow>(DefinitionID,R);
    const double Now=GI->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute;
    return Saved&&Crop&&Saved->CropID==DefinitionID
        ?ResolveGrowthStage(*Crop,Now-Saved->PlantedAtGameMinute):INDEX_NONE;
}
bool AICLifeActor::IsHarvestable() const
{
    if(!GetGameInstance())return false;FICDefinitionResult R;
    const auto* Crop=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>()->Find<FICCropRow>(DefinitionID,R);
    const int32 Stage=GetGrowthStage();return Crop&&Stage==Crop->GrowthStages.Num()-1&&Crop->GrowthStages.IsValidIndex(Stage)&&Crop->GrowthStages[Stage].bHarvestable;
}
bool AICLifeActor::IsResourceAvailable() const
{
    if(!GetGameInstance()||LifeType!=EICDefinitionType::Resource)return false;
    const auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
    const auto Clock=GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock();
    if(const auto* Ready=State->GetResourceReadyAtGameMinute(PointKey()))return Clock.GameMinute>=*Ready;
    return Clock.PlaySecond>=State->GetResourceReadyAtPlaySecond(PointKey());
}
void AICLifeActor::EnsureNaturalCrop()
{
    if(!GetGameInstance()||LifeType!=EICDefinitionType::Crop||bPlantingPlot)return;FICDefinitionResult Result;
    auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();const auto* Crop=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>()->Find<FICCropRow>(DefinitionID,Result);
    if(!Crop||!Crop->bGrowsNaturally||!State->HasCreatedPlayer()||State->GetCropRecord(PointKey()))return;
    auto Next=State->ExportState();
    auto& Saved=Next.Crops.Add(PointKey());Saved.CropID=DefinitionID;Saved.OwnerCharacterID=UICWorldStateSubsystem::PlayerId();
    Saved.PlantedAtGameMinute=GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute;
    Saved.HarvestableAtGameMinute=Saved.PlantedAtGameMinute;for(const auto& Stage:Crop->GrowthStages)Saved.HarvestableAtGameMinute+=Stage.DurationGameMinutes;
    State->CommitGameplayTransaction(Next,FGuid::NewGuid());
}
FText AICLifeActor::GetInteractionText() const
{
    if(!GetGameInstance())return Super::GetInteractionText();
    if(LifeType==EICDefinitionType::Crop)
    {
        if(!GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->HasCropAt(PointKey()))
            return bPlantingPlot ? NSLOCTEXT("ICFarm","EmptyPlot","빈 밭 · 씨앗 심기") : FText::GetEmpty();
        FICDefinitionResult R;const auto* Crop=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>()->Find<FICCropRow>(DefinitionID,R);
        const int32 Stage=GetGrowthStage();if(!Crop)return Super::GetInteractionText();
        if(IsHarvestable())return ICText::FormatText(TEXT("Life_HarvestReady"),InteractionText);
        if(Stage>=0)return ICText::FormatText(TEXT("Life_Growing"),InteractionText,Stage+1,Crop->GrowthStages.Num());
    }
    return Super::GetInteractionText();
}
void AICLifeActor::RefreshScheduledLife()
{
#if WITH_EDITOR && CSV_PROFILER
    CSV_SCOPED_TIMING_STAT_GLOBAL(ICPhaseLifeRefresh);
    CSV_CUSTOM_STAT_GLOBAL(ICPhaseLifeRefreshCalls,1,ECsvCustomStatOp::Accumulate);
#endif
    // 재생 여부는 계속 확인합니다. 상태가 같으면 에셋·재질·충돌 갱신을 다시 호출하지 않습니다.
    if (LifeType == EICDefinitionType::Resource && PresentedResourceID == DefinitionID &&
        PresentedResourceAvailability.IsSet() && PresentedResourceAvailability.GetValue() == IsResourceAvailable()) return;
    RefreshLife();
}

void AICLifeActor::RefreshLife()
{
    if(!GetGameInstance())return;
    auto* D=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult R;
    if(LifeType==EICDefinitionType::Crop)
    {
        auto* State=GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>();
        if(bPlantingPlot)
        {
            const auto* Saved=State->GetCropAt(PointKey());
            DefinitionID=Saved ? Saved->CropID : NAME_None;
        }
        EnsureNaturalCrop();
        const auto* Crop=D->Find<FICCropRow>(DefinitionID,R);
        const auto* Saved=State->GetCropAt(PointKey());
        const int32 Stage=Crop&&Saved&&Saved->CropID==DefinitionID
            ? ResolveGrowthStage(*Crop,GetGameInstance()->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute-Saved->PlantedAtGameMinute)
            : INDEX_NONE;
        auto* Mesh=Crop&&Crop->GrowthStages.IsValidIndex(Stage)?Crop->GrowthStages[Stage].Mesh.LoadSynchronous():nullptr;
        if(!bPlantingPlot&&Stage==INDEX_NONE&&Crop&&!Crop->GrowthStages.IsEmpty()&&(bPreviewUnplantedCrop||Crop->bGrowsNaturally))
        {
            if(!State->GetCropRecord(PointKey()))Mesh=Crop->GrowthStages[0].Mesh.LoadSynchronous();
        }
        if(VisualMesh->GetStaticMesh()!=Mesh)VisualMesh->SetStaticMesh(Mesh);
        if(bPlantingPlot&&Mesh)
        {
            const double VisualScale = Crop->GrowthStages[Stage].WorldScale;
            const FBox Bounds = Mesh->GetBoundingBox();
            const FVector Center = Bounds.GetCenter() * VisualScale;
            const FVector Scale = Shape->GetComponentScale();
            VisualMesh->SetWorldScale3D(FVector(VisualScale));
            VisualMesh->SetRelativeLocation(FVector(-Center.X/FMath::Max(.01,Scale.X),
                -Center.Y/FMath::Max(.01,Scale.Y),
                -83.333+(PlantingGroundOffset-Bounds.Min.Z*VisualScale)/FMath::Max(.01,Scale.Z)));
        }
        VisualMesh->SetVisibility(Mesh!=nullptr);PresentedStage=Stage;
        LifeLabel->SetVisibility(bShowLifeLabel&&(bPlantingPlot||Mesh!=nullptr));
        if(Crop&&!Crop->NameKey.IsEmpty())InteractionText=FText::FromStringTable(TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Definitions.ST_IC_Definitions"),Crop->NameKey);
    }
    else if(LifeType==EICDefinitionType::Resource)
    {
        if (GetWorldTimerManager().IsTimerActive(TreeFallTimer)) return;
        const auto* Resource=D->Find<FICResourceRow>(DefinitionID,R);const bool Available=IsResourceAvailable();
        if(Resource)
        {
            auto* Mesh=Available?Resource->AvailableMesh.LoadSynchronous():Resource->DepletedMesh.LoadSynchronous();
            if(VisualMesh->GetStaticMesh()!=Mesh)VisualMesh->SetStaticMesh(Mesh);
            if(!VisualMesh->GetRelativeTransform().Equals(Resource->VisualTransform))
                VisualMesh->SetRelativeTransform(Resource->VisualTransform);
            if(auto* Collection=Resource->OreCollection.LoadSynchronous();OreMesh->GetRestCollection()!=Collection)OreMesh->SetRestCollection(Collection);
            if(auto* Material=Resource->MaterialOverride.LoadSynchronous())
            {
                if(VisualMesh->GetMaterial(0)!=Material)VisualMesh->SetMaterial(0,Material);
                for(int32 I=0;I<OreMesh->GetNumMaterials();++I)
                    if(OreMesh->GetMaterial(I)!=Material)OreMesh->SetMaterial(I,Material);
            }
            if(!Resource->NameKey.IsEmpty())InteractionText=FText::FromStringTable(TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Definitions.ST_IC_Definitions"),Resource->NameKey);
        }
        else
        {
            VisualMesh->SetStaticMesh(nullptr);
            OreMesh->SetVisibility(false);
        }
        VisualMesh->SetVisibility(VisualMesh->GetStaticMesh()!=nullptr);
        if (bBlocksPawnWhileAvailable)
        {
            if(VisualMesh->GetCollisionProfileName()!=TEXT("BlockAll"))
                VisualMesh->SetCollisionProfileName(TEXT("BlockAll"));
            const auto Collision = Available && VisualMesh->GetStaticMesh()
                ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision;
            if(VisualMesh->GetCollisionEnabled()!=Collision)VisualMesh->SetCollisionEnabled(Collision);
        }
        OreMesh->SetVisibility(Available&&!VisualMesh->GetStaticMesh()&&OreMesh->GetRestCollection()!=nullptr);
        PresentedResourceID=DefinitionID;
        PresentedResourceAvailability=Available;
    }
    if(auto* Widget=LifeLabel->GetUserWidgetObject())if(auto* Text=Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("LifeLabelText"))))Text->SetText(GetInteractionText());
}
bool AICLifeActor::CanPlantCrop(AICPlayerController* Controller,FName CropID,FText& Failure) const
{
    Failure=FText::GetEmpty();
    if(!Controller||!GetGameInstance()||Controller->GetWorld()!=GetWorld()||LifeType!=EICDefinitionType::Crop||!bPlantingPlot)
    {Failure=NSLOCTEXT("ICFarm","InvalidPlot","씨앗을 심을 수 있는 밭이 아닙니다.");return false;}
    FICDefinitionResult Result;
    const auto* Crop=GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>()->Find<FICCropRow>(CropID,Result);
    if(!Crop){Failure=NSLOCTEXT("ICFarm","InvalidCrop","심을 작물 정보를 찾을 수 없습니다.");return false;}
    if(!Crop->AllowedPlotAnchorIDs.IsEmpty()&&!Crop->AllowedPlotAnchorIDs.Contains(PointKey()))
    {Failure=NSLOCTEXT("ICFarm","PlotRestricted","이 밭에는 선택한 씨앗을 심을 수 없습니다.");return false;}
    if(GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->HasCropAt(PointKey()))
    {Failure=NSLOCTEXT("ICFarm","PlotOccupied","이미 작물이 심어진 밭입니다.");return false;}
    if(!Controller->GetInventory()||Controller->GetInventory()->CountItem(Crop->SeedItemID)<1)
    {Failure=NSLOCTEXT("ICFarm","NeedSeed","심을 씨앗이 부족합니다.");return false;}
    return true;
}
bool AICLifeActor::Plant(AICPlayerController* Controller)
{
    FText Failure;if(!CanPlantCrop(Controller,DefinitionID,Failure))return false;
    auto* GI=GetGameInstance();auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult R;
    const auto* Crop=D->Find<FICCropRow>(DefinitionID,R);if(!Crop||!State->FlushParticipants())return false;
    if(State->HasCropAt(PointKey()))return false;
    auto Next=State->ExportState();
    auto* Staging=NewObject<UICInventoryComponent>();Staging->BeginStaging(D,Next.Job);
    if(!Staging->ApplySnapshot(Next.Inventory)||!Staging->Consume(Crop->SeedItemID,1))return false;
    if(!PayLifeAction(GI,Next,D->Find<FICProductionRow>(Crop->PlantingProductionID,R),TEXT("farm"),Failure))return false;
    auto& Planted=Next.Crops.Add(PointKey(),FICCropState{});Planted.CropID=DefinitionID;Planted.OwnerCharacterID=UICWorldStateSubsystem::PlayerId();
    Planted.PlantedAtGameMinute=GI->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute;
    Planted.HarvestableAtGameMinute=Planted.PlantedAtGameMinute;
    for(const auto& Stage:Crop->GrowthStages)Planted.HarvestableAtGameMinute+=Stage.DurationGameMinutes;
    Next.Inventory=Staging->GetSnapshot();const bool Success=State->CommitGameplayTransaction(Next,FGuid::NewGuid());RefreshLife();return Success;
}
bool AICLifeActor::TryInteract_Implementation(AICPlayerController* Controller)
{
    if(!Controller||!GetGameInstance())return false;
    if(LifeType==EICDefinitionType::FishingPoint)return false; // The controller resolves the aimed landing before starting fishing.
    if(LifeType==EICDefinitionType::Crop&&bPlantingPlot&&!GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>()->HasCropAt(PointKey()))return UICSeedPickerWidget::Open(Controller,this);
    return GetGameInstance()->GetSubsystem<UICGatheringSubsystem>()->StartGather(this,Controller);
}
namespace
{
void FishingSurface(const UStaticMeshComponent* Surface,FVector& Center,FVector& Normal)
{
    const FBox Bounds=Surface->GetStaticMesh()->GetBoundingBox();
    const FVector Local=FVector(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Max.Z);
    Center=Surface->GetComponentTransform().TransformPosition(Local);Normal=Surface->GetUpVector();
}
bool InsideFishingSurface(const UStaticMeshComponent* Surface,const FVector& Point)
{
    const FBox Bounds=Surface->GetStaticMesh()->GetBoundingBox();
    const FVector Local=Surface->GetComponentTransform().InverseTransformPosition(Point);
    FVector Center,Normal;FishingSurface(Surface,Center,Normal);
    return Local.X>=Bounds.Min.X&&Local.X<=Bounds.Max.X&&Local.Y>=Bounds.Min.Y&&Local.Y<=Bounds.Max.Y
        &&FMath::Abs(FVector::DotProduct(Point-Center,Normal))<=12.f;
}
}
void AICLifeActor::GetFishingRegions(TArray<UStaticMeshComponent*>& Regions) const
{
    TInlineComponentArray<UStaticMeshComponent*> Meshes;GetComponents(Meshes);
    for(auto* Mesh:Meshes)if(Mesh!=Shape&&Mesh->GetStaticMesh())Regions.Add(Mesh);
    if(Regions.IsEmpty()&&Shape&&Shape->GetStaticMesh())Regions.Add(Shape);
}
void AICLifeActor::GetFishingSurface(FVector& Center,FVector& Normal) const
{
    TArray<UStaticMeshComponent*> Regions;GetFishingRegions(Regions);
    if(Regions.IsEmpty()){Center=GetActorLocation();Normal=GetActorUpVector();return;}
    FishingSurface(Regions[0],Center,Normal);
}
void AICLifeActor::GetFishingGuideSamples(const FVector& Origin,TArray<FVector>& Samples) const
{
    Samples.Reset();
    TArray<UStaticMeshComponent*> Regions;GetFishingRegions(Regions);
    for(const auto* Surface:Regions)
    {
        const FBox Box=Surface->GetStaticMesh()->GetBoundingBox().ExpandBy(FVector(-.01,-.01,0));
        const FTransform Transform=Surface->GetComponentTransform();
        const FVector LocalOrigin=Transform.InverseTransformPosition(Origin);
        // Include the nearest point as well as spaced edge samples for blocked banks.
        Samples.Add(Transform.TransformPosition(FVector(
            FMath::Clamp(LocalOrigin.X,Box.Min.X,Box.Max.X),
            FMath::Clamp(LocalOrigin.Y,Box.Min.Y,Box.Max.Y),Box.Max.Z)));
        for(int32 Index=0;Index<5;++Index)
        {
            const double X=FMath::Lerp(Box.Min.X,Box.Max.X,Index/4.);
            const double Y=FMath::Lerp(Box.Min.Y,Box.Max.Y,Index/4.);
            Samples.Add(Transform.TransformPosition(FVector(X,Box.Min.Y,Box.Max.Z)));
            Samples.Add(Transform.TransformPosition(FVector(X,Box.Max.Y,Box.Max.Z)));
            Samples.Add(Transform.TransformPosition(FVector(Box.Min.X,Y,Box.Max.Z)));
            Samples.Add(Transform.TransformPosition(FVector(Box.Max.X,Y,Box.Max.Z)));
        }
    }
}
bool AICLifeActor::ResolveFishingLanding(const FVector& Origin,const FVector& Direction,FVector& Landing) const
{
    if(LifeType!=EICDefinitionType::FishingPoint)return false;
    TArray<UStaticMeshComponent*> Regions;GetFishingRegions(Regions);double Best=MAX_dbl;bool Found=false;
    for(const auto* Surface:Regions)
    {
        FVector Center,Normal;FishingSurface(Surface,Center,Normal);
        const double Denominator=FVector::DotProduct(Direction,Normal);if(Denominator>=-.01)continue;
        const double Distance=FVector::DotProduct(Center-Origin,Normal)/Denominator;
        if(Distance<=0||Distance>=Best)continue;
        const FVector Point=Origin+Direction*Distance;
        if(InsideFishingSurface(Surface,Point)){Best=Distance;Landing=Point;Found=true;}
    }
    return Found;
}
bool AICLifeActor::ContainsFishingLanding(FVector Point) const
{
    if(LifeType!=EICDefinitionType::FishingPoint)return false;
    // These meshes describe mathematical fishing areas, even when hidden or non-colliding.
    TArray<UStaticMeshComponent*> Regions;GetFishingRegions(Regions);
    for(const auto* Surface:Regions)if(InsideFishingSurface(Surface,Point))return true;
    return false;
}
bool AICLifeActor::CompletePlayerAction(AICPlayerController* Controller,FName CropToPlant,FText& Failure,int32 FarmWorkDay)
{
    if(!Controller||!GetGameInstance())return false;
    if(LifeType==EICDefinitionType::Resource)return CompleteResourceGather(Controller,Failure);
    if(!CropToPlant.IsNone())
    {
        if(!CanPlantCrop(Controller,CropToPlant,Failure))return false;
        DefinitionID=CropToPlant;const bool Done=Plant(Controller);
        if(!Done){RefreshLife();Failure=NSLOCTEXT("ICFarm","PlantFailed","씨앗을 심지 못했습니다. 밭과 씨앗을 확인하고 다시 시도해 주세요.");}
        return Done;
    }
    if (LifeType==EICDefinitionType::FishingPoint)
    {
        FICFishingCatch Catch;
        return SelectFishingCatch(*Controller,Catch) &&
            (!Catch.Receipt.IsValid() || GrantFishingCatch(Catch,Failure));
    }
    if(LifeType!=EICDefinitionType::Crop)return false;
    auto* GI=GetGameInstance();auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();auto* D=GI->GetSubsystem<UICDefinitionSubsystem>();FICDefinitionResult R;
    if(!State->FlushParticipants())return false;auto Next=State->ExportState();TArray<FICItemAmount> Yields;
    int32 HarvestYieldCount=0;EPlayerItemGrade HarvestGrade=EPlayerItemGrade::Common;
    if(LifeType==EICDefinitionType::Crop)
    {
        if(!Next.Crops.Contains(PointKey()))return false;
        const auto* Crop=D->Find<FICCropRow>(DefinitionID,R);if(!Crop||!IsHarvestable())return false;
        if(!PayLifeAction(GI,Next,D->Find<FICProductionRow>(Crop->HarvestProductionID,R),TEXT("farm"),Failure))return false;
        Yields=Crop->HarvestYields;HarvestYieldCount=Yields.Num();
        if(const auto* SeedDefinition=D->Find<FICItemRow>(Crop->SeedItemID,R)) HarvestGrade=SeedDefinition->DefaultGrade;
        const float SeedRoll = FMath::FRand();
        if (!Crop->NextGradeSeedItemID.IsNone() && SeedRoll < Crop->NextGradeSeedChance)
        {
            FICItemAmount Seed;
            Seed.ItemID = Crop->NextGradeSeedItemID;
            Seed.Count = 1;
            Yields.Add(Seed);
        }
        else if (!Crop->SeedItemID.IsNone() && SeedRoll < Crop->SeedDropChance)
        {
            FICItemAmount Seed;
            Seed.ItemID = Crop->SeedItemID;
            Seed.Count = 1;
            Yields.Add(Seed);
        }
        if(bPlantingPlot)Next.Crops.Remove(PointKey());
        else Next.Crops.FindChecked(PointKey()).bHarvested=true;
    }
    else return false;
    auto* Staging=NewObject<UICInventoryComponent>();Staging->BeginStaging(D,Next.Job);
    if(Yields.IsEmpty()||!Staging->ApplySnapshot(Next.Inventory))return false;
    auto* Mastery = GI->GetSubsystem<UICLifeMasterySubsystem>();
    if (FMath::FRand() < Mastery->Resolve(Next,TEXT("farm")).ExtraYieldChance) ++Yields[0].Count;
    const int32 HarvestSeedGrade=int32(HarvestGrade);
    const auto FarmBonus=FICLifeSkillBonuses::Resolve(Next,D,GI->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond);
    Yields[0].Count+=FarmBonus.BonusYield(TEXT("farm"),FMath::FRand());
    HarvestGrade=static_cast<EPlayerItemGrade>(FarmBonus.UpgradeGrade(int32(HarvestGrade),TEXT("farm"),FMath::FRand()));
    for(int32 Index=0;Index<Yields.Num();++Index)
    {
        const auto& Item=Yields[Index];const auto* Definition=D->Find<FICItemRow>(Item.ItemID,R);
        const bool bGradedCrop=Index<HarvestYieldCount && Definition && Definition->Kind==EPlayerItemKind::Material;
        if(bGradedCrop ? !Staging->AddGradedMaterial(Item.ItemID,Item.Count,HarvestGrade) : !Staging->AddItem(Item.ItemID,Item.Count,false))return false;
    }
    FICDefinitionResult XPResult;
    const auto* CropDefinition=D->Find<FICCropRow>(DefinitionID,XPResult);
    const auto* HarvestProduction=CropDefinition?D->Find<FICProductionRow>(CropDefinition->HarvestProductionID,XPResult):nullptr;
    Mastery->Award(Next,TEXT("farm"),HarvestProduction?HarvestProduction->CompletionMasteryXP:0);
    const FGuid HarvestReceipt=FGuid::NewGuid();
    FString CropBase=DefinitionID.ToString();if(CropBase.Len()>2&&CropBase[CropBase.Len()-2]=='_')CropBase.LeftChopInline(2);
    auto HarvestEvent=UICAtlasAchievementLibrary::Make(HarvestReceipt,TEXT("crop_harvested"),FName(*CropBase),CropDefinition?CropDefinition->RegionID:NAME_None,Yields[0].Count,int32(HarvestGrade),GI->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute);
    HarvestEvent.Values.Add(TEXT("selfPlanted"),bPlantingPlot?TEXT("true"):TEXT("false"));
    if(FarmWorkDay==INDEX_NONE)UICAtlasAchievementLibrary::Record(Next,HarvestEvent);
    if(FarmWorkDay==INDEX_NONE&&CropDefinition&&!CropDefinition->NextGradeSeedItemID.IsNone()&&Yields.ContainsByPredicate([&](const FICItemAmount& Y){return Y.ItemID==CropDefinition->NextGradeSeedItemID;}))
    {HarvestEvent.Event=TEXT("seed_upgraded");HarvestEvent.Values.Add(TEXT("fromGrade"),FString::Chr(TEXT("CBASR")[HarvestSeedGrade]));HarvestEvent.Values.Add(TEXT("toGrade"),FString::Chr(TEXT("CBASR")[FMath::Min(4,HarvestSeedGrade+1)]));UICAtlasAchievementLibrary::Record(Next,HarvestEvent);}
    if (FarmWorkDay != INDEX_NONE) Next.Codex.FarmLastWorkDay = FarmWorkDay;
    Next.Inventory=Staging->GetSnapshot();const bool Success=State->CommitGameplayTransaction(Next,FGuid::NewGuid());
    if(Success)
    {
        State->OnItemsReceived.Broadcast(Yields);
        ReportCollectedActivity(GI, Yields, EICLifeActivity::Harvesting, HarvestReceipt);
    }
    RefreshLife();return Success;
}

bool AICLifeActor::SelectFishingCatch(AICPlayerController& Controller, FICFishingCatch& Catch) const
{
    auto* GI=GetGameInstance();
    auto* Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();
    FICDefinitionResult Result;
    const auto* Point=Definitions->Find<FICFishingPointRow>(DefinitionID,Result);
    if (!Point) return false;
    Catch={};
    Catch.WaterID=DefinitionID;
    const double Minute=GI->GetSubsystem<UICTimeSubsystem>()->GetClock().GameMinute;
    Catch.SelectedAtGameMinute=Minute;
    double Weight=0.;
    for (const auto& Entry : Point->FishSelections) Weight+=Entry.ActiveWeight(Minute);
    const FGuid Receipt=FGuid::NewGuid();
    FRandomStream Random(GetTypeHash(Receipt));
    if (Weight<=0. || !Point->IsOpen(Minute) || Random.FRand()>FMath::Clamp(Point->SuccessChance,0.,1.))
    {
        Controller.ShowLocalized(NSLOCTEXT("ICFishing","NoCatch","아무것도 낚지 못했습니다. 다시 시도할 수 있습니다."));
        return true;
    }
    if (!Point->RegionalItems.IsEmpty() && Random.FRand()<Point->RegionalItemChance)
    {
        double Total=0.;
        for(int32 I=0;I<Point->RegionalItems.Num();++I)
            Total+=Point->RegionalItemWeights.IsValidIndex(I)?FMath::Max(0.,Point->RegionalItemWeights[I]):1.;
        double Roll=Random.FRand()*Total;
        for(int32 I=0;I<Point->RegionalItems.Num()&&Total>0.;++I)
        {
            const double W=Point->RegionalItemWeights.IsValidIndex(I)?FMath::Max(0.,Point->RegionalItemWeights[I]):1.;
            Roll-=W;if(W<=0.||Roll>=0.)continue;
            Catch.Reward=Point->RegionalItems[I];Catch.Receipt=Receipt;return true;
        }
    }
    double Choice=Random.FRand()*Weight;
    for (const auto& Entry : Point->FishSelections)
    {
        const double ActiveWeight=Entry.ActiveWeight(Minute);
        if (ActiveWeight<=0.) continue;
        Choice-=ActiveWeight;
        if (Choice>0.) continue;
        const auto* Fish=Definitions->Find<FICFishRow>(Entry.FishID,Result);
        if (!Fish || Entry.CatchCount<=0) return false;
        Catch.FishID=Entry.FishID;
        Catch.Reward={Fish->ItemID,Entry.CatchCount};
        const auto* Mastery=GI->GetSubsystem<UICLifeMasterySubsystem>();
        const auto State=GI->GetSubsystem<UICWorldStateSubsystem>()->ExportState();
        const auto Rank=Mastery->Resolve(State,TEXT("fish"));
        if (Random.FRand()<Rank.ExtraYieldChance) ++Catch.Reward.Count;
        Catch.Grade=UICLifeMasterySubsystem::RollMaterialGrade(Rank,Random.FRand());
        const auto Bonus=FICLifeSkillBonuses::Resolve(State,Definitions,GI->GetSubsystem<UICTimeSubsystem>()->GetClock().PlaySecond);
        Catch.Reward.Count+=Bonus.BonusYield(TEXT("fish"),Random.FRand());
        Catch.Grade=Bonus.UpgradeGrade(Catch.Grade,TEXT("fish"),Random.FRand());
        Catch.Receipt=Receipt;
        return true;
    }
    return false;
}

bool AICLifeActor::GrantFishingCatch(const FICFishingCatch& Catch, FText& Failure) const
{
    auto* GI=GetGameInstance();
    auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();
    if (!Catch.Receipt.IsValid() || !State->FlushParticipants()) return false;
    auto Next=State->ExportState();
    if(Next.CompletedTransactionIDs.Contains(Catch.Receipt))return false;
    auto* Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();
    FICDefinitionResult R;
    const auto* Point=Definitions->Find<FICFishingPointRow>(DefinitionID,R);
    const auto* Fish=Catch.FishID.IsNone()?nullptr:Definitions->Find<FICFishRow>(Catch.FishID,R);
    if(!Point||Catch.WaterID!=DefinitionID||Catch.Reward.Count<=0||Catch.Grade<0||Catch.Grade>4)return false;
    if(!Catch.FishID.IsNone()&&!Fish)return false;
    if(Fish&&Fish->ItemID!=Catch.Reward.ItemID)return false;
    if(!Fish&&!Point->RegionalItems.ContainsByPredicate([&](const FICItemAmount& I){return I.ItemID==Catch.Reward.ItemID&&I.Count==Catch.Reward.Count;}))return false;
    const double SPCost=Fish?Fish->CatchSPCost:0.;
    auto* Character=Next.Characters.Find(UICWorldStateSubsystem::PlayerId());
    if(!Character||!FMath::IsFinite(SPCost)||SPCost<0.)return false;
    if(Character->SP<SPCost){Failure=ICText::Get(TEXT("AtlasFishingNeedSP"));return false;}
    Character->SP-=SPCost;
    auto* Inventory=NewObject<UICInventoryComponent>();
    Inventory->BeginStaging(GI->GetSubsystem<UICDefinitionSubsystem>(),Next.Job);
    if (!Inventory->ApplySnapshot(Next.Inventory)) return false;
    FICDefinitionResult ItemResult;
    const auto* Item=GI->GetSubsystem<UICDefinitionSubsystem>()->Find<FICItemRow>(Catch.Reward.ItemID,ItemResult);
    auto GrantClue=[&](FName ID)
    {
        const auto* Clue=Definitions->Find<FICItemRow>(ID,R);
        const auto* Recipe=Clue?Definitions->Find<FICRecipeRow>(Clue->RecipeUnlockID,R):nullptr;
        if(!Recipe)return false;
        Next.Codex.AcquiredItemIDs.Add(ID);
        if(Next.UnlockedRecipeIDs.Contains(Clue->RecipeUnlockID))
        {if(Clue->SellPrice<0||int64(Next.Gold)+Clue->SellPrice>MAX_int32)return false;Next.Gold+=Clue->SellPrice;}
        else Next.UnlockedRecipeIDs.Add(Clue->RecipeUnlockID);
        return true;
    };
    const bool bDirectClue=Catch.Reward.ItemID==Point->RecipeClueItemID&&!Point->RecipeClueItemID.IsNone();
    const bool bGradedFish=!Catch.FishID.IsNone()&&Item&&Item->Kind==EPlayerItemKind::Material;
    if (bDirectClue ? !GrantClue(Catch.Reward.ItemID) : bGradedFish ? !Inventory->AddGradedMaterial(Catch.Reward.ItemID,Catch.Reward.Count,static_cast<EPlayerItemGrade>(Catch.Grade))
                    : !Inventory->AddItem(Catch.Reward.ItemID,Catch.Reward.Count,false))
    {
        Failure=ICText::Get(TEXT("Life_BagFull"));
        return false;
    }
    TArray<FICItemAmount> Received{Catch.Reward};
    bool bClue=Catch.Reward.ItemID==Point->RecipeClueItemID&&!Point->RecipeClueItemID.IsNone();
    if(!Point->RecipeClueItemID.IsNone())
    {
        int32& Counter=Next.FishingCatchesSinceClue.FindOrAdd(DefinitionID);
        Counter=FMath::Min(Counter,MAX_int32-1)+1;
        if(!bClue&&Point->RecipeCluePity>0&&Counter>=Point->RecipeCluePity)
        {
            if(!GrantClue(Point->RecipeClueItemID)){Failure=ICText::Get(TEXT("Life_BagFull"));return false;}
            Received.Add({Point->RecipeClueItemID,1});bClue=true;
        }
        if(bClue)Counter=0;
    }
    if(Fish)GI->GetSubsystem<UICLifeMasterySubsystem>()->Award(Next,TEXT("fish"),Fish->CompletionMasteryXP);
    if(Fish)
    {
        auto Event=UICAtlasAchievementLibrary::Make(Catch.Receipt,TEXT("fish_caught"),Catch.FishID,Point->RegionID,Catch.Reward.Count,Catch.Grade,Catch.SelectedAtGameMinute);
        Event.Values.Add(TEXT("waterId"),DefinitionID.ToString());Event.Values.Add(TEXT("perfect"),Catch.bPerfect?TEXT("true"):TEXT("false"));
        UICAtlasAchievementLibrary::Record(Next,Event);
    }
    if(bClue)UICAtlasAchievementLibrary::Record(Next,UICAtlasAchievementLibrary::Make(Catch.Receipt,TEXT("fishing_clue_acquired"),Point->RecipeClueItemID,Point->RegionID,1,0,Catch.SelectedAtGameMinute));
    Next.Inventory=Inventory->GetSnapshot();
    if (!State->CommitGameplayTransaction(Next,Catch.Receipt)) return false;
    State->OnItemsReceived.Broadcast(Received);
    if (Fish) ReportCollectedActivity(GI, {Catch.Reward}, EICLifeActivity::Fishing, Catch.Receipt);
    return true;
}

bool AICLifeActor::CompleteResourceGather(AICPlayerController* Controller, FText& Failure)
{
    if(!Controller||!GetGameInstance()||LifeType!=EICDefinitionType::Resource)return false;
    auto* GI=GetGameInstance();auto* State=GI->GetSubsystem<UICWorldStateSubsystem>();
    auto* Definitions=GI->GetSubsystem<UICDefinitionSubsystem>();auto* Clock=GI->GetSubsystem<UICTimeSubsystem>();
    FICDefinitionResult Result;const auto* Resource=Definitions->Find<FICResourceRow>(DefinitionID,Result);
    if(!Resource||!State->FlushParticipants())return false;
    auto Next=State->ExportState();
    if(!IsResourceAvailable())return false;
    auto* Staging=NewObject<UICInventoryComponent>();Staging->BeginStaging(Definitions,Next.Job);
    if(Resource->Yields.IsEmpty()||!Staging->ApplySnapshot(Next.Inventory))return false;
    TArray<FICItemAmount> Yields = Resource->Yields;
    auto* Mastery = GI->GetSubsystem<UICLifeMasterySubsystem>();
    const FName Track = Resource->Activity == EICLifeActivity::Mining ? TEXT("mine") :
        Resource->Activity == EICLifeActivity::Woodcutting ? TEXT("wood") : TEXT("gather");
    if(!PayLifeAction(GI,Next,Definitions->Find<FICProductionRow>(Resource->ProductionID,Result),Track,Failure))return false;
    const auto SkillBonus=FICLifeSkillBonuses::Resolve(Next,Definitions,Clock->GetClock().PlaySecond);
    const bool bFoundRare = Resource->Activity == EICLifeActivity::Gathering && !Resource->RareYield.ItemID.IsNone()
        && Resource->RareYield.Count > 0 && Resource->RareChance>0 && FMath::FRand() < FMath::Min(1.,Resource->RareChance+SkillBonus.RareYield.FindRef(Track));
    if (bFoundRare && !Resource->bAddRareYield)
    {
        Yields = {Resource->RareYield};
    }
    else
    {
        if (FMath::FRand() < Mastery->Resolve(Next,Track).ExtraYieldChance) ++Yields[0].Count;
        if (bFoundRare) Yields.Add(Resource->RareYield);
    }
    Yields[0].Count+=SkillBonus.BonusYield(Track,FMath::FRand());
    const auto Rank=Mastery->Resolve(Next,Track);
    const FGuid GatherReceipt=FGuid::NewGuid();
    for(const auto& Item:Yields)
    {
        const auto* Definition=Definitions->Find<FICItemRow>(Item.ItemID,Result);
        // A seed already encodes its crop grade. Resource quality rolls must not
        // turn a C-grade seed into an A-labelled stack that still plants a C crop.
        const bool bMaterial=Definition&&Definition->Kind==EPlayerItemKind::Material&&Definition->CropID.IsNone();
        const auto Grade=static_cast<EPlayerItemGrade>(bMaterial?SkillBonus.UpgradeGrade(UICLifeMasterySubsystem::RollMaterialGrade(Rank,FMath::FRand()),Track,FMath::FRand()):0);
        if(bMaterial ? !Staging->AddGradedMaterial(Item.ItemID,Item.Count,Grade) : !Staging->AddItem(Item.ItemID,Item.Count,false))
        {Failure=ICText::Get(TEXT("Life_BagFull"));return false;}
        if(!Definition||Definition->CropID.IsNone())
            UICAtlasAchievementLibrary::Record(Next,UICAtlasAchievementLibrary::Make(GatherReceipt,TEXT("resource_collected"),DefinitionID,Resource->RegionID,Item.Count,int32(Grade),Clock->GetClock().GameMinute));
    }
    Next.Inventory=Staging->GetSnapshot();
    Next.ResourceReadyAt.Remove(PointKey());
    Next.ResourceReadyAtGameMinute.Add(PointKey(),Clock->GetClock().GameMinute+Resource->RegenerationGameMinutes);
    const auto* GatherProduction=Definitions->Find<FICProductionRow>(Resource->ProductionID,Result);
    Mastery->Award(Next,Track,GatherProduction?GatherProduction->CompletionMasteryXP:0);
    // Commit broadcasts RefreshLife, which clears the depleted node's visible mesh.
    // Capture the intact mesh pose before committing so shards match its actual placement.
    const FTransform OrePose=VisualMesh->GetStaticMesh()?VisualMesh->GetComponentTransform():OreMesh->GetComponentTransform();
    const FVector OreCenter=VisualMesh->GetStaticMesh()?VisualMesh->Bounds.Origin:OreMesh->Bounds.Origin;
    const float OreRadius=FMath::Max(200.f,float(VisualMesh->Bounds.SphereRadius)*2.f);
    const bool Success=State->CommitGameplayTransaction(Next,FGuid::NewGuid());
    if (Success)
    {
        ReportCollectedActivity(GI, Yields, Resource->Activity, GatherReceipt);
        if (Resource->Activity == EICLifeActivity::Woodcutting && Controller->GetPawn())
            StartTreeFall(Controller->GetPawn()->GetActorLocation());
        if (Resource->Activity == EICLifeActivity::Mining)
        {
            if (const auto* Collection = OreMesh->GetRestCollection())
                if (auto* Debris = GetWorld()->SpawnActor<AActor>())
                {
                    auto* Shards = NewObject<UGeometryCollectionComponent>(Debris);
                    Debris->AddInstanceComponent(Shards);
                    Debris->SetRootComponent(Shards);
                    Shards->SetRestCollection(Collection);
                    // The harvest already broke the rock. Simulate the authored fracture pieces
                    // immediately, independently of the individual asset's cluster thresholds.
                    Shards->EnableClustering=false;
                    Shards->ObjectType=EObjectStateTypeEnum::Chaos_Object_Dynamic;
                    Shards->SetCollisionProfileName(TEXT("PhysicsActor"));
                    if (auto* Material = Resource->MaterialOverride.LoadSynchronous())
                        for (int32 Index=0;Index<Shards->GetNumMaterials();++Index) Shards->SetMaterial(Index,Material);
                    Shards->SetWorldTransform(OrePose);
                    Shards->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
                    Shards->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
                    Shards->SetSimulatePhysics(true);
                    Shards->SetEnableGravity(true);
                    Shards->RegisterComponent();
                    // Chaos creates the physics proxy after registration; immediate strain
                    // was lost before its first simulation step.
                    TWeakObjectPtr<UGeometryCollectionComponent> WeakShards=Shards;
                    FTimerHandle BreakTimer;
                    GetWorldTimerManager().SetTimer(BreakTimer,[WeakShards,OreCenter,OreRadius]()
                    {
                        if(auto* Pieces=WeakShards.Get())
                        {
                            Pieces->AddRadialImpulse(OreCenter-FVector(0,0,30),OreRadius,240.f,RIF_Linear,true);
                        }
                    },.12f,false);
                    Debris->SetLifeSpan(3);
                }
        }
        State->OnItemsReceived.Broadcast(Yields);
    }
    RefreshLife();return Success;
}

void AICLifeActor::StartTreeFall(const FVector& PlayerLocation)
{
    if (!VisualMesh->GetStaticMesh()) return;
    TreeRestTransform = VisualMesh->GetComponentTransform();
    const FBox Bounds = VisualMesh->GetStaticMesh()->GetBoundingBox();
    TreeHinge = TreeRestTransform.TransformPosition(FVector(0,0,Bounds.Min.Z));
    const FVector Away = (TreeHinge-PlayerLocation).GetSafeNormal2D();
    TreeFallAxis = Away.IsNearlyZero() ? FVector::RightVector : FVector::CrossProduct(FVector::UpVector,Away);
    TreeFallStart = GetWorld()->GetTimeSeconds();
    VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetWorldTimerManager().SetTimer(TreeFallTimer,this,&ThisClass::AnimateTreeFall,1.0f/30.0f,true);
}

void AICLifeActor::AnimateTreeFall()
{
    const double Elapsed = GetWorld()->GetTimeSeconds()-TreeFallStart;
    constexpr double FallSeconds = 1.2;
    constexpr double ClearSeconds = 1.0;
    if (Elapsed >= FallSeconds+ClearSeconds)
    {
        GetWorldTimerManager().ClearTimer(TreeFallTimer);
        RefreshLife();
        return;
    }

    const double Lean = FMath::Square(FMath::Clamp(Elapsed/FallSeconds,0.0,1.0))*UE_DOUBLE_HALF_PI;
    const FQuat Rotation(TreeFallAxis,Lean);
    const double Remaining = 1.0-FMath::Clamp((Elapsed-FallSeconds)/ClearSeconds,0.0,1.0);
    FTransform Pose = TreeRestTransform;
    Pose.SetRotation(Rotation*Pose.GetRotation());
    Pose.SetLocation(TreeHinge + Rotation.RotateVector(Pose.GetLocation()-TreeHinge)*Remaining);
    Pose.SetScale3D(Pose.GetScale3D()*Remaining);
    VisualMesh->SetWorldTransform(Pose);
}
