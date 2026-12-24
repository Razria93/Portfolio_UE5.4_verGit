#include "System/Combat/CBossEncounter.h"

#include "Character/Enemy/CEnemy.h"
#include "Character/Player/CPlayer.h"
#include "Component/CCombatSignalTargetComponent.h"
#include "Component/CCombatTargetComponent.h"
#include "Component/CHealthComponent.h"
#include "UI/SBossVictoryResult.h"

#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

ACBossEncounter::ACBossEncounter()
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> shade(TEXT("/Game/08_UI/CombatHUD/EncounterResult/T_HUDVictoryShade"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> emblem(TEXT("/Game/08_UI/CombatHUD/EncounterResult/T_HUDVictoryEmblem"));
	VictoryShade = shade.Object;
	VictoryEmblem = emblem.Object;
}

// Lifecycle

void ACBossEncounter::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	if (UCHealthComponent* bossHealth = BossHealth.Get()) bossHealth->OnDeadStateChanged.RemoveAll(this);
	if (IsValid(Boss))
	{
		if (UCCombatTargetComponent* target = Boss->GetCombatTargetComp()) target->OnCombatTargetChanged.RemoveAll(this);
		if (UCCombatSignalTargetComponent* signals = Boss->GetCombatSignalTargetComp())
		{
			signals->OnCombatSignalTargetAccepted.RemoveAll(this);
			signals->OnExecutionOutcomeApplied.RemoveAll(this);
		}
	}

	Super::EndPlay(InEndPlayReason);
}

void ACBossEncounter::StartEncounter()
{
	if (!IsValid(Boss)) return;
	UCHealthComponent* bossHealth = Boss->GetHealthComp();
	if (!IsValid(bossHealth)) return;

	BossHealth = bossHealth;
	bossHealth->OnDeadStateChanged.AddUObject(this, &ACBossEncounter::HandleBossDeadStateChanged);
	if (UCCombatTargetComponent* target = Boss->GetCombatTargetComp())
		target->OnCombatTargetChanged.AddUObject(this, &ThisClass::HandleBossTargetChanged);
	if (UCCombatSignalTargetComponent* signals = Boss->GetCombatSignalTargetComp())
	{
		signals->OnCombatSignalTargetAccepted.AddUObject(this, &ThisClass::HandleAcceptedContact);
		signals->OnExecutionOutcomeApplied.AddUObject(this, &ThisClass::HandleExecutionApplied);
	}
	EncounterName = Boss->GetCombatHUDDisplayName();
	UE_LOG(LogBossEncounter, Log, TEXT("Ready | Boss=%s"), *GetNameSafe(Boss));

	Super::StartEncounter();
	HandleBossDeadStateChanged(EDeadState::Alive, bossHealth->GetDeadState());
}

void ACBossEncounter::OnPlayerChanged(const ACPlayer* InPlayer)
{
	if (UCCombatSignalTargetComponent* signals = PlayerSignals.Get()) signals->OnCombatSignalTargetAccepted.RemoveAll(this);
	PlayerSignals.Reset();
	if (!InPlayer) return;

	PlayerSignals = InPlayer->GetCombatSignalTargetComp();
	if (PlayerSignals.IsValid()) PlayerSignals->OnCombatSignalTargetAccepted.AddUObject(this, &ThisClass::HandleAcceptedContact);
	if (IsValid(Boss) && Boss->GetCombatTargetComp())
		StartCombatClock(Boss->GetCombatTargetComp()->GetCombatTargetActor());
}

// Victory Record

void ACBossEncounter::HandleBossTargetChanged(const FCombatTargetChange& InChange)
{
	StartCombatClock(InChange.CurrentSnapshot.TargetActor);
}

void ACBossEncounter::StartCombatClock(AActor* InPlayer)
{
	if (CombatStartedAt >= 0. || GetResult() != EResult::InProgress
		|| !InPlayer || GetLocalPawn() != InPlayer) return;

	CombatStartedAt = GetWorld()->GetAudioTimeSeconds();
	UE_LOG(LogBossEncounter, Log, TEXT("Combat started | Time=%.4f"), CombatStartedAt);
}

void ACBossEncounter::HandleAcceptedContact(const FCombatSignalTargetPacket& InPacket)
{
	APawn* player = GetLocalPawn();
	if (!player || GetResult() != EResult::InProgress || !InPacket.Result.bAccepted) return;

	if (InPacket.Context.SourceActor == player && InPacket.Context.TargetActor == Boss)
	{
		StartCombatClock(player);
		return;
	}
	if (InPacket.Context.SourceActor != Boss || InPacket.Context.TargetActor != player) return;
	StartCombatClock(player);

	switch (InPacket.Result.DefenseOutcome)
	{
	case EDamageDefenseOutcome::Parry:
		++VictoryRecord.Parries;
		break;
	case EDamageDefenseOutcome::PerfectDodge:
		++VictoryRecord.PerfectDodges;
		break;
	default:
		break;
	}
}

void ACBossEncounter::HandleExecutionApplied(const FExecutionOutcomePacket& InPacket)
{
	const auto& context = InPacket.CollaborationContext;
	const APawn* player = GetLocalPawn();
	if (!player || context.SessionId.SourceActor != player || context.TargetSnapshot.TargetActor != Boss
		|| GetResult() == EResult::Defeat || IsResultReady()) return;

	// A killing execution resolves victory before the damage receiver publishes the applied outcome.
	if (context.OutcomePolicy == EExecutionOutcomePolicy::Lethal) ++VictoryRecord.LethalExecutions;
	else if (context.OutcomePolicy == EExecutionOutcomePolicy::Standard) ++VictoryRecord.StandardExecutions;
}

// Encounter Result

void ACBossEncounter::HandleBossDeadStateChanged(EDeadState InPreviousState, EDeadState InNewState)
{
	if (InNewState != EDeadState::Dead || !ResolveEncounter(EResult::Victory, Boss)) return;

	const double endedAt = GetWorld()->GetAudioTimeSeconds();
	VictoryRecord.ClearCentiseconds = CombatStartedAt >= 0. ? FMath::RoundToInt64((endedAt - CombatStartedAt) * 100.) : 0;
	UE_LOG(LogBossEncounter, Log, TEXT("Combat ended | Time=%.4f | ClearCs=%lld"), endedAt, VictoryRecord.ClearCentiseconds);
}

TSharedPtr<SWidget> ACBossEncounter::CreateVictoryWidget()
{
	UE_LOG(LogBossEncounter, Log, TEXT("Victory record | ClearCs=%lld | Parries=%d | PerfectDodges=%d | Standard=%d | Lethal=%d"),
		VictoryRecord.ClearCentiseconds, VictoryRecord.Parries, VictoryRecord.PerfectDodges, VictoryRecord.StandardExecutions, VictoryRecord.LethalExecutions);
	return SNew(SBossVictoryResult, VictoryRecord, EncounterName, VictoryShade.Get(), VictoryEmblem.Get(), VictoryFont.Get());
}
