// 성장책 등 성장 관련 기능을 여는 작업 오브젝트입니다.
// 플레이어의 상호작용을 성장 화면과 실제 적용 규칙에 연결합니다.

#include "Life/Crafting/ICGrowthDesk.h"
#include "UI/Life/ICGrowthDeskWidget.h"
#include "UI/Framework/ICText.h"
#include "Core/Controller/ICPlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Inventory/Components/ICInventoryComponent.h"
#include "Inventory/Use/ICItemUseService.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Time/ICTimeSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

AICGrowthDesk::AICGrowthDesk()
{
    Action=TEXT("GrowthDesk");
    InteractionText=FText::FromStringTable(TEXT("/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI.ST_IC_UI"),TEXT("GrowthDesk_Interact"));
    Shape->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Meshes/Props/Interior/Furniture/SM_Farm_WoodDesk_01.SM_Farm_WoodDesk_01")));
    Label->SetVisibility(false);
}
bool AICGrowthDesk::CanAccess(const AICPlayerController* PC) const
{
    return PC&&PC->GetWorld()==GetWorld()&&PC->GetPawn()&&PC->bCreated&&!PC->IsDead()&&!PC->bInCombat&&!PC->bInDialogue&&!PC->bInEvent
        &&FVector::DistSquared(PC->GetPawn()->GetActorLocation(),GetActorLocation())<=FMath::Square(350.);
}
bool AICGrowthDesk::TryInteract_Implementation(AICPlayerController* PC)
{
    if(!CanAccess(PC)||!PC->Menu.IsEmpty())return false;
    if(!OpenWidget)
    {
        UClass* Type=DeskWidgetClass?DeskWidgetClass.Get():LoadClass<UICGrowthDeskWidget>(nullptr,TEXT("/Game/IsekaiClass/Life/Crafting/WBP_IC_GrowthDesk.WBP_IC_GrowthDesk_C"));
        if(!Type)return false;
        OpenWidget=CreateWidget<UICGrowthDeskWidget>(PC,Type);
    }
    return OpenWidget&&OpenWidget->OpenDesk(this);
}
bool AICGrowthDesk::IsEligibleTarget(const FICCharacterState& Target)
{
    return Target.HasStats()&&!Target.IsDowned()&&Target.HP>0
        &&((Target.Kind==EICCharacterKind::Player&&Target.CharacterId==UICWorldStateSubsystem::PlayerId())
        ||(Target.Kind==EICCharacterKind::Recruitable&&Target.Mode==EICCharacterMode::Companion&&Target.PartySlot>=0&&Target.PartySlot<3));
}
bool AICGrowthDesk::IsGrowthBook(const FICItemRow* Item)
{
    return Item&&!Item->bDeprecated&&Item->Kind==EPlayerItemKind::Consumable&&(Item->UseEffect==EICItemEffect::GrowthBook||Item->UseEffect==EICItemEffect::GrowthElixir)
        &&Item->GrowthStat!=EPlayerMainStat::None&&Item->GrowthStat!=EPlayerMainStat::Charisma&&Item->GrowthAmount>0;
}
FText AICGrowthDesk::StatName(EPlayerMainStat Stat)
{
    switch(Stat)
    {
        case EPlayerMainStat::Strength:return ICText::Get(TEXT("GrowthDesk_STR"));
        case EPlayerMainStat::Dexterity:return ICText::Get(TEXT("GrowthDesk_DEX"));
        case EPlayerMainStat::Intelligence:return ICText::Get(TEXT("GrowthDesk_INT"));
        case EPlayerMainStat::Constitution:return ICText::Get(TEXT("GrowthDesk_CON"));
        case EPlayerMainStat::Luck:return ICText::Get(TEXT("GrowthDesk_LUK"));
        default:return FText::GetEmpty();
    }
}
FText AICGrowthDesk::BookName(const FICItemRow& Book)
{
    return FText::Format(ICText::Get(TEXT("GrowthDesk_BookName")),StatName(Book.GrowthStat),FText::AsNumber(Book.GrowthAmount));
}
bool AICGrowthDesk::Preview(const FICCharacterState& Target,const FICItemRow& Book,int32 Cap,int32& Before,int32& After)
{
    Before=After=0;if(!IsEligibleTarget(Target)||!IsGrowthBook(&Book)||Cap<1||Cap>10000)return false;
    const int32 Index=static_cast<int32>(Book.GrowthStat);
    if(Index<0||Index>5||Index==4)return false;
    Before=Target.MainStats.Get(static_cast<EICMainStat>(Index));
    After=static_cast<int32>(FMath::Min<int64>(Cap,static_cast<int64>(Before)+Book.GrowthAmount));
    return After>Before;
}
bool AICGrowthDesk::ApplyBook(AICPlayerController* PC,FName TargetID,FName BookID,FText& Reason)
{
    Reason=ICText::Get(TEXT("GrowthDesk_Unavailable"));
    if(bApplying||!CanAccess(PC)||PC->Menu!=TEXT("GrowthDesk")||!OpenWidget||!OpenWidget->IsOpenFor(this)||OpenWidget->GetOwningPlayer()!=PC)return false;
    TGuardValue<bool> Guard(bApplying,true);
    auto* State=PC->GetWorldState();auto* Inventory=PC->GetInventory();
    if(!State||!Inventory||!State->FlushParticipants())return false;
    const auto* Book=Inventory->Find(BookID);
    if(!IsGrowthBook(Book)){Reason=ICText::Get(TEXT("GrowthDesk_NoBook"));return false;}
    auto Next=State->ExportState();const auto* Target=Next.Characters.Find(TargetID);
    if(!Target||!IsEligibleTarget(*Target)){Reason=ICText::Get(TEXT("GrowthDesk_TargetUnavailable"));return false;}
    FICDefinitionResult Lookup;const auto* Rules=Inventory->GetDefinitions()->Find<FICStatSettingsRow>(TEXT("CFG_STAT_001"),Lookup);
    int32 Before=0,After=0;
    if(!Rules||!Preview(*Target,*Book,Rules->MainStatCap,Before,After)){Reason=ICText::Get(TEXT("GrowthDesk_Cap"));return false;}
    const double Cooldown=PC->GetItemCooldown(BookID);
    if(Cooldown>0){Reason=FText::Format(ICText::Get(TEXT("GrowthDesk_Cooldown")),FText::AsNumber(FMath::CeilToInt(Cooldown)));return false;}
    auto Prepared=UICItemUseService::PrepareAtGrowthDesk(Inventory,Inventory->GetDefinitions(),BookID,*Target);
    if(!Prepared.bSuccess){Reason=FText::FromString(Prepared.Reason);return false;}
    Next.Inventory=MoveTemp(Prepared.Inventory);Next.Characters.Add(TargetID,Prepared.Character);
    if(Book->CooldownPlaySeconds>0&&PC->GetTime())Next.Inventory.ItemReadyAtPlaySecond.Add(BookID,PC->GetTime()->GetClock().PlaySecond+Book->CooldownPlaySeconds);
    if(!State->CommitGameplayTransaction(Next,FGuid::NewGuid()))return false;
    PC->OnStatElixirApplied.Broadcast(TargetID,Prepared.GrowthStat,Prepared.GrowthAmount);
    Reason=FText::Format(ICText::Get(TEXT("GrowthDesk_Applied")),StatName(Book->GrowthStat),FText::AsNumber(Before),FText::AsNumber(After));
    return true;
}
