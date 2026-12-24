#include "Component/CCombatHUDPresenterComponent.h"
#include "Action/CAction_GroundDash.h"
#include "Character/Player/CPlayer.h"
#include "Character/Enemy/CEnemy.h"
#include "Component/CHealthComponent.h"
#include "Component/CCombatResourceComponent.h"
#include "Component/CBalanceComponent.h"
#include "Component/CCombatTargetComponent.h"
#include "Component/CEnemyOverheadHUDComponent.h"
#include "Component/CDefenseComponent.h"
#include "Component/CActionComponent.h"
#include "Component/CActionOrchestratorComponent.h"
#include "Component/CExecutionCollaborationComponent.h"
#include "Component/CCombatSignalTargetComponent.h"
#include "Component/CTargetLockAssistComponent.h"
#include "Engine/World.h"
#include "UI/CCombatHUDWidget.h"
#include "GameFramework/PlayerController.h"

namespace
{
	FHUDResourceViewData ReadHealth(const UCHealthComponent* Health)
	{
		FHUDResourceViewData result;
		if (IsValid(Health) && Health->GetMaxHP() > 0.f)
		{
			result.Availability = EHUDResourceAvailability::Available;
			result.Current = Health->GetCurrentHP();
			result.Maximum = Health->GetMaxHP();
		}
		return result;
	}

	FHUDResourceViewData ReadShield(const UCHealthComponent* Health)
	{
		FHUDResourceViewData result;
		if (IsValid(Health) && Health->GetMaxShield() > 0.f)
		{
			result.Availability = EHUDResourceAvailability::Available;
			result.Current = Health->GetCurrentShield();
			result.Maximum = Health->GetMaxShield();
		}
		return result;
	}
}

// Construction

UCCombatHUDPresenterComponent::UCCombatHUDPresenterComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
	WidgetClass = UCCombatHUDWidget::StaticClass();
}

// Component Reference

void UCCombatHUDPresenterComponent::SetControlledPlayer(ACPlayer* InPlayer)
{
	UnbindPlayerEvents();
	UnbindTarget();

	ResetParryPresentationRuntime();

	LockAssist = IsValid(GetOwner()) ? GetOwner()->FindComponentByClass<UCTargetLockAssistComponent>() : nullptr;

	CachePlayerReferences(bEndingPlay ? nullptr : InPlayer);
	SetComponentTickEnabled(Player.IsValid());

	BindPlayerEvents();
	RefreshTarget();
}

// Encounter Presentation

void UCCombatHUDPresenterComponent::SetCombatHUDVisible(bool bVisible)
{
	if (Widget) Widget->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

// Lifecycle

void UCCombatHUDPresenterComponent::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* controller = Cast<APlayerController>(GetOwner());
	if (!IsValid(controller) || !controller->IsLocalController()) return;

	if (WidgetClass)
	{
		Widget = CreateWidget<UCCombatHUDWidget>(controller, WidgetClass);
		if (Widget) Widget->AddToViewport(WidgetZOrder);
	}

	SetControlledPlayer(Cast<ACPlayer>(controller->GetPawn()));
}

void UCCombatHUDPresenterComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	bEndingPlay = true;

	SetControlledPlayer(nullptr);

	if (Widget) Widget->RemoveFromParent();
	Widget = nullptr;

	Super::EndPlay(Reason);
}

void UCCombatHUDPresenterComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	RefreshActions();
	RefreshTargetStatus();
}

// Player Reference Cache

void UCCombatHUDPresenterComponent::CachePlayerReferences(ACPlayer* InPlayer)
{
	Player = InPlayer;
	PlayerCombatTarget = Player.IsValid() ? Player->GetCombatTargetComp() : nullptr;

	PlayerHealth = Player.IsValid() ? Player->GetHealthComp() : nullptr;
	PlayerResources = Player.IsValid() ? Player->GetCombatResourceComp() : nullptr;
	Defense = Player.IsValid() ? Player->FindComponentByClass<UCDefenseComponent>() : nullptr;

	Actions = Player.IsValid() ? Player->FindComponentByClass<UCActionComponent>() : nullptr;
	ActionOrchestrator = Player.IsValid() ? Player->FindComponentByClass<UCActionOrchestratorComponent>() : nullptr;
	Execution = Player.IsValid() ? Player->FindComponentByClass<UCExecutionCollaborationComponent>() : nullptr;

	PlayerCombatSignals = Player.IsValid() ? Player->FindComponentByClass<UCCombatSignalTargetComponent>() : nullptr;
}

