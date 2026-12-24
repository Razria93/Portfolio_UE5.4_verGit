#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "System/Combat/CBossEncounter.h"
#include "System/Combat/CCombatEncounter.h"
#include "Character/Enemy/CEnemy.h"
#include "Character/Player/CPlayer.h"
#include "Component/CCombatSignalTargetComponent.h"
#include "Component/CHealthComponent.h"
#include "Type/CCombatSignalTargetTypes.h"
#include "Type/CExecutionCollaborationTypes.h"

#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "TimerManager.h"
#include "UObject/Script.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEncounterResultWaitsForRemovalTest, "Portfolio.Combat.Encounter.ResultWaitsForRemoval",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEncounterResultWaitsForRemovalTest::RunTest(const FString&)
{
	const FEditorScriptExecutionGuard scriptExecutionGuard;
	UWorld* world = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(world);
	for (const ACCombatEncounter::EResult result : { ACCombatEncounter::EResult::Victory, ACCombatEncounter::EResult::Defeat })
	{
		ACBossEncounter* encounter = world->SpawnActor<ACBossEncounter>();
		AActor* pending = world->SpawnActor<AActor>();
		AActor* other = world->SpawnActor<AActor>();
		pending->DispatchBeginPlay();
		TestTrue(TEXT("The first death locks the outcome"), encounter->ResolveEncounter(result, pending));
		const auto opposite = result == ACCombatEncounter::EResult::Victory
			? ACCombatEncounter::EResult::Defeat : ACCombatEncounter::EResult::Victory;
		TestFalse(TEXT("A competing death cannot replace the result"), encounter->ResolveEncounter(opposite, other));
		TestTrue(TEXT("The first outcome is retained"), encounter->GetResult() == result);
		TestFalse(TEXT("A confirmed death does not yet present an outcome"), encounter->bReadyToPresent);
		encounter->HandleDefeatedActorDestroyed(other);
		TestTrue(TEXT("An unrelated actor cannot release the pending result"), encounter->PendingRemoval.Get() == pending);
		TestTrue(TEXT("The defeated actor is destroyed in the fixture world"), pending->Destroy());
		TestFalse(TEXT("The destruction callback defers presentation until the next tick"), encounter->bReadyToPresent);
		++GFrameCounter;
		world->GetTimerManager().Tick(.016f);
		TestTrue(TEXT("The outcome becomes presentable after the defeated actor disappears"), encounter->bReadyToPresent);
		TestFalse(TEXT("The encounter releases its reference to the defeated actor"), encounter->PendingRemoval.Get(true) == pending);
	}
	GEngine->DestroyWorldContext(world);
	world->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEncounterPlayerObservationTest, "Portfolio.Combat.Encounter.PlayerObservation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEncounterPlayerObservationTest::RunTest(const FString&)
{
	const FEditorScriptExecutionGuard scriptExecutionGuard;
	UWorld* world = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(world);

	APlayerController* controller = world->SpawnActor<APlayerController>();
	// This isolated world skips controller PostInitializeComponents.
	world->AddController(controller);
	ACPlayer* first = world->SpawnActor<ACPlayer>();
	ACPlayer* next = world->SpawnActor<ACPlayer>(FVector(400.f, 0.f, 0.f), FRotator::ZeroRotator);
	controller->Possess(first);

	ACCombatEncounter* missingBoss = world->SpawnActor<ACBossEncounter>();
	missingBoss->DispatchBeginPlay();
	TestFalse(TEXT("A boss encounter without a boss does not observe the player"), missingBoss->PlayerHealth.IsValid());

	ACCombatEncounter* encounter = world->SpawnActor<ACCombatEncounter>();
	encounter->DispatchBeginPlay();
	TestTrue(TEXT("The base observes the possessed player"), encounter->PlayerHealth.Get() == first->GetHealthComp());
	controller->Possess(next);
	TestTrue(TEXT("The observer follows the new pawn"), encounter->PlayerHealth.Get() == next->GetHealthComp());

	first->GetHealthComp()->OnDeadStateChanged.Broadcast(EDeadState::Alive, EDeadState::Dead);
	TestTrue(TEXT("Late death from the old pawn has no effect"), encounter->GetResult() == ACCombatEncounter::EResult::InProgress);
	next->GetHealthComp()->OnDeadStateChanged.Broadcast(EDeadState::Alive, EDeadState::Dead);
	TestTrue(TEXT("Death is attributed to the new pawn"), encounter->PendingRemoval.Get() == next);
	TestTrue(TEXT("Death without an active reaction starts the fallback"), world->GetTimerManager().TimerExists(encounter->ResultTimer));
	encounter->RestartEncounter();
	TestFalse(TEXT("No restart before the result widget"), encounter->bRestartRequested);

	const FTimerHandle timer = encounter->ResultTimer;
	// The fixture does not initialize the entire level. Exercise teardown before weak delegates expire.
	encounter->EndPlay(EEndPlayReason::LevelTransition);
	TestFalse(TEXT("EndPlay cancels pending defeat"), world->GetTimerManager().TimerExists(timer));
	TestFalse(TEXT("EndPlay releases the health delegate"), next->GetHealthComp()->OnDeadStateChanged.IsBoundToObject(encounter));

	GEngine->DestroyWorldContext(world);
	world->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEncounterVictoryRecordTest, "Portfolio.Combat.Encounter.VictoryRecord",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEncounterVictoryRecordTest::RunTest(const FString&)
{
	const FEditorScriptExecutionGuard scriptExecutionGuard;
	UWorld* world = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(world);

	APlayerController* controller = world->SpawnActor<APlayerController>();
	// This isolated world skips controller PostInitializeComponents.
	world->AddController(controller);
	ACPlayer* player = world->SpawnActor<ACPlayer>();
	ACEnemy* boss = world->SpawnActor<ACEnemy>(FVector(400.f, 0.f, 0.f), FRotator::ZeroRotator);
	controller->Possess(player);
	ACBossEncounter* encounter = world->SpawnActor<ACBossEncounter>();
	encounter->Boss = boss;
	encounter->DispatchBeginPlay();

	FCombatSignalTargetPacket hit;
	hit.Context.SourceActor = boss;
	hit.Context.TargetActor = player;
	hit.Result.bAccepted = false;
	player->GetCombatSignalTargetComp()->OnCombatSignalTargetAccepted.Broadcast(hit);
	TestTrue(TEXT("Rejected contact does not start the clock"), encounter->CombatStartedAt < 0.);
	hit.Result.bAccepted = true;
	hit.Result.DefenseOutcome = EDamageDefenseOutcome::Parry;
	player->GetCombatSignalTargetComp()->OnCombatSignalTargetAccepted.Broadcast(hit);
	hit.Result.DefenseOutcome = EDamageDefenseOutcome::PerfectDodge;
	player->GetCombatSignalTargetComp()->OnCombatSignalTargetAccepted.Broadcast(hit);
	TestTrue(TEXT("A boss contact starts the clock"), encounter->CombatStartedAt >= 0.);

	FExecutionOutcomePacket execution;
	execution.CollaborationContext.SessionId.SourceActor = player;
	execution.CollaborationContext.TargetSnapshot.TargetActor = boss;
	execution.CollaborationContext.OutcomePolicy = EExecutionOutcomePolicy::Standard;
	boss->GetCombatSignalTargetComp()->OnExecutionOutcomeApplied.Broadcast(execution);
	boss->GetHealthComp()->OnDeadStateChanged.Broadcast(EDeadState::Alive, EDeadState::Dead);
	TestTrue(TEXT("Boss death locks victory"), encounter->GetResult() == ACBossEncounter::EResult::Victory);
	player->GetCombatSignalTargetComp()->OnCombatSignalTargetAccepted.Broadcast(hit);
	execution.CollaborationContext.OutcomePolicy = EExecutionOutcomePolicy::Lethal;
	boss->GetCombatSignalTargetComp()->OnExecutionOutcomeApplied.Broadcast(execution);
	TestEqual(TEXT("Parries"), encounter->VictoryRecord.Parries, 1);
	TestEqual(TEXT("No defense counts after victory"), encounter->VictoryRecord.PerfectDodges, 1);
	TestEqual(TEXT("Standard execution"), encounter->VictoryRecord.StandardExecutions, 1);
	TestEqual(TEXT("Last execution arrives after the death signal"), encounter->VictoryRecord.LethalExecutions, 1);

	// The fixture does not initialize the entire level. Exercise teardown before weak delegates expire.
	encounter->EndPlay(EEndPlayReason::LevelTransition);
	TestFalse(TEXT("Victory signals detach"), boss->GetCombatSignalTargetComp()->OnExecutionOutcomeApplied.IsBoundToObject(encounter));
	TestFalse(TEXT("Player contacts detach"), player->GetCombatSignalTargetComp()->OnCombatSignalTargetAccepted.IsBoundToObject(encounter));

	GEngine->DestroyWorldContext(world);
	world->DestroyWorld(false);
	return true;
}
#endif
