#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "HAL/IConsoleManager.h"
#include "Core/Debug/FDebugOverlaySnapshotStore.h"
#include "Tests/CCombatKnockbackProbe.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GameFramework/WorldSettings.h"
#include "Animation/AnimMontage.h"
#include "Character/Player/CPlayer.h"
#include "Component/CMovementComponent.h"
#include "Component/CHealthComponent.h"
#include "Component/CStateComponent.h"
#include "Component/CBalanceComponent.h"
#include "Component/CActionComponent.h"
#include "Component/CReactionFeedbackComponent.h"
#include "Component/CObservableOverlayComponent.h"
#include "Component/CReactionOrchestratorComponent.h"
#include "Component/CCombatSignalTargetComponent.h"
#include "Component/CHitFeedbackComponent.h"
#include "Component/CDefenseComponent.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UnrealType.h"
#include "Components/BoxComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include <limits>

namespace CombatKnockbackTest
{
	template<typename T> T& Field(UObject* Object, const TCHAR* Name)
	{
		FProperty* property = FindFProperty<FProperty>(Object->GetClass(), Name);
		check(property);
		return *property->ContainerPtrToValuePtr<T>(Object);
	}

	struct FFixture
	{
		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
		ACPlayer* Player = World->SpawnActor<ACPlayer>();
		UCMovementComponent* Movement = Player->FindComponentByClass<UCMovementComponent>();
		UCReactionComponent* Reaction = Player->FindComponentByClass<UCReactionComponent>();
		UCharacterMovementComponent* CharacterMovement = Player->GetCharacterMovement();
		FCharacterComponentReferences References;

		FFixture(bool bWorldTick = false)
			: Player(bWorldTick ? World->SpawnActor<ACCombatKnockbackCharacterProbe>() : World->SpawnActor<ACPlayer>())
		{
			References.OwnerCharacter = Player;
			References.CharacterMovementComponent = CharacterMovement;
			References.MovementComponent = Movement;
			References.HealthComponent = Player->GetHealthComp();
			References.StateComponent = Player->FindComponentByClass<UCStateComponent>();
			References.BalanceComponent = Player->FindComponentByClass<UCBalanceComponent>();
			References.ActionComponent = Player->FindComponentByClass<UCActionComponent>();
			References.ReactionComponent = Reaction;
			References.ReactionFeedbackComponent = Player->FindComponentByClass<UCReactionFeedbackComponent>();
			References.ObservableOverlayComponent = Player->FindComponentByClass<UCObservableOverlayComponent>();
			Player->GetHealthComp()->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::ClampCurrent);
			References.StateComponent->InitializeReferences(References);
			Movement->InitializeReferences(References);
			Reaction->InitializeReferences(References);
			if (!Movement->IsRegistered()) Movement->RegisterComponent();
			if (!CharacterMovement->IsRegistered()) CharacterMovement->RegisterComponent();
			CharacterMovement->Activate(true);
			CharacterMovement->bRunPhysicsWithNoController = true;
			CharacterMovement->SetMovementMode(MOVE_Walking);
		}

		~FFixture() { World->DestroyWorld(false); }

		void TickMovement(float Delta = 1.f / 60.f)
		{
			static_cast<UActorComponent*>(Movement)->TickComponent(Delta, LEVELTICK_All, &Movement->PrimaryComponentTick);
			CharacterMovement->TickComponent(Delta, LEVELTICK_All, &CharacterMovement->PrimaryComponentTick);
		}

		UBoxComponent* AddBox(FVector Position, FVector Extent)
		{
			AActor* actor = World->SpawnActor<AActor>();
			UBoxComponent* box = NewObject<UBoxComponent>(actor);
			actor->SetRootComponent(box);
			box->SetBoxExtent(Extent);
			box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			box->SetCollisionObjectType(ECC_WorldStatic);
			box->SetCollisionResponseToAllChannels(ECR_Block);
			box->RegisterComponent();
			actor->SetActorLocation(Position);
			return box;
		}

