#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "System/Combat/CBossEncounter.h"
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
	for (const ACBossEncounter::EResult result : { ACBossEncounter::EResult::Victory, ACBossEncounter::EResult::Defeat })
	{
		ACBossEncounter* encounter = world->SpawnActor<ACBossEncounter>();
		AActor* pending = world->SpawnActor<AActor>();
		AActor* other = world->SpawnActor<AActor>();
		pending->DispatchBeginPlay();
		encounter->ResolveEncounter(result, pending);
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
#endif
