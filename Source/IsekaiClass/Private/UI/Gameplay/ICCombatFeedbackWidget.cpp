// 피해, 회복, 상태와 전투 대상 등 전투 중 화면 피드백을 표시합니다.
// 전투 시스템에서 받은 결과를 화면의 숫자·표식·알림으로 바꿉니다.

#include "UI/Gameplay/ICCombatFeedbackWidget.h"
#include "Enemy/Character/ICEnemyBase.h"
#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "World/State/ICWorldStateSubsystem.h"
#include "Data/Definitions/ICDefinitionSubsystem.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Data/Text/ICTextLibrary.h"
#include "Internationalization/StringTable.h"
#include "World/Warp/Settings/ICGameUserSettings.h"
#include "Core/Controller/ICPlayerController.h"
#include "Character/Base/ICCharacterBase.h"
#include "UI/Framework/ICFrontendLayout.h"
#include "UI/Gameplay/ICCharacterStatusWidget.h"
#include "UI/Gameplay/ICMonsterHUDLayout.h"
#include "UI/Framework/ICWidgetTemplates.h"

void UICDamageNumberWidget::SetDamage(float Value)
{
    if(auto* Text=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_Damage"))))
    {
        Text->SetText(FText::AsNumber(FMath::RoundToInt(Value)));
        Text->SetColorAndOpacity(bPlayerDamage?FLinearColor(1,.19f,.16f):FLinearColor(1,.88f,.46f));
    }
}
void UICMonsterHealthWidget::SetEnemy(AICEnemyBase* Value){Enemy=Value;RefreshHealth();}
void UICMonsterHealthWidget::RefreshHealth()
{
    const bool bVisible = Enemy.IsValid() && Enemy->ShouldShowHealthBar();
    SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    auto* ASC = bVisible ? Enemy->GetICAbilitySystem() : nullptr;
    if (!ASC) return;
    const auto State = ASC->Capture();
    if (auto* Bar = Cast<UProgressBar>(GetWidgetFromName(TEXT("BAR_MonsterHP"))))
        Bar->SetPercent(State.MaxHP > 0 ? FMath::Clamp(State.HP / State.MaxHP, 0.f, 1.f) : 0.f);
    if (auto* Name = Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_MonsterName"))))
    {
        const FText Label = ICMonsterHUDLayout::ResolveName(*Enemy.Get());
        Name->SetText(Label);
        Name->SetVisibility(Label.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
        if (auto* Paper = GetWidgetFromName(TEXT("IMG_MonsterHealthPaper"))) Paper->SetVisibility(Name->GetVisibility());
    }
    if (auto* Effects = Cast<UICCharacterStatusWidget>(GetWidgetFromName(TEXT("MonsterStatusEffects"))))
    {
        auto* GI = GetGameInstance();
        Effects->UpdateEnemyStatusEffects(State, GI ? GI->GetSubsystem<UICDefinitionSubsystem>() : nullptr, ASC->PlaySecond());
    }
}
void UICMonsterHealthWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{Super::NativeTick(Geometry,DeltaSeconds);RefreshHealth();}
void UICRewardNoticeWidget::SetReward(int32 Gold,const TArray<FICItemAmount>& Items,FName MonsterID,int32 Essence)
{
    PopulateReward(Gold, Items, MonsterID, Essence, 0);
}
void UICRewardNoticeWidget::SetRecipeReward(int32 Count)
{
    PopulateReward(0, {}, NAME_None, 0, Count);
}
void UICRewardNoticeWidget::PopulateReward(int32 Gold, const TArray<FICItemAmount>& Items, FName MonsterID, int32 Essence, int32 Recipes)
{
    auto* Rows = Cast<UVerticalBox>(GetWidgetFromName(TEXT("RewardRows")));
    if (!Rows) return;
    Rows->ClearChildren();
    const auto Add = [&](UTexture2D* Icon, int32 Count, bool bGold = false)
    {
        if (Count <= 0) return;
        auto* Entry = ICWidgetTemplates::Create(this, TEXT("WBP_IC_RewardEntry"));
        if (!Entry) return;
        if (auto* Image = Cast<UImage>(Entry->GetWidgetFromName(TEXT("IMG_RewardIcon"))); Image && !bGold)
            Image->SetBrushFromTexture(Icon ? Icon : LoadObject<UTexture2D>(nullptr,
                TEXT("/Game/IsekaiClass/UI/SampleUI/FantasyIconPack/Textures/Light_Leather_Bag.Light_Leather_Bag")));
        if (auto* Text = Cast<UTextBlock>(Entry->GetWidgetFromName(TEXT("TXT_RewardCount"))))
            Text->SetText(FText::Format(INVTEXT("+{0}"), FText::AsNumber(Count, &FNumberFormattingOptions::DefaultNoGrouping())));
        auto* Slot = Rows->AddChildToVerticalBox(Entry);
        Slot->SetHorizontalAlignment(HAlign_Left);
        Slot->SetPadding(FMargin(0,0,0,5));
    };
    Add(nullptr, Gold, true);
    auto* Definitions = GetGameInstance() ? GetGameInstance()->GetSubsystem<UICDefinitionSubsystem>() : nullptr;
    for (const auto& Item : Items)
    {
        FICDefinitionResult Result;
        const auto* Definition = Definitions ? Definitions->Find<FICItemRow>(Item.ItemID, Result) : nullptr;
        auto* Icon = Definition && Definition->UseEffect == EICItemEffect::GrowthBook && GrowthBookIcon
            ? GrowthBookIcon.Get() : (Definition ? Definition->Icon.LoadSynchronous() : nullptr);
        Add(Icon, Item.Count);
    }
    Add(RecipeIcon, Recipes);
    if (Essence > 0)
    {
        FICDefinitionResult Result;
        const auto* Monster = Definitions ? Definitions->Find<FICMonsterRow>(MonsterID, Result) : nullptr;
        Add(Monster ? Monster->Portrait.LoadSynchronous() : nullptr, Essence);
    }
    ForceLayoutPrepass();
}
UICCombatFeedbackWidget::UICCombatFeedbackWidget(const FObjectInitializer& Initializer):Super(Initializer)
{
    PlayerDamageClass=FSoftClassPath(TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_PlayerDamage.WBP_IC_PlayerDamage_C"));
    MonsterDamageClass=FSoftClassPath(TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_MonsterDamage.WBP_IC_MonsterDamage_C"));
    RewardNoticeClass=FSoftClassPath(TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_RewardNotice.WBP_IC_RewardNotice_C"));
}
void UICCombatFeedbackWidget::NativeConstruct()
{
    Super::NativeConstruct();
    LockMarker=Cast<UTextBlock>(GetWidgetFromName(TEXT("TXT_LockOn")));
    BoundState=GetGameInstance()?GetGameInstance()->GetSubsystem<UICWorldStateSubsystem>():nullptr;
    if(BoundState)
    {
        BoundState->OnCombatDamageReceived.AddUniqueDynamic(this,&ThisClass::ShowDamage);
        BoundState->OnMonsterRewardReceived.AddUniqueDynamic(this,&ThisClass::ShowReward);
        BoundState->OnItemsReceived.AddUniqueDynamic(this,&ThisClass::ShowItems);
        BoundState->OnGoldReceived.AddUniqueDynamic(this,&ThisClass::ShowGold);
        BoundState->OnChestRecipesLearned.AddUniqueDynamic(this,&ThisClass::ShowChestRecipes);
        BoundState->OnWorldRestored.AddUniqueDynamic(this,&ThisClass::ClearEntries);
    }
}
void UICCombatFeedbackWidget::NativeDestruct()
{
    if(BoundState)
    {
        BoundState->OnCombatDamageReceived.RemoveDynamic(this,&ThisClass::ShowDamage);
        BoundState->OnMonsterRewardReceived.RemoveDynamic(this,&ThisClass::ShowReward);
        BoundState->OnItemsReceived.RemoveDynamic(this,&ThisClass::ShowItems);
        BoundState->OnGoldReceived.RemoveDynamic(this,&ThisClass::ShowGold);
        BoundState->OnChestRecipesLearned.RemoveDynamic(this,&ThisClass::ShowChestRecipes);
        BoundState->OnWorldRestored.RemoveDynamic(this,&ThisClass::ClearEntries);
    }
    ClearEntries();BoundState=nullptr;Super::NativeDestruct();
}
void UICCombatFeedbackWidget::ClearEntries()
{
    for(auto& Entry:FloatingEntries)if(Entry.Widget)Entry.Widget->RemoveFromParent();
    FloatingEntries.Reset();
}
void UICCombatFeedbackWidget::ShowDamage(AActor* Victim,float Amount)
{
    if(!UICGameUserSettings::Get()->bDamageNumbers)return;
    auto* Canvas=Cast<UCanvasPanel>(GetWidgetFromName(TEXT("FeedbackCanvas")));
    if(!Canvas||!IsValid(Victim)||Amount<=0||!GetOwningPlayer())return;
    const bool Player=Victim==GetOwningPlayerPawn();
    if(!Player&&!Victim->ActorHasTag(TEXT("IC.Enemy")))return;
    auto* Class=(Player?PlayerDamageClass:MonsterDamageClass).LoadSynchronous();
    auto* Number=Class?CreateWidget<UICDamageNumberWidget>(GetOwningPlayer(),Class):nullptr;
    if(!Number)return;
    Number->SetDamage(Amount);Number->SetVisibility(ESlateVisibility::HitTestInvisible);
    FVector Origin,Extent;Victim->GetActorBounds(true,Origin,Extent);
    const FVector Position=Origin+FVector(0,0,Extent.Z*.7f);
    auto* Placement=Canvas->AddChildToCanvas(Number);Placement->SetSize({140,60});Placement->SetAlignment({.5f,.5f});
    FVector2D Screen;
    Number->SetVisibility(UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(),Position,Screen,false)?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);
    const auto ViewportGeometry=UWidgetLayoutLibrary::GetViewportWidgetGeometry(this);
    Placement->SetPosition(GetCachedGeometry().AbsoluteToLocal(ViewportGeometry.LocalToAbsolute(Screen)));
    auto& Entry=FloatingEntries.AddDefaulted_GetRef();Entry.Widget=Number;Entry.WorldPosition=Position;
    if(FloatingEntries.Num()>64){FloatingEntries[0].Widget->RemoveFromParent();FloatingEntries.RemoveAt(0);}
}
void UICCombatFeedbackWidget::ShowReward(int32 Gold,const TArray<FICItemAmount>& Items,FName MonsterID,int32 Essence)
{
    ShowRewardNotice(Gold, Items, MonsterID, Essence, 0);
}
void UICCombatFeedbackWidget::ShowChestRecipes(int32 Count)
{
    ShowRewardNotice(0, {}, NAME_None, 0, Count);
}
void UICCombatFeedbackWidget::ShowRewardNotice(int32 Gold, const TArray<FICItemAmount>& Items, FName MonsterID, int32 Essence, int32 Recipes)
{
    auto* Canvas=Cast<UCanvasPanel>(GetWidgetFromName(TEXT("FeedbackCanvas")));
    if(!Canvas||!GetOwningPlayer()||(Gold<=0&&Items.IsEmpty()&&Essence<=0&&Recipes<=0))return;
    auto* Class=RewardNoticeClass.LoadSynchronous();
    auto* Notice=Class?CreateWidget<UICRewardNoticeWidget>(GetOwningPlayer(),Class):nullptr;
    if(!Notice)return;
    if (Recipes > 0) Notice->SetRecipeReward(Recipes);
    else Notice->SetReward(Gold,Items,MonsterID,Essence);
    Notice->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* Placement=Canvas->AddChildToCanvas(Notice);
    Placement->SetAnchors(FAnchors(.68f,.63f));Placement->SetAlignment({0.f,1.f});Placement->SetAutoSize(true);
    auto& Entry=FloatingEntries.AddDefaulted_GetRef();Entry.Widget=Notice;Entry.bReward=true;
    int32 Count=0;
    for(int32 Index=FloatingEntries.Num()-1;Index>=0;--Index)if(FloatingEntries[Index].bReward&&++Count>4)
    {FloatingEntries[Index].Widget->RemoveFromParent();FloatingEntries.RemoveAt(Index);}
}
void UICCombatFeedbackWidget::ShowItems(const TArray<FICItemAmount>& Items)
{ ShowReward(0,Items,NAME_None,0); }
void UICCombatFeedbackWidget::ShowGold(int32 Amount)
{ ShowReward(Amount,{},NAME_None,0); }
void UICCombatFeedbackWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);double RewardOffset=0;
    if(LockMarker)
    {
        const auto* PC=Cast<AICPlayerController>(GetOwningPlayer());auto* Target=PC?PC->GetLockedCombatTarget():nullptr;FVector2D Screen;
        const bool Visible=Target&&PC->Menu.IsEmpty()&&UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(),Target->GetActorLocation(),Screen,false);
        LockMarker->SetVisibility(Visible?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
        if(Visible)CastChecked<UCanvasPanelSlot>(LockMarker->Slot)->SetPosition(Geometry.AbsoluteToLocal(UWidgetLayoutLibrary::GetViewportWidgetGeometry(this).LocalToAbsolute(Screen)));
    }
    for(int32 Index=FloatingEntries.Num()-1;Index>=0;--Index)
    {
        auto& Entry=FloatingEntries[Index];Entry.Age+=DeltaSeconds;
        const float Lifetime=Entry.bReward?1.f:1.1f;
        if(!Entry.Widget||Entry.Age>=Lifetime)
        {if(Entry.Widget)Entry.Widget->RemoveFromParent();FloatingEntries.RemoveAt(Index);continue;}
        if (!Entry.bReward) Entry.Widget->SetRenderOpacity(FMath::Clamp((Lifetime-Entry.Age)/.35f,0.f,1.f));
        auto* Placement=Cast<UCanvasPanelSlot>(Entry.Widget->Slot);
        if(!Placement)continue;
        if(Entry.bReward)
        {
            Placement->SetPosition({0,-RewardOffset});
            RewardOffset += Entry.Widget->GetDesiredSize().Y + 4.;
        }
        else
        {
            FVector2D Screen;const bool Visible=GetOwningPlayer()&&UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(),Entry.WorldPosition,Screen,false);
            Entry.Widget->SetVisibility(Visible?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);
            const auto ViewportGeometry=UWidgetLayoutLibrary::GetViewportWidgetGeometry(this);
            const FVector2D Local=Geometry.AbsoluteToLocal(ViewportGeometry.LocalToAbsolute(Screen));
            Placement->SetPosition(Local+FVector2D(0,-Entry.Age*60));
        }
    }
}
