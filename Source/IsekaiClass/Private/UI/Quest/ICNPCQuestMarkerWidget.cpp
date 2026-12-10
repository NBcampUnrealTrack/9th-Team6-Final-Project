#include "UI/Quest/ICNPCQuestMarkerWidget.h"
#include "NPC/Character/ICNPCBase.h"
#include "Quest/ICQuestSubsystem.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Core/Controller/ICPlayerController.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

void UICNPCQuestMarkerWidget::SetNPC(AICNPCBase* Value) { NPC=Value; RefreshMarker(); }
void UICNPCQuestMarkerWidget::RefreshMarker()
{
    auto* Quests=GetGameInstance()?GetGameInstance()->GetSubsystem<UICQuestSubsystem>():nullptr;
    const auto* Player = Cast<AICPlayerController>(GetOwningPlayer());
    if (!Player && GetWorld())
        Player = Cast<AICPlayerController>(GetWorld()->GetFirstPlayerController());
    const bool bBuilding = Player && Player->Menu == TEXT("PlayerHouse");
    int32 Marker = !bBuilding && NPC.IsValid() && Quests ? Quests->GetNPCQuestMarker(NPC->NPCDefinitionID) : 0;
    if (Marker == 1)
    {
        const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
        const float Range = FMath::Max(0.f, AvailableQuestDisplayDistance);
        if (!Pawn || FVector::DistSquared(Pawn->GetActorLocation(), NPC->GetActorLocation()) > FMath::Square(Range))
            Marker = 0;
    }
    auto* Icon = Cast<UImage>(GetWidgetFromName(TEXT("QuestMarkerIcon")));
    const bool bShowIcon = Marker == 2 && Icon && Icon->GetBrush().GetResourceObject();
    if (Icon)
        Icon->SetVisibility(bShowIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
    if(auto* Text=Cast<UTextBlock>(GetWidgetFromName(TEXT("QuestMarkerText"))))
    {
        Text->SetText(FText::FromString(Marker==2?TEXT("?"):Marker==1?TEXT("!"):TEXT("")));
        Text->SetColorAndOpacity(Marker==2?FLinearColor(1,.38f,.035f):FLinearColor(.08f,1,.22f));
        // Keep the owner widget ticking even when the glyph is absent.
        Text->SetVisibility(Marker && !bShowIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
    }
}
void UICNPCQuestMarkerWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);
    RefreshRemaining-=DeltaSeconds;
    if(RefreshRemaining<=0){RefreshRemaining=.3f;RefreshMarker();}
}