// Player Event Binding

void UCCombatHUDPresenterComponent::BindPlayerEvents()
{
	if (Player.IsValid())
		Player->OnEndPlay.AddUniqueDynamic(this, &ThisClass::HandlePlayerEndPlay);

	if (PlayerResources.IsValid())
	{
		PlayerResources->OnBetaEnergyValuesChanged.AddUObject(this, &ThisClass::HandleEnergyValuesChanged);
		PlayerResources->OnBurstGaugeValuesChanged.AddUObject(this, &ThisClass::HandleEnergyValuesChanged);
	}

	if (PlayerCombatTarget.IsValid())
		PlayerCombatTarget->OnCombatTargetChanged.AddUObject(this, &ThisClass::HandleTargetChanged);

	if (PlayerHealth.IsValid())
		PlayerHealth->OnHealthValuesChanged.AddUObject(this, &ThisClass::RefreshView);

	if (PlayerCombatSignals.IsValid())
		PlayerCombatSignals->OnCombatSignalTargetAccepted.AddUObject(this, &ThisClass::HandlePlayerCombatResult);
}

void UCCombatHUDPresenterComponent::UnbindPlayerEvents()
{
	if (Player.IsValid())
		Player->OnEndPlay.RemoveDynamic(this, &ThisClass::HandlePlayerEndPlay);

	if (PlayerResources.IsValid())
	{
		PlayerResources->OnBetaEnergyValuesChanged.RemoveAll(this);
		PlayerResources->OnBurstGaugeValuesChanged.RemoveAll(this);
	}

	if (PlayerCombatTarget.IsValid())
		PlayerCombatTarget->OnCombatTargetChanged.RemoveAll(this);

	if (PlayerHealth.IsValid())
		PlayerHealth->OnHealthValuesChanged.RemoveAll(this);

	if (PlayerCombatSignals.IsValid())
		PlayerCombatSignals->OnCombatSignalTargetAccepted.RemoveAll(this);
}

// Target Binding

void UCCombatHUDPresenterComponent::RefreshTarget()
{
	AActor* next = PlayerCombatTarget.IsValid() ? PlayerCombatTarget->GetCombatTargetActor() : nullptr;

	if (Target.Get() != next)
	{
		UnbindTarget();

		if (IsValid(next) && !next->IsActorBeingDestroyed())
		{
			Target = next;
			TargetHealth = next->FindComponentByClass<UCHealthComponent>();
			TargetBalance = next->FindComponentByClass<UCBalanceComponent>();
			TargetExecution = next->FindComponentByClass<UCExecutionCollaborationComponent>();

			next->OnEndPlay.AddUniqueDynamic(this, &ThisClass::HandleTargetEndPlay);

			if (TargetHealth.IsValid())
			{
				TargetHealth->OnHealthValuesChanged.AddUObject(this, &ThisClass::RefreshView);
				TargetHealth->OnDeadStateChanged.AddUObject(this, &ThisClass::HandleDeadStateChanged);
			}

			if (TargetBalance.IsValid())
				TargetBalance->OnBalanceValuesChanged.AddUObject(this, &ThisClass::RefreshView);
		}
	}

	RefreshView();
}

void UCCombatHUDPresenterComponent::UnbindTarget()
{
	if (Target.IsValid()) Target->OnEndPlay.RemoveDynamic(this, &ThisClass::HandleTargetEndPlay);

	if (TargetHealth.IsValid())
	{
		TargetHealth->OnHealthValuesChanged.RemoveAll(this);
		TargetHealth->OnDeadStateChanged.RemoveAll(this);
	}

	if (TargetBalance.IsValid()) TargetBalance->OnBalanceValuesChanged.RemoveAll(this);

	Target.Reset();
	TargetHealth.Reset();
	TargetBalance.Reset();
	TargetExecution.Reset();
	// Also reset presentation when switching controlled pawns with equal target revisions.
	ViewData.bHasTarget = false;
	ViewData.bTargetLethalHealth = false;
	if (Widget) Widget->ApplyViewData(ViewData);
}

// Presentation Runtime

void UCCombatHUDPresenterComponent::ResetParryPresentationRuntime()
{
	ParryHighlightUntil = 0.0;
	LastParryResultSerial = 0;
}

// View Synchronization

