// 보스 시험 환경에서 화면 위에 정보를 보여 주는 HUD입니다.
// 실험 플레이에서 보스나 캐릭터 상태를 확인하는 데 사용합니다.

#include "BossTestHUD.h"
#include "BossTestPlayerCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

void ABossTestHUD::DrawHUD()
{
    Super::DrawHUD();
    const ABossTestPlayerCharacter* Player=PlayerOwner ? Cast<ABossTestPlayerCharacter>(PlayerOwner->GetPawn()) : nullptr;
    if(!Player || !Canvas || !GEngine) return;
    const float Scale=FMath::Clamp(Canvas->SizeY/900.0f,0.8f,1.8f);
    DrawText(FString::Printf(TEXT("HITS %d   |   DAMAGE TAKEN %.0f"),Player->GetReceivedHitCount(),Player->GetTotalDamageTaken()),
        FLinearColor::White,24,Canvas->SizeY-60*Scale,GEngine->GetMediumFont(),Scale);
    const float Remaining=Player->GetHitFeedbackRemaining();
    if(Remaining<=0) return;
    const float Flash=FMath::Clamp((Remaining-0.65f)/0.35f,0.0f,1.0f);
    const float Edge=FMath::Max(6.0f,Canvas->SizeY*0.012f);
    const FLinearColor Red(1.0f,0.025f,0.015f,Flash*0.8f);
    DrawRect(Red,0,0,Canvas->SizeX,Edge);DrawRect(Red,0,Canvas->SizeY-Edge,Canvas->SizeX,Edge);
    DrawRect(Red,0,0,Edge,Canvas->SizeY);DrawRect(Red,Canvas->SizeX-Edge,0,Edge,Canvas->SizeY);
    const FString Label=FString::Printf(TEXT("HIT  -%.0f"),Player->GetLastHitDamage());
    const float Alpha=FMath::Min(1.0f,Remaining*3);
    float Width=0,Height=0,SourceWidth=0,SourceHeight=0;
    GetTextSize(Label,Width,Height,GEngine->GetLargeFont(),Scale*1.6f);
    GetTextSize(Player->GetLastHitLabel(),SourceWidth,SourceHeight,GEngine->GetMediumFont(),Scale);
    const float PanelWidth=FMath::Max(260*Scale,FMath::Max(Width,SourceWidth)+32*Scale);
    const float Top=Canvas->SizeY*0.8f;
    DrawRect(FLinearColor(0.015f,0.005f,0.005f,Alpha*0.8f),(Canvas->SizeX-PanelWidth)*0.5f,Top-10*Scale,
        PanelWidth,Height+SourceHeight+28*Scale);
    DrawText(Label,FLinearColor(1,0.85f,0.75f,Alpha),
        (Canvas->SizeX-Width)*0.5f,Top,GEngine->GetLargeFont(),Scale*1.6f);
    DrawText(Player->GetLastHitLabel(),FLinearColor(1,0.7f,0.6f,Alpha),
        (Canvas->SizeX-SourceWidth)*0.5f,Top+Height+6*Scale,GEngine->GetMediumFont(),Scale);
}
