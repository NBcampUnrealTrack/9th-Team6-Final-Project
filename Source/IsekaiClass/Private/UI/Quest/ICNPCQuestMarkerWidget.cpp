// NPC 위에 보이는 퀘스트 상태 표식을 그립니다.
// 수락하거나 완료 가능한 상태 등 현재 진행 정보를 보고 표시를 바꿉니다.

#include "UI/Quest/ICNPCQuestMarkerWidget.h"
#include "NPC/Character/ICNPCBase.h"
#include "Quest/ICQuestSubsystem.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Core/Controller/ICPlayerController.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

void UICNPCQuestMarkerWidget::SetNPC(AICNPCBase* Value)
{
    NPC = Value;
    RefreshMarker();
    // 같은 시점에 생성된 주민이 0.3초마다 동시에 확인하지 않도록 첫 갱신 시점을 나눕니다.
    if (Value) RefreshRemaining = 0.3f * (1.f + GetTypeHash(Value->NPCDefinitionID) % 8u) / 8.f;
}
void UICNPCQuestMarkerWidget::RefreshMarker()
{
    auto* Quests=GetGameInstance()?GetGameInstance()->GetSubsystem<UICQuestSubsystem>():nullptr;
    const auto* Player = Cast<AICPlayerController>(GetOwningPlayer());
    if (!Player && GetWorld())
        Player = Cast<AICPlayerController>(GetWorld()->GetFirstPlayerController());
    const bool bBuilding = Player && Player->Menu == TEXT("PlayerHouse");
    const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
    const float Range = FMath::Max(0.f, AvailableQuestDisplayDistance);
    const bool bInOfferRange = Pawn && NPC.IsValid()
        && FVector::DistSquared(Pawn->GetActorLocation(), NPC->GetActorLocation()) <= FMath::Square(Range);
    const int32 Marker = !bBuilding && NPC.IsValid() && Quests
        ? Quests->GetNPCQuestMarkerForHUD(NPC->NPCDefinitionID, bInOfferRange) : 0;
    auto* Icon = Cast<UImage>(GetWidgetFromName(TEXT("QuestMarkerIcon")));
    const bool bShowIcon = Marker == 2 && Icon && Icon->GetBrush().GetResourceObject();
    const auto IconVisibility = bShowIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden;
    if (Icon && Icon->GetVisibility() != IconVisibility) Icon->SetVisibility(IconVisibility);
    if(auto* Text=Cast<UTextBlock>(GetWidgetFromName(TEXT("QuestMarkerText"))))
    {
        if (DisplayedText.Get() != Text || DisplayedMarker != Marker)
        {
            Text->SetText(FText::FromString(Marker == 2 ? TEXT("?") : Marker == 1 ? TEXT("!") : TEXT("")));
            Text->SetColorAndOpacity(Marker == 2 ? FLinearColor(1, .38f, .035f) : FLinearColor(.08f, 1, .22f));
            DisplayedText = Text;
            DisplayedMarker = Marker;
        }
        // 글자가 숨겨진 동안에도 플레이어와의 거리를 계속 확인합니다.
        const auto TextVisibility = Marker && !bShowIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden;
        if (Text->GetVisibility() != TextVisibility) Text->SetVisibility(TextVisibility);
    }
}
void UICNPCQuestMarkerWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);
    RefreshRemaining-=DeltaSeconds;
    if(RefreshRemaining<=0){RefreshRemaining=.3f;RefreshMarker();}
}
