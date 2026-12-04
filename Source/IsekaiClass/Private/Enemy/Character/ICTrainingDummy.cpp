#include "Enemy/Character/ICTrainingDummy.h"

#include "Combat/GAS/ICAbilitySystemComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UI/Gameplay/ICCombatFeedbackWidget.h"

AICTrainingDummy::AICTrainingDummy()
{
    bInitializeWhenPlaced = false;
    GetCharacterMovement()->SetMovementMode(MOVE_None);
    auto* Post = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TrainingPost"));
    Post->SetupAttachment(GetRootComponent());
    Post->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
    Post->SetRelativeScale3D(FVector(.24,.24,1.66));
    Post->SetRelativeLocation(FVector(0,0,-14));
    Post->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    auto* Crossbar = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Crossbar"));
    Crossbar->SetupAttachment(GetRootComponent());
    Crossbar->SetStaticMesh(Post->GetStaticMesh());
    Crossbar->SetRelativeRotation(FRotator(0,0,90));
    Crossbar->SetRelativeScale3D(FVector(.17,.17,.92));
    Crossbar->SetRelativeLocation(FVector(0,0,24));
    Crossbar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    auto* Text = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Name"));
    Text->SetupAttachment(GetRootComponent());
    Text->SetRelativeLocation(FVector(0,0,103));
    Text->SetHorizontalAlignment(EHTA_Center);
    Text->SetWorldSize(18);
    Text->SetText(NSLOCTEXT("ICTraining","TrainingDummy","전투용 허수아비"));
}

void AICTrainingDummy::BeginPlay()
{
    Super::BeginPlay();
    CharacterID = FName(*GetName());
    EnableCombat(false,false);
    constexpr float MaxHP = 1000000.f;
    AbilitySystem->SetCombatBase(MaxHP,0,0,0,0,0,1,0,1);
    FICCharacterState Current;
    Current.CharacterId = CharacterID;
    Current.Kind = EICCharacterKind::Background;
    Current.HP = Current.MaxHP = MaxHP;
    Current.MP = Current.MaxMP = Current.SP = 0;
    Current.MaxSP = 1;
    AbilitySystem->Restore(Current);
    AbilitySystem->SetOrdinaryStaggerImmunity(true);
    if (auto* WidgetClass = LoadClass<UICMonsterHealthWidget>(nullptr,
        TEXT("/Game/IsekaiClass/UI/Widget/WBP_IC_MonsterHealthBar.WBP_IC_MonsterHealthBar_C")))
    {
        HealthBar->SetWidgetClass(WidgetClass);
        HealthBar->InitWidget();
        if (auto* Widget = Cast<UICMonsterHealthWidget>(HealthBar->GetUserWidgetObject())) Widget->SetEnemy(this);
    }
}

void AICTrainingDummy::Tick(float DeltaSeconds)
{
    AICCharacterBase::Tick(DeltaSeconds);
    const auto Current=AbilitySystem->Capture();
    if (Current.HP<Current.MaxHP) AbilitySystem->SetVitals(Current.MaxHP,0,0);
    const bool Nearby = ShouldShowHealthBar();
    HealthBar->SetVisibility(Nearby);
    if (Nearby)
        if (auto* Widget = Cast<UICMonsterHealthWidget>(HealthBar->GetUserWidgetObject())) Widget->RefreshHealth();
}

bool AICTrainingDummy::ShouldShowHealthBar() const
{
    const auto* Player = UGameplayStatics::GetPlayerPawn(this,0);
    return Player && FVector::DistSquared(Player->GetActorLocation(),GetActorLocation()) < FMath::Square(1100.f);
}

void AICTrainingDummy::HandleZeroHP()
{
    AbilitySystem->SetVitals(AbilitySystem->Capture().MaxHP,0,0);
}