void UCCombatHUDPresenterComponent::RefreshView()
{
	const FHUDActionViewData previousActions = ViewData.Actions;

	ViewData = FCombatHUDViewData();

	ViewData.Actions = previousActions;
	ViewData.bHasPlayer = Player.IsValid() && !Player->IsActorBeingDestroyed();

	if (ViewData.bHasPlayer)
	{
		ViewData.PlayerHealth = ReadHealth(PlayerHealth.Get());
		ViewData.PlayerShield = ReadShield(PlayerHealth.Get());
		if (Player->GetMaxBurstGauge() > 0)
		{
			ViewData.PlayerBurstGauge.Availability = EHUDResourceAvailability::Available;
			ViewData.PlayerBurstGauge.Current = Player->GetCurrentBurstGauge();
			ViewData.PlayerBurstGauge.Maximum = Player->GetMaxBurstGauge();
		}
		if (Player->GetMaxBetaEnergy() > 0)
		{
			ViewData.PlayerBetaEnergy.Availability = EHUDResourceAvailability::Available;
			ViewData.PlayerBetaEnergy.Current = Player->GetCurrentBetaEnergy();
			ViewData.PlayerBetaEnergy.Maximum = Player->GetMaxBetaEnergy();
		}
		ViewData.TargetRevision = PlayerCombatTarget.IsValid() ? PlayerCombatTarget->GetCombatTargetRevision() : 0;

		ViewData.bHasTarget = Target.IsValid() && !Target->IsActorBeingDestroyed()
			&& TargetHealth.IsValid() && TargetHealth->IsAlive()
			&& PlayerCombatTarget.IsValid() && PlayerCombatTarget->GetCombatTargetActor() == Target.Get();

		if (ViewData.bHasTarget)
		{
			const auto* overheadHUD = Target->FindComponentByClass<UCEnemyOverheadHUDComponent>();
			ViewData.bTargetUsesOverheadGauges = IsValid(overheadHUD) && overheadHUD->IsShowingGauges();
			ViewData.TargetHealth = ReadHealth(TargetHealth.Get());
			ViewData.TargetShield = ReadShield(TargetHealth.Get());
			ViewData.bTargetLethalHealth = ReadTargetLethalHealth();
			if (TargetHealth.IsValid() && TargetHealth->UsesBossBreakRules() && TargetHealth->IsAlive())
			{
				ViewData.bTargetShieldBroken = TargetHealth->GetMaxShield() > 0.f && TargetHealth->GetCurrentShield() <= 0.f;
				ViewData.ArmorBreakSeconds = FMath::CeilToInt(TargetHealth->GetArmorBreakSecondsRemaining());
				ViewData.ArmorBreakDamagePercent = FMath::RoundToInt((TargetHealth->GetIncomingHPDamageMultiplier() - 1.f) * 100.f);
			}

			const ACEnemy* enemy = Cast<ACEnemy>(Target.Get());
			ViewData.TargetName = enemy && !enemy->GetCombatHUDDisplayName().IsEmpty() ? enemy->GetCombatHUDDisplayName() : NSLOCTEXT("CombatHUD", "Target", "TARGET");

			if (TargetBalance.IsValid())
			{
				ViewData.BalanceMaximum = FMath::Max(0, TargetBalance->GetBalanceThreshold());
				ViewData.BalanceRemaining = FMath::Clamp(ViewData.BalanceMaximum - TargetBalance->GetCurrentBalanceCount(), 0, ViewData.BalanceMaximum);
			}
		}
	}

	if (Widget) Widget->ApplyViewData(ViewData);

	RefreshActions();
}

