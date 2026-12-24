#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/CActionFacingProbe.h"

#include "Component/CCombatResourceComponent.h"
#include "Component/CCombatTimedEffectComponent.h"
#include "Component/CHealthComponent.h"
#include "Type/CCharacterComponentReferenceTypes.h"
#include "Type/CExecutionCollaborationTypes.h"
#include "Engine/World.h"
#include "Misc/ScopeExit.h"
#include "TimerManager.h"
#include "UObject/Script.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatTimedEffectLifecycleTest, "Portfolio.Combat.TimedEffect.OverdriveLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatTimedEffectLifecycleTest::RunTest(const FString&)
{
	FEditorScriptExecutionGuard scriptExecutionGuard;
	UWorld* world = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("World"), world)) return false;
	ON_SCOPE_EXIT { world->DestroyWorld(false); };

	auto* player = world->SpawnActor<ACActionFacingCharacterProbe>();
	if (!TestNotNull(TEXT("Player"), player)) return false;
	auto* effects = player->FindComponentByClass<UCCombatTimedEffectComponent>();
	auto* resources = player->GetCombatResourceComp();
	if (!TestNotNull(TEXT("Effects"), effects) || !TestNotNull(TEXT("Resources"), resources)) return false;

	FCharacterComponentReferences refs;
	refs.OwnerCharacter = player;
	refs.HealthComponent = player->GetHealthComp();
	refs.HealthComponent->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::ClampCurrent);
	resources->InitializeReferences(refs);
	auto* maximum = FindFProperty<FIntProperty>(player->GetClass(), TEXT("MaxBurstGauge"));
	if (!TestNotNull(TEXT("BU capacity"), maximum)) return false;
	maximum->SetPropertyValue_InContainer(player, 1200);
	player->DispatchBeginPlay();

	constexpr auto effect = ECombatTimedEffect::Overdrive;
	const FCombatTimedEffectSpec spec{14.f, 1.25f, 1.1f};
	int32 expirations = 0;
	const FDelegateHandle expiryHandle = effects->OnExpired.AddLambda([&](ECombatTimedEffect InEffect)
	{
		TestTrue(TEXT("Expired effect"), InEffect == effect);
		TestEqual(TEXT("Cleared before callback"), player->GetOutgoingHPDamageMultiplier(), 1.f);
		++expirations;
	});
	ON_SCOPE_EXIT { effects->OnExpired.Remove(expiryHandle); };

	player->PrepareTrainingEnergy(0, 599);
	TestFalse(TEXT("Zero request"), effects->TryApply(effect, 0, spec, [] { return true; }));
	TestFalse(TEXT("Invalid duration"), effects->TryApply(effect, 1, {}, [] { return true; }));
	TestFalse(TEXT("Insufficient BU at commit"), effects->TryApply(effect, 1, spec, [&]()
	{
		return resources->TrySpendBurstGauge(600, 1);
	}));
	TestEqual(TEXT("Failed cost preserves BU"), player->GetCurrentBurstGauge(), 599);
	TestTrue(TEXT("Failed cost rolls back"), effects->ActiveEffects.IsEmpty());
	TestEqual(TEXT("No speed bonus on failure"), player->GetBasicAttackSpeedMultiplier(), 1.f);

	player->PrepareTrainingEnergy(0, 1200);
	int32 charges = 0;
	auto& changed = resources->OnBurstGaugeValuesChanged;
	const FDelegateHandle costHandle = changed.AddLambda([&]()
	{
		++charges;
		TestEqual(TEXT("Effect visible during cost notification"), player->GetOverdriveSecondsRemaining(), 14.f);
		TestEqual(TEXT("Damage"), player->GetOutgoingHPDamageMultiplier(), 1.25f);
		TestFalse(TEXT("No recursive activation"), player->TryActivateOverdrive(3));
	});
	const bool bApplied = player->TryActivateOverdrive(2);
	changed.Remove(costHandle);
	if (!TestTrue(TEXT("Activation"), bApplied)) return false;
	TestFalse(TEXT("Duplicate activation"), player->TryActivateOverdrive(2));
	TestEqual(TEXT("Single notification"), charges, 1);
	TestEqual(TEXT("Single charge"), player->GetCurrentBurstGauge(), 600);

	resources->InitializeReferences(refs);
	resources->InitializeReferences(refs);
	player->ReleaseOverdriveCast(1);
	if (!TestTrue(TEXT("Still pending"), effects->ActiveEffects.Contains(effect))) return false;
	TestEqual(TEXT("Old release ignored"), effects->ActiveEffects[effect].RequestSerial, 2u);
	TestEqual(TEXT("Speed after reinjection"), player->GetBasicAttackSpeedMultiplier(), 1.1f);
	player->ReleaseOverdriveCast(2);
	const auto first = effects->ActiveEffects[effect];
	TestTrue(TEXT("Timer started"), world->GetTimerManager().TimerExists(first.ExpiryTimer));
	player->ReleaseOverdriveCast(2);
	TestTrue(TEXT("Duplicate release keeps timer"), effects->ActiveEffects[effect].ExpiryTimer == first.ExpiryTimer);
	TestFalse(TEXT("Recast during countdown"), player->TryActivateOverdrive(3));
	effects->ActiveEffects[effect].EndTime = world->GetTimeSeconds();
	TestEqual(TEXT("Deadline wins before callback"), player->GetOutgoingHPDamageMultiplier(), 1.f);
	TestTrue(TEXT("New application with reused serial"), effects->TryApply(effect, 2, spec, [] { return true; }));
	player->ReleaseOverdriveCast(2);
	effects->HandleExpiry(effect, first.ApplicationId);
	TestEqual(TEXT("Old callback cannot expire reused serial"), player->GetOverdriveSecondsRemaining(), 14.f);
	TestFalse(TEXT("Replaced timer cancelled"), world->GetTimerManager().TimerExists(first.ExpiryTimer));
	const auto resetTimer = effects->ActiveEffects[effect].ExpiryTimer;
	effects->ResetEffects();
	TestFalse(TEXT("Reset cancels timer"), world->GetTimerManager().TimerExists(resetTimer));

	TestFalse(TEXT("Outer transaction failed"), effects->TryApply(effect, 3, spec, [&]()
	{
		effects->ResetEffects();
		TestTrue(TEXT("Independent replacement"), player->TryActivateOverdrive(4));
		return false;
	}));
	if (!TestTrue(TEXT("Replacement survives stale rollback"), effects->ActiveEffects.Contains(effect))) return false;
	player->ReleaseOverdriveCast(2);
	TestEqual(TEXT("Pending replacement"), effects->ActiveEffects[effect].RequestSerial, 4u);
	player->ReleaseOverdriveCast(4);
	const auto second = effects->ActiveEffects[effect];
	resources->InitializeReferences(refs);
	TestTrue(TEXT("Reinjection preserves timer"), effects->ActiveEffects[effect].ExpiryTimer == second.ExpiryTimer);
	effects->HandleExpiry(effect, first.ApplicationId);
	TestTrue(TEXT("Stale expiry leaves new timer"), world->GetTimerManager().TimerExists(second.ExpiryTimer));
	TestEqual(TEXT("No stale notification"), expirations, 0);

	auto* targetActor = world->SpawnActor<ACharacter>();
	if (!TestNotNull(TEXT("Target"), targetActor)) return false;
	auto* target = NewObject<UCHealthComponent>(targetActor);
	FCharacterComponentReferences targetRefs;
	targetRefs.OwnerCharacter = targetActor;
	targetRefs.CombatTimedEffectComponent = NewObject<UCCombatTimedEffectComponent>(targetActor);
	target->InitializeReferences(targetRefs);
	auto* bossRules = FindFProperty<FBoolProperty>(target->GetClass(), TEXT("bUseBossBreakRules"));
	if (!TestNotNull(TEXT("Boss rules"), bossRules)) return false;
	bossRules->SetPropertyValue_InContainer(target, true);
	target->InitializeHealth(1000.f, 1000.f, EMaxHPUpdatePolicy::ClampCurrent);
	FExecutionSessionId session;
	session.SourceActor = player;
	session.Serial = 1;
	TestTrue(TEXT("Target debuff"), target->TryApplyExecutionArmorBreak(session));
	target->StartArmorBreakCountdown(session);
	const auto combinedDamage = [&]()
	{
		return 90.f * player->GetOutgoingHPDamageMultiplier() * target->GetShieldHPDamageMultiplier()
			* target->GetIncomingHPDamageMultiplier();
	};
	TestEqual(TEXT("Combined multipliers without shield"), combinedDamage(), 146.25f);

	++GFrameCounter;
	world->GetTimerManager().Tick(0.f);
	++GFrameCounter;
	world->GetTimerManager().Tick(13.9f);
	TestEqual(TEXT("No early expiry"), expirations, 0);
	++GFrameCounter;
	world->GetTimerManager().Tick(0.2f);
	TestEqual(TEXT("Timer expires once"), expirations, 1);
	effects->HandleExpiry(effect, second.ApplicationId);
	TestEqual(TEXT("Duplicate expiry ignored"), expirations, 1);
	TestEqual(TEXT("Armor break still independent"), combinedDamage(), 117.f);
	TestEqual(TEXT("Speed restored"), player->GetBasicAttackSpeedMultiplier(), 1.f);

	player->PrepareTrainingEnergy(0, 600);
	const FDelegateHandle deathHandle = changed.AddLambda([&]()
	{
		refs.HealthComponent->CommitSeparatedCombatDamage(1000.f, 1000.f);
	});
	TestTrue(TEXT("Charge committed before death"), player->TryActivateOverdrive(5));
	changed.Remove(deathHandle);
	player->ReleaseOverdriveCast(5);
	TestTrue(TEXT("Death cleared pending effect"), effects->ActiveEffects.IsEmpty());
	TestEqual(TEXT("No death refund"), player->GetCurrentBurstGauge(), 0);
	TestEqual(TEXT("Death does not signal natural expiry"), expirations, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatArmorBreakLifecycleTest, "Portfolio.Combat.TimedEffect.ArmorBreakLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatArmorBreakLifecycleTest::RunTest(const FString&)
{
	FEditorScriptExecutionGuard scriptExecutionGuard;
	UWorld* world = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("World"), world)) return false;
	ON_SCOPE_EXIT { world->DestroyWorld(false); };

	auto* actor = world->SpawnActor<ACharacter>();
	if (!TestNotNull(TEXT("Target"), actor)) return false;
	auto* health = NewObject<UCHealthComponent>(actor);
	auto* effects = NewObject<UCCombatTimedEffectComponent>(actor);
	auto* bossRules = FindFProperty<FBoolProperty>(health->GetClass(), TEXT("bUseBossBreakRules"));
	if (!TestNotNull(TEXT("Boss rules"), bossRules)) return false;

	FCharacterComponentReferences refs;
	refs.OwnerCharacter = actor;
	refs.CombatTimedEffectComponent = effects;
	health->InitializeReferences(refs);
	health->InitializeHealth(1000.f, 1000.f, EMaxHPUpdatePolicy::ClampCurrent);
	FExecutionSessionId first;
	first.SourceActor = world->SpawnActor<AActor>();
	first.Serial = 1;
	FExecutionSessionId other = first;
	other.SourceActor = world->SpawnActor<AActor>();
	if (!TestTrue(TEXT("Sources"), first.IsValidMinimal() && other.IsValidMinimal())) return false;
	TestFalse(TEXT("Ordinary enemy"), health->TryApplyExecutionArmorBreak(first));
	bossRules->SetPropertyValue_InContainer(health, true);
	TestFalse(TEXT("Invalid session"), health->TryApplyExecutionArmorBreak({}));
	TestFalse(TEXT("Invalid duration"), effects->TryApplyArmorBreak(first, 0.f, 1.3f));
	health->TakeDamage(500.f);

	constexpr auto effect = ECombatTimedEffect::ArmorBreak;
	int32 notifications = 0;
	const auto changed = health->OnHealthValuesChanged.AddLambda([&]() { ++notifications; });
	ON_SCOPE_EXIT { health->OnHealthValuesChanged.Remove(changed); };
	if (!TestTrue(TEXT("Commit"), health->TryApplyExecutionArmorBreak(first))) return false;
	TestFalse(TEXT("Duplicate before release"), health->TryApplyExecutionArmorBreak(first));
	TestEqual(TEXT("Single activation notification"), notifications, 1);
	TestEqual(TEXT("Immediate multiplier"), health->GetIncomingHPDamageMultiplier(), 1.3f);
	TestEqual(TEXT("Full duration during execution"), health->GetArmorBreakSecondsRemaining(), 18.f);
	health->StartArmorBreakCountdown(other);
	TestFalse(TEXT("Same serial, different source"), effects->ActiveEffects[effect].EndTime.IsSet());
	health->StartArmorBreakCountdown(first);
	const auto old = effects->ActiveEffects[effect];
	auto& timers = world->GetTimerManager();
	TestTrue(TEXT("Timer after release"), timers.TimerExists(old.ExpiryTimer));
	health->StartArmorBreakCountdown(first);
	TestFalse(TEXT("Duplicate during countdown"), health->TryApplyExecutionArmorBreak(first));
	health->InitializeReferences(refs);
	TestEqual(TEXT("Reinjection preserves HP"), health->GetCurrentHP(), 500.f);
	TestEqual(TEXT("No duplicate notification"), notifications, 1);
	if (!TestTrue(TEXT("Reinjection preserves effect"), effects->ActiveEffects.Contains(effect))) return false;
	TestTrue(TEXT("Same timer"), effects->ActiveEffects[effect].ExpiryTimer == old.ExpiryTimer);
	TestTrue(TEXT("Same deadline"), effects->ActiveEffects[effect].EndTime == old.EndTime);

	if (!TestTrue(TEXT("New execution refreshes"), health->TryApplyExecutionArmorBreak(other))) return false;
	TestFalse(TEXT("Old timer cleared"), timers.TimerExists(old.ExpiryTimer));
	health->StartArmorBreakCountdown(first);
	TestFalse(TEXT("Old release ignored"), effects->ActiveEffects[effect].EndTime.IsSet());
	health->StartArmorBreakCountdown(other);
	effects->HandleExpiry(effect, old.ApplicationId);
	TestEqual(TEXT("Stale callback ignored"), health->GetIncomingHPDamageMultiplier(), 1.3f);
	int32 expirations = 0;
	const auto expired = effects->OnExpired.AddLambda([&](ECombatTimedEffect InEffect)
	{
		TestTrue(TEXT("Only armor break expired"), InEffect == effect);
		TestEqual(TEXT("Removed before expiry notification"), health->GetIncomingHPDamageMultiplier(), 1.f);
		++expirations;
	});
	ON_SCOPE_EXIT { effects->OnExpired.Remove(expired); };
	++GFrameCounter;
	timers.Tick(0.f);
	++GFrameCounter;
	timers.Tick(17.99f);
	TestEqual(TEXT("Not expired early"), expirations, 0);
	++GFrameCounter;
	timers.Tick(0.02f);
	TestEqual(TEXT("Single expiry"), expirations, 1);
	TestEqual(TEXT("Bonus removed"), health->GetArmorBreakSecondsRemaining(), 0.f);

	++first.Serial;
	TestTrue(TEXT("Independent buff"), effects->TryApply(ECombatTimedEffect::Overdrive, 1, {14.f, 1.25f, 1.1f}, [] { return true; }));
	TestTrue(TEXT("Apply before reset"), health->TryApplyExecutionArmorBreak(first));
	health->InitializeHealth(1000.f, 1000.f, EMaxHPUpdatePolicy::ClampCurrent);
	TestFalse(TEXT("Explicit reset removes pending debuff"), effects->ActiveEffects.Contains(effect));
	TestEqual(TEXT("Reset preserves other effect"), effects->GetSecondsRemaining(ECombatTimedEffect::Overdrive), 14.f);

	++first.Serial;
	if (!TestTrue(TEXT("Apply before death"), health->TryApplyExecutionArmorBreak(first))) return false;
	health->StartArmorBreakCountdown(first);
	const auto dying = effects->ActiveEffects[effect];
	const auto onDeath = health->OnDeadStateChanged.AddLambda([&](EDeadState, EDeadState)
	{
		TestFalse(TEXT("Cleared before death notification"), effects->ActiveEffects.Contains(effect));
	});
	TestTrue(TEXT("Kill"), health->TryKill());
	health->OnDeadStateChanged.Remove(onDeath);
	TestFalse(TEXT("Death clears timer"), timers.TimerExists(dying.ExpiryTimer));
	TestFalse(TEXT("No activation on corpse"), health->TryApplyExecutionArmorBreak(other));
	health->StartArmorBreakCountdown(first);
	effects->HandleExpiry(effect, dying.ApplicationId);
	TestEqual(TEXT("No expiry notification on death"), expirations, 1);
	return true;
}

#endif
