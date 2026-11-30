#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Component/CHealthComponent.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShieldDamageTest,
	"Portfolio.Combat.Shield.DamageCommit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FShieldDamageTest::RunTest(const FString& Parameters)
{
	UCHealthComponent* health = NewObject<UCHealthComponent>();
	const FFloatProperty* maxShield = FindFProperty<FFloatProperty>(UCHealthComponent::StaticClass(), TEXT("InitMaxShield"));
	const FFloatProperty* bonus = FindFProperty<FFloatProperty>(UCHealthComponent::StaticClass(), TEXT("ShieldBreakBonusDamage"));
	if (!TestNotNull(TEXT("Shield configuration"), maxShield) || !TestNotNull(TEXT("Shield break bonus"), bonus))
		return false;

	maxShield->SetPropertyValue_InContainer(health, 100.f);
	bonus->SetPropertyValue_InContainer(health, 20.f);
	health->InitializeHealth(1000.f, 1000.f, EMaxHPUpdatePolicy::FillToMax);

	int32 notifications = 0;
	bool bReenterOnShieldBreak = false;
	health->OnHealthValuesChanged.AddLambda([&]()
	{
		++notifications;
		if (!bReenterOnShieldBreak) return;

		bReenterOnShieldBreak = false;
		TestEqual(TEXT("Callback sees shield spent"), health->GetCurrentShield(), 0.f);
		TestEqual(TEXT("Callback sees original HP result"), health->GetCurrentHP(), 980.f);
		TestEqual(TEXT("Nested contact only commits its own damage"), health->CommitCombatDamage(10.f, true).CommittedDamage, 10.f);
	});

	const FHealthDamageCommit absorb = health->CommitCombatDamage(60.f, true);
	TestEqual(TEXT("Shield absorbs contact"), absorb.Shield.Absorbed, 60.f);
	TestEqual(TEXT("Shield before"), absorb.Shield.Before, 100.f);
	TestEqual(TEXT("Shield after"), absorb.Shield.After, 40.f);
	TestEqual(TEXT("No HP loss"), absorb.CommittedDamage, 0.f);
	TestEqual(TEXT("Shield-only event delivered once"), notifications, 1);

	bReenterOnShieldBreak = true;
	const FHealthDamageCommit exact = health->CommitCombatDamage(40.f, true);
	TestTrue(TEXT("Equality breaks shield"), exact.Shield.IsBroken());
	TestEqual(TEXT("Bonus applies once"), exact.Shield.AppliedBonus, 20.f);
	TestEqual(TEXT("Result retains original HP after nested contact"), exact.HealthAfter, 980.f);
	TestEqual(TEXT("Nested damage applied"), health->GetCurrentHP(), 970.f);
	TestEqual(TEXT("Exactly one value event per contact"), notifications, 3);

	const FHealthDamageCommit spent = health->CommitCombatDamage(40.f, true);
	TestFalse(TEXT("Empty shield does not trigger again"), spent.Shield.IsBroken());
	TestEqual(TEXT("Only base HP damage after shield is spent"), spent.CommittedDamage, 40.f);

	health->InitializeHealth(1000.f, 1000.f, EMaxHPUpdatePolicy::FillToMax);
	TestEqual(TEXT("New initialization restores shield"), health->GetCurrentShield(), 100.f);
	TestEqual(TEXT("Direct HP API bypasses shield"), health->TakeDamage(35.f), 35.f);
	TestEqual(TEXT("Direct HP damage leaves the shield"), health->GetCurrentShield(), 100.f);
	const FHealthDamageCommit overflow = health->CommitCombatDamage(120.f, true);
	TestTrue(TEXT("Overflow breaks shield"), overflow.Shield.IsBroken());
	TestEqual(TEXT("Overflow and bonus combine"), overflow.CommittedDamage, 40.f);

	health->InitializeHealth(15.f, 15.f, EMaxHPUpdatePolicy::FillToMax);
	int32 deaths = 0;
	health->OnDeadStateChanged.AddLambda([&](EDeadState, EDeadState)
	{
		++deaths;
		TestEqual(TEXT("Death observes the final shield"), health->GetCurrentShield(), 0.f);
	});
	const FHealthDamageCommit lethal = health->CommitCombatDamage(100.f, true);
	TestEqual(TEXT("Lethal break applies only available HP"), lethal.Shield.AppliedBonus, 15.f);
	TestTrue(TEXT("Death committed"), lethal.DeadStateAfter == EDeadState::Dead);
	health->CommitCombatDamage(100.f, true);
	TestEqual(TEXT("Death published once"), deaths, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSegmentedShieldDamageTest,
	"Portfolio.Combat.Shield.SegmentedDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSegmentedShieldDamageTest::RunTest(const FString& Parameters)
{
	auto* health = NewObject<UCHealthComponent>();
	const auto* maxShield = FindFProperty<FFloatProperty>(UCHealthComponent::StaticClass(), TEXT("InitMaxShield"));
	const auto* bonus = FindFProperty<FFloatProperty>(UCHealthComponent::StaticClass(), TEXT("ShieldBreakBonusDamage"));
	const auto* segments = FindFProperty<FIntProperty>(UCHealthComponent::StaticClass(), TEXT("ShieldSegmentCount"));
	const auto* reduction = FindFProperty<FFloatProperty>(UCHealthComponent::StaticClass(), TEXT("HPDamageReductionPerShieldSegment"));
	if (!maxShield || !bonus || !segments || !reduction) return false;

	maxShield->SetPropertyValue_InContainer(health, 200.f);
	bonus->SetPropertyValue_InContainer(health, 20.f);
	segments->SetPropertyValue_InContainer(health, 2);
	reduction->SetPropertyValue_InContainer(health, .175f);
	health->InitializeHealth(1200.f, 1200.f, EMaxHPUpdatePolicy::FillToMax);

	const auto first = health->CommitSeparatedCombatDamage(100.f * health->GetShieldHPDamageMultiplier(), 60.f);
	TestEqual(TEXT("HP and shield are spent independently"), first.HealthAfter, 1135.f);
	TestEqual(TEXT("First contact spends 60 shield"), first.Shield.After, 140.f);
	TestTrue(TEXT("A partial upper segment still reduces HP damage"), FMath::IsNearlyEqual(health->GetShieldHPDamageMultiplier(), .65f));

	health->CommitSeparatedCombatDamage(0.f, 40.f);
	TestTrue(TEXT("Exactly one segment remains at its boundary"), FMath::IsNearlyEqual(health->GetShieldHPDamageMultiplier(), .825f));
	const auto broken = health->CommitSeparatedCombatDamage(100.f * health->GetShieldHPDamageMultiplier(), 180.f);
	TestTrue(TEXT("The breaking hit uses the remaining segment"), FMath::IsNearlyEqual(broken.CommittedDamage, 82.5f));
	TestEqual(TEXT("Excess shield damage does not spill into HP"), broken.Shield.After, 0.f);
	TestEqual(TEXT("Segmented break carries no bonus HP damage"), broken.Shield.AppliedBonus, 0.f);
	TestEqual(TEXT("Empty shield provides no reduction"), health->GetShieldHPDamageMultiplier(), 1.f);
	return true;
}
#endif