void UCCombatHUDPresenterComponent::RefreshActions()
{
	FHUDActionViewData next;
	if (Player.IsValid() && !Player->IsActorBeingDestroyed() && PlayerHealth.IsValid() && PlayerHealth->IsAlive())
	{
		EActionRequestRejectReason reason;
		next.OverdriveCost = Player->GetOverdriveBurstCost();
		next.OverdriveSeconds = FMath::CeilToInt(Player->GetOverdriveSecondsRemaining());
		next.OverdriveDamagePercent = FMath::RoundToInt((Player->GetOutgoingHPDamageMultiplier() - 1.f) * 100.f);
		next.OverdriveSpeedPercent = FMath::RoundToInt((Player->GetBasicAttackSpeedMultiplier() - 1.f) * 100.f);
		next.bOverdriveReady = Player->CanActivateOverdrive() && ActionOrchestrator.IsValid()
			&& ActionOrchestrator->QueryCombatActionAvailability(ECombatActionIntent::Overdrive, reason);
		if (ActionOrchestrator.IsValid())
		{
			next.Guard = ActionOrchestrator->QueryCombatActionAvailability(ECombatActionIntent::Guard, reason) ? EHUDActionState::Ready : EHUDActionState::Unavailable;
			next.Dodge = ActionOrchestrator->QueryCombatActionAvailability(ECombatActionIntent::Dodge, reason) ? EHUDActionState::Ready : EHUDActionState::Unavailable;
		}

		next.bCounterOpportunityOpen = Defense.IsValid() && Defense->GetOpenCounterOpportunityTarget();

		const bool bExternalInputAllowed = !Execution.IsValid() || Execution->GetExternalCombatInputPolicy() == EExternalCombatInputPolicy::Normal;
		const auto readActionState = [&](EActionType InType, ECombatActionIntent InIntent)
		{
			if (bExternalInputAllowed && Actions.IsValid() && Actions->IsActiveActionType(InType))
				return EHUDActionState::Active;

			return ActionOrchestrator.IsValid() && ActionOrchestrator->QueryCombatActionAvailability(InIntent, reason)
				? EHUDActionState::Ready : EHUDActionState::Unavailable;
		};
		const auto readBetaSkill = [&](EActionType InType, ECombatActionIntent InIntent)
		{
			FHUDSkillViewData skill;
			skill.Cost = Player->GetBetaEnergyCost(InType);
			skill.bCanAfford = Player->CanSpendBetaEnergy(InType);
			skill.State = readActionState(InType, InIntent);
			return skill;
		};

		next.GroundDash = readActionState(EActionType::GroundDash, ECombatActionIntent::GroundDash);
		FActionExecutionContext groundDashContext;
		const FActionDataKey groundDashKey{ EActionType::GroundDash, CActionIndexConstants::FirstActionIndex };
		if (Actions.IsValid() && Actions->FindPreparedActionContext(groundDashKey, groundDashContext))
		{
			if (const UCAction_GroundDash* dash = Cast<UCAction_GroundDash>(groundDashContext.ActionExecutor))
			{
				next.GroundDashCooldownEndTime = dash->GetCooldownEndTime();
				next.GroundDashCooldownDuration = dash->GetCooldownDuration();
			}
		}
		next.Triplet = readBetaSkill(EActionType::Triplet, ECombatActionIntent::Triplet);
		next.Slash = readBetaSkill(EActionType::Slash, ECombatActionIntent::Slash);
		next.Shockwave = readBetaSkill(EActionType::Shockwave, ECombatActionIntent::Shockwave);
		const FActionDataKey shieldBreakerKey{ EActionType::ShieldBreaker, CActionIndexConstants::FirstActionIndex };
		FActionExecutionContext shieldBreakerContext;
		if (Actions.IsValid() && Actions->FindPreparedActionContext(shieldBreakerKey, shieldBreakerContext))
			next.ShieldBreaker = readBetaSkill(EActionType::ShieldBreaker, ECombatActionIntent::ShieldBreaker);

		const FCounterInputChoice counter = Player->QueryCounterInput();
		if (counter.Intent == ECombatActionIntent::CounterRush)
			next.CounterRush = EHUDActionState::Ready;
		else if (counter.Intent == ECombatActionIntent::CounterAttack)
		{
			next.bCounterAttackOpportunityOpen = true;
			next.CounterAttack.Cost = counter.BurstCost;
			next.CounterAttack.bCanAfford = counter.bCanAfford;
			next.CounterAttack.State = counter.bCanExecute ? EHUDActionState::Ready : EHUDActionState::Unavailable;
		}

		if (bExternalInputAllowed && Defense.IsValid() && Defense->IsGuardingPose())
			next.Guard = EHUDActionState::Active;

		if (bExternalInputAllowed && Actions.IsValid() && Actions->IsActiveActionType(EActionType::Dodge))
			next.Dodge = EHUDActionState::Active;

		next.bPerfectDodgeActive = bExternalInputAllowed && Defense.IsValid() && Defense->IsPerfectDodgeExecutionActive();
		if (next.bPerfectDodgeActive)
			next.Dodge = EHUDActionState::Active;

		if (bExternalInputAllowed && Actions.IsValid() && Actions->IsActiveActionType(EActionType::CounterRush))
			next.CounterRush = EHUDActionState::Active;

		if (bExternalInputAllowed && Actions.IsValid() && Actions->IsActiveActionType(EActionType::CounterAttack))
			next.CounterAttack.State = EHUDActionState::Active;

		if (Execution.IsValid())
		{
			const FExecutionCollaborationRuntimeSnapshot session = Execution->GetExecutionCollaborationRuntimeSnapshot();

			EExecutionAvailabilityBlock block;
			if (session.bHasActiveSession && session.bIsSourceRole)
			{
				next.Execution = EHUDActionState::Active;
				next.ExecutionOutcome = session.CollaborationContext.OutcomePolicy;
			}
			else if (LockAssist.IsValid() && LockAssist->IsTargetLockActive()
				&& Execution->QueryCombatExecutionAvailability(block, next.ExecutionOutcome))
				next.Execution = EHUDActionState::Ready;
		}

		next.bParrySuccess = GetWorld() && GetWorld()->GetTimeSeconds() < ParryHighlightUntil;
	}
	else
	{
		ParryHighlightUntil = 0.0;
	}

	if (next == ViewData.Actions) return;
	ViewData.Actions = next;

	if (Widget) Widget->ApplyActionViewData(next);
}

