#include "Component/CEnemyOverheadHUDComponent.h"

#include "Component/CBalanceComponent.h"
#include "Component/CHealthComponent.h"
#include "Component/CWeaponComponent.h"
#include "Character/Enemy/CEnemy.h"
#include "Weapon/CWeaponActor.h"
#include "UI/CEnemyOverheadHUDWidget.h"
#include "TimerManager.h"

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
	const ACEnemy* enemy = Cast<ACEnemy>(GetOwner());
	if (IsValid(enemy) && enemy->HasIsolatedAttack())
		GetWorld()->GetTimerManager().SetTimer(IsolationPresentationTimer, this, &ThisClass::RefreshIsolation, .1f, true);
}

void UCEnemyOverheadHUDComponent::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(IsolationPresentationTimer);
	IsolationOverlay.Restore();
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

void UCEnemyOverheadHUDComponent::RefreshIsolation()
{
	const ACEnemy* enemy = Cast<ACEnemy>(GetOwner());
	const bool bIsolated = IsValid(enemy) && enemy->IsIsolatedInCombat();
	const UCWeaponComponent* weaponComp = IsValid(enemy) ? enemy->GetWeaponComp() : nullptr;
	if (auto* widget = Cast<UCEnemyOverheadHUDWidget>(GetUserWidgetObject()))
		widget->SetIsolationStatus(bIsolated, IsValid(weaponComp) ? weaponComp->GetCurrentWeaponType() : EWeaponType::None);

	ACWeaponActor* weapon = bIsolated && IsValid(weaponComp) ? weaponComp->GetWeaponActor() : nullptr;
	const double now = GetWorld()->GetTimeSeconds();
	if (weapon != LitWeapon.Get() || (!weapon && !IsolationOverlay.Leases.IsEmpty()))
	{
		IsolationOverlay.Restore();
		LitWeapon = weapon;
		if (IsValid(weapon))
		{
			TArray<UMeshComponent*> parts;
			weapon->GetWeaponBodyMeshes(parts);
			IsolationOverlay.Start(this, parts, enemy->GetIsolationWeaponMaterial(), TEXT("Alpha"));
			IsolationFlashUntil = now + .25;
		}
	}
	if (weapon) IsolationOverlay.SetWeight(FMath::Lerp(.78f, 1.f, static_cast<float>(FMath::Clamp((IsolationFlashUntil - now) / .25, 0., 1.))));
}

void UCEnemyOverheadHUDComponent::HandleDeadStateChanged(EDeadState InPreviousState, EDeadState InCurrentState)
{
	RefreshGauges();
	RefreshIsolation();
}