		FReactionExecutionResult MakeResult(UCCombatKnockbackProbe* Probe, EReactionType Type = EReactionType::Hit)
		{
			FReactionExecutionResult result;
			result.Decision = EExecutionDecision::Accept;
			result.ApplyMode = EExecutionApplyMode::Start;
			FReactionExecutionContext& context = result.ResolvedContext;
			context.ReactionDataKey.MatchMode = EReactionDataMatchMode::Global;
			context.ReactionDataKey.ReactionType = Type;
			context.ReactionDataKey.ReactionIndex = INDEX_NONE;
			context.ReactionData.ReactionDataKey = context.ReactionDataKey;
			context.ReactionData.ReactionExecutorKey = Probe->GetClass();
			context.ReactionData.Montage = NewObject<UAnimMontage>();
			context.ReactionExecutor = Probe;
			context.Knockback.Spec.Speed = 300.f;
			context.Knockback.Spec.Duration = 0.2f;
			context.Knockback.Direction = FVector::ForwardVector;
			return result;
		}
	};

	FCombatKnockbackContext Context()
	{
		FCombatKnockbackContext context;
		context.Spec.Speed = 300.f;
		context.Spec.Duration = 0.2f;
		context.Direction = FVector::ForwardVector;
		return context;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReactionCleanupReentryTest, "Portfolio.Combat.ExecutionCleanup.ReactionReentry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FReactionCleanupReentryTest::RunTest(const FString&)
{
	CombatKnockbackTest::FFixture f;
	auto* probe = NewObject<UCCombatKnockbackProbe>(f.Reaction);
	probe->InitializeReferences(f.References);
	FReactionExecutionResult first = f.MakeResult(probe);
	first.ResolvedContext.Knockback = FCombatKnockbackContext();
	TestTrue(TEXT("First reaction starts"), f.Reaction->ApplyReactionDecision(first));
	const uint64 generation = f.Reaction->GetActiveReactionGeneration();
	int32 cleanupCalls = 0;
	TestTrue(TEXT("Cleanup registers once"), f.Reaction->RegisterActiveExecutionCleanup(probe, generation,
		[&f, probe, first, generation, &cleanupCalls](const TCHAR* InReason, bool bInInterrupted)
		{
			++cleanupCalls;
			f.Reaction->HandleApplyReactionFinished(probe, generation, EReactionFinishReason::Interrupted);
			f.Reaction->ApplyReactionDecision(first);
		}));
	TestFalse(TEXT("Reentrant replacement remains active"), f.Reaction->CancelActiveReactionForSystem());
	TestEqual(TEXT("Old cleanup runs once"), cleanupCalls, 1);
	const uint64 replacement = f.Reaction->GetActiveReactionGeneration();
	TestTrue(TEXT("Replacement has a fresh generation"), replacement != generation);
	f.Reaction->HandleApplyReactionFinished(probe, generation, EReactionFinishReason::Completed);
	TestTrue(TEXT("Old completion cannot finish replacement"), f.Reaction->IsCurrentReactionExecution(probe, replacement));
	f.Reaction->CancelActiveReactionForSystem();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatKnockbackOwnershipTest, "Portfolio.Combat.Knockback.Ownership",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatKnockbackOwnershipTest::RunTest(const FString& Parameters)
{
	using namespace CombatKnockbackTest;
	FFixture fixture;
	FCombatKnockbackContext context = Context();
	TestFalse(TEXT("Default disabled"), fixture.Movement->StartKnockback(FCombatKnockbackContext(), 1));
	TestFalse(TEXT("Zero owner rejected"), fixture.Movement->StartKnockback(context, 0));
	context.Spec.Speed = std::numeric_limits<float>::infinity();
	TestFalse(TEXT("Infinite speed rejected"), fixture.Movement->StartKnockback(context, 1));
	context = Context();
	context.Direction.Z = 1.f;
	TestFalse(TEXT("Vertical direction rejected"), fixture.Movement->StartKnockback(context, 1));
	context = Context();
	TestTrue(TEXT("First owner starts"), fixture.Movement->StartKnockback(context, 10));
	TestTrue(TEXT("Replacement owner starts"), fixture.Movement->StartKnockback(context, 11));
	fixture.Movement->StopKnockback(10);
	TestTrue(TEXT("Stale stop preserves replacement"), fixture.Movement->IsKnockbackActive());
	TSharedPtr<FRootMotionSource_ConstantForce> unrelated = MakeShared<FRootMotionSource_ConstantForce>();
	unrelated->InstanceName = TEXT("UnrelatedTestMotion");
	unrelated->Duration = 2.f;
	unrelated->Force = FVector(0.f, 20.f, 0.f);
	const uint16 unrelatedID = fixture.CharacterMovement->ApplyRootMotionSource(unrelated);
	fixture.Movement->StopKnockback(11);
	TestFalse(TEXT("Owner stop clears knockback"), fixture.Movement->IsKnockbackActive());
	TestTrue(TEXT("Unrelated source retained"), fixture.CharacterMovement->GetRootMotionSourceByID(unrelatedID).IsValid());
	TestFalse(TEXT("Unrelated source not marked for removal"), unrelated->Status.HasFlag(ERootMotionSourceStatusFlags::MarkedForRemoval));
	TestTrue(TEXT("Reinitialization setup"), fixture.Movement->StartKnockback(context, 12));
	fixture.Movement->InitializeReferences(fixture.References);
	TestFalse(TEXT("Reinitialization clears motion"), fixture.Movement->IsKnockbackActive());
	fixture.CharacterMovement->SetMovementMode(MOVE_Falling);
	TestFalse(TEXT("Airborne start rejected"), fixture.Movement->StartKnockback(context, 12));
	fixture.CharacterMovement->SetMovementMode(MOVE_Walking);
	fixture.Player->GetHealthComp()->TryKill();
	TestFalse(TEXT("Dead start rejected"), fixture.Movement->StartKnockback(context, 13));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatKnockbackReactionTest, "Portfolio.Combat.Knockback.ReactionLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatKnockbackReactionTest::RunTest(const FString& Parameters)
{
	using namespace CombatKnockbackTest;
	FFixture fixture;
	UCCombatKnockbackProbe* probe = NewObject<UCCombatKnockbackProbe>(fixture.Reaction);
	probe->InitializeReferences(fixture.References);
	FReactionExecutionResult result = fixture.MakeResult(probe);
	fixture.Reaction->OnReactionTypeChanged.AddDynamic(probe, &UCCombatKnockbackProbe::CancelOnTypeChanged);
	TestFalse(TEXT("Type-change callback cancels start"), fixture.Reaction->ApplyReactionDecision(result));
	TestEqual(TEXT("Cancelled context does not invoke executor"), probe->StartCalls, 0);
	TestFalse(TEXT("Type-change cancellation has no movement"), fixture.Movement->IsKnockbackActive());
	fixture.Reaction->OnReactionTypeChanged.RemoveDynamic(probe, &UCCombatKnockbackProbe::CancelOnTypeChanged);
	probe->bFailStart = true;
	TestFalse(TEXT("Failed executor start"), fixture.Reaction->ApplyReactionDecision(result));
	TestFalse(TEXT("Failed start has no knockback"), fixture.Movement->IsKnockbackActive());
	probe->bFailStart = false;
	probe->bCompleteDuringStart = true;
	fixture.Reaction->ApplyReactionDecision(result);
	TestFalse(TEXT("Synchronous completion has no knockback"), fixture.Movement->IsKnockbackActive());
	probe->bCompleteDuringStart = false;
	TestTrue(TEXT("Hit starts"), fixture.Reaction->ApplyReactionDecision(result));
	TestTrue(TEXT("Hit starts knockback"), fixture.Movement->IsKnockbackActive());
	probe->Complete();
	TestFalse(TEXT("Completion stops knockback"), fixture.Movement->IsKnockbackActive());
	TestTrue(TEXT("Same executor can start next Hit"), fixture.Reaction->ApplyReactionDecision(result));
	TestTrue(TEXT("Cancellation succeeds"), fixture.Reaction->CancelActiveReactionForSystem());
	TestFalse(TEXT("Cancellation stops knockback"), fixture.Movement->IsKnockbackActive());
	result = fixture.MakeResult(probe, EReactionType::BlockHit);
	result.ResolvedContext.Knockback.Spec.bApplyOnBlockHit = true;
	TestTrue(TEXT("Opted-in BlockHit starts"), fixture.Reaction->ApplyReactionDecision(result));
	TestTrue(TEXT("Opted-in BlockHit starts knockback"), fixture.Movement->IsKnockbackActive());
	TestTrue(TEXT("BlockHit cancellation succeeds"), fixture.Reaction->CancelActiveReactionForSystem());
	TestFalse(TEXT("BlockHit cancellation stops knockback"), fixture.Movement->IsKnockbackActive());
	for (EReactionType type : {EReactionType::BlockHit, EReactionType::Parry, EReactionType::CollapseHit,
		EReactionType::ExecutionStandard, EReactionType::ExecutionLethal, EReactionType::Dead})
	{
		result = fixture.MakeResult(probe, type);
		TestTrue(TEXT("Excluded reaction still starts"), fixture.Reaction->ApplyReactionDecision(result));
		TestFalse(TEXT("Excluded reaction has no knockback"), fixture.Movement->IsKnockbackActive());
		probe->Complete();
	}
	if (!fixture.Reaction->IsRegistered()) fixture.Reaction->RegisterComponent();
	fixture.Reaction->RegisterAllComponentTickFunctions(true);
	static_cast<UActorComponent*>(fixture.Reaction)->BeginPlay();
	result = fixture.MakeResult(probe);
	TestTrue(TEXT("EndPlay cleanup setup starts Hit"), fixture.Reaction->ApplyReactionDecision(result));
	TestTrue(TEXT("EndPlay cleanup setup has motion"), fixture.Movement->IsKnockbackActive());
	static_cast<UActorComponent*>(fixture.Reaction)->EndPlay(EEndPlayReason::Destroyed);
	TestFalse(TEXT("Reaction EndPlay clears movement"), fixture.Movement->IsKnockbackActive());
	TestFalse(TEXT("Reaction EndPlay resets active runtime"), fixture.Reaction->IsActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatKnockbackMovementTest, "Portfolio.Combat.Knockback.Movement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatKnockbackMovementTest::RunTest(const FString& Parameters)
{
	using namespace CombatKnockbackTest;
	FFixture fixture;
	fixture.AddBox(FVector(0.f, 0.f, -20.f), FVector(1000.f, 1000.f, 20.f));
	fixture.Player->SetActorLocation(FVector(0.f, 0.f, 100.f));
	for (int32 i = 0; i < 12; ++i) fixture.TickMovement();
	TestTrue(TEXT("Fixture settled on ground"), fixture.CharacterMovement->IsMovingOnGround());
	const FVector start = fixture.Player->GetActorLocation();
	TestTrue(TEXT("Grounded motion starts"), fixture.Movement->StartKnockback(Context(), 20));
	for (int32 i = 0; i < 30; ++i) fixture.TickMovement();
	TestTrue(TEXT("Character displaced horizontally"), fixture.Player->GetActorLocation().X > start.X + 20.f);
	TestTrue(TEXT("No unexpected lateral displacement"), FMath::IsNearlyEqual(fixture.Player->GetActorLocation().Y, start.Y, 0.1f));
	TestFalse(TEXT("Duration expires"), fixture.Movement->IsKnockbackActive());
	const FVector end = fixture.Player->GetActorLocation();
	for (int32 i = 0; i < 10; ++i) fixture.TickMovement();
	TestTrue(TEXT("No persistent residual movement"), FVector::Dist2D(end, fixture.Player->GetActorLocation()) < 0.1f);
	fixture.AddBox(FVector(end.X + 80.f, 0.f, 100.f), FVector(10.f, 200.f, 100.f));
	FCombatKnockbackContext context = Context();
	context.Spec.Duration = 1.f;
	TestTrue(TEXT("Wall-directed motion starts"), fixture.Movement->StartKnockback(context, 21));
	for (int32 i = 0; i < 75; ++i) fixture.TickMovement();
	TestTrue(TEXT("Wall prevents penetration"), fixture.Player->GetActorLocation().X < end.X + 70.f);
	TestTrue(TEXT("Death cleanup setup"), fixture.Movement->StartKnockback(context, 22));
	fixture.Player->GetHealthComp()->TryKill();
	fixture.TickMovement();
	TestFalse(TEXT("Death stops existing motion"), fixture.Movement->IsKnockbackActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatKnockbackPipelineTest, "Portfolio.Combat.Knockback.DamagePipeline",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatKnockbackPipelineTest::RunTest(const FString& Parameters)
{
	using namespace CombatKnockbackTest;
	FFixture fixture;
	UCReactionOrchestratorComponent* orchestrator = fixture.Player->FindComponentByClass<UCReactionOrchestratorComponent>();
	UCCombatSignalTargetComponent* target = fixture.Player->FindComponentByClass<UCCombatSignalTargetComponent>();
	fixture.References.ReactionOrchestratorComponent = orchestrator;
	fixture.References.HitFeedbackComponent = fixture.Player->FindComponentByClass<UCHitFeedbackComponent>();
	fixture.References.DefenseComponent = fixture.Player->FindComponentByClass<UCDefenseComponent>();
	orchestrator->InitializeReferences(fixture.References);
	fixture.References.ObservableOverlayComponent->InitializeReferences(fixture.References);
	target->InitializeReferences(fixture.References);
	UCCombatKnockbackProbe* probe = NewObject<UCCombatKnockbackProbe>(fixture.Reaction);
	probe->InitializeReferences(fixture.References);
	FReactionExecutionResult prepared = fixture.MakeResult(probe);
	FReactionData data = prepared.ResolvedContext.ReactionData;
	Field<TMap<FReactionDataKey, FReactionData>>(fixture.Reaction, TEXT("ReactionDataMap")).Add(data.ReactionDataKey, data);
	Field<TMap<UClass*, UCReaction*>>(fixture.Reaction, TEXT("ReactionExecutorMap")).Add(probe->GetClass(), probe);
	EReactionRequestRejectReason reason;
	const FVector initialPosition = fixture.Player->GetActorLocation();
	TestTrue(TEXT("Prepared Hit query is available"), orchestrator->QueryPreparedReactionAvailability(data.ReactionDataKey, false, reason));
	TestFalse(TEXT("Availability does not start reaction"), fixture.Reaction->IsActive());
	TestFalse(TEXT("Availability does not start movement"), fixture.Movement->IsKnockbackActive());
	TestTrue(TEXT("Availability preserves position"), fixture.Player->GetActorLocation().Equals(initialPosition));

	AActor* source = fixture.World->SpawnActor<ACharacter>();
	source->SetActorLocation(initialPosition - FVector(200.f, 0.f, 0.f));
	APlayerController* controller = fixture.World->SpawnActor<APlayerController>();
	FDefaultDamageEvent damage;
	damage.SourceActor = source;
	damage.TargetActor = fixture.Player;
	damage.DamageSpecKey.WeaponType = EWeaponType::Sword;
	damage.DamageSpecKey.ActionType = EActionType::ComboAttack;
	damage.DamageSpecKey.ActionIndex = 0;
	damage.DamageSpec.BaseDamage = 1.f;
	damage.DamageRequestAmount.RequestDamage = 1.f;
	damage.DamageSpec.Knockback = Context().Spec;
	data.ReactionDataKey.MatchMode = EReactionDataMatchMode::DamageSpec;
	data.ReactionDataKey.DamageSpecKey = damage.DamageSpecKey;
	Field<TMap<FReactionDataKey, FReactionData>>(fixture.Reaction, TEXT("ReactionDataMap")).Add(data.ReactionDataKey, data);
	FCombatSignalTargetPacket accepted;
	target->OnCombatSignalTargetAccepted.AddLambda([&](const FCombatSignalTargetPacket& Packet) { accepted = Packet; });
	TestEqual(TEXT("Hit commits damage"), target->RequestCombatDamageTarget(1.f, damage, controller, source), 1.f);
	TestTrue(TEXT("Target resolved valid knockback"), accepted.Context.Knockback.IsValid());
	TestTrue(TEXT("Direction points away from source"), accepted.Context.Knockback.Direction.Equals(FVector::ForwardVector));
	FReactionExecutionContext active;
	TestTrue(TEXT("Damage starts reaction"), fixture.Reaction->GetActiveReactionContext(active));
	TestEqual(TEXT("Speed propagated to execution"), active.Knockback.Spec.Speed, damage.DamageSpec.Knockback.Speed);
	TestEqual(TEXT("Duration propagated to execution"), active.Knockback.Spec.Duration, damage.DamageSpec.Knockback.Duration);
	TestTrue(TEXT("Pipeline starts movement"), fixture.Movement->IsKnockbackActive());
	probe->Complete();
	fixture.CharacterMovement->SetMovementMode(MOVE_Falling);
	target->RequestCombatDamageTarget(1.f, damage, controller, source);
	TestFalse(TEXT("Airborne damage has no knockback context"), accepted.Context.Knockback.IsValid());
	TestFalse(TEXT("Airborne damage has no movement"), fixture.Movement->IsKnockbackActive());
	probe->Complete();

	fixture.CharacterMovement->SetMovementMode(MOVE_Walking);
	damage.DamageSpec.KnockbackHitIndex = 2;
	for (const int32 hitIndex : { 2, 1, 2 })
	{
		damage.HitIndex = hitIndex;
		TestEqual(TEXT("Each authored hit still deals damage"), target->RequestCombatDamageTarget(1.f, damage, controller, source), 1.f);
		TestEqual(TEXT("Only the selected window resolves knockback"), accepted.Context.Knockback.IsValid(), hitIndex == 2);
		TestEqual(TEXT("Only the selected window moves the target"), fixture.Movement->IsKnockbackActive(), hitIndex == 2);
		probe->Complete();
	}
	damage.DamageSpec.KnockbackHitIndex = 0;

	Field<bool>(fixture.References.DefenseComponent, TEXT("bCanGuard")) = true;
	data.ReactionDataKey.ReactionType = EReactionType::BlockHit;
	Field<TMap<FReactionDataKey, FReactionData>>(fixture.Reaction, TEXT("ReactionDataMap")).Add(data.ReactionDataKey, data);
	const float guardDamage = fixture.References.DefenseComponent->GetGuardDamageTakenMultiplier();
	TestEqual(TEXT("Default guard keeps mitigated damage"), target->RequestCombatDamageTarget(1.f, damage, controller, source), guardDamage);
	TestEqual(TEXT("Default guard resolves BlockHit"), accepted.Result.ReactionOutcome, EDamageReactionOutcome::BlockHit);
	TestFalse(TEXT("Default guard has no knockback"), accepted.Context.Knockback.IsValid());
	TestFalse(TEXT("Default guard has no movement"), fixture.Movement->IsKnockbackActive());
	probe->Complete();

	damage.DamageSpec.Knockback.bApplyOnBlockHit = true;
	TestEqual(TEXT("Opted-in guard keeps mitigated damage"), target->RequestCombatDamageTarget(1.f, damage, controller, source), guardDamage);
	TestEqual(TEXT("Opted-in guard resolves BlockHit"), accepted.Result.ReactionOutcome, EDamageReactionOutcome::BlockHit);
	TestTrue(TEXT("Opted-in guard resolves knockback"), accepted.Context.Knockback.IsValid());
	TestTrue(TEXT("Opted-in guard starts movement"), fixture.Movement->IsKnockbackActive());
	probe->Complete();
	TestFalse(TEXT("BlockHit completion stops knockback"), fixture.Movement->IsKnockbackActive());

	Field<bool>(fixture.References.DefenseComponent, TEXT("bCanParry")) = true;
	TestEqual(TEXT("Parry of opted-in attack takes no damage"), target->RequestCombatDamageTarget(1.f, damage, controller, source), 0.f);
	TestEqual(TEXT("Parry takes precedence over opted-in guard"), accepted.Result.ReactionOutcome, EDamageReactionOutcome::Parry);
	TestFalse(TEXT("Parry has no knockback"), accepted.Context.Knockback.IsValid());
	TestFalse(TEXT("Parry has no movement"), fixture.Movement->IsKnockbackActive());
	target->OnCombatSignalTargetAccepted.Clear();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossNormalHitRecoveryTest, "Portfolio.Combat.Boss.NormalHitRecovery",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBossNormalHitRecoveryTest::RunTest(const FString&)
{
	using namespace CombatKnockbackTest;
	FFixture f(true);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(f.World);
	ON_SCOPE_EXIT { GEngine->DestroyWorldContext(f.World); };
	f.AddBox(FVector(0, 0, -20), FVector(2000, 2000, 20));
	f.Player->SetActorLocation(FVector(0, 0, 100));
	auto* controller = f.World->SpawnActor<APlayerController>();
	controller->Possess(f.Player);
	f.World->InitializeActorsForPlay(FURL());
	f.World->GetWorldSettings()->NotifyBeginPlay();

	auto* target = f.Player->FindComponentByClass<UCCombatSignalTargetComponent>();
	auto* orchestrator = f.Player->FindComponentByClass<UCReactionOrchestratorComponent>();
	f.References.ReactionOrchestratorComponent = orchestrator;
	f.References.HitFeedbackComponent = f.Player->FindComponentByClass<UCHitFeedbackComponent>();
	f.References.DefenseComponent = f.Player->FindComponentByClass<UCDefenseComponent>();
	f.Movement->InitializeReferences(f.References);
	f.Reaction->InitializeReferences(f.References);
	f.References.ObservableOverlayComponent->InitializeReferences(f.References);
	orchestrator->InitializeReferences(f.References);
	target->InitializeReferences(f.References);

	auto* health = f.Player->GetHealthComp();
	Field<float>(health, TEXT("InitMaxShield")) = 20.f;
	health->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::ClampCurrent);

	auto* probe = NewObject<UCCombatKnockbackProbe>(f.Reaction);
	probe->InitializeReferences(f.References);
	FReactionData hit = f.MakeResult(probe).ResolvedContext.ReactionData;
	hit.ReactionDataKey.MatchMode = EReactionDataMatchMode::DamageSpec;
	hit.ReactionDataKey.DamageSpecKey.WeaponType = EWeaponType::Sword;
	hit.ReactionDataKey.DamageSpecKey.ActionType = EActionType::ComboAttack;
	hit.ReactionDataKey.DamageSpecKey.ActionIndex = 0;
	FExecutionInterventionParticipantFilter filter;
	filter.Domain = EExecutionDomain::Reaction;
	filter.ReactionType = EReactionType::Hit;
	hit.WantInterventionRules.AddDefaulted_GetRef().ParticipantFilters.Add(filter);
	hit.AllowInterventionRules.AddDefaulted_GetRef().ParticipantFilters.Add(filter);

	auto& data = Field<TMap<FReactionDataKey, FReactionData>>(f.Reaction, TEXT("ReactionDataMap"));
	data.Add(hit.ReactionDataKey, hit);
	FReactionData counter = hit;
	counter.ReactionDataKey.DamageSpecKey.ActionType = EActionType::CounterAttack;
	data.Add(counter.ReactionDataKey, counter);
	FReactionData stagger = hit;
	stagger.ReactionDataKey.MatchMode = EReactionDataMatchMode::Global;
	stagger.ReactionDataKey.ReactionType = EReactionType::Stagger;
	data.Add(stagger.ReactionDataKey, stagger);
	Field<TMap<UClass*, UCReaction*>>(f.Reaction, TEXT("ReactionExecutorMap")).Add(probe->GetClass(), probe);

	auto* source = f.World->SpawnActor<ACharacter>();
	source->SetActorLocation(FVector(-200, 0, 100));
	EReactionRequestResultType resultType = EReactionRequestResultType::None;
	const FDelegateHandle reactionResolved = target->OnCombatSignalTargetReactionResolved.AddLambda(
		[&](const FCombatSignalTargetPacket&, const FReactionRequestResult& InResult) { resultType = InResult.ResultType; });
	ON_SCOPE_EXIT { target->OnCombatSignalTargetReactionResolved.Remove(reactionResolved); };
	const auto deliver = [&](float InAmount, EActionType InSourceAction = EActionType::ComboAttack)
	{
		FDefaultDamageEvent damage;
		damage.SourceActor = source;
		damage.TargetActor = f.Player;
		damage.DamageSpecKey = hit.ReactionDataKey.DamageSpecKey;
		damage.DamageSpecKey.ActionType = InSourceAction;
		damage.DamageSpec.BaseDamage = InAmount;
		damage.DamageRequestAmount.RequestDamage = InAmount;
		damage.DamageSpec.Knockback = Context().Spec;
		target->RequestCombatDamageTarget(InAmount, damage, controller, source);
	};
	const auto advance = [&](int32 InFrames)
	{
		for (int32 frame = 0; frame < InFrames; ++frame)
		{
			++GFrameCounter;
			f.World->Tick(LEVELTICK_All, .02f);
		}
	};

	advance(12);
	auto& limit = Field<float>(f.Reaction, TEXT("NormalHitRecoveryLimit"));
	deliver(1.f);
	TestEqual(TEXT("Unconfigured target starts Hit"), resultType, EReactionRequestResultType::Started);
	advance(85);
	TestTrue(TEXT("Unconfigured target still owns its Hit"), f.Reaction->IsActive());
	probe->Complete();

	limit = 1.60f;
	deliver(1.f);
	TestEqual(TEXT("First ordinary Hit starts"), resultType, EReactionRequestResultType::Started);
	const double firstDeadline = f.World->GetTimeSeconds() + limit;
	advance(12);
	probe->Complete();
	advance(64);
	TestTrue(TEXT("Replacement is delivered before the deadline"), f.World->GetTimeSeconds() < firstDeadline);
	deliver(1.f);
	TestEqual(TEXT("Hit can start near the boundary"), resultType, EReactionRequestResultType::Started);
	const uint64 previousGeneration = f.Reaction->GetActiveReactionGeneration();
	// The probe skips montage setup, including the active data normally cached by Start.
	Field<FReactionData>(probe, TEXT("ActiveData_Cached")) = hit;
	deliver(1.f);
	TestEqual(TEXT("New Hit can replace the active Hit before the deadline"), resultType, EReactionRequestResultType::Intervened);
	TestTrue(TEXT("Replacement owns a new generation"), f.Reaction->GetActiveReactionGeneration() != previousGeneration);
	advance(6);
	TestTrue(TEXT("World clock crossed the first deadline"), f.World->GetTimeSeconds() >= firstDeadline);
	TestFalse(TEXT("Deadline closes the replacement execution"), f.Reaction->IsActive());
	TestFalse(TEXT("Deadline cleans owned knockback"), f.Movement->IsKnockbackActive());

	const float shieldBefore = health->GetCurrentShield();
	deliver(1.f);
	TestEqual(TEXT("Ordinary Hit is ignored after the deadline"), resultType, EReactionRequestResultType::Ignored);
	TestEqual(TEXT("Ignored Hit still commits shield damage"), health->GetCurrentShield(), shieldBefore - 1.f);
	deliver(1.f, EActionType::CounterAttack);
	TestEqual(TEXT("Existing CounterAttack exception still starts Hit"), resultType, EReactionRequestResultType::Started);
	probe->Complete();
	const float hpBefore = health->GetCurrentHP();
	deliver(20.f);
	TestEqual(TEXT("Shield depletion still starts Stagger"), f.Reaction->GetActiveReactionType(), EReactionType::Stagger);
	TestTrue(TEXT("Shield overflow still commits HP damage"), health->GetCurrentHP() < hpBefore);
	probe->Complete();
	f.Reaction->ResetNormalHitRecovery(TEXT("AttackStarted"));
	deliver(1.f);
	TestEqual(TEXT("Confirmed attack reset reopens Hit"), resultType, EReactionRequestResultType::Started);
	probe->Complete();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatKnockbackLaunchTest, "Portfolio.Combat.Knockback.ExternalLaunch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatKnockbackLaunchTest::RunTest(const FString& Parameters)
{
	using namespace CombatKnockbackTest;
	FFixture fixture;
	fixture.AddBox(FVector(0.f, 0.f, -20.f), FVector(1000.f, 1000.f, 20.f));
	fixture.Player->SetActorLocation(FVector(0.f, 0.f, 100.f));
	for (int32 i = 0; i < 12; ++i) fixture.TickMovement();
	FCombatKnockbackContext context = Context();
	context.Spec.Duration = 1.f;
	TestTrue(TEXT("Launch test starts grounded knockback"), fixture.Movement->StartKnockback(context, 30));
	fixture.TickMovement();
	TestTrue(TEXT("Movement component is active for Launch"), fixture.CharacterMovement->IsActive());
	fixture.Player->LaunchCharacter(FVector(200.f, 0.f, 300.f), true, true);
	TestTrue(TEXT("Launch queues velocity"), !fixture.CharacterMovement->PendingLaunchVelocity.IsZero());
	fixture.CharacterMovement->TickComponent(1.f / 60.f, LEVELTICK_All, &fixture.CharacterMovement->PrimaryComponentTick);
	TestTrue(TEXT("External launch enters Falling"), fixture.CharacterMovement->IsFalling());
	const FVector launchedVelocity = fixture.CharacterMovement->Velocity;
	TestTrue(TEXT("Launch has horizontal velocity before cleanup"), launchedVelocity.SizeSquared2D() > 0.f);
	static_cast<UActorComponent*>(fixture.Movement)->TickComponent(1.f / 60.f, LEVELTICK_All, &fixture.Movement->PrimaryComponentTick);
	TestFalse(TEXT("Airborne transition clears owned knockback"), fixture.Movement->IsKnockbackActive());
	TestTrue(TEXT("Cleanup preserves external airborne velocity"), fixture.CharacterMovement->Velocity.Equals(launchedVelocity));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatKnockbackFrameRateTest, "Portfolio.Combat.Knockback.FrameRate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatKnockbackFrameRateTest::RunTest(const FString& Parameters)
{
	using namespace CombatKnockbackTest;
	TArray<double> distances;
	for (int32 rate : {30, 60, 144})
	{
		FFixture fixture;
		fixture.AddBox(FVector(0.f, 0.f, -20.f), FVector(1000.f, 1000.f, 20.f));
		fixture.Player->SetActorLocation(FVector(0.f, 0.f, 100.f));
		for (int32 i = 0; i < 12; ++i) fixture.TickMovement();
		const double startX = fixture.Player->GetActorLocation().X;
		FCombatKnockbackContext context = Context();
		context.Spec.Duration = 0.5f;
		TestTrue(TEXT("Frame-rate motion starts"), fixture.Movement->StartKnockback(context, 40));
		for (int32 i = 0; i < rate; ++i) fixture.TickMovement(1.f / rate);
		distances.Add(fixture.Player->GetActorLocation().X - startX);
		TestFalse(TEXT("Frame-rate motion expires"), fixture.Movement->IsKnockbackActive());
		TestTrue(TEXT("Distance matches speed times duration within one 30Hz frame"), FMath::Abs(distances.Last() - 150.0) <= 10.1);
	}
	TestTrue(TEXT("30Hz and 144Hz displacement stay within one 30Hz frame"), FMath::Abs(distances[0] - distances[2]) <= 10.1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatKnockbackExpiryReviewTest, "Portfolio.Combat.Knockback.ExpiryBoundary",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatKnockbackExpiryReviewTest::RunTest(const FString& Parameters)
{
	using namespace CombatKnockbackTest;
	for (int32 scenario = 0; scenario < 4; ++scenario)
	for (int32 rate : {30, 60, 144})
	for (bool noBraking : {false, true})
	{
		FFixture fixture;
		APlayerController* controller = fixture.World->SpawnActor<APlayerController>();
		controller->Possess(fixture.Player);
		UBoxComponent* floor = fixture.AddBox(FVector(0, 0, -20), FVector(2000, 2000, 20));
		if (scenario == 2) floor->SetWorldRotation(FRotator(15, 0, 0));
		fixture.Player->SetActorLocation(FVector(0, 0, 100));
		for (int32 i = 0; i < 30; ++i) fixture.TickMovement();
		if (!TestTrue(TEXT("Review fixture grounded"), fixture.CharacterMovement->IsMovingOnGround())) continue;
		if (scenario == 1)
		{
			UBoxComponent* wall = fixture.AddBox(FVector(80, 0, 100), FVector(10, 500, 200));
			wall->SetWorldRotation(FRotator(0, 30, 0));
		}
		if (noBraking)
		{
			fixture.CharacterMovement->GroundFriction = 0.f;
			fixture.CharacterMovement->BrakingFriction = 0.f;
			fixture.CharacterMovement->BrakingDecelerationWalking = 0.f;
		}
		FCombatKnockbackContext context = Context();
		context.Spec.Duration = 0.213f;
		TestTrue(TEXT("Review motion starts"), fixture.Movement->StartKnockback(context, 100));
		if (scenario == 3)
		{
			auto other = MakeShared<FRootMotionSource_ConstantForce>();
			other->InstanceName = TEXT("ReviewOther");
			other->Priority = 600;
			other->AccumulateMode = ERootMotionAccumulateMode::Override;
			other->Force = FVector(0, 40, 0);
			other->Duration = 2.f;
			fixture.CharacterMovement->ApplyRootMotionSource(other);
		}
		const float dt = 1.f / rate;
		const FVector start = fixture.Player->GetActorLocation();
		TSharedPtr<FRootMotionSource> source;
		for (int32 frame = 0; frame < rate; ++frame)
		{
			fixture.TickMovement(dt);
			for (const auto& candidate : fixture.CharacterMovement->CurrentRootMotion.RootMotionSources)
				if (candidate.IsValid() && candidate->InstanceName == TEXT("CombatKnockback")) source = candidate;
			if (!source.IsValid() || !source->Status.HasFlag(ERootMotionSourceStatusFlags::Finished)) continue;
			const FVector before = fixture.Player->GetActorLocation();
			const FVector velocityBefore = fixture.CharacterMovement->Velocity;
			const FVector prepared = source->RootMotionParams.GetRootMotionTransform().GetTranslation();
			const bool present = fixture.CharacterMovement->GetRootMotionSourceByID(source->LocalID) == source;
			static_cast<UActorComponent*>(fixture.Movement)->TickComponent(dt, LEVELTICK_All, &fixture.Movement->PrimaryComponentTick);
			const FVector afterCleanup = fixture.CharacterMovement->Velocity;
			fixture.CharacterMovement->TickComponent(dt, LEVELTICK_All, &fixture.CharacterMovement->PrimaryComponentTick);
			const double firstDrift = FVector::Dist2D(before, fixture.Player->GetActorLocation());
			for (int32 i = 0; i < 5; ++i) fixture.TickMovement(dt);
			TestTrue(TEXT("Owned source still exists before project cleanup"), present);
			if (scenario < 3)
			{
				TestTrue(TEXT("Expiration clears horizontal velocity immediately"), afterCleanup.Size2D() < 0.001);
				TestTrue(TEXT("First post-expiration frame has no residual displacement"), firstDrift < 0.001);
				TestTrue(TEXT("Following frames have no residual displacement"), FVector::Dist2D(before, fixture.Player->GetActorLocation()) < 0.001);
			}
			else
			{
				TestTrue(TEXT("Other source velocity survives cleanup"), afterCleanup.Equals(FVector(0, 40, 0), 0.001));
				TestTrue(TEXT("Other source continues moving"), FMath::IsNearlyEqual(fixture.Player->GetActorLocation().Y - before.Y, 40.0 * dt * 6, 0.01));
			}
			AddInfo(FString::Printf(TEXT("ExpiryReview scenario=%d hz=%d noBraking=%d present=%d sourceTime=%.6f before=(%.6f,%.6f) prepared=(%.6f,%.6f) afterCleanup=(%.6f,%.6f) firstDrift=%.6f sixFrameDrift=%.6f grounded=%d motionDelta=%s"),
				scenario, rate, noBraking, present, source->GetTime(), velocityBefore.X, velocityBefore.Y, prepared.X, prepared.Y,
				afterCleanup.X, afterCleanup.Y, firstDrift, FVector::Dist2D(before, fixture.Player->GetActorLocation()), fixture.CharacterMovement->IsMovingOnGround(), *(before - start).ToString()));
			TestFalse(TEXT("Expired owner is inactive"), fixture.Movement->IsKnockbackActive());
			break;
		}
		TestTrue(TEXT("Review reached natural expiration"), source.IsValid() && source->Status.HasFlag(ERootMotionSourceStatusFlags::Finished));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatKnockbackExpiryCounterfactualTest, "Portfolio.Combat.Knockback.ExpiryCounterfactual",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatKnockbackExpiryCounterfactualTest::RunTest(const FString& Parameters)
{
	using namespace CombatKnockbackTest;
	FFixture f;
	f.AddBox(FVector(0, 0, -20), FVector(2000, 2000, 20));
	f.Player->SetActorLocation(FVector(0, 0, 100));
	f.World->SpawnActor<APlayerController>()->Possess(f.Player);
	for (int32 i = 0; i < 30; ++i) f.TickMovement();
	f.CharacterMovement->GroundFriction = 0;
	f.CharacterMovement->BrakingFriction = 0;
	f.CharacterMovement->BrakingDecelerationWalking = 0;
	TestTrue(TEXT("Counterfactual starts"), f.Movement->StartKnockback(Context(), 100));
	bool observed = false;
	for (int32 i = 0; i < 60; ++i)
	{
		f.TickMovement();
		TSharedPtr<FRootMotionSource> expired;
		for (const auto& source : f.CharacterMovement->CurrentRootMotion.RootMotionSources)
			if (source.IsValid() && source->InstanceName == TEXT("CombatKnockback") && source->Status.HasFlag(ERootMotionSourceStatusFlags::Finished)) expired = source;
		if (!expired) continue;
		// Counterfactual: intentionally bypass the registered tick prerequisite.
		f.CharacterMovement->TickComponent(1.f / 60.f, LEVELTICK_All, &f.CharacterMovement->PrimaryComponentTick);
		TestFalse(TEXT("Engine-first tick removed the source"), f.CharacterMovement->GetRootMotionSourceByID(expired->LocalID).IsValid());
		static_cast<UActorComponent*>(f.Movement)->TickComponent(1.f / 60.f, LEVELTICK_All, &f.Movement->PrimaryComponentTick);
		TestTrue(TEXT("Counterfactual retains velocity; not the supported tick order"), f.CharacterMovement->Velocity.Size2D() > 299.0);
		observed = true;
		break;
	}
	TestTrue(TEXT("Counterfactual reached expiry"), observed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatKnockbackWorldTickExpiryTest, "Portfolio.Combat.Knockback.WorldTickExpiry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatKnockbackWorldTickExpiryTest::RunTest(const FString& Parameters)
{
	using namespace CombatKnockbackTest;
	for (int32 rate : {30, 60, 144})
	{
		FFixture f(true);
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(f.World);
		ON_SCOPE_EXIT { GEngine->DestroyWorldContext(f.World); };
		f.AddBox(FVector(0, 0, -20), FVector(2000, 2000, 20));
		f.Player->SetActorLocation(FVector(0, 0, 100));
		f.World->SpawnActor<APlayerController>()->Possess(f.Player);
		f.World->InitializeActorsForPlay(FURL());
		f.World->GetWorldSettings()->NotifyBeginPlay();
		f.Movement->InitializeReferences(f.References);
		f.Player->GetHealthComp()->InitializeHealth(100, 100, EMaxHPUpdatePolicy::ClampCurrent);
		const float dt = 1.f / rate;
		const auto tickWorld = [&f, dt]()
		{
			// TickTaskManager queues each tick function once per engine frame.
			++GFrameCounter;
			f.World->Tick(LEVELTICK_All, dt);
		};
		TestTrue(TEXT("CharacterMovement depends on project Movement tick"), f.CharacterMovement->PrimaryComponentTick.GetPrerequisites().ContainsByPredicate([&f](const FTickPrerequisite& Prerequisite)
		{
			return Prerequisite.Get() == &f.Movement->PrimaryComponentTick;
		}));
		for (int32 i = 0; i < rate; ++i) tickWorld();
		TestTrue(TEXT("World tick fixture is grounded"), f.CharacterMovement->IsMovingOnGround());
		f.CharacterMovement->GroundFriction = 0;
		f.CharacterMovement->BrakingFriction = 0;
		f.CharacterMovement->BrakingDecelerationWalking = 0;
		FCombatKnockbackContext context = Context();
		context.Spec.Duration = 0.213f;
		TestTrue(TEXT("World tick starts motion"), f.Movement->StartKnockback(context, 100));
		bool reached = false;
		const FVector start = f.Player->GetActorLocation();
		for (int32 i = 0; i < rate; ++i)
		{
			tickWorld();
			bool finished = false;
			for (const auto& source : f.CharacterMovement->CurrentRootMotion.RootMotionSources)
				if (source.IsValid() && source->InstanceName == TEXT("CombatKnockback")) finished = source->Status.HasFlag(ERootMotionSourceStatusFlags::Finished);
			if (!finished) continue;
			const FVector end = f.Player->GetActorLocation();
			TestTrue(TEXT("Scheduler actually advanced knockback"), FVector::Dist2D(start, end) > 20);
			for (int32 frame = 0; frame < 6; ++frame)
			{
				tickWorld();
				TestTrue(TEXT("World scheduler clears residual velocity"), f.CharacterMovement->Velocity.Size2D() < 0.001);
				TestTrue(TEXT("World scheduler prevents post-expiry drift"), FVector::Dist2D(end, f.Player->GetActorLocation()) < 0.001);
			}
			TestFalse(TEXT("World scheduler cleared owned motion"), f.Movement->IsKnockbackActive());
			AddInfo(FString::Printf(TEXT("WorldTickExpiry hz=%d displacement=%.6f residual=%.6f"), rate, FVector::Dist2D(start, end), FVector::Dist2D(end, f.Player->GetActorLocation())));
			reached = true;
			break;
		}
		TestTrue(TEXT("World scheduler reached source expiration"), reached);
	}
	return true;
}

#if !UE_BUILD_SHIPPING
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKnockbackReactionDiagnosticTest, "Portfolio.DebugOverlay.CombatMotion.ReactionLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FKnockbackReactionDiagnosticTest::RunTest(const FString& Parameters)
{
	IConsoleVariable* enabled = IConsoleManager::Get().FindConsoleVariable(TEXT("Portfolio.DebugOverlay.Knockback.Enabled"));
	if (!TestNotNull(TEXT("Knockback diagnostic CVar"), enabled)) return false;
	const int32 previous = enabled->GetInt();
	const auto previousPriority = static_cast<EConsoleVariableFlags>(enabled->GetFlags() & ECVF_SetByMask);
	enabled->Set(1, ECVF_SetByCode);
	ON_SCOPE_EXIT
	{
		enabled->Set(previous, ECVF_SetByCode);
		enabled->ClearFlags(ECVF_SetByMask);
		enabled->SetFlags(previousPriority);
	};
	CombatKnockbackTest::FFixture f;
	UCCombatKnockbackProbe* probe = NewObject<UCCombatKnockbackProbe>(f.Reaction);
	probe->InitializeReferences(f.References);
	FReactionExecutionResult result = f.MakeResult(probe);
	FCombatKnockbackDebugHistory history;
	const auto expectReason = [this, &f, &history](const TCHAR* Reason)
	{
		TestTrue(TEXT("Reaction diagnostic captured"), FDebugOverlaySnapshotStore::TryGetKnockbackDiagnostic(f.Player, history));
		TestEqual(TEXT("Observed reason matches lifecycle"), history.Last.Reason, FName(Reason));
	};
	f.Reaction->OnReactionTypeChanged.AddDynamic(probe, &UCCombatKnockbackProbe::CancelOnTypeChanged);
	TestFalse(TEXT("Setup callback cancels actual start"), f.Reaction->ApplyReactionDecision(result));
	expectReason(TEXT("EndedDuringContextSetup"));
	f.Reaction->OnReactionTypeChanged.RemoveDynamic(probe, &UCCombatKnockbackProbe::CancelOnTypeChanged);
	probe->bFailStart = true;
	TestFalse(TEXT("Executor rejects actual start"), f.Reaction->ApplyReactionDecision(result));
	expectReason(TEXT("ExecutorStartFailed"));
	TestFalse(TEXT("Failure creates no motion"), f.Movement->IsKnockbackActive());
	probe->bFailStart = false;
	probe->bCompleteDuringStart = true;
	f.Reaction->ApplyReactionDecision(result);
	expectReason(TEXT("EndedDuringStart"));
	TestFalse(TEXT("Synchronous completion creates no motion"), f.Movement->IsKnockbackActive());
	probe->bCompleteDuringStart = false;
	TestTrue(TEXT("Normal hit starts"), f.Reaction->ApplyReactionDecision(result));
	probe->Complete();
	expectReason(TEXT("ReactionCompleted"));
	TestTrue(TEXT("Interrupt setup starts"), f.Reaction->ApplyReactionDecision(result));
	f.Reaction->CancelActiveReactionForSystem();
	expectReason(TEXT("ReactionInterrupted"));
	result = f.MakeResult(probe, EReactionType::CollapseHit);
	TestTrue(TEXT("Excluded reaction still starts normally"), f.Reaction->ApplyReactionDecision(result));
	expectReason(TEXT("NotHit"));
	TestFalse(TEXT("Excluded reaction creates no motion"), f.Movement->IsKnockbackActive());
	probe->Complete();
	UAnimMontage* rootMotion = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/04_Montage/Stellar/Attack/Combo01/AM_Stellar_Combo_01_01.AM_Stellar_Combo_01_01"));
	if (TestNotNull(TEXT("Existing root motion montage"), rootMotion))
	{
		TestTrue(TEXT("Asset contains root motion"), rootMotion->HasRootMotion());
		result = f.MakeResult(probe);
		result.ResolvedContext.ReactionData.Montage = rootMotion;
		TestTrue(TEXT("Root motion reaction probe starts"), f.Reaction->ApplyReactionDecision(result));
		expectReason(TEXT("MontageRootMotion"));
		TestFalse(TEXT("Montage exclusion creates no knockback"), f.Movement->IsKnockbackActive());
		probe->Complete();
	}
	result = f.MakeResult(probe);
	TestTrue(TEXT("Reference reset setup starts"), f.Reaction->ApplyReactionDecision(result));
	f.Movement->InitializeReferences(f.References);
	expectReason(TEXT("ReferencesReset"));
	TestFalse(TEXT("Reset removes owned source"), f.Movement->IsKnockbackActive());
	probe->Complete();
	FDebugOverlaySnapshotStore::Reset(f.World);
	return true;
}
#endif
#endif