bool UCCombatHUDPresenterComponent::ReadTargetLethalHealth() const
{
	if (!ViewData.bHasTarget || !TargetExecution.IsValid()) return false;
	const FExecutionCollaborationRuntimeSnapshot session = TargetExecution->GetExecutionCollaborationRuntimeSnapshot();
	if (session.bHasActiveSession && !session.bIsSourceRole)
		return session.CollaborationContext.OutcomePolicy == EExecutionOutcomePolicy::Lethal;
	return TargetExecution->IsInLethalExecutionHealthRange(Execution.Get());
}

void UCCombatHUDPresenterComponent::RefreshTargetStatus()
{
	const bool lethal = ReadTargetLethalHealth();
	const int32 seconds = TargetHealth.IsValid() ? FMath::CeilToInt(TargetHealth->GetArmorBreakSecondsRemaining()) : 0;
	const int32 percent = seconds > 0 ? FMath::RoundToInt((TargetHealth->GetIncomingHPDamageMultiplier() - 1.f) * 100.f) : 0;
	if (ViewData.bTargetLethalHealth == lethal && ViewData.ArmorBreakSeconds == seconds
		&& ViewData.ArmorBreakDamagePercent == percent) return;

	ViewData.bTargetLethalHealth = lethal;
	ViewData.ArmorBreakSeconds = seconds;
	ViewData.ArmorBreakDamagePercent = percent;
	if (Widget) Widget->ApplyViewData(ViewData);
}

// Event Handlers

void UCCombatHUDPresenterComponent::HandleEnergyValuesChanged()
{
	if (!Player.IsValid()) return;

	// Training sets both balances before notifying the HUD about each resource.
	if (ViewData.PlayerBetaEnergy.Current == Player->GetCurrentBetaEnergy()
		&& ViewData.PlayerBetaEnergy.Maximum == Player->GetMaxBetaEnergy()
		&& ViewData.PlayerBurstGauge.Current == Player->GetCurrentBurstGauge()
		&& ViewData.PlayerBurstGauge.Maximum == Player->GetMaxBurstGauge()) return;

	RefreshView();
}

void UCCombatHUDPresenterComponent::HandlePlayerCombatResult(const FCombatSignalTargetPacket& Packet)
{
	if (!Player.IsValid()
		|| !PlayerHealth.IsValid()
		|| !PlayerHealth->IsAlive()
		|| Packet.Context.TargetActor != Player.Get()
		|| !Packet.Result.bAccepted
		|| Packet.Result.DefenseOutcome != EDamageDefenseOutcome::Parry
		|| Packet.ResultSerial == 0 || Packet.ResultSerial <= LastParryResultSerial) return;

	LastParryResultSerial = Packet.ResultSerial;
	ParryHighlightUntil = GetWorld() ? GetWorld()->GetTimeSeconds() + 0.25 : 0.0;
}

void UCCombatHUDPresenterComponent::HandleTargetChanged(const FCombatTargetChange&)
{
	RefreshTarget();
}

void UCCombatHUDPresenterComponent::HandleDeadStateChanged(EDeadState, EDeadState)
{
	RefreshView();
}

void UCCombatHUDPresenterComponent::HandlePlayerEndPlay(AActor*, EEndPlayReason::Type)
{
	SetControlledPlayer(nullptr);
}

void UCCombatHUDPresenterComponent::HandleTargetEndPlay(AActor* Actor, EEndPlayReason::Type)
{
	if (Target.Get() != Actor) return;

	UnbindTarget();
	RefreshView();
}
