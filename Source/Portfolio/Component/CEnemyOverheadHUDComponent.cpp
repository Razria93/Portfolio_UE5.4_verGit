#include "Component/CEnemyOverheadHUDComponent.h"

#include "Component/CBalanceComponent.h"
#include "Component/CHealthComponent.h"
#include "UI/CEnemyOverheadHUDWidget.h"

UCEnemyOverheadHUDComponent::UCEnemyOverheadHUDComponent()
{
	SetWidgetClass(UCEnemyOverheadHUDWidget::StaticClass());
	SetWidgetSpace(EWidgetSpace::Screen);
	SetDrawSize(FVector2D(UCEnemyOverheadHUDWidget::GaugeWidth, UCEnemyOverheadHUDWidget::GaugeHeight));
	SetPivot(FVector2D(0.5f, 1.f));
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
}

void UCEnemyOverheadHUDComponent::InitializeReferences(UCHealthComponent* InHealth, UCBalanceComponent* InBalance)
{
	Health_Injected = InHealth;
	Balance_Injected = InBalance;
}

bool UCEnemyOverheadHUDComponent::IsShowingGauges() const
{
	return IsVisible() && IsValid(GetUserWidgetObject());
}

void UCEnemyOverheadHUDComponent::BeginPlay()
{
	Super::BeginPlay();
	InitWidget();

	if (IsValid(Health_Injected))
	{
		Health_Injected->OnHealthValuesChanged.AddUObject(this, &ThisClass::RefreshGauges);
		Health_Injected->OnDeadStateChanged.AddUObject(this, &ThisClass::HandleDeadStateChanged);
	}
	if (IsValid(Balance_Injected))
		Balance_Injected->OnBalanceValuesChanged.AddUObject(this, &ThisClass::RefreshGauges);

	RefreshGauges();
}

void UCEnemyOverheadHUDComponent::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	if (IsValid(Health_Injected))
	{
		Health_Injected->OnHealthValuesChanged.RemoveAll(this);
		Health_Injected->OnDeadStateChanged.RemoveAll(this);
	}
	if (IsValid(Balance_Injected))
		Balance_Injected->OnBalanceValuesChanged.RemoveAll(this);

	Health_Injected = nullptr;
	Balance_Injected = nullptr;
	Super::EndPlay(InEndPlayReason);
}

void UCEnemyOverheadHUDComponent::RefreshGauges()
{
	auto* widget = Cast<UCEnemyOverheadHUDWidget>(GetUserWidgetObject());
	const bool bShow = IsValid(widget) && IsValid(Health_Injected) && Health_Injected->IsAlive()
		&& IsValid(Balance_Injected);
	SetVisibility(bShow);
	if (!bShow) return;

	const float healthMaximum = Health_Injected->GetMaxHP();
	const float shieldMaximum = Health_Injected->GetMaxShield();
	const int32 balanceMaximum = Balance_Injected->GetBalanceThreshold();
	const float healthFraction = healthMaximum > 0.f ? Health_Injected->GetCurrentHP() / healthMaximum : 0.f;
	const TOptional<float> shieldFraction = shieldMaximum > 0.f
		? TOptional<float>(Health_Injected->GetCurrentShield() / shieldMaximum) : TOptional<float>();
	const int32 balanceRemaining = balanceMaximum - Balance_Injected->GetCurrentBalanceCount();
	widget->ApplyGauges(healthFraction, shieldFraction, balanceRemaining, balanceMaximum);
}

void UCEnemyOverheadHUDComponent::HandleDeadStateChanged(EDeadState InPreviousState, EDeadState InCurrentState)
{
	RefreshGauges();
}
