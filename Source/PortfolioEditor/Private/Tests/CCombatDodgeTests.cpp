#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Tests/CActionFacingProbe.h"
#include "Tests/CCombatKnockbackProbe.h"
#include "Tests/CCombatTestMeshes.h"
#include "Tests/CMontageNotifyProbe.h"
#include "Action/CAction_Dodge.h"
#include "Action/CAction_Overdrive.h"
#include "Action/CAction_Triplet.h"
#include "Action/CAction_Shockwave.h"
#include "Notify/CAnimNotify_ShockwaveLaunch.h"
#include "Notify/CAnimNotify_AllowGuardStart.h"
#include "Notify/CAnimNotify_CompleteAction.h"
#include "EngineUtils.h"
#include "Action/CAction_ComboAttack.h"
#include "Action/CAction_CounterRush.h"
#include "Action/CAction_CounterAttack.h"
#include "Action/CAction_GroundDash.h"
#include "Action/CRushPresentation.h"
#include "Action/CAction_Guard.h"
#include "Reaction/CReaction_PerfectDodge.h"
#include "Reaction/CReaction_Parry.h"
#include "Reaction/CReaction_Hit.h"
#include "Reaction/CReaction_Stagger.h"
#include "Reaction/CReaction_CollapseIn.h"
#include "Character/CAnimInstance.h"
#include "Notify/CAnimNotify_PerfectDodgePresentation.h"
#include "Notify/CAnimNotify_WeaponGlow.h"
#include "Notify/CAnimNotify_BodyGlow.h"
#include "Notify/CAnimNotify_CounterOpportunity.h"
#include "Animation/ActiveMontageInstanceScope.h"
#include "Notify/CAnimNotifyState_DodgeWindow.h"
#include "Component/CReactionFeedbackComponent.h"
#include "NiagaraComponent.h"
#include "Component/CActionComponent.h"
#include "Component/CActionFeedbackComponent.h"
#include "Component/CActionOrchestratorComponent.h"
#include "Component/CBalanceComponent.h"
#include "Component/CCombatHUDPresenterComponent.h"
#include "Component/CCombatResourceComponent.h"
#include "Component/CCombatSignalSourceComponent.h"
#include "Component/CCombatSignalTargetComponent.h"
#include "Component/CCombatTargetComponent.h"
#include "Component/CDefenseComponent.h"
#include "Component/CHealthComponent.h"
#include "Component/CHitFeedbackComponent.h"
#include "Component/CMovementComponent.h"
#include "Component/CObservableOverlayComponent.h"
#include "Component/CReactionComponent.h"
#include "Component/CReactionOrchestratorComponent.h"
#include "Component/CStateComponent.h"
#include "Component/CWeaponComponent.h"
#include "Type/CCombatCameraFocus.h"
#include "Weapon/CWeaponActor.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "System/Combat/CWorldSubsystem_CombatFeedback.h"
#include "HAL/PlatformProcess.h"
#include "Animation/AnimMontage.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/Script.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include <cmath>
#include <limits>

namespace CombatDodgeTest
{
	template<typename T> T& Field(UObject* InObject, const TCHAR* InName)
	{
		FProperty* property = FindFProperty<FProperty>(InObject->GetClass(), InName);
		check(property);
		return *property->ContainerPtrToValuePtr<T>(InObject);
	}

	struct FFixture
	{
		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
		ACPlayer* Player = World->SpawnActor<ACActionFacingCharacterProbe>();
		ACharacter* Attacker = World->SpawnActor<ACharacter>();
		APlayerController* Controller = World->SpawnActor<APlayerController>();
		UCActionComponent* Actions = Player->FindComponentByClass<UCActionComponent>();
		UCDefenseComponent* Defense = Player->FindComponentByClass<UCDefenseComponent>();
		UCCombatSignalTargetComponent* Target = Player->FindComponentByClass<UCCombatSignalTargetComponent>();
		UCAction_Dodge* Dodge = NewObject<UCAction_Dodge>(Actions);
		FCharacterComponentReferences References;
		FCombatSignalTargetPacket LastPacket;
		int32 AcceptedCount = 0;
		UAnimMontage* AuthoredDodge = nullptr;
		UAnimMontage* Montage = nullptr;

		ACPlayer* PlayerDefaults = nullptr;

		explicit FFixture(ACPlayer* InPlayerDefaults = CombatTestMeshes::StellarDefaults())
			: PlayerDefaults(InPlayerDefaults)
		{
			References.OwnerCharacter = Player;
			References.CharacterMovementComponent = Player->GetCharacterMovement();
			References.ActionComponent = Actions;
			References.DefenseComponent = Defense;
			References.HealthComponent = Player->GetHealthComp();
			References.MovementComponent = Player->FindComponentByClass<UCMovementComponent>();
			References.StateComponent = Player->FindComponentByClass<UCStateComponent>();
			References.WeaponComponent = Player->FindComponentByClass<UCWeaponComponent>();
			References.ActionFeedbackComponent = Player->FindComponentByClass<UCActionFeedbackComponent>();
			References.ActionOrchestratorComponent = Player->FindComponentByClass<UCActionOrchestratorComponent>();
			References.ReactionComponent = Player->FindComponentByClass<UCReactionComponent>();
			References.ReactionFeedbackComponent = Player->FindComponentByClass<UCReactionFeedbackComponent>();
			References.ReactionOrchestratorComponent = Player->FindComponentByClass<UCReactionOrchestratorComponent>();
			References.CombatSignalSourceComponent = Player->FindComponentByClass<UCCombatSignalSourceComponent>();
			References.CombatTargetComponent = Player->FindComponentByClass<UCCombatTargetComponent>();
			References.ObservableOverlayComponent = Player->FindComponentByClass<UCObservableOverlayComponent>();
			References.BalanceComponent = Player->FindComponentByClass<UCBalanceComponent>();
			References.HitFeedbackComponent = Player->FindComponentByClass<UCHitFeedbackComponent>();
			References.HealthComponent->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::ClampCurrent);
			Player->GetCombatResourceComp()->InitializeReferences(References);
			References.StateComponent->InitializeReferences(References);
			References.MovementComponent->InitializeReferences(References);
			Actions->InitializeReferences(References);
			Defense->InitializeReferences(References);
			Field<FDefenseDodgeTuning>(Defense, TEXT("DodgeTuning")).PerfectEnd = 0.f;
			Dodge->InitializeReferences(References);
			References.ReactionComponent->InitializeReferences(References);
			References.ReactionOrchestratorComponent->InitializeReferences(References);
			Target->InitializeReferences(References);
			Target->OnCombatSignalTargetAccepted.AddLambda([this](const FCombatSignalTargetPacket& InPacket)
			{
				LastPacket = InPacket;
				++AcceptedCount;
			});
			Controller->Possess(Attacker);
			UCHealthComponent* attackerHealth = NewObject<UCHealthComponent>(Attacker);
			Attacker->AddInstanceComponent(attackerHealth);
			attackerHealth->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::ClampCurrent);
			USkeletalMesh* mesh = CombatTestMeshes::Leader(PlayerDefaults);
			auto* actions = PlayerDefaults ? PlayerDefaults->GetActionComp() : nullptr;
			if (!mesh || !actions)
			{
				UE_LOG(LogTemp, Error, TEXT("Missing player BP mesh or actions for dodge fixture"));
				return;
			}

			const auto* dodge = Field<TArray<FActionData>>(actions, TEXT("ActionDatas"))
				.FindByPredicate([](const FActionData& InData)
				{
					return InData.ActionDataKey.ActionType == EActionType::Dodge && InData.ActionDataKey.ActionIndex == 0;
				});
			if (!dodge || !dodge->Montage || !mesh->GetSkeleton() || mesh->GetSkeleton() != dodge->Montage->GetSkeleton())
			{
				UE_LOG(LogTemp, Error, TEXT("Missing or incompatible dodge montage for %s"), *GetNameSafe(PlayerDefaults));
				return;
			}

			Player->GetMesh()->SetSkeletalMesh(mesh);
			Player->GetMesh()->SetAnimInstanceClass(UCMontageProbeAnimInstance::StaticClass());
			Player->GetMesh()->InitAnim(true);
			// Unit tests supply their own events. Never alter the BP's original montage.
			AuthoredDodge = dodge->Montage;
			Montage = DuplicateObject<UAnimMontage>(AuthoredDodge, GetTransientPackage());
			Montage->Notifies.Reset();
			Montage->RefreshCacheData();
		}

		~FFixture()
		{
			Target->OnCombatSignalTargetAccepted.Clear();
			Actions->CancelActiveActionForSystem();
			References.ReactionComponent->CancelActiveReactionForSystem();
			World->DestroyWorld(false);
		}

		FActionExecutionResult MakeStart()
		{
			FActionExecutionResult result;
			result.Decision = EExecutionDecision::Accept;
			result.ApplyMode = EExecutionApplyMode::Start;
			auto& context = result.ResolvedContext;
			context.ActionDataKey.ActionType = EActionType::Dodge;
			context.ActionDataKey.ActionIndex = 0;
			context.ActionExecutor = Dodge;
			context.ActionData.ActionDataKey = context.ActionDataKey;
			context.ActionData.ActionExecutorKey = Dodge->GetClass();
			context.ActionData.Montage = Montage;
			return result;
		}

		FDefaultDamageEvent Damage()
		{
			FDefaultDamageEvent damage;
			damage.SourceActor = Attacker;
			damage.TargetActor = Player;
			damage.DamageSpecKey = { };
			damage.DamageSpecKey.WeaponType = EWeaponType::Sword;
			damage.DamageSpecKey.ActionType = EActionType::ComboAttack;
			damage.DamageSpecKey.ActionIndex = 0;
			damage.DamageSpec.BaseDamage = 10.f;
			damage.DamageRequestAmount.RequestDamage = 10.f;
			return damage;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBetaExecutorIsolationTest, "Portfolio.Combat.Beta.ExecutorIsolation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBetaExecutorIsolationTest::RunTest(const FString&)
{
	using namespace CombatDodgeTest;
	FEditorScriptExecutionGuard scriptExecutionGuard;
	FFixture f;
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
	auto* defaults = f.PlayerDefaults->GetActionComp();
	if (!TestNotNull(TEXT("Authored actions"), defaults)) return false;

	Field<int32>(f.Player, TEXT("MaxBetaEnergy")) = 1200;

	// Keep the saved keys and classes, with a fixture montage for controlled notify delivery.
	auto& rows = Field<TArray<FActionData>>(f.Actions, TEXT("ActionDatas"));
	rows.Reset();
	for (const FActionData& row : Field<TArray<FActionData>>(defaults, TEXT("ActionDatas")))
	{
		const EActionType type = row.ActionDataKey.ActionType;
		if (type != EActionType::Triplet && type != EActionType::Shockwave) continue;

		FActionData& copy = rows.Add_GetRef(row);
		copy.Montage = f.Montage;
	}
	if (!TestEqual(TEXT("Two saved beta rows"), rows.Num(), 2)) return false;
	f.Player->DispatchBeginPlay();
	Field<EWeaponType>(f.References.WeaponComponent, TEXT("CurrentWeaponType")) = EWeaponType::Sword;
	f.Attacker->SetActorLocation(FVector(1200.f, 0.f, 0.f));

	FActionExecutionContext first;
	FActionExecutionContext second;
	if (!TestTrue(TEXT("Triplet prepared"), f.Actions->FindPreparedActionContext({ EActionType::Triplet, 0 }, first))
		|| !TestTrue(TEXT("Shockwave prepared"), f.Actions->FindPreparedActionContext({ EActionType::Shockwave, 0 }, second))) return false;
	auto* triplet = Cast<UCAction_Triplet>(first.ActionExecutor);
	auto* shockwave = Cast<UCAction_Shockwave>(second.ActionExecutor);
	if (!TestNotNull(TEXT("Triplet executor"), triplet) || !TestNotNull(TEXT("Shockwave executor"), shockwave)) return false;

	const auto start = [&](const FActionExecutionContext& InContext)
	{
		f.Player->PrepareTrainingEnergy(1200, f.Player->GetCurrentBurstGauge());
		FActionExecutionResult result = f.MakeStart();
		result.ResolvedContext = InContext;
		return f.Actions->ApplyActionDecision(result);
	};
	if (!TestTrue(TEXT("Start Triplet"), start(first))) return false;
	const uint64 generation = f.Actions->GetActiveActionGeneration();
	TestTrue(TEXT("First hit"), triplet->TryBeginHitWindow(generation, 1));
	TestFalse(TEXT("Repeated first hit"), triplet->TryBeginHitWindow(generation, 1));
	TestTrue(TEXT("Second hit"), triplet->TryBeginHitWindow(generation, 2));
	TestFalse(TEXT("Out of order"), triplet->TryBeginHitWindow(generation, 1));
	TestTrue(TEXT("Third hit"), triplet->TryBeginHitWindow(generation, 3));
	f.Actions->CancelActiveActionForSystem();

	if (!TestTrue(TEXT("Start Shockwave"), start(second))) return false;
	auto* launch = NewObject<UCAnimNotify_ShockwaveLaunch>();
	const auto release = [&](int32 InInstance, int32 InIndex)
	{
		Field<int32>(launch, TEXT("ReleaseIndex")) = InIndex;
		FAnimNotifyEventReference reference;
		reference.AddContextData<UE::Anim::FAnimNotifyMontageInstanceContext>(InInstance);
		launch->Notify(f.Player->GetMesh(), f.Montage, reference);
	};
	const auto countShots = [&]()
	{
		int32 count = 0;
		for (TActorIterator<ACShockwaveProjectile> it(f.World); it; ++it) ++count;
		return count;
	};
	const int32 instance = shockwave->GetActiveMontageInstanceId();
	release(instance, -1);
	release(instance, 3);
	TestEqual(TEXT("Invalid release indices ignored"), countShots(), 0);

	AActor* wall = f.World->SpawnActor<AActor>();
	auto* box = NewObject<UBoxComponent>(wall);
	wall->SetRootComponent(box);
	box->SetBoxExtent(FVector(10.f, 200.f, 200.f));
	box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	box->SetCollisionObjectType(ECC_WorldStatic);
	box->SetCollisionResponseToAllChannels(ECR_Block);
	box->RegisterComponent();
	wall->SetActorLocation(f.Player->GetActorLocation() + FVector(24.f, 0.f, 0.f));
	release(instance, 0);
	TestEqual(TEXT("Obstructed release skipped"), countShots(), 0);
	box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	release(instance, 0);
	TestEqual(TEXT("Blocked release cannot retry"), countShots(), 0);
	release(instance, 1);
	release(instance, 1);
	release(instance, 2);
	TestEqual(TEXT("One projectile per valid release"), countShots(), 2);
	f.Actions->CancelActiveActionForSystem();
	TestEqual(TEXT("Launched projectiles survive interruption"), countShots(), 2);

	if (!TestTrue(TEXT("Triplet reused"), start(first))) return false;
	TestFalse(TEXT("Stale hit rejected"), triplet->TryBeginHitWindow(generation, 3));
	TestTrue(TEXT("Next first hit accepted"), triplet->TryBeginHitWindow(f.Actions->GetActiveActionGeneration(), 1));
	f.Actions->CancelActiveActionForSystem();
	if (!TestTrue(TEXT("Shockwave reused"), start(second))) return false;
	release(instance, 0);
	TestEqual(TEXT("Previous montage cannot release"), countShots(), 2);
	release(shockwave->GetActiveMontageInstanceId(), 0);
	TestEqual(TEXT("Release mask cleared on restart"), countShots(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTripletComboCancelTest, "Portfolio.Combat.Triplet.ComboCancel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTripletComboCancelTest::RunTest(const FString&)
{
	using namespace CombatDodgeTest;
	FEditorScriptExecutionGuard scriptExecutionGuard;
	FFixture f;
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
	f.Player->DispatchBeginPlay();
	f.References.ActionOrchestratorComponent->InitializeReferences(f.References);
	Field<int32>(f.Player, TEXT("MaxBetaEnergy")) = 1400;
	Field<EWeaponType>(f.References.WeaponComponent, TEXT("CurrentWeaponType")) = EWeaponType::Sword;

	FActorSpawnParameters spawn;
	spawn.bDeferConstruction = true;
	auto* weapon = f.World->SpawnActor<ACWeaponActor>(spawn);
	weapon->PivotSocketName = NAME_None;
	weapon->FinishSpawning(FTransform::Identity);
	weapon->SetOwner(f.Player);
	weapon->InitializeReferences(f.References);
	Field<ACWeaponActor*>(f.References.WeaponComponent, TEXT("WeaponActor")) = weapon;

	auto* combo = NewObject<UCAction_ComboAttack>(f.Actions);
	auto* triplet = NewObject<UCAction_Triplet>(f.Actions);
	combo->InitializeReferences(f.References);
	triplet->InitializeReferences(f.References);
	auto& data = Field<TMap<FActionDataKey, FActionData>>(f.Actions, TEXT("ActionDataMap"));
	auto& executors = Field<TMap<UClass*, UCAction*>>(f.Actions, TEXT("ActionExecutorMap"));
	executors.Add(combo->GetClass(), combo);
	executors.Add(triplet->GetClass(), triplet);

	FActionData comboData[4];
	for (int32 index = 0; index < UE_ARRAY_COUNT(comboData); ++index)
	{
		FActionData& row = comboData[index];
		row.ActionDataKey = FActionDataKey{ EActionType::ComboAttack, index };
		row.ActionExecutorKey = combo->GetClass();
		row.Montage = DuplicateObject<UAnimMontage>(f.Montage, GetTransientPackage());
		row.BetaCancelRecoveryRange = FVector2D(.20 + index * .05, .70);
		row.DefenseCancelRecoveryRange = row.BetaCancelRecoveryRange;
		data.Add(row.ActionDataKey, row);
	}
	FActionData tripletData;
	tripletData.ActionDataKey = FActionDataKey{ EActionType::Triplet, 0 };
	tripletData.ActionExecutorKey = triplet->GetClass();
	tripletData.Montage = DuplicateObject<UAnimMontage>(f.Montage, GetTransientPackage());
	data.Add(tripletData.ActionDataKey, tripletData);

	const auto startCombo = [&](int32 InIndex)
	{
		FActionExecutionResult start = f.MakeStart();
		auto& context = start.ResolvedContext;
		context.ActionData = comboData[InIndex];
		context.ActionDataKey = context.ActionData.ActionDataKey;
		context.ActionExecutor = combo;
		context.ActionRequestSerial = 100 + InIndex;
		return f.Actions->ApplyActionDecision(start);
	};
	const auto request = [&]() { return f.Player->HandleCombatAction(ECombatActionIntent::Triplet); };
	auto* anim = f.Player->GetMesh()->GetAnimInstance();
	for (int32 index = 0; index < UE_ARRAY_COUNT(comboData); ++index)
	{
		f.Player->PrepareTrainingEnergy(1200, f.Player->GetCurrentBurstGauge());
		if (!TestTrue(TEXT("Combo step begins"), startCombo(index))) return false;
		const uint64 generation = f.Actions->GetActiveActionGeneration();
		UAnimMontage* current = comboData[index].Montage;
		anim->Montage_SetPosition(current, .10f);
		TestFalse(TEXT("Early input preserves the combo"), request().IsAccepted());
		anim->Montage_SetPosition(current, .75f);
		TestFalse(TEXT("Late input preserves the combo"), request().IsAccepted());
		anim->Montage_SetPosition(current, .5f);
		Field<bool>(weapon, TEXT("bHitWindowOpened")) = true;
		TestFalse(TEXT("Actual open blade still blocks cancellation"), request().IsAccepted());
		Field<bool>(weapon, TEXT("bHitWindowOpened")) = false;
		f.Player->PrepareTrainingEnergy(599, f.Player->GetCurrentBurstGauge());
		TestFalse(TEXT("Insufficient BE"), request().IsAccepted());
		TestEqual(TEXT("Insufficient BE is preserved"), f.Player->GetCurrentBetaEnergy(), 599);
		f.Player->PrepareTrainingEnergy(1200, f.Player->GetCurrentBurstGauge());
		data.FindChecked(tripletData.ActionDataKey).Montage = NewObject<UAnimMontage>(GetTransientPackage());
		TestFalse(TEXT("Invalid playback rejects the cancel before stopping the combo"), request().IsAccepted());
		data.Add(tripletData.ActionDataKey, tripletData);
		TestEqual(TEXT("Rejected requests preserve the active combo generation"), f.Actions->GetActiveActionGeneration(), generation);
		TestEqual(TEXT("Failed playback does not spend BE"), f.Player->GetCurrentBetaEnergy(), 1200);

		if (index + 1 < UE_ARRAY_COUNT(comboData))
		{
			combo->OpenReserveChainWindow();
			TestTrue(TEXT("Plain combo can reserve the next step"),
				f.Player->HandleCombatAction(ECombatActionIntent::ComboAttack).IsAccepted());
		}
		const FActionRequestResult result = request();
		if (!TestEqual(FString::Printf(TEXT("Triplet intervenes on step %d (reject reason %d)"),
			index + 1, static_cast<int32>(result.RejectReason)), result.ResultType, EActionRequestResultType::Intervened)) return false;
		TestTrue(TEXT("Triplet owns the active execution"), f.Actions->GetActiveActionExecutor() == triplet);
		TestEqual(TEXT("Successful Triplet costs 600"), f.Player->GetCurrentBetaEnergy(), 600);
		combo->ConsumeChain();
		TestTrue(TEXT("The old combo cannot consume its reservation"), f.Actions->GetActiveActionExecutor() == triplet);
		TestFalse(TEXT("Repeat input cannot restart an active Triplet"), request().IsAccepted());
		TestEqual(TEXT("Repeat input does not spend more BE"), f.Player->GetCurrentBetaEnergy(), 600);
		TestFalse(TEXT("No abandoned blade window"), weapon->IsHitWindowOpened());
		f.Actions->CancelActiveActionForSystem();
	}

	if (!TestTrue(TEXT("Start a normal combo for the chain regression"), startCombo(0))) return false;
	combo->OpenReserveChainWindow();
	TestTrue(TEXT("Normal combo accepts a reserve input"),
		f.Player->HandleCombatAction(ECombatActionIntent::ComboAttack).IsAccepted());
	combo->ConsumeChain();
	TestTrue(TEXT("Ordinary chain reaches the second attack"), f.Actions->GetActiveActionExecutor() == combo
		&& combo->GetActiveDataKey().ActionIndex == 1);
	TestFalse(TEXT("Next step owns its own recovery timing"), request().IsAccepted());
	f.Actions->CancelActiveActionForSystem();

	auto* guard = NewObject<UCAction_Guard>(f.Actions);
	guard->InitializeReferences(f.References);
	FActionData guardData;
	guardData.ActionDataKey = { EActionType::Guard, GetGuardActionPhaseIndex(EGuardActionPhase::In) };
	guardData.ActionExecutorKey = guard->GetClass();
	guardData.Montage = DuplicateObject<UAnimMontage>(f.Montage, GetTransientPackage());
	data.Add(guardData.ActionDataKey, guardData);
	executors.Add(guard->GetClass(), guard);

	FActionData dodgeData = f.MakeStart().ResolvedContext.ActionData;
	dodgeData.Montage = DuplicateObject<UAnimMontage>(f.Montage, GetTransientPackage());
	data.Add(dodgeData.ActionDataKey, dodgeData);
	executors.Add(f.Dodge->GetClass(), f.Dodge);

	for (const ECombatActionIntent intent : { ECombatActionIntent::Guard, ECombatActionIntent::Dodge })
	{
		if (!TestTrue(TEXT("Start fourth combo for defense"), startCombo(3))) return false;
		UAnimMontage* current = comboData[3].Montage;
		const uint64 generation = f.Actions->GetActiveActionGeneration();
		anim->Montage_SetPosition(current, .30f);
		TestFalse(TEXT("Early defense is rejected"), f.Player->HandleCombatAction(intent).IsAccepted());
		anim->Montage_SetPosition(current, .50f);
		Field<bool>(weapon, TEXT("bHitWindowOpened")) = true;
		TestFalse(TEXT("Open blade blocks defense"), f.Player->HandleCombatAction(intent).IsAccepted());
		Field<bool>(weapon, TEXT("bHitWindowOpened")) = false;
		anim->Montage_SetPosition(current, .75f);
		TestFalse(TEXT("Defense after the recovery window is rejected"), f.Player->HandleCombatAction(intent).IsAccepted());
		TestEqual(TEXT("Rejected defense preserves the combo"), f.Actions->GetActiveActionGeneration(), generation);
		anim->Montage_SetPosition(current, .50f);
		TestEqual(TEXT("Defense takes over in recovery"), f.Player->HandleCombatAction(intent).ResultType, EActionRequestResultType::Intervened);
		TestEqual(TEXT("Defense owns the action"), f.Actions->GetActiveActionType(),
			intent == ECombatActionIntent::Guard ? EActionType::Guard : EActionType::Dodge);
		TestFalse(TEXT("Defense leaves no abandoned blade window"), weapon->IsHitWindowOpened());
		f.Actions->CancelActiveActionForSystem();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FResourceHitInterventionTest, "Portfolio.Combat.Boss.ResourceHitIntervention",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FResourceHitInterventionTest::RunTest(const FString&)
{
	using namespace CombatDodgeTest;
	FEditorScriptExecutionGuard scriptExecutionGuard;
	FFixture f;
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
	f.Player->DispatchBeginPlay();
	auto* balance = NewObject<UCBalanceComponent>(f.Player);
	f.Player->AddInstanceComponent(balance);
	balance->RegisterComponent();
	f.References.BalanceComponent = balance;
	f.References.ReactionOrchestratorComponent->InitializeReferences(f.References);
	f.References.ObservableOverlayComponent->InitializeReferences(f.References);
	f.Target->InitializeReferences(f.References);
	f.References.HealthComponent->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::ClampCurrent);

	FActorSpawnParameters spawn;
	spawn.bDeferConstruction = true;
	auto* weapon = f.World->SpawnActor<ACWeaponActor>(spawn);
	weapon->PivotSocketName = NAME_None;
	weapon->FinishSpawning(FTransform::Identity);
	weapon->SetOwner(f.Player);
	weapon->InitializeReferences(f.References);
	Field<ACWeaponActor*>(f.References.WeaponComponent, TEXT("WeaponActor")) = weapon;

	auto* combo = NewObject<UCAction_ComboAttack>(f.Actions);
	combo->InitializeReferences(f.References);
	FActionExecutionResult start = f.MakeStart();
	auto& action = start.ResolvedContext;
	action.ActionExecutor = combo;
	action.ActionRequestSerial = 100;
	action.ActionDataKey = FActionDataKey{ EActionType::ComboAttack, 100 };
	action.ActionData.ActionDataKey = action.ActionDataKey;
	action.ActionData.ActionExecutorKey = combo->GetClass();
	action.ActionData.ResourceHitInterventionRange = FVector2D(.30, .70);

	auto* reaction = f.References.ReactionComponent;
	auto* hit = NewObject<UCCombatKnockbackProbe>(reaction);
	hit->InitializeReferences(f.References);
	FReactionData hitData;
	hitData.ReactionDataKey.ReactionType = EReactionType::Hit;
	hitData.ReactionDataKey.MatchMode = EReactionDataMatchMode::DamageSpec;
	hitData.ReactionDataKey.DamageSpecKey.WeaponType = EWeaponType::Sword;
	hitData.ReactionDataKey.DamageSpecKey.ActionType = EActionType::All;
	hitData.ReactionExecutorKey = hit->GetClass();
	hitData.Montage = f.Montage;
	FExecutionInterventionParticipantFilter anyAction;
	anyAction.Domain = EExecutionDomain::Action;
	anyAction.ActionType = EActionType::All;
	hitData.WantInterventionRules.AddDefaulted_GetRef().ParticipantFilters.Add(anyAction);
	Field<TMap<FReactionDataKey, FReactionData>>(reaction, TEXT("ReactionDataMap")).Add(hitData.ReactionDataKey, hitData);
	Field<TMap<UClass*, UCReaction*>>(reaction, TEXT("ReactionExecutorMap")).Add(hit->GetClass(), hit);
	for (EActionType type : { EActionType::Triplet, EActionType::Slash, EActionType::CounterAttack })
	{
		FExecutionInterventionParticipantFilter filter;
		filter.Domain = EExecutionDomain::Reaction;
		filter.ReactionType = EReactionType::Hit;
		filter.ReactionSourceActionType = type;
		action.ActionData.AllowInterventionRules.AddDefaulted_GetRef().ParticipantFilters.Add(filter);
	}

	EReactionRequestResultType result = EReactionRequestResultType::None;
	const auto resultHandle = f.Target->OnCombatSignalTargetReactionResolved.AddLambda(
		[&](const FCombatSignalTargetPacket&, const FReactionRequestResult& InResult) { result = InResult.ResultType; });
	const auto deliver = [&](EActionType InType, uint64 InGeneration, int32 InHitIndex = 0)
	{
		FDefaultDamageEvent damage = f.Damage();
		damage.DamageSpecKey.ActionType = InType;
		damage.DamageSpec.BaseDamage = 1.f;
		damage.DamageRequestAmount.RequestDamage = 1.f;
		damage.SourceActionGeneration = InGeneration;
		damage.HitIndex = InHitIndex;
		f.Target->RequestCombatDamageTarget(1.f, damage, f.Controller, f.Attacker);
	};
	auto* anim = f.Player->GetMesh()->GetAnimInstance();
	const auto verifyIntervention = [&]()
	{
		if (!TestTrue(TEXT("Boss pattern starts"), f.Actions->ApplyActionDecision(start))) return;
		anim->Montage_SetPosition(f.Montage, .10f);
		deliver(EActionType::Triplet, 8);
		TestEqual(TEXT("Before preparation only commits damage"), result, EReactionRequestResultType::Ignored);
		anim->Montage_SetPosition(f.Montage, .80f);
		deliver(EActionType::Triplet, 8);
		TestEqual(TEXT("Past the preparation window only commits damage"), result, EReactionRequestResultType::Ignored);
		anim->Montage_SetPosition(f.Montage, .50f);
		deliver(EActionType::Triplet, 0);
		TestEqual(TEXT("A delivery needs its source execution"), result, EReactionRequestResultType::Ignored);
		Field<bool>(weapon, TEXT("bHitWindowOpened")) = true;
		deliver(EActionType::Triplet, 8);
		TestEqual(TEXT("Open blade blocks the interruption"), result, EReactionRequestResultType::Ignored);
		Field<bool>(weapon, TEXT("bHitWindowOpened")) = false;
		deliver(EActionType::CounterRush, 7);
		TestEqual(TEXT("First R retains its ordinary rule"), result, EReactionRequestResultType::Rejected);
		deliver(EActionType::Triplet, 8);
		TestEqual(TEXT("Triplet interrupts in preparation"), result, EReactionRequestResultType::Intervened);
		TestFalse(TEXT("The old pattern is no longer active"), f.Actions->IsActive());
		hit->Complete();
		const float hp = f.References.HealthComponent->GetCurrentHP();
		deliver(EActionType::Triplet, 8);
		TestEqual(TEXT("Same cast cannot start a second reaction during idle"), result, EReactionRequestResultType::Ignored);
		TestEqual(TEXT("Suppressed followup still deals damage"), f.References.HealthComponent->GetCurrentHP(), hp - 1.f);

		if (!TestTrue(TEXT("Next pattern starts"), f.Actions->ApplyActionDecision(start))) return;
		anim->Montage_SetPosition(f.Montage, .50f);
		deliver(EActionType::Slash, 9);
		TestEqual(TEXT("New cast can interrupt"), result, EReactionRequestResultType::Intervened);
		hit->Complete();
		if (!TestTrue(TEXT("Pattern starts for legacy R"), f.Actions->ApplyActionDecision(start))) return;
		anim->Montage_SetPosition(f.Montage, .80f);
		deliver(EActionType::CounterAttack, 10);
		TestEqual(TEXT("Legacy followup R remains available outside the new window"), result, EReactionRequestResultType::Intervened);
	};
	verifyIntervention();
	hit->Complete();

	Field<bool>(f.References.ReactionOrchestratorComponent, TEXT("bAllowResourceSkillHitReaction")) = true;
	Field<bool>(balance, TEXT("bAdvanceBalanceOnTripletHit")) = true;
	Field<int32>(balance, TEXT("BalanceThreshold")) = 8;
	auto* health = f.References.HealthComponent;
	Field<float>(health, TEXT("InitMaxShield")) = 5.f;
	health->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::FillToMax);
	deliver(EActionType::Triplet, 11, 1);
	TestEqual(TEXT("Shield-only contact starts a resource Hit"), result, EReactionRequestResultType::Started);
	TestEqual(TEXT("Shield absorbs the damage"), health->GetCurrentShield(), 4.f);
	TestEqual(TEXT("Absorption does not take HP"), health->GetCurrentHP(), 100.f);
	TestEqual(TEXT("First Triplet hit leaves Balance unchanged"), balance->GetCurrentBalanceCount(), 0);
	FReactionExecutionContext activeHit;
	TestTrue(TEXT("The reaction retains the resource hit identity"),
		reaction->GetActiveReactionContext(activeHit) && activeHit.bResourceSkillHit);
	deliver(EActionType::Triplet, 11, 2);
	TestEqual(TEXT("Second hit does not restart the reaction"), result, EReactionRequestResultType::Ignored);
	TestEqual(TEXT("Second Triplet hit leaves Balance unchanged"), balance->GetCurrentBalanceCount(), 0);
	deliver(EActionType::Triplet, 11, 3);
	TestEqual(TEXT("Third hit does not restart the reaction"), result, EReactionRequestResultType::Ignored);
	TestEqual(TEXT("Suppressed reactions still spend shield"), health->GetCurrentShield(), 2.f);
	TestEqual(TEXT("Third Triplet hit spends one Balance"), balance->GetCurrentBalanceCount(), 1);
	deliver(EActionType::Triplet, 11, 3);
	TestEqual(TEXT("Duplicate third hit does not spend more Balance"), balance->GetCurrentBalanceCount(), 1);
	hit->Complete();

	Field<float>(health, TEXT("InitMaxShield")) = 0.f;
	health->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::FillToMax);
	deliver(EActionType::Slash, 12);
	TestEqual(TEXT("An unshielded target also reacts"), result, EReactionRequestResultType::Started);
	TestEqual(TEXT("Unshielded hit takes HP"), health->GetCurrentHP(), 99.f);
	TestEqual(TEXT("Slash does not spend Balance"), balance->GetCurrentBalanceCount(), 1);
	hit->Complete();

	Field<bool>(balance, TEXT("bAdvanceBalanceOnTripletHit")) = false;
	uint64 sourceGeneration = 13;
	for (int32 pattern : { 0, 100, 101, 103, 104 })
	{
		action.ActionDataKey.ActionIndex = pattern;
		action.ActionData.ActionDataKey = action.ActionDataKey;
		action.ActionData.ResourceHitInterventionRange = FVector2D::ZeroVector;
		action.ActionData.bStopRootMotionOnInterrupt = pattern == 103;
		for (EActionType skill : { EActionType::Triplet, EActionType::Slash })
		{
			for (const float position : { .10f, .50f, .80f })
			{
				if (!TestTrue(FString::Printf(TEXT("Pattern %d starts"), pattern), f.Actions->ApplyActionDecision(start))) break;
				anim->Montage_SetPosition(f.Montage, position);
				const int32 montageId = combo->GetActiveMontageInstanceId();
				Field<bool>(weapon, TEXT("bHitWindowOpened")) = position == .50f;
				deliver(skill, sourceGeneration++);
				TestEqual(TEXT("Each phase accepts a valid resource hit"), result, EReactionRequestResultType::Intervened);
				TestFalse(TEXT("The interrupted weapon window is closed"), weapon->IsHitWindowOpened());
				if (pattern == 103)
				{
					const FAnimMontageInstance* instance = anim->GetMontageInstanceForID(montageId);
					TestTrue(TEXT("Stopped charge cannot extract more motion"), !instance || instance->IsRootMotionDisabled());
				}
				hit->Complete();
			}
		}
	}
	Field<bool>(f.References.ReactionOrchestratorComponent, TEXT("bAllowResourceSkillHitReaction")) = false;
	Field<bool>(f.References.ReactionOrchestratorComponent, TEXT("bAllowTripletHitIntervention")) = true;
	action.ActionData.AllowInterventionRules.RemoveAll([](const FExecutionInterventionAllowRule& InRule)
	{
		return InRule.ParticipantFilters.ContainsByPredicate([](const FExecutionInterventionParticipantFilter& InFilter)
		{
			return InFilter.ReactionSourceActionType == EActionType::Slash;
		});
	});
	if (TestTrue(TEXT("Pattern starts with the main map's Triplet permission"), f.Actions->ApplyActionDecision(start)))
	{
		anim->Montage_SetPosition(f.Montage, .80f);
		deliver(EActionType::Slash, sourceGeneration++);
		TestTrue(TEXT("Slash leaves the main pattern active"), f.Actions->IsActive());
		deliver(EActionType::Triplet, sourceGeneration++, 1);
		TestEqual(TEXT("Triplet can interrupt the main pattern in recovery"), result, EReactionRequestResultType::Intervened);
		hit->Complete();
	}
	Field<bool>(f.References.ReactionOrchestratorComponent, TEXT("bAllowResourceSkillHitReaction")) = true;
	Field<bool>(balance, TEXT("bAdvanceBalanceOnTripletHit")) = true;

	const auto addReaction = [&](UCReaction* InReaction, EReactionType InType)
	{
		InReaction->InitializeReferences(f.References);
		FReactionData data;
		data.ReactionDataKey.MatchMode = EReactionDataMatchMode::Global;
		data.ReactionDataKey.ReactionType = InType;
		data.ReactionExecutorKey = InReaction->GetClass();
		data.Montage = f.Montage;
		FExecutionInterventionParticipantFilter allow;
		allow.Domain = EExecutionDomain::Reaction;
		allow.ReactionType = EReactionType::CollapseIn;
		data.AllowInterventionRules.AddDefaulted_GetRef().ParticipantFilters.Add(allow);
		Field<TMap<FReactionDataKey, FReactionData>>(reaction, TEXT("ReactionDataMap")).Add(data.ReactionDataKey, data);
		Field<TMap<UClass*, UCReaction*>>(reaction, TEXT("ReactionExecutorMap")).Add(InReaction->GetClass(), InReaction);
	};
	addReaction(NewObject<UCReaction_Stagger>(reaction), EReactionType::Stagger);
	addReaction(NewObject<UCReaction_CollapseIn>(reaction), EReactionType::CollapseIn);
	f.Player->GetMesh()->SetAnimInstanceClass(UCAnimInstance::StaticClass());
	auto* pose = CastChecked<UCAnimInstance>(f.Player->GetMesh()->GetAnimInstance());
	auto* feedback = f.References.HitFeedbackComponent;
	feedback->InitializeReferences(f.References);
	Field<float>(feedback, TEXT("StaggerHitFlinchDuration")) = .18f;
	Field<FRotator>(feedback, TEXT("StaggerHitFlinchPeak")) = FRotator(-15.f, 0.f, 5.f);

	Field<float>(health, TEXT("InitMaxShield")) = 1.f;
	health->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::FillToMax);
	deliver(EActionType::Triplet, sourceGeneration, 1);
	TestTrue(TEXT("Shield break below the threshold starts Stagger"), reaction->GetActiveReactionContext(activeHit)
		&& activeHit.ReactionDataKey.ReactionType == EReactionType::Stagger);
	const uint64 staggerGeneration = reaction->GetActiveReactionGeneration();
	deliver(EActionType::Triplet, sourceGeneration++, 3);
	TestEqual(TEXT("The third hit leaves the Stagger execution in place"), reaction->GetActiveReactionGeneration(), staggerGeneration);
	pose->NativeUpdateAnimation(.03f);
	TestFalse(TEXT("The followup contact drives the upper-body recoil"), Field<FRotator>(pose, TEXT("StaggerHitFlinchRotation")).IsNearlyZero());
	TestEqual(TEXT("The shield-breaking cast spends only one Balance"), balance->GetCurrentBalanceCount(), 2);
	reaction->CancelActiveReactionForSystem();
	pose->NativeUpdateAnimation(.03f);
	TestTrue(TEXT("Ending Stagger clears the recoil"), Field<FRotator>(pose, TEXT("StaggerHitFlinchRotation")).IsNearlyZero());

	Field<int32>(balance, TEXT("CurrentBalanceCount")) = 7;
	health->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::FillToMax);
	deliver(EActionType::Triplet, sourceGeneration++, 3);
	TestTrue(TEXT("One hit breaks shield and last Balance"), f.LastPacket.Result.Shield.IsBroken()
		&& balance->GetCurrentBalanceCount() == 8);
	TestTrue(TEXT("Collapse wins over the same hit's shield Stagger"), reaction->GetActiveReactionContext(activeHit)
		&& activeHit.ReactionDataKey.ReactionType == EReactionType::CollapseIn);

	reaction->CancelActiveReactionForSystem();
	balance->ShutdownBalanceRuntime();
	f.References.ReactionOrchestratorComponent->InitializeReferences(f.References);
	Field<float>(health, TEXT("InitMaxShield")) = 0.f;
	health->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::FillToMax);
	TestEqual(TEXT("Teardown clears consumed Balance"), balance->GetCurrentBalanceCount(), 0);
	deliver(EActionType::Triplet, 1, 3);
	TestEqual(TEXT("A new runtime accepts a third hit even if the first two miss"), balance->GetCurrentBalanceCount(), 1);
	TestEqual(TEXT("A new runtime accepts the first reaction"), result, EReactionRequestResultType::Started);
	f.Target->OnCombatSignalTargetReactionResolved.Remove(resultHandle);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRepeatedParryTest, "Portfolio.Combat.Guard.RepeatedParry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRepeatedParryTest::RunTest(const FString&)
{
	using namespace CombatDodgeTest;
	FEditorScriptExecutionGuard scriptExecutionGuard;
	FFixture f;
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;

	const ACPlayer* playerDefaults = f.PlayerDefaults;
	auto* authoredActions = playerDefaults->FindComponentByClass<UCActionComponent>();
	auto* authoredReactions = playerDefaults->FindComponentByClass<UCReactionComponent>();
	if (!TestNotNull(TEXT("Authored action component"), authoredActions)
		|| !TestNotNull(TEXT("Authored reaction component"), authoredReactions)) return false;

	Field<int32>(f.Player, TEXT("MaxBetaEnergy")) = 1400;
	Field<int32>(f.Player, TEXT("BetaEnergyPerPerfectParry")) = 150;
	f.Player->DispatchBeginPlay();
	f.Attacker->SetActorLocation(f.Player->GetActorLocation() + FVector(125.f, 0.f, 0.f));
	Field<EWeaponType>(f.References.WeaponComponent, TEXT("CurrentWeaponType")) = EWeaponType::Sword;
	f.References.ActionOrchestratorComponent->InitializeReferences(f.References);
	f.References.ObservableOverlayComponent->InitializeReferences(f.References);

	auto& actions = Field<TMap<FActionDataKey, FActionData>>(f.Actions, TEXT("ActionDataMap"));
	for (FActionData data : Field<TArray<FActionData>>(authoredActions, TEXT("ActionDatas")))
	{
		if (data.ActionDataKey.ActionType != EActionType::Guard) continue;

		data.Montage = f.Montage;
		data.StartSectionName = NAME_None;
		actions.Add(data.ActionDataKey, data);
	}

	auto damage = f.Damage();
	const auto* parryEntry = Field<TArray<FReactionData>>(authoredReactions, TEXT("ReactionDatas"))
		.FindByPredicate([](const FReactionData& InData)
		{
			return InData.ReactionDataKey.ReactionType == EReactionType::Parry;
		});
	if (!TestNotNull(TEXT("Authored parry reaction"), parryEntry)) return false;

	FReactionData parry = *parryEntry;
	parry.ReactionDataKey.MatchMode = EReactionDataMatchMode::DamageSpec;
	parry.ReactionDataKey.DamageSpecKey = damage.DamageSpecKey;
	// This synthetic hit carries no contact point, regardless of the copied row's direction.
	parry.ReactionDataKey.ReactionIndex = INDEX_NONE;
	parry.Montage = DuplicateObject<UAnimMontage>(f.Montage, GetTransientPackage());
	auto* reactionComponent = f.References.ReactionComponent;
	Field<TMap<FReactionDataKey, FReactionData>>(reactionComponent, TEXT("ReactionDataMap"))
		.Add(parry.ReactionDataKey, parry);

	if (!TestTrue(TEXT("Guard In starts"), f.Player->HandleCombatAction(ECombatActionIntent::Guard).IsAccepted())) return false;
	if (!TestTrue(TEXT("Guard In opens the parry window"), f.Defense->CanParry())) return false;
	f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker);
	if (!TestEqual(TEXT("First contact parries"), f.LastPacket.Result.DefenseOutcome, EDamageDefenseOutcome::Parry)) return false;
	TestEqual(TEXT("No contact point requests an unindexed parry"), f.LastPacket.Context.DirectionalParryReactionIndex, INDEX_NONE);
	TestEqual(TEXT("First reaction is a parry"), reactionComponent->GetActiveReactionType(), EReactionType::Parry);
	TestEqual(TEXT("First parry grants BE"), f.Player->GetCurrentBetaEnergy(), 150);
	TestFalse(TEXT("The held key does not reopen the parry window"), f.Defense->CanParry());
	const uint64 firstReaction = reactionComponent->GetActiveReactionGeneration();
	if (!TestTrue(TEXT("First parry reaction is still active"), firstReaction != 0)) return false;
	AddInfo(FString::Printf(TEXT("First parry: registered=%d requested=%d generation=%llu BE=%d"),
		parry.ReactionDataKey.ReactionIndex, f.LastPacket.Context.DirectionalParryReactionIndex,
		firstReaction, f.Player->GetCurrentBetaEnergy()));

	f.Player->HandleCombatAction(ECombatActionIntent::Guard, EActionIntentEvent::Completed);
	if (!TestTrue(TEXT("A new Guard In interrupts parry recovery"),
		f.Player->HandleCombatAction(ECombatActionIntent::Guard).IsAccepted())) return false;
	TestTrue(TEXT("New Guard In reopens the parry window"), f.Defense->CanParry());
	f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker);
	TestEqual(TEXT("Re-entry accepts a second hit"), f.AcceptedCount, 2);
	TestEqual(TEXT("Second contact parries"), f.LastPacket.Result.DefenseOutcome, EDamageDefenseOutcome::Parry);
	TestEqual(TEXT("Second reaction is a parry"), reactionComponent->GetActiveReactionType(), EReactionType::Parry);
	TestFalse(TEXT("Second parry closes the window again"), f.Defense->CanParry());
	TestTrue(TEXT("Second parry owns a new reaction"), reactionComponent->GetActiveReactionGeneration() > firstReaction);
	TestEqual(TEXT("Two separate parries grant BE twice"), f.Player->GetCurrentBetaEnergy(), 300);
	AddInfo(FString::Printf(TEXT("Re-entry: generation=%llu BE=%d"),
		reactionComponent->GetActiveReactionGeneration(), f.Player->GetCurrentBetaEnergy()));

	f.Player->HandleCombatAction(ECombatActionIntent::Guard, EActionIntentEvent::Completed);
	if (!TestTrue(TEXT("The second parry also allows Guard In"),
		f.Player->HandleCombatAction(ECombatActionIntent::Guard).IsAccepted())) return false;
	TestTrue(TEXT("Unparryable attack arrives inside the parry window"), f.Defense->CanParry());
	damage.DamageSpec.bCanParry = false;
	damage.DamageSpec.bCanGuard = false;
	const float previousHP = f.References.HealthComponent->GetCurrentHP();
	f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker);
	TestEqual(TEXT("Third contact accepted"), f.AcceptedCount, 3);
	TestEqual(TEXT("Unparryable damage remains a hit"), f.LastPacket.Result.DefenseOutcome, EDamageDefenseOutcome::None);
	TestEqual(TEXT("Unparryable contact selects a hit"), f.LastPacket.Result.ReactionOutcome, EDamageReactionOutcome::Hit);
	TestTrue(TEXT("Unparryable contact reduces HP"), f.References.HealthComponent->GetCurrentHP() < previousHP);
	TestEqual(TEXT("Unparryable contact grants no BE"), f.Player->GetCurrentBetaEnergy(), 300);
	AddInfo(FString::Printf(TEXT("Unparryable: contacts=%d HP=%.2f->%.2f BE=%d"),
		f.AcceptedCount, previousHP, f.References.HealthComponent->GetCurrentHP(), f.Player->GetCurrentBetaEnergy()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStellarDirectionalParryTest, "Portfolio.Combat.Guard.DirectionalParry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FStellarDirectionalParryTest::RunTest(const FString&)
{
	using namespace CombatDodgeTest;
	FEditorScriptExecutionGuard scriptExecutionGuard;
	ACPlayer* defaults = CombatTestMeshes::StellarDefaults();
	if (!TestNotNull(TEXT("Main Stellar defaults"), defaults)) return false;
	auto* actions = defaults->FindComponentByClass<UCActionComponent>();
	auto* reactions = defaults->FindComponentByClass<UCReactionComponent>();
	auto* target = defaults->FindComponentByClass<UCCombatSignalTargetComponent>();
	if (!TestNotNull(TEXT("Stellar actions"), actions) || !TestNotNull(TEXT("Stellar reactions"), reactions)
		|| !TestNotNull(TEXT("Stellar signal target"), target)) return false;
	const bool bDirectional = Field<bool>(target, TEXT("bSelectParryByContactPoint"));
	if (!TestTrue(TEXT("Stellar selects parries by contact point"), bDirectional)) return false;
	const int32 reward = Field<int32>(defaults, TEXT("BetaEnergyPerPerfectParry"));
	TestEqual(TEXT("Stellar parry reward"), reward, 100);

	struct FContact
	{
		double Right;
		double Height;
		int32 Index;
		const TCHAR* Montage;
	};
	const FContact contacts[] = {
		{ 25., 20., 1, TEXT("AM_Stellar_Parry_UpR") },
		{ -25., 20., 3, TEXT("AM_Stellar_Parry_UpL") },
		{ -25., -20., 4, TEXT("AM_Stellar_Parry_LowL") },
		{ 25., -20., 5, TEXT("AM_Stellar_Parry_LowR") }
	};
	for (const FContact& contact : contacts)
	{
		FFixture f(defaults);
		if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
		USkeletalMeshComponent* mesh = f.Player->GetMesh();
		Field<bool>(f.Target, TEXT("bSelectParryByContactPoint")) = bDirectional;
		Field<int32>(f.Player, TEXT("MaxBetaEnergy")) = defaults->GetMaxBetaEnergy();
		Field<int32>(f.Player, TEXT("BetaEnergyPerPerfectParry")) = reward;
		auto* reaction = f.References.ReactionComponent;
		Field<TArray<FActionData>>(f.Actions, TEXT("ActionDatas")) = Field<TArray<FActionData>>(actions, TEXT("ActionDatas"));
		Field<TArray<FReactionData>>(reaction, TEXT("ReactionDatas")) = Field<TArray<FReactionData>>(reactions, TEXT("ReactionDatas"));
		f.Player->DispatchBeginPlay();
		Field<EWeaponType>(f.References.WeaponComponent, TEXT("CurrentWeaponType")) = EWeaponType::Sword;
		f.References.ActionOrchestratorComponent->InitializeReferences(f.References);
		f.References.ObservableOverlayComponent->InitializeReferences(f.References);

		f.Player->SetActorRotation(FRotator(0., 90., 0.));
		f.Attacker->SetActorLocation(f.Player->GetActorLocation() + f.Player->GetActorForwardVector() * 125.);
		if (!TestTrue(TEXT("Guard In starts"), f.Player->HandleCombatAction(ECombatActionIntent::Guard).IsAccepted())) return false;
		const FVector center = (mesh->GetSocketLocation(TEXT("pelvis")) + mesh->GetSocketLocation(TEXT("spine_02"))) * 0.5;
		FDefaultDamageEvent damage = f.Damage();
		damage.DamageSpec.bCanGuard = false;
		damage.HitImpactContext.bHasHitResult = true;
		damage.HitImpactContext.Source = EHitImpactContextSource::SweepResult;
		damage.HitImpactContext.HitResult.ImpactPoint = center + f.Player->GetActorRightVector() * contact.Right
			+ FVector::UpVector * contact.Height;
		f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker);

		TestEqual(TEXT("Directional contact parries"), f.LastPacket.Result.DefenseOutcome, EDamageDefenseOutcome::Parry);
		TestEqual(contact.Montage, f.LastPacket.Context.DirectionalParryReactionIndex, contact.Index);
		FReactionData active;
		if (!TestTrue(TEXT("Starts a directional reaction"), reaction->GetActiveReactionData(active))) continue;
		TestEqual(TEXT("Active parry row"), active.ReactionDataKey.ReactionIndex, contact.Index);
		TestEqual(TEXT("Active reaction is a parry"), active.ReactionDataKey.ReactionType, EReactionType::Parry);
		TestEqual(TEXT("Authored montage"), GetNameSafe(active.Montage), FString(contact.Montage));
		UCReaction* executor = reaction->GetActiveReactionExecutor();
		if (!TestNotNull(TEXT("Active parry executor"), executor)) continue;
		UAnimInstance* anim = mesh->GetAnimInstance();
		if (!TestNotNull(TEXT("Stellar animation instance"), anim)) continue;
		const auto* instance = anim->GetMontageInstanceForID(executor->GetActiveMontageInstanceId());
		if (!TestNotNull(TEXT("Owned parry playback"), instance)) continue;
		TestTrue(TEXT("Playing the selected montage"), instance->IsPlaying() && instance->Montage == active.Montage);
		TestEqual(TEXT("First parry pays once"), f.Player->GetCurrentBetaEnergy(), reward);
		TestFalse(TEXT("Parry closes the window"), f.Defense->CanParry());

		// A second contact without a new press must not reuse the first window.
		const float previousHP = f.References.HealthComponent->GetCurrentHP();
		f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker);
		TestEqual(TEXT("Both contacts accepted"), f.AcceptedCount, 2);
		TestEqual(TEXT("Held input cannot parry again"), f.LastPacket.Result.DefenseOutcome, EDamageDefenseOutcome::None);
		TestTrue(TEXT("The second contact reduces HP"), f.References.HealthComponent->GetCurrentHP() < previousHP);
		TestEqual(TEXT("Held input grants no extra BE"), f.Player->GetCurrentBetaEnergy(), reward);
		AddInfo(FString::Printf(TEXT("Parry row=%d montage=%s heldHP=%.2f->%.2f BE=%d"),
			active.ReactionDataKey.ReactionIndex, *GetNameSafe(active.Montage),
			previousHP, f.References.HealthComponent->GetCurrentHP(), f.Player->GetCurrentBetaEnergy()));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDirectionalHitReactionTest, "Portfolio.Combat.Hit.DirectionalSelection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDirectionalHitReactionTest::RunTest(const FString&)
{
	using namespace CombatDodgeTest;
	FEditorScriptExecutionGuard scriptExecutionGuard;
	FFixture f;
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;

	UCReactionComponent* reaction = f.References.ReactionComponent;
	UCReaction_Hit* executor = NewObject<UCReaction_Hit>(reaction);
	executor->InitializeReferences(f.References);
	Field<TMap<UClass*, UCReaction*>>(reaction, TEXT("ReactionExecutorMap")).Add(executor->GetClass(), executor);

	FDefaultDamageEvent damage = f.Damage();
	damage.DamageSpec.bCanGuard = false;
	damage.DamageSpec.bCanParry = false;
	auto& rows = Field<TMap<FReactionDataKey, FReactionData>>(reaction, TEXT("ReactionDataMap"));
	FReactionData hit;
	hit.ReactionDataKey.DamageSpecKey = damage.DamageSpecKey;
	hit.ReactionDataKey.ReactionType = EReactionType::Hit;
	hit.ReactionExecutorKey = executor->GetClass();
	hit.Montage = f.Montage;
	constexpr int32 hitRows[] = { INDEX_NONE, 0, 1, 2, 3 };
	for (const int32 index : hitRows)
	{
		hit.ReactionDataKey.ReactionIndex = index;
		rows.Add(hit.ReactionDataKey, hit);
	}

	const auto checkHit = [this, &f, &damage, reaction](const TCHAR* InLabel, const FVector& InOffset,
		int32 InExpectedDirection, int32 InExpectedRow)
	{
		reaction->CancelActiveReactionForSystem();
		f.Player->SetActorRotation(FRotator::ZeroRotator);
		f.References.HealthComponent->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::FillToMax);
		f.Attacker->SetActorLocation(f.Player->GetActorLocation() + InOffset, false, nullptr, ETeleportType::TeleportPhysics);
		const int32 acceptedBefore = f.AcceptedCount;
		f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker);
		TestEqual(FString::Printf(TEXT("%s accepts one hit"), InLabel), f.AcceptedCount, acceptedBefore + 1);
		TestEqual(FString::Printf(TEXT("%s selects the direction"), InLabel), f.LastPacket.Context.DirectionalHitReactionIndex, InExpectedDirection);
		FReactionExecutionContext active;
		if (TestTrue(FString::Printf(TEXT("%s starts a hit reaction"), InLabel), reaction->GetActiveReactionContext(active)))
		{
			TestEqual(FString::Printf(TEXT("%s uses the resolved row"), InLabel), active.ReactionDataKey.ReactionIndex, InExpectedRow);
		}
	};

	checkHit(TEXT("Feature disabled"), FVector(0., 150., 0.), INDEX_NONE, INDEX_NONE);
	Field<bool>(f.Target, TEXT("bUseDirectionalHitReactions")) = true;
	checkHit(TEXT("Front boundary"), FVector(150., 150., 0.), 0, 0);
	checkHit(TEXT("Right"), FVector(0., 150., 0.), 1, 1);
	checkHit(TEXT("Rear boundary"), FVector(-150., 150., 0.), 2, 2);
	checkHit(TEXT("Left"), FVector(0., -150., 0.), 3, 3);
	checkHit(TEXT("Overhead without planar bearing"), FVector(0., 0., 200.), INDEX_NONE, INDEX_NONE);
	hit.ReactionDataKey.ReactionIndex = 1;
	rows.Remove(hit.ReactionDataKey);
	checkHit(TEXT("Missing directional row"), FVector(0., 150., 0.), 1, INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAnnihilatorChargeLaunchTest, "Portfolio.Combat.Boss.AnnihilatorChargeLaunch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAnnihilatorChargeLaunchTest::RunTest(const FString&)
{
	const UAnimMontage* montage = LoadObject<UAnimMontage>(nullptr,
		TEXT("/Game/04_Montage/Annihilator/Attack/AM_Annihilator_Attack_Running_Simple.AM_Annihilator_Attack_Running_Simple"));
	if (!TestNotNull(TEXT("Annihilator charge montage"), montage)) return false;
	if (!TestTrue(TEXT("Charge uses root motion"), montage->HasRootMotion())) return false;

	const FVector advance = montage->ExtractRootMotionFromTrackRange(0.f, .30f).GetTranslation();
	const FVector forward = advance.GetSafeNormal2D();
	TestTrue(TEXT("Charge advances across the floor"), advance.Size2D() > 60.);
	double previousDistance = 0.;
	for (const float time : { 1.f / 240.f, 1.f / 120.f, 1.f / 60.f, 1.f / 30.f })
	{
		const double distance = FVector::DotProduct(montage->ExtractRootMotionFromTrackRange(0.f, time).GetTranslation(), forward);
		AddInfo(FString::Printf(TEXT("DashRoot t=%.6f forward_cm=%.4f"), time, distance));
		TestTrue(TEXT("Charge advances from the first sampled interval"), distance > previousDistance + .3);
		previousDistance = distance;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDodgeWindowBoundsTest, "Portfolio.Combat.Dodge.WindowBounds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDodgeWindowBoundsTest::RunTest(const FString& Parameters)
{
	FDefenseDodgeTuning tuning;
	tuning.InvulnerabilityStart = 0.1f;
	tuning.InvulnerabilityEnd = 0.5f;
	TestFalse(TEXT("Before start"), tuning.ContainsInvulnerabilityPosition(0.099f));
	TestTrue(TEXT("Start inclusive"), tuning.ContainsInvulnerabilityPosition(0.1f));
	TestTrue(TEXT("Inside"), tuning.ContainsInvulnerabilityPosition(0.499f));
	TestFalse(TEXT("End exclusive"), tuning.ContainsInvulnerabilityPosition(0.5f));
	TestFalse(TEXT("NaN rejected"), tuning.ContainsInvulnerabilityPosition(std::numeric_limits<float>::quiet_NaN()));
	tuning.InvulnerabilityEnd = 0.05f;
	TestFalse(TEXT("Reversed window rejected"), tuning.ContainsInvulnerabilityPosition(0.1f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDodgeMontageWindowTest, "Portfolio.Combat.Dodge.MontageWindows",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDodgeMontageWindowTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	FFixture f;
	if (!TestNotNull(TEXT("Montage"), f.Montage)) return false;
	auto& tuning = Field<FDefenseDodgeTuning>(f.Defense, TEXT("DodgeTuning"));
	TestFalse(TEXT("Existing assets retain legacy timing"), tuning.bUseMontageWindows);
	tuning.bUseMontageWindows = true;
	TestTrue(TEXT("Dodge starts"), f.Actions->ApplyActionDecision(f.MakeStart()));
	TestFalse(TEXT("Missing markers fail closed, no numeric fallback"), f.Defense->IsDodgeInvulnerabilityActive());
	const auto add = [&f](EDodgeWindowKind kind, float start, float end)
	{
		auto* marker = NewObject<UCAnimNotifyState_DodgeWindow>(f.Montage);
		marker->Kind = kind;
		auto& event = f.Montage->Notifies.AddDefaulted_GetRef();
		event.NotifyStateClass = marker;
		event.Link(f.Montage, start);
		event.SetDuration(end - start);
		event.EndLink.Link(f.Montage, end);
	};
	add(EDodgeWindowKind::Invulnerability, .1f, .5f);
	add(EDodgeWindowKind::Perfect, 0.f, .25f);
	auto* anim = f.Player->GetMesh()->GetAnimInstance();
	anim->Montage_SetPosition(f.Montage, .05f);
	TestTrue(TEXT("Perfect marker outside immunity cannot grant defense"), f.Defense->ResolveDodgeContact() == EDamageDefenseOutcome::None);
	anim->Montage_SetPosition(f.Montage, .1f);
	TestTrue(TEXT("Start inclusive without NotifyBegin delivery"), f.Defense->IsDodgeInvulnerabilityActive());
	TestTrue(TEXT("Perfect contact"), f.Defense->ResolveDodgeContact() == EDamageDefenseOutcome::PerfectDodge);
	TestTrue(TEXT("Reading the outcome does not spend the window"), f.Defense->ResolveDodgeContact() == EDamageDefenseOutcome::PerfectDodge);
	f.Defense->ConsumePerfectDodgeContact();
	TestTrue(TEXT("Success only once per execution"), f.Defense->ResolveDodgeContact() == EDamageDefenseOutcome::Dodge);
	anim->Montage_SetPosition(f.Montage, .5f);
	TestFalse(TEXT("End exclusive without NotifyEnd delivery"), f.Defense->IsDodgeInvulnerabilityActive());
	TestFalse(TEXT("NaN rejected"), UCAnimNotifyState_DodgeWindow::Contains(f.Montage, EDodgeWindowKind::Perfect, std::numeric_limits<float>::quiet_NaN()));
	anim->Montage_SetPosition(f.Montage, .2f);
	f.Actions->CancelActiveActionForSystem();
	TestFalse(TEXT("Interrupt clears ownership inside interval"), f.Defense->IsDodgeInvulnerabilityActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDodgePlaybackOwnershipTest, "Portfolio.Combat.Dodge.PlaybackOwnership",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDodgePlaybackOwnershipTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	FFixture f;
	if (!TestNotNull(TEXT("Dodge montage loaded"), f.Montage)) return false;
	TestFalse(TEXT("Idle has no immunity"), f.Defense->IsDodgeInvulnerabilityActive());
	TestTrue(TEXT("Actual montage starts"), f.Actions->ApplyActionDecision(f.MakeStart()));
	const uint64 firstGeneration = f.Actions->GetActiveActionGeneration();
	TestTrue(TEXT("Playback opens window"), f.Defense->IsDodgeInvulnerabilityActive());
	f.Defense->EndDodgeExecution(firstGeneration);
	f.Defense->BeginDodgeExecution(firstGeneration, f.Montage, INDEX_NONE);
	TestFalse(TEXT("Invalid montage instance cannot register dodge"), f.Defense->IsDodgeInvulnerabilityActive());
	f.Defense->BeginDodgeExecution(firstGeneration, f.Montage, f.Dodge->GetActiveMontageInstanceId());
	TestTrue(TEXT("Only the executor-owned montage can register dodge"), f.Defense->IsDodgeInvulnerabilityActive());
	UAnimInstance* anim = f.Player->GetMesh()->GetAnimInstance();
	anim->Montage_SetPosition(f.Montage, 0.5f);
	TestFalse(TEXT("Actual montage end boundary closes window"), f.Defense->IsDodgeInvulnerabilityActive());
	f.Dodge->Complete();
	TestFalse(TEXT("Completion removes immunity"), f.Defense->IsDodgeInvulnerabilityActive());
	TestTrue(TEXT("Second execution starts"), f.Actions->ApplyActionDecision(f.MakeStart()));
	f.Defense->EndDodgeExecution(firstGeneration);
	TestTrue(TEXT("Old cleanup cannot clear successor"), f.Defense->IsDodgeInvulnerabilityActive());
	anim->Montage_Stop(0.f, f.Montage);
	TestFalse(TEXT("Stopped animation cannot retain immunity"), f.Defense->IsDodgeInvulnerabilityActive());
	f.Actions->CancelActiveActionForSystem();
	FActionExecutionResult failed = f.MakeStart();
	failed.ResolvedContext.ActionData.Montage = NewObject<UAnimMontage>();
	TestFalse(TEXT("Invalid playback fails"), f.Actions->ApplyActionDecision(failed));
	TestFalse(TEXT("Failed start cannot grant immunity"), f.Defense->IsDodgeInvulnerabilityActive());
	FExecutionDecisionQuery query;
	query.Snapshot.ExecutionState = EExecutionState::Reaction;
	query.IncomingPart.bIsValid = true;
	query.IncomingPart.ParticipantDomain = EExecutionDomain::Action;
	query.IncomingPart.ActionContext = f.MakeStart().ResolvedContext;
	TestTrue(TEXT("Reaction escape explicitly rejected"), f.Dodge->ResolveExecutionDecision(query).Decision == EExecutionDecision::Reject);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDodgeDamagePolicyTest, "Portfolio.Combat.Dodge.DamagePolicy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDodgeDamagePolicyTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	FFixture f;
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
	TestTrue(TEXT("Dodge start"), f.Actions->ApplyActionDecision(f.MakeStart()));
	FDefaultDamageEvent damage = f.Damage();
	FDamageDeliveryReceipt receipt;
	damage.DeliveryReceipt = &receipt;
	damage.DamageSpec.bCanGuard = false;
	damage.DamageSpec.bCanParry = false;
	TestEqual(TEXT("Unblockable dodgeable attack avoided"), f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker), 0.f);
	TestTrue(TEXT("Zero HP loss is accepted delivery"), receipt.bAccepted);
	TestTrue(TEXT("Dodge outcome"), f.LastPacket.Result.DefenseOutcome == EDamageDefenseOutcome::Dodge);
	TestTrue(TEXT("No hit reaction"), f.LastPacket.Result.ReactionOutcome == EDamageReactionOutcome::None);
	TestFalse(TEXT("No knockback"), f.LastPacket.Context.Knockback.IsValid());
	damage.DamageSpec.bCanDodge = false;
	TestEqual(TEXT("Undodgeable attack deals damage"), f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker), 10.f);
	f.Actions->CancelActiveActionForSystem();
	Field<bool>(f.Defense, TEXT("bCanParry")) = true;
	Field<bool>(f.Defense, TEXT("bCanGuard")) = true;
	damage.DamageSpec.bCanParry = true;
	damage.DamageSpec.bCanGuard = true;
	TestEqual(TEXT("Parry avoids damage"), f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker), 0.f);
	TestTrue(TEXT("Guard mitigation cannot overwrite parry"), f.LastPacket.Result.DefenseOutcome == EDamageDefenseOutcome::Parry);
	damage.DamageSpec.bCanParry = false;
	TestEqual(TEXT("Guard only"), f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker), 5.f);
	damage.DamageSpec.bCanGuard = false;
	TestEqual(TEXT("Neither defense allowed"), f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker), 10.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDodgeContactConsumptionTest, "Portfolio.Combat.Dodge.ContactConsumption",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDodgeContactConsumptionTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	FFixture f;
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
	UCCombatSignalSourceComponent* source = NewObject<UCCombatSignalSourceComponent>(f.Attacker);
	FCharacterComponentReferences references;
	references.OwnerCharacter = f.Attacker;
	source->InitializeReferences(references);
	FDefaultDamageEvent damage = f.Damage();
	Field<TMap<FDamageSpecKey, FDamageSpec>>(source, TEXT("DamageSpecContainer")).Add(damage.DamageSpecKey, damage.DamageSpec);
	AActor* weapon = f.World->SpawnActor<AActor>();
	weapon->SetOwner(f.Attacker);
	UBoxComponent* collision = NewObject<UBoxComponent>(weapon);
	FHitContext hit;
	hit.OverlapContext.OwnerActor = f.Attacker;
	hit.OverlapContext.DamageCauser = weapon;
	hit.OverlapContext.OverlappedComponent = collision;
	hit.OverlapContext.OverlapShape = collision;
	hit.OverlapContext.OtherActor = f.Player;
	hit.OverlapContext.OtherComponent = f.Player->GetCapsuleComponent();
	hit.OverlapContext.HitWindowId = 1;
	hit.WeaponContext.WeaponType = EWeaponType::Sword;
	hit.ActionDataKey.ActionType = EActionType::ComboAttack;
	hit.ActionDataKey.ActionIndex = 0;
	source->NotifyHitWindowOpened(weapon, 1);
	TestTrue(TEXT("Dodge starts"), f.Actions->ApplyActionDecision(f.MakeStart()));
	f.Target->OnCombatSignalTargetAccepted.AddLambda([&](const FCombatSignalTargetPacket&) { source->RequestCombatSignalSource(hit); });
	source->RequestCombatSignalSource(hit);
	TestEqual(TEXT("Reentrant duplicate prevented"), f.AcceptedCount, 1);
	f.Actions->CancelActiveActionForSystem();
	source->RequestCombatSignalSource(hit);
	TestEqual(TEXT("Accepted evasion consumes same attack beyond immunity"), f.AcceptedCount, 1);
	TestEqual(TEXT("Health preserved"), f.Player->GetHealthComp()->GetCurrentHP(), 100.f);
	source->NotifyHitWindowClosed(weapon, 1);
	source->RequestCombatSignalSource(hit);
	TestEqual(TEXT("Closed window rejects stale contact"), f.AcceptedCount, 1);
	hit.OverlapContext.HitWindowId = 2;
	source->NotifyHitWindowOpened(weapon, 2);
	source->RequestCombatSignalSource(hit);
	TestEqual(TEXT("New attack may hit"), f.AcceptedCount, 2);
	TestEqual(TEXT("New attack damage"), f.Player->GetHealthComp()->GetCurrentHP(), 90.f);
	f.Target->OnCombatSignalTargetAccepted.AddLambda([&](const FCombatSignalTargetPacket&)
	{
		source->NotifyHitWindowClosed(weapon, hit.OverlapContext.HitWindowId);
	});
	hit.OverlapContext.HitWindowId = 3;
	source->NotifyHitWindowOpened(weapon, 3);
	source->RequestCombatSignalSource(hit);
	source->RequestCombatSignalSource(hit);
	TestEqual(TEXT("Synchronous close cannot resurrect window"), f.AcceptedCount, 3);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPerfectDodgeLifecycleTest, "Portfolio.Combat.Dodge.PerfectLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPerfectDodgeLifecycleTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	FFixture f(CombatTestMeshes::QuinnDefaults());
	if (!TestNotNull(TEXT("Montage loaded"), f.Montage)) return false;
	auto* feedback = f.References.ReactionFeedbackComponent;
	feedback->InitializeReferences(f.References);
	UMaterialInterface* glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/07_FX/Shared/Overlay/Materials/MI_Fresnel"));
	if (!TestNotNull(TEXT("Glow material loaded"), glow)) return false;
	Field<UMaterialInterface*>(feedback, TEXT("PerfectBodyMaterial")) = glow;
	Field<UMaterialInterface*>(feedback, TEXT("CounterWeaponMaterial")) = glow;
	UClass* weaponClass = CombatTestMeshes::WeaponClass(f.PlayerDefaults);
	if (!TestNotNull(TEXT("Authored weapon class"), weaponClass)) return false;
	Field<ACWeaponActor*>(f.References.WeaponComponent, TEXT("WeaponActor")) = f.World->SpawnActor<ACWeaponActor>(weaponClass);
	Field<FDefenseDodgeTuning>(f.Defense, TEXT("DodgeTuning")).PerfectEnd = 0.18f;
	FReactionData data;
	data.ReactionDataKey.MatchMode = EReactionDataMatchMode::Global;
	data.ReactionDataKey.ReactionType = EReactionType::PerfectDodge;
	data.ReactionExecutorKey = UCReaction_PerfectDodge::StaticClass();
	data.Montage = DuplicateObject<UAnimMontage>(f.Montage, GetTransientPackage());
	Field<TMap<FReactionDataKey, FReactionData>>(f.References.ReactionComponent, TEXT("ReactionDataMap")).Add(data.ReactionDataKey, data);
	TestTrue(TEXT("Dodge starts"), f.Actions->ApplyActionDecision(f.MakeStart()));
	const uint64 dodgeGeneration = f.Actions->GetActiveActionGeneration();
	FDefaultDamageEvent damage = f.Damage();
	TestEqual(TEXT("Perfect contact avoids damage"), f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker), 0.f);
	TestTrue(TEXT("Perfect outcome"), f.LastPacket.Result.DefenseOutcome == EDamageDefenseOutcome::PerfectDodge);
	TestTrue(TEXT("Dodge interrupted"), !f.Actions->IsActive());
	TestTrue(TEXT("Actual success reaction owns immunity"), f.Defense->IsPerfectDodgeExecutionActive());
	TestNull(TEXT("Counter connection not open at start"), f.Defense->GetCounterRushTarget());
	TestTrue(TEXT("Presentation includes preparation before input opens"), f.Defense->IsCounterRushPresentationPending(f.LastPacket.ResultSerial));
	TestFalse(TEXT("Success waits for body Start marker"), Field<FCombatPresentationEnvelopeState>(feedback, TEXT("BodyEnvelopeState")).bRunning);
	TestFalse(TEXT("Success does not auto-start weapon"), Field<FCombatPresentationEnvelopeState>(feedback, TEXT("WeaponEnvelopeState")).bRunning);
	const uint64 perfectGeneration = f.References.ReactionComponent->GetActiveReactionGeneration();
	feedback->StartWeaponGlow(false, perfectGeneration, 1.f, .08f, .18f, 8.f);
	TestTrue(TEXT("Point Start sustains weapon"), Field<FCombatPresentationEnvelopeState>(feedback, TEXT("WeaponEnvelopeState")).bSustain);
	feedback->EndWeaponGlow(false, perfectGeneration + 1, 0.f);
	TestFalse(TEXT("Stale End ignored"), Field<FCombatPresentationEnvelopeState>(feedback, TEXT("WeaponEnvelopeState")).bReleased);
	f.Defense->EndDodgeExecution(dodgeGeneration);
	TestTrue(TEXT("Old dodge cleanup preserves perfect immunity"), f.Defense->IsPerfectDodgeExecutionActive());
	f.Player->GetMesh()->GetAnimInstance()->Montage_SetPosition(data.Montage, 0.9f);
	TestTrue(TEXT("Counter remembers attacker"), f.Defense->GetCounterRushTarget() == f.Attacker);
	const uint64 opportunity = f.Defense->GetCounterRushSerial();
	TestEqual(TEXT("Query does not consume opportunity"), f.Defense->GetCounterRushSerial(), opportunity);
	f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker);
	TestTrue(TEXT("Later contact is evasion, not new success"), f.LastPacket.Result.DefenseOutcome == EDamageDefenseOutcome::Dodge);
	TestEqual(TEXT("No restart on contact"), f.References.ReactionComponent->GetActiveReactionGeneration(), perfectGeneration);
	f.References.ReactionComponent->GetActiveReactionExecutor()->Complete();
	TestTrue(TEXT("Completion without End releases glow"), Field<FCombatPresentationEnvelopeState>(feedback, TEXT("WeaponEnvelopeState")).bReleased);
	TestFalse(TEXT("Completion clears immunity"), f.Defense->IsPerfectDodgeExecutionActive());
	TestTrue(TEXT("Completion grants real-time grace"), f.Defense->GetCounterRushTarget() == f.Attacker);
	f.Attacker->SetActorLocation(FVector(1000.f, 0.f, 0.f));
	TestNull(TEXT("Out of range rejected"), f.Defense->GetCounterRushTarget());
	TestTrue(TEXT("Temporary distance does not flicker preparation glow"), f.Defense->IsCounterRushPresentationPending(opportunity));
	f.Attacker->SetActorLocation(FVector(250.f, 0.f, 0.f));
	f.Player->SetActorScale3D(FVector(1.25));
	f.Attacker->SetActorScale3D(FVector(2.));
	auto& rushTuning = Field<FCounterRushTuning>(f.Actions, TEXT("CounterRushTuning"));
	rushTuning.MaxTravelDistance = 75.f;
	rushTuning.ExtraGap = 17.f;
	UCAction_CounterRush* rush = NewObject<UCAction_CounterRush>(f.Actions);
	rush->InitializeReferences(f.References);
	FActionExecutionResult rushResult = f.MakeStart();
	rushResult.ResolvedContext.ActionDataKey.ActionType = EActionType::CounterRush;
	rushResult.ResolvedContext.ActionRequestSerial = 17;
	rushResult.ResolvedContext.ActionExecutor = rush;
	rushResult.ResolvedContext.ActionData.ActionDataKey = rushResult.ResolvedContext.ActionDataKey;
	rushResult.ResolvedContext.ActionData.ActionExecutorKey = rush->GetClass();
	rushResult.ResolvedContext.ActionData.Montage = NewObject<UAnimMontage>();
	TestFalse(TEXT("Failed rush playback"), f.Actions->ApplyActionDecision(rushResult));
	TestEqual(TEXT("Failed rush preserves opportunity"), f.Defense->GetCounterRushSerial(), opportunity);
	rushResult.ResolvedContext.ActionData.Montage = f.Montage;
	TestTrue(TEXT("Rush starts during grace"), f.Actions->ApplyActionDecision(rushResult));
	const FCounterRushPlan committedPlan = rush->GetRushPlan();
	TestEqual(TEXT("Runtime plan uses scaled player capsule"), committedPlan.PlayerRadius, f.Player->GetCapsuleComponent()->GetScaledCapsuleRadius());
	TestEqual(TEXT("Runtime plan uses scaled target capsule"), committedPlan.TargetRadius, f.Attacker->GetCapsuleComponent()->GetScaledCapsuleRadius());
	TestEqual(TEXT("Component tuning supplies gap"), committedPlan.CenterSpacing, committedPlan.PlayerRadius + committedPlan.TargetRadius + 17.f);
	TestTrue(TEXT("Component tuning limits distance"), committedPlan.TravelDistance <= 75.f);
	f.Attacker->SetActorLocation(FVector(300.f, 200.f, 0.f));
	rush->Tick(0.f);
	TestTrue(TEXT("Rush does not retarget after commit"), rush->GetRushPlan().Target.Equals(committedPlan.Target));
	TestEqual(TEXT("Actual rush consumes once"), f.Defense->GetCounterRushSerial(), uint64(0));
	TestFalse(TEXT("Consumed opportunity no longer pending"), f.Defense->IsCounterRushPresentationPending(opportunity));
	feedback->StartWeaponGlow(true, f.Actions->GetActiveActionGeneration(), 1.f, .08f, .18f, 8.f);
	f.Actions->HandleActionCollisionWindowEnd();
	TestFalse(TEXT("Collision end does not release authored glow"), Field<FCombatPresentationEnvelopeState>(feedback, TEXT("WeaponEnvelopeState")).bReleased);
	feedback->EndWeaponGlow(false, perfectGeneration, 0.f);
	TestFalse(TEXT("Old reaction End cannot release rush glow"), Field<FCombatPresentationEnvelopeState>(feedback, TEXT("WeaponEnvelopeState")).bReleased);
	feedback->EndWeaponGlow(true, f.Actions->GetActiveActionGeneration(), .12f);
	TestTrue(TEXT("Point End releases weapon"), Field<FCombatPresentationEnvelopeState>(feedback, TEXT("WeaponEnvelopeState")).bReleased);
	TestFalse(TEXT("Rush inherits no invulnerability"), f.Defense->IsDodgeInvulnerabilityActive() || f.Defense->IsPerfectDodgeExecutionActive());
	TestFalse(TEXT("Repeated request cannot reuse success"), f.Actions->ApplyActionDecision(rushResult));
	f.Actions->CancelActiveActionForSystem();
	TestTrue(TEXT("Next dodge starts"), f.Actions->ApplyActionDecision(f.MakeStart()));
	f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker);
	f.Defense->EndPerfectDodgeExecution(perfectGeneration);
	TestTrue(TEXT("Stale success cleanup preserves successor"), f.Defense->IsPerfectDodgeExecutionActive());
	f.References.ReactionComponent->CancelActiveReactionForSystem();
	TestFalse(TEXT("Interrupt clears immunity"), f.Defense->IsPerfectDodgeExecutionActive());
	data.Montage = NewObject<UAnimMontage>();
	Field<TMap<FReactionDataKey, FReactionData>>(f.References.ReactionComponent, TEXT("ReactionDataMap")).Add(data.ReactionDataKey, data);
	TestTrue(TEXT("Dodge before failed success start"), f.Actions->ApplyActionDecision(f.MakeStart()));
	TestEqual(TEXT("Failed reaction never retroactively applies damage"), f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker), 0.f);
	TestFalse(TEXT("Failed reaction leaves no immunity"), f.Defense->IsPerfectDodgeExecutionActive());
	TestFalse(TEXT("Failed reaction leaves no pending authorization"), f.Defense->CanStartRequestedPerfectDodge(f.LastPacket.ResultSerial));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponGlowOwnershipTest, "Portfolio.Combat.Presentation.WeaponGlowOwnership",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FWeaponGlowOwnershipTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	FFixture f;
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
	auto* feedback = f.References.ReactionFeedbackComponent;
	feedback->InitializeReferences(f.References);
	feedback->CounterWeaponMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/07_FX/Stellar/Glow/MI_PerfectDodge_Weapon"));
	feedback->bOverrideCounterRushGlow = true;
	feedback->CounterRushGlowColor = FLinearColor::Green;
	feedback->CounterRushGlowIntensity = 7.f;
	UClass* weaponClass = CombatTestMeshes::WeaponClass(f.PlayerDefaults);
	if (!TestNotNull(TEXT("Weapon class"), weaponClass) || !TestNotNull(TEXT("Material"), feedback->CounterWeaponMaterial)) return false;
	Field<ACWeaponActor*>(f.References.WeaponComponent, TEXT("WeaponActor")) = f.World->SpawnActor<ACWeaponActor>(weaponClass);
	FReactionData data;
	data.ReactionDataKey.MatchMode = EReactionDataMatchMode::Global;
	data.ReactionDataKey.ReactionType = EReactionType::PerfectDodge;
	data.ReactionExecutorKey = UCReaction_PerfectDodge::StaticClass();
	data.Montage = DuplicateObject<UAnimMontage>(f.Montage, GetTransientPackage());
	Field<TMap<FReactionDataKey, FReactionData>>(f.References.ReactionComponent, TEXT("ReactionDataMap")).Add(data.ReactionDataKey, data);
	Field<FDefenseDodgeTuning>(f.Defense, TEXT("DodgeTuning")).PerfectEnd = .18f;
	TestTrue(TEXT("Dodge starts"), f.Actions->ApplyActionDecision(f.MakeStart()));
	f.Target->RequestCombatDamageTarget(10.f, f.Damage(), f.Controller, f.Attacker);
	const uint64 reactionGeneration = f.References.ReactionComponent->GetActiveReactionGeneration();
	feedback->StartWeaponGlow(false, reactionGeneration, .7f, .08f, .18f, 8.f);
	TestTrue(TEXT("Glow started"), feedback->WeaponEnvelopeState.bRunning);
	if (!TestFalse(TEXT("Weapon has a glow lease"), feedback->WeaponOverlay.Leases.IsEmpty())) return false;
	UMaterialInstanceDynamic* instance = feedback->WeaponOverlay.Leases[0]->Instance;
	if (!TestNotNull(TEXT("Dodge MID"), instance)) return false;
	feedback->WeaponOverlay.SetWeight(.37f);
	const float alpha = instance->K2_GetScalarParameterValue(TEXT("Alpha"));
	TestFalse(TEXT("Dodge does not use rush color"), instance->K2_GetVectorParameterValue(TEXT("Color")).Equals(FLinearColor::Green));
	const double deadline = feedback->WeaponSafetyDeadline;
	feedback->StartWeaponGlow(false, reactionGeneration, .7f, .08f, .18f, 100.f);
	TestEqual(TEXT("Repeated Start cannot extend deadline"), feedback->WeaponSafetyDeadline, deadline);
	f.Player->GetMesh()->GetAnimInstance()->Montage_SetPosition(data.Montage, .9f);
	const uint64 serial = f.Defense->GetCounterRushSerial();
	feedback->BeginWeaponGlowTransfer(serial, 17);
	f.References.ReactionComponent->GetActiveReactionExecutor()->Complete();
	TestFalse(TEXT("Pending handoff survives old reaction cleanup"), feedback->WeaponEnvelopeState.bReleased);
	auto* rush = NewObject<UCAction_CounterRush>(f.Actions);
	rush->InitializeReferences(f.References);
	FActionExecutionResult result = f.MakeStart();
	result.ResolvedContext.ActionDataKey.ActionType = EActionType::CounterRush;
	result.ResolvedContext.ActionRequestSerial = 17;
	result.ResolvedContext.ActionExecutor = rush;
	result.ResolvedContext.ActionData.ActionDataKey = result.ResolvedContext.ActionDataKey;
	result.ResolvedContext.ActionData.ActionExecutorKey = rush->GetClass();
	TestTrue(TEXT("Committed rush transfers glow"), f.Actions->ApplyActionDecision(result));
	TestTrue(TEXT("Action owns transferred glow"), feedback->bWeaponTransferredToAttack);
	TestFalse(TEXT("Handoff did not release"), feedback->WeaponEnvelopeState.bReleased);
	TestEqual(TEXT("Handoff preserves safety deadline"), feedback->WeaponSafetyDeadline, deadline);
	TestTrue(TEXT("Same MID after transfer"), !feedback->WeaponOverlay.Leases.IsEmpty()
		&& feedback->WeaponOverlay.Leases[0]->Instance == instance);
	TestEqual(TEXT("Handoff preserves alpha"), instance->K2_GetScalarParameterValue(TEXT("Alpha")), alpha);
	TestTrue(TEXT("Rush owns color"), instance->K2_GetVectorParameterValue(TEXT("Color")).Equals(FLinearColor::Green));
	TestEqual(TEXT("Rush owns intensity"), instance->K2_GetScalarParameterValue(TEXT("GlowIntensity")), 7.f);
	feedback->EndWeaponGlow(false, reactionGeneration, 0.f);
	TestFalse(TEXT("Late reaction End ignored"), feedback->WeaponEnvelopeState.bReleased);
	f.Actions->CancelActiveActionForSystem();
	TestTrue(TEXT("Rush cancellation releases"), feedback->WeaponEnvelopeState.bReleased);
	TestEqual(TEXT("Cancellation clears safety deadline"), feedback->WeaponSafetyDeadline, 0.);
	// Exercise timeout deterministically without sleeping or depending on game time dilation.
	TestTrue(TEXT("Next dodge"), f.Actions->ApplyActionDecision(f.MakeStart()));
	f.Target->RequestCombatDamageTarget(10.f, f.Damage(), f.Controller, f.Attacker);
	const uint64 next = f.References.ReactionComponent->GetActiveReactionGeneration();
	feedback->StartWeaponGlow(false, next, 1.f, 0.f, 0.f, 8.f);
	if (!TestFalse(TEXT("Next dodge has a fresh lease"), feedback->WeaponOverlay.Leases.IsEmpty())) return false;
	auto* fresh = feedback->WeaponOverlay.Leases[0]->Instance.Get();
	TestTrue(TEXT("New dodge did not retain rush override"), fresh && fresh != instance
		&& !fresh->K2_GetVectorParameterValue(TEXT("Color")).Equals(FLinearColor::Green)
		&& fresh->K2_GetScalarParameterValue(TEXT("GlowIntensity")) == 1.f);
	feedback->WeaponSafetyDeadline = FPlatformTime::Seconds() - 1.;
	feedback->TickComponent(0.f, LEVELTICK_All, nullptr);
	TestFalse(TEXT("Missing End times out and restores"), feedback->WeaponEnvelopeState.bRunning);
	feedback->StartWeaponGlow(false, next, 1.f, 0.f, .18f, 8.f);
	feedback->BeginWeaponGlowTransfer(feedback->WeaponOpportunitySerial, 18);
	feedback->EndWeaponGlowOwner(false, next);
	feedback->FinishWeaponGlowTransfer(18);
	TestTrue(TEXT("Failed handoff releases ended owner"), feedback->WeaponEnvelopeState.bReleased);
	feedback->RestoreCounterWeapon();
	feedback->StartWeaponGlow(false, next, 1.f, 0.f, .18f, 8.f);
	feedback->EndWeaponGlow(false, next, .25f);
	TestEqual(TEXT("Explicit End clears watchdog"), feedback->WeaponSafetyDeadline, 0.);
	TestEqual(TEXT("End chooses fade duration"), feedback->WeaponEnvelopeState.Profile.FadeOut, .25f);
	Field<ACWeaponActor*>(f.References.WeaponComponent, TEXT("WeaponActor")) = nullptr;
	feedback->TickComponent(0.f, LEVELTICK_All, nullptr);
	TestFalse(TEXT("Unequip restores immediately"), feedback->WeaponEnvelopeState.bRunning);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStellarGlowRestoreTest, "Portfolio.Combat.Presentation.StellarGlowRestore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FStellarGlowRestoreTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	FFixture fixture;
	if (!TestNotNull(TEXT("Fixture montage"), fixture.Montage)) return false;
	auto* feedback = fixture.References.ReactionFeedbackComponent;
	feedback->InitializeReferences(fixture.References);
	auto* mesh = fixture.Player->GetMesh();
	auto* original = mesh->GetOverlayMaterial();
	auto* overdrive = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/07_FX/Stellar/Glow/MI_Overdrive_Weapon"));
	auto* beta = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/07_FX/Stellar/Glow/MI_Shockwave_Weapon"));
	if (!TestNotNull(TEXT("Overdrive"), overdrive) || !TestNotNull(TEXT("Shockwave"), beta)) return false;

	for (bool bExpireFirst : { false, true })
	{
		FCombatOverlayPlayback top;
		if (!feedback->OverdriveWeaponOverlay.Start(feedback, { mesh }, overdrive, TEXT("Alpha"))) return false;
		auto* lower = mesh->GetOverlayMaterial();
		if (!top.Start(feedback, { mesh }, beta, TEXT("Alpha"))) return false;
		auto* upper = mesh->GetOverlayMaterial();
		if (bExpireFirst)
		{
			feedback->InitializeReferences(fixture.References);
			TestTrue(TEXT("Reinjection leaves covering beta intact"), mesh->GetOverlayMaterial() == upper);
		}
		top.Restore();
		TestTrue(TEXT("Only live overlays return"), mesh->GetOverlayMaterial() == (bExpireFirst ? original : lower));
		feedback->InitializeReferences(fixture.References);
		TestTrue(TEXT("Reinjection restores original"), mesh->GetOverlayMaterial() == original);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPerfectDodgeCleanupTest, "Portfolio.Combat.Dodge.OpportunityCleanup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPerfectDodgeCleanupTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	FFixture f;
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
	Field<FDefenseDodgeTuning>(f.Defense, TEXT("DodgeTuning")).PerfectEnd = .18f;
	FReactionData data;
	data.ReactionDataKey.MatchMode = EReactionDataMatchMode::Global;
	data.ReactionDataKey.ReactionType = EReactionType::PerfectDodge;
	data.ReactionExecutorKey = UCReaction_PerfectDodge::StaticClass();
	data.Montage = DuplicateObject<UAnimMontage>(f.Montage, GetTransientPackage());
	Field<TMap<FReactionDataKey, FReactionData>>(f.References.ReactionComponent, TEXT("ReactionDataMap")).Add(data.ReactionDataKey, data);
	auto startPerfect = [&]()
	{
		f.Actions->ApplyActionDecision(f.MakeStart());
		f.Target->RequestCombatDamageTarget(10.f, f.Damage(), f.Controller, f.Attacker);
		f.Player->GetMesh()->GetAnimInstance()->Montage_SetPosition(data.Montage, .9f);
	};
	UCHealthComponent* targetHealth = f.Attacker->FindComponentByClass<UCHealthComponent>();
	// Earlier listener revives synchronously; the death event must still invalidate the opportunity.
	targetHealth->OnDeadStateChanged.AddLambda([&](EDeadState, EDeadState Current)
	{
		if (Current == EDeadState::Dead) targetHealth->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::FillToMax);
	});
	startPerfect();
	TestNotNull(TEXT("Opportunity before target death"), f.Defense->GetCounterRushTarget());
	targetHealth->TryKill();
	TestTrue(TEXT("Target synchronously revived"), targetHealth->IsAlive());
	TestNull(TEXT("Death permanently invalidates old opportunity"), f.Defense->GetCounterRushTarget());
	TestTrue(TEXT("Target death does not cancel perfect immunity"), f.Defense->IsPerfectDodgeExecutionActive());
	f.References.ReactionComponent->CancelActiveReactionForSystem();
	Field<FDefenseDodgeTuning>(f.Defense, TEXT("DodgeTuning")).CounterGraceSeconds = 0.f;
	startPerfect();
	f.References.ReactionComponent->GetActiveReactionExecutor()->Complete();
	TestNull(TEXT("Zero grace expires at completion"), f.Defense->GetCounterRushTarget());
	startPerfect();
	f.Defense->InitializeReferences(f.References);
	TestFalse(TEXT("Reference reset clears immunity"), f.Defense->IsPerfectDodgeExecutionActive());
	TestNull(TEXT("Reference reset clears opportunity"), f.Defense->GetCounterRushTarget());
	f.References.ReactionComponent->CancelActiveReactionForSystem();
	startPerfect();
	f.References.HealthComponent->TryKill();
	f.References.HealthComponent->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::FillToMax);
	TestFalse(TEXT("Owner death then revive cannot restore immunity"), f.Defense->IsPerfectDodgeExecutionActive());
	TestNull(TEXT("Owner death then revive cannot restore opportunity"), f.Defense->GetCounterRushTarget());
	targetHealth->OnDeadStateChanged.Clear();
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDodgeAuthoredPlaybackTest, "Portfolio.Combat.Dodge.AuthoredPlayback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FDodgeAuthoredPlaybackTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;

	// Finish synchronous loads before the real-time counter window starts.
	ACPlayer* playerDefaults = CombatTestMeshes::StellarDefaults();
	UCActionComponent* authoredActions = playerDefaults ? playerDefaults->GetActionComp() : nullptr;
	if (!TestNotNull(TEXT("Authored action configuration"), authoredActions)) return false;
	TStrongObjectPtr<UAnimMontage> rushMontage;
	for (const FActionData& entry : Field<TArray<FActionData>>(authoredActions, TEXT("ActionDatas")))
	{
		if (entry.ActionDataKey.ActionType == EActionType::CounterRush
			&& entry.ActionExecutorKey && entry.ActionExecutorKey->IsChildOf(UCAction_CounterRush::StaticClass()))
		{
			rushMontage.Reset(entry.Montage);
			break;
		}
	}
	if (!TestNotNull(TEXT("Authored rush montage"), rushMontage.Get())) return false;

	auto playDodge = [this](FFixture& InFixture, ACPlayer* InDefaults)
	{
		auto* mesh = InFixture.Player->GetMesh()->GetSkeletalMeshAsset();
		auto* reactions = InDefaults ? InDefaults->GetReactionComp() : nullptr;
		if (!TestNotNull(TEXT("Player leader mesh"), mesh) || !TestNotNull(TEXT("Authored reactions"), reactions)
			|| !TestNotNull(TEXT("Authored normal dodge"), InFixture.AuthoredDodge)
			|| !TestTrue(TEXT("Probe uses player BP leader"), mesh == CombatTestMeshes::Leader(InDefaults))) return false;
		const auto* perfect = Field<TArray<FReactionData>>(reactions, TEXT("ReactionDatas"))
			.FindByPredicate([](const FReactionData& InData)
			{
				return InData.ReactionDataKey.ReactionType == EReactionType::PerfectDodge
					&& InData.ReactionDataKey.MatchMode == EReactionDataMatchMode::Global;
			});
		if (!TestNotNull(TEXT("Global perfect dodge"), perfect)
			|| !TestNotNull(TEXT("Authored perfect montage"), perfect->Montage)
			|| !TestTrue(TEXT("Compatible perfect dodge skeleton"), perfect->Montage->GetSkeleton() == mesh->GetSkeleton())) return false;
		AddInfo(FString::Printf(TEXT("Dodge player=%s leader=%s normal=%s perfect=%s"),
			*GetNameSafe(InDefaults), *GetNameSafe(mesh), *GetNameSafe(InFixture.AuthoredDodge), *GetNameSafe(perfect->Montage)));

		InFixture.References.ReactionFeedbackComponent->InitializeReferences(InFixture.References);
		InFixture.Montage = InFixture.AuthoredDodge;
		TestTrue(TEXT("Original dodge starts"), InFixture.Actions->ApplyActionDecision(InFixture.MakeStart()));
		auto* anim = Cast<UCMontageProbeAnimInstance>(InFixture.Player->GetMesh()->GetAnimInstance());
		if (!TestNotNull(TEXT("Dodge animation probe"), anim)) return false;
		for (int32 tick = 0; tick < 60; ++tick) anim->AdvanceWeightedProbe(1.f / 30.f);
		TestFalse(TEXT("Original completion notify exits dodge"), InFixture.Actions->IsActive());
		TestFalse(TEXT("Original completion clears immunity"), InFixture.Defense->IsDodgeInvulnerabilityActive());
		Field<FDefenseDodgeTuning>(InFixture.Defense, TEXT("DodgeTuning")).PerfectEnd = .18f;
		Field<TMap<FReactionDataKey, FReactionData>>(InFixture.References.ReactionComponent, TEXT("ReactionDataMap"))
			.Add(perfect->ReactionDataKey, *perfect);
		TestTrue(TEXT("Dodge before authored perfect"), InFixture.Actions->ApplyActionDecision(InFixture.MakeStart()));
		InFixture.Target->RequestCombatDamageTarget(10.f, InFixture.Damage(), InFixture.Controller, InFixture.Attacker);
		TestTrue(TEXT("Authored perfect owns immunity"), InFixture.Defense->IsPerfectDodgeExecutionActive());
		TestFalse(TEXT("Success itself does not start vignette before Notify"),
			Field<FCombatPresentationEnvelopeState>(InFixture.References.ReactionFeedbackComponent, TEXT("ScreenEnvelopeState")).bRunning);
		TestEqual(TEXT("Success itself does not start slow before Notify"), InFixture.Player->CustomTimeDilation, 1.f);
		InFixture.Controller->Possess(InFixture.Player);
		float presentationTime = 0.f;
		int32 presentationCount = 0;
		for (const auto& event : perfect->Montage->Notifies)
			if (Cast<UCAnimNotify_PerfectDodgePresentation>(event.Notify))
			{
				presentationTime = FMath::Max(presentationTime, event.GetTime());
				++presentationCount;
			}
		TestEqual(TEXT("Authored slow and vignette markers exist"), presentationCount, 2);
		anim->AdvanceWeightedProbe(presentationTime + .02f);
		TestTrue(TEXT("Authored point Notify starts vignette"),
			Field<FCombatPresentationEnvelopeState>(InFixture.References.ReactionFeedbackComponent, TEXT("ScreenEnvelopeState")).bRunning);
		FPlatformProcess::Sleep(.04f);
		InFixture.World->GetSubsystem<UCWorldSubsystem_CombatFeedback>()->Tick(0.f);
		TestTrue(TEXT("Authored point Notify slows player"), InFixture.Player->CustomTimeDilation < 1.f);
		TestTrue(TEXT("Authored point Notify slows remembered attacker"), InFixture.Attacker->CustomTimeDilation < 1.f);
		for (int32 tick = 0; tick < 60; ++tick) anim->AdvanceWeightedProbe(1.f / 30.f);
		TestFalse(TEXT("Authored complete reaction notify exits success"), InFixture.References.ReactionComponent->IsActive());
		TestFalse(TEXT("Authored completion clears perfect immunity"), InFixture.Defense->IsPerfectDodgeExecutionActive());
		return true;
	};

	// Retain Quinn's notify coverage, then run the entire counter sequence on Stellar.
	{
		ACPlayer* quinn = CombatTestMeshes::QuinnDefaults();
		FFixture control(quinn);
		if (!playDodge(control, quinn)) return false;
		TestTrue(TEXT("Quinn retains the attacker"), control.Defense->GetCounterRushTarget() == control.Attacker);
		TestTrue(TEXT("Quinn grants a numbered opportunity"), control.Defense->GetCounterRushSerial() != 0);
	}

	FFixture f(playerDefaults);
	if (!TestNotNull(TEXT("Stellar leader"), CombatTestMeshes::Leader(playerDefaults))
		|| !TestTrue(TEXT("Compatible rush skeleton"), rushMontage->GetSkeleton() == CombatTestMeshes::Leader(playerDefaults)->GetSkeleton())) return false;
	if (!playDodge(f, playerDefaults)) return false;
	const double checkStart = FPlatformTime::Seconds();
	TestTrue(TEXT("Authored completion grants an opportunity against the attacker"), f.Defense->GetCounterRushTarget() == f.Attacker);
	const uint64 opportunity = f.Defense->GetCounterRushSerial();
	if (!TestTrue(TEXT("Completion grants a numbered opportunity"), opportunity != 0)) return false;

	auto* orchestrator = f.References.ActionOrchestratorComponent;
	orchestrator->InitializeReferences(f.References);
	Field<EWeaponType>(f.References.WeaponComponent, TEXT("CurrentWeaponType")) = EWeaponType::Sword;
	UCAction_CounterRush* rush = NewObject<UCAction_CounterRush>(f.Actions);
	rush->InitializeReferences(f.References);
	FActionData rushData;
	rushData.ActionDataKey.ActionType = EActionType::CounterRush;
	rushData.ActionDataKey.ActionIndex = 0;
	rushData.ActionExecutorKey = rush->GetClass();
	rushData.Montage = rushMontage.Get();
	Field<TMap<FActionDataKey, FActionData>>(f.Actions, TEXT("ActionDataMap")).Add(rushData.ActionDataKey, rushData);
	Field<TMap<UClass*, UCAction*>>(f.Actions, TEXT("ActionExecutorMap")).Add(rush->GetClass(), rush);

	// Sample the presenter without ticking the world or retaining subscriptions on early failure.
	auto* presenter = NewObject<UCCombatHUDPresenterComponent>(f.Controller);
	const auto readHUD = [&f, presenter]()
	{
		presenter->SetControlledPlayer(f.Player);
		const FHUDActionViewData actions = presenter->GetViewData().Actions;
		presenter->SetControlledPlayer(nullptr);
		return actions;
	};

	EActionRequestRejectReason reason;
	const FVector originalAttackerLocation = f.Attacker->GetActorLocation();
	f.Attacker->SetActorLocation(f.Player->GetActorLocation() + FVector(10000.f, 0.f, 0.f));
	const FHUDActionViewData outsideHUD = readHUD();
	const FCounterInputChoice outside = f.Player->QueryCounterInput();
	TestTrue(TEXT("Distance keeps the original attacker"), f.Defense->GetOpenCounterOpportunityTarget() == f.Attacker);
	TestTrue(TEXT("HUD keeps the opportunity open outside range"), outsideHUD.bCounterOpportunityOpen);
	TestTrue(TEXT("HUD disables the out-of-range rush"), outsideHUD.CounterRush == EHUDActionState::Unavailable);
	TestTrue(TEXT("R selects no action outside range"), !outside.bCanExecute && outside.Intent == ECombatActionIntent::None);
	TestFalse(TEXT("Executor rejects an out-of-range rush"), orchestrator->QueryCombatActionAvailability(ECombatActionIntent::CounterRush, reason));
	TestFalse(TEXT("Direct out-of-range request is rejected"), f.Player->HandleCombatAction(ECombatActionIntent::CounterRush).IsAccepted());
	TestTrue(TEXT("Rejected request keeps the open target"), f.Defense->GetOpenCounterOpportunityTarget() == f.Attacker);
	TestTrue(TEXT("Original opportunity is still pending"), f.Defense->IsCounterRushPresentationPending(opportunity));

	f.Attacker->SetActorLocation(originalAttackerLocation);
	const FHUDActionViewData restoredHUD = readHUD();
	const FCounterInputChoice restored = f.Player->QueryCounterInput();
	const uint64 restoredOpportunity = f.Defense->GetCounterRushSerial();
	TestEqual(TEXT("Returning to range restores the same opportunity"), restoredOpportunity, opportunity);
	TestTrue(TEXT("HUD shows the available rush"), restoredHUD.bCounterOpportunityOpen && restoredHUD.CounterRush == EHUDActionState::Ready);
	TestFalse(TEXT("Attack input does not select the reserved rush"), orchestrator->QueryCombatActionAvailability(ECombatActionIntent::ComboAttack, reason));
	TestTrue(TEXT("Executor accepts the dedicated rush"), orchestrator->QueryCombatActionAvailability(ECombatActionIntent::CounterRush, reason));
	if (!TestTrue(TEXT("R selects the available rush"), restored.bCanExecute && restored.Intent == ECombatActionIntent::CounterRush)) return false;

	const double checkMs = (FPlatformTime::Seconds() - checkStart) * 1000.;
	const FActionRequestResult rushResult = f.Player->HandleCombatAction(restored.Intent);
	const FString startCheck = FString::Printf(TEXT("Dedicated input starts authored Stellar rush (rejection: %s)"),
		*UEnum::GetValueAsString(rushResult.RejectReason));
	if (!TestTrue(startCheck, rushResult.IsAccepted())) return false;
	TestTrue(TEXT("Input owns a numbered request"), rushResult.ActionRequestSerial != 0);
	TestTrue(TEXT("The rush is running"), f.Actions->IsActiveActionType(EActionType::CounterRush));
	TestEqual(TEXT("The active request belongs to this input"), f.Actions->GetActiveActionRequestSerial(), rushResult.ActionRequestSerial);
	const uint64 receivedOpportunity = rush->GetRushOpportunitySerial();
	TestEqual(TEXT("Rush received the original opportunity"), receivedOpportunity, opportunity);
	TestTrue(TEXT("Rush received the original attacker"), rush->GetRushTarget() == f.Attacker);
	const FHUDActionViewData activeHUD = readHUD();
	TestTrue(TEXT("HUD shows an active rush with no unspent opportunity"), activeHUD.CounterRush == EHUDActionState::Active && !activeHUD.bCounterOpportunityOpen);
	TestFalse(TEXT("The spent opportunity is unavailable"), orchestrator->QueryCombatActionAvailability(ECombatActionIntent::CounterRush, reason));

	if (!TestTrue(TEXT("Counter rush retains Stellar leader"),
		f.Player->GetMesh()->GetSkeletalMeshAsset() == CombatTestMeshes::Leader(playerDefaults))) return false;
	auto* anim = Cast<UCMontageProbeAnimInstance>(f.Player->GetMesh()->GetAnimInstance());
	if (!TestNotNull(TEXT("Counter rush animation probe"), anim)) return false;
	for (int32 tick = 0; tick < 60; ++tick) anim->AdvanceWeightedProbe(1.f / 30.f);
	TestFalse(TEXT("Authored rush complete notify exits action"), f.Actions->IsActive());
	TestEqual(TEXT("Authored rush consumes opportunity"), f.Defense->GetCounterRushSerial(), uint64(0));
	const FHUDActionViewData finishedHUD = readHUD();
	TestTrue(TEXT("HUD clears the finished rush"), finishedHUD.CounterRush == EHUDActionState::Unavailable && !finishedHUD.bCounterOpportunityOpen);
	TestFalse(TEXT("R cannot reuse the opportunity"), f.Player->QueryCounterInput().bCanExecute);
	AddInfo(FString::Printf(TEXT("CounterRush opportunity=%llu restored=%llu received=%llu request=%u checkToInputMs=%.3f"),
		opportunity, restoredOpportunity, receivedOpportunity, rushResult.ActionRequestSerial, checkMs));
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPerfectVignetteEnvelopeTest, "Portfolio.Combat.Presentation.VignetteLifetime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPerfectVignetteEnvelopeTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	FFixture f;
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
	f.Controller->Possess(f.Player);
	auto* feedback = f.References.ReactionFeedbackComponent;
	feedback->InitializeReferences(f.References);
	auto* camera = f.Player->FindComponentByClass<UCameraComponent>();
	if (!TestNotNull(TEXT("Player camera"), camera)) return false;
	camera->PostProcessSettings.VignetteIntensity = .2f;
	camera->PostProcessSettings.bOverride_VignetteIntensity = false;
	FCombatPresentationEnvelope profile;
	profile.FadeIn = profile.FadeOut = 2.f;
	profile.Hold = 1.f;
	feedback->StartPerfectDodgeVignette(profile, .8f);
	TestEqual(TEXT("Start does not jump to peak"), camera->PostProcessSettings.VignetteIntensity, .2f);
	auto& state = Field<FCombatPresentationEnvelopeState>(feedback, TEXT("ScreenEnvelopeState"));
	state.StartedAt = FPlatformTime::Seconds() - 1.;
	static_cast<UActorComponent*>(feedback)->TickComponent(0.f, LEVELTICK_All, nullptr);
	TestTrue(TEXT("Fade in reaches midpoint"), FMath::IsNearlyEqual(camera->PostProcessSettings.VignetteIntensity, .5f, .01f));
	state.StartedAt = FPlatformTime::Seconds() - 4.;
	static_cast<UActorComponent*>(feedback)->TickComponent(0.f, LEVELTICK_All, nullptr);
	TestTrue(TEXT("Fade out reaches midpoint"), FMath::IsNearlyEqual(camera->PostProcessSettings.VignetteIntensity, .5f, .01f));
	state.StartedAt = FPlatformTime::Seconds() - 6.;
	static_cast<UActorComponent*>(feedback)->TickComponent(0.f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Original intensity restored"), camera->PostProcessSettings.VignetteIntensity, .2f);
	TestFalse(TEXT("Original override restored"), camera->PostProcessSettings.bOverride_VignetteIntensity);
	feedback->StartPerfectDodgeVignette(profile, .8f);
	camera->PostProcessSettings.VignetteIntensity = .93f;
	static_cast<UActorComponent*>(feedback)->TickComponent(0.f, LEVELTICK_All, nullptr);
	feedback->InitializeReferences(f.References);
	TestEqual(TEXT("External vignette owner survives cleanup"), camera->PostProcessSettings.VignetteIntensity, .93f);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCounterRushFOVTest, "Portfolio.Combat.Presentation.RushFOV",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCounterRushFOVTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	FFixture f;
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
	f.Controller->Possess(f.Player);
	auto* feedback = f.References.ReactionFeedbackComponent;
	feedback->InitializeReferences(f.References);
	auto* camera = f.Player->FindComponentByClass<UCameraComponent>();
	if (!TestNotNull(TEXT("Player camera"), camera)) return false;
	camera->SetFieldOfView(90.f);
	feedback->BeginRushPresentation(41);
	const double start = feedback->RushLastRealTime;
	feedback->TickRushPresentation(start + 1.);
	TestEqual(TEXT("No actual movement means no FOV expansion"), camera->FieldOfView, 90.f);
	feedback->UpdateRushPresentation(41, 1.f);
	feedback->TickRushPresentation(start + 1.02);
	TestTrue(TEXT("FOV blends through midpoint"), FMath::IsNearlyEqual(camera->FieldOfView, 92.5f, .01f));
	feedback->TickRushPresentation(start + 1.04);
	TestEqual(TEXT("Full movement reaches configured offset"), camera->FieldOfView, 95.f);
	feedback->EndRushPresentation(40);
	TestFalse(TEXT("Stale execution cannot end current cue"), feedback->bRushPresentationReleased);
	feedback->UpdateRushPresentation(41, 0.f);
	feedback->TickRushPresentation(start + 1.16);
	TestTrue(TEXT("Blocked movement fades back"), FMath::IsNearlyEqual(camera->FieldOfView, 90.f));
	feedback->EndRushPresentation(41);
	feedback->TickRushPresentation(start + 1.3);
	TestEqual(TEXT("Finished cue releases serial"), feedback->RushPresentationSerial, uint64(0));
	feedback->BeginRushPresentation(42);
	feedback->UpdateRushPresentation(42, 1.f);
	feedback->TickRushPresentation(feedback->RushLastRealTime + 1.);
	camera->SetFieldOfView(77.f);
	feedback->TickRushPresentation(feedback->RushLastRealTime + 1.);
	feedback->InitializeReferences(f.References);
	TestEqual(TEXT("External FOV survives cleanup"), camera->FieldOfView, 77.f);
	feedback->BeginRushPresentation(43);
	feedback->UpdateRushPresentation(43, 1.f);
	feedback->TickRushPresentation(feedback->RushLastRealTime + 1.);
	feedback->InitializeReferences(f.References);
	TestEqual(TEXT("Owned FOV restored on reinitialization"), camera->FieldOfView, 77.f);
	feedback->RushFOVOffset = 0.f;
	feedback->BeginRushPresentation(44);
	TestEqual(TEXT("VFX lifetime does not require FOV"), feedback->RushPresentationSerial, uint64(44));
	TestFalse(TEXT("FOV disabled independently"), feedback->RushCamera.IsValid());
	auto* ownedVFX = NewObject<UNiagaraComponent>(f.Player);
	ownedVFX->SetupAttachment(f.Player->GetRootComponent());
	feedback->RushVFXComponent = ownedVFX;
	feedback->EndRushPresentation(44);
	TestNull(TEXT("VFX tail detaches from follow-up attack movement"), ownedVFX->GetAttachParent());
	const double released = feedback->RushReleasedAt;
	feedback->EndRushPresentation(44);
	TestEqual(TEXT("Repeated end does not extend tail"), feedback->RushReleasedAt, released);
	feedback->TickRushPresentation(released + .1);
	TestNotNull(TEXT("Owned VFX retained within tail budget"), feedback->RushVFXComponent);
	feedback->TickRushPresentation(released + .3);
	TestNull(TEXT("Owned VFX removed after tail budget"), feedback->RushVFXComponent);
	feedback->BeginRushPresentation(45);
	feedback->RushVFXComponent = NewObject<UNiagaraComponent>(f.Player);
	feedback->InitializeReferences(f.References);
	TestNull(TEXT("Reinitialization clears VFX immediately"), feedback->RushVFXComponent);

	feedback->RushFOVOffset = 5.f;
	auto* defaults = f.PlayerDefaults->FindComponentByClass<UCReactionFeedbackComponent>();
	if (!TestNotNull(TEXT("Stellar reaction settings"), defaults)) return false;
	feedback->RushFocusMaterial = defaults->RushFocusMaterial;
	if (!TestNotNull(TEXT("Rush focus material"), feedback->RushFocusMaterial.Get())) return false;
	feedback->InitializeReferences(f.References);
	feedback->BeginRushPresentation(46);
	feedback->UpdateRushPresentation(46, 1.f);
	feedback->TickRushPresentation(feedback->RushLastRealTime + 1.);
	TestEqual(TEXT("Fallback owns FOV before transfer"), camera->FieldOfView, 82.f);
	TestNotNull(TEXT("Fallback owns focus before transfer"), feedback->RushFocusInstance.Get());
	f.Controller->Possess(f.Attacker);
	feedback->TickRushPresentation(feedback->RushLastRealTime + .1);
	TestEqual(TEXT("Possession change restores owned FOV"), camera->FieldOfView, 77.f);
	TestNull(TEXT("Possession change releases focus"), feedback->RushFocusInstance.Get());
	f.Controller->Possess(f.Player);
	feedback->TickRushPresentation(feedback->RushLastRealTime + .1);
	TestEqual(TEXT("Repossessing does not resume the old camera cue"), camera->FieldOfView, 77.f);
	feedback->EndRushPresentation(46);
	feedback->InitializeReferences(f.References);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRushFocusOwnershipTest, "Portfolio.Combat.Presentation.RushFocusOwnership",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRushFocusOwnershipTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	FFixture f;
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
	auto* rush = f.World->SpawnActor<ACRushPresentation>();
	auto* next = f.World->SpawnActor<ACActionFacingCharacterProbe>();
	if (!TestNotNull(TEXT("Level presentation"), rush) || !TestNotNull(TEXT("Replacement player"), next)) return false;
	next->GetMesh()->SetSkeletalMesh(CombatTestMeshes::Leader(f.PlayerDefaults));
	auto* camera = next->FindComponentByClass<UCameraComponent>();
	if (!TestNotNull(TEXT("Replacement camera"), camera)) return false;

	auto* focus = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/07_FX/Stellar/Rush/GroundDash/Materials/M_Stellar_GroundDash_Focus.M_Stellar_GroundDash_Focus"));
	auto* tail = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/07_FX/Stellar/Rush/GroundDash/Materials/M_Stellar_GroundDash_LimbTail.M_Stellar_GroundDash_LimbTail"));
	auto* impact = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/07_FX/Stellar/Rush/GroundDash/Materials/M_Stellar_GroundDash_ImpactWrap.M_Stellar_GroundDash_ImpactWrap"));
	if (!TestNotNull(TEXT("Focus"), focus) || !TestNotNull(TEXT("Tail"), tail) || !TestNotNull(TEXT("Impact"), impact)) return false;
	focus->EnsureIsComplete();
	Field<TObjectPtr<UMaterialInterface>>(rush, TEXT("FocusMaterial")) = focus;
	Field<TObjectPtr<UMaterialInterface>>(rush, TEXT("TailMaterial")) = tail;
	Field<TObjectPtr<UMaterialInterface>>(rush, TEXT("ImpactMaterial")) = impact;
	Field<bool>(rush, TEXT("bUsePreparedFocusBlendable")) = true;
	auto& instance = Field<TObjectPtr<UMaterialInstanceDynamic>>(rush, TEXT("FocusInstance"));

	f.Controller->Possess(f.Player);
	rush->Start(*f.Player, *f.Attacker, 7, 1, FVector::ForwardVector, 900.f);
	auto* firstCamera = f.Player->FindComponentByClass<UCameraComponent>();
	if (!TestNotNull(TEXT("First camera"), firstCamera)) return false;
	const int32 firstCount = firstCamera->PostProcessSettings.WeightedBlendables.Array.Num();
	FCombatCameraFocus::Update(firstCamera, focus, instance, .38f);
	TestEqual(TEXT("First camera bound"), firstCamera->PostProcessSettings.WeightedBlendables.Array.Num(), firstCount + 1);
	f.Controller->Possess(next);
	rush->Start(*next, *f.Attacker, 7, 2, FVector::ForwardVector, 900.f);
	TestEqual(TEXT("First camera restored on replacement"), firstCamera->PostProcessSettings.WeightedBlendables.Array.Num(), firstCount);

	auto* other = UMaterialInstanceDynamic::Create(focus, camera);
	camera->AddOrUpdateBlendable(other, .5f);
	const auto& blendables = camera->PostProcessSettings.WeightedBlendables.Array;
	const int32 count = blendables.Num();
	FCombatCameraFocus::Update(camera, focus, instance, .19f);
	auto* active = instance.Get();
	if (!TestNotNull(TEXT("Focus created on replacement"), active)) return false;
	FCombatCameraFocus::Update(camera, focus, instance, .38f);
	TestTrue(TEXT("Updates reuse the same MID"), instance == active);
	TestEqual(TEXT("Intensity follows the caller"), active->K2_GetScalarParameterValue(TEXT("Focus")), .38f);
	TestEqual(TEXT("One additional blendable"), blendables.Num(), count + 1);
	rush->Stop(*next, 6);
	TestTrue(TEXT("Old generation ignored"), instance == active);
	rush->Stop(*f.Player, 7);
	TestTrue(TEXT("Previous pawn with the same generation ignored"), instance == active);
	rush->Stop(*next, 7);
	TestNull(TEXT("Current owner releases focus"), instance.Get());
	TestEqual(TEXT("Restores blendable count"), blendables.Num(), count);
	FCombatCameraFocus::Update(camera, focus, instance, .28f);
	FCombatCameraFocus::Update(camera, focus, instance, 0.f);
	TestNull(TEXT("Zero motion removes focus"), instance.Get());
	FCombatCameraFocus::Update(camera, focus, instance, .28f);
	FCombatCameraFocus::Update(camera, nullptr, instance, .28f);
	TestNull(TEXT("Missing material removes focus"), instance.Get());
	TestEqual(TEXT("Invalid update restores blendable count"), blendables.Num(), count);
	FCombatCameraFocus::Update(camera, focus, instance, .28f);
	FCombatCameraFocus::Update(camera, focus, instance, std::numeric_limits<float>::quiet_NaN());
	TestNull(TEXT("Non-finite strength removes focus"), instance.Get());
	FCombatCameraFocus::Release(camera, instance);
	TestTrue(TEXT("Cleanup preserves the independent blendable"), blendables.Num() == count
		&& blendables.ContainsByPredicate([other](const FWeightedBlendable& InEntry) { return InEntry.Object == other && InEntry.Weight == .5f; }));
	camera->RemoveBlendable(other);

	// A controller handoff on the same pawn must not cancel the active world-space cue.
	auto* replacement = f.World->SpawnActor<APlayerController>();
	if (!TestNotNull(TEXT("New controller"), replacement)) return false;
	f.Controller->Possess(f.Player);
	auto* anim = f.Player->GetMesh()->GetAnimInstance();
	auto* actions = f.PlayerDefaults->GetActionComp();
	const auto* entry = Field<TArray<FActionData>>(actions, TEXT("ActionDatas")).FindByPredicate([](const FActionData& InData)
	{
		return InData.ActionDataKey.ActionType == EActionType::CounterRush;
	});
	if (!TestNotNull(TEXT("Authored rush action"), entry) || !TestNotNull(TEXT("Animation instance"), anim)) return false;
	UAnimMontage* montage = entry->Montage;
	if (!TestNotNull(TEXT("Authored rush montage"), montage) || !TestTrue(TEXT("Rush playback"), anim->Montage_Play(montage) > 0.f)) return false;
	const auto* playing = anim->GetActiveInstanceForMontage(montage);
	if (!TestNotNull(TEXT("Rush montage instance"), playing)) return false;
	rush->Start(*f.Player, *f.Attacker, 8, playing->GetInstanceID(), FVector::ForwardVector, 900.f, montage);
	FCombatCameraFocus::Update(firstCamera, focus, instance, .38f);
	if (!replacement->PlayerCameraManager) replacement->SpawnPlayerCameraManager();
	replacement->Possess(f.Player);
	if (!TestNotNull(TEXT("Camera manager"), replacement->PlayerCameraManager.Get())) return false;
	rush->Tick(1.f / 60.f);
	TestFalse(TEXT("New controller does not inherit focus"), Field<TWeakObjectPtr<UCameraComponent>>(rush, TEXT("FocusCamera")).IsValid());
	TestEqual(TEXT("Controller handoff removes the previous MID"), firstCamera->PostProcessSettings.WeightedBlendables.Array.Num(), firstCount);
	TestTrue(TEXT("Handoff preserves the ongoing rush"), Field<TWeakObjectPtr<ACharacter>>(rush, TEXT("Player")).Get() == f.Player);
	replacement->UnPossess();
	rush->Tick(1.f / 60.f);
	TestFalse(TEXT("Without a controller the actor clears"), Field<TWeakObjectPtr<ACharacter>>(rush, TEXT("Player")).IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNormalDodgePlayerDeathTest, "Portfolio.Combat.Dodge.NormalPlayerDeathStopsRootMotion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNormalDodgePlayerDeathTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	for (int32 scenario = 0; scenario < 4; ++scenario)
	{
		FFixture f;
		if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
		f.Player->DispatchBeginPlay();
		Field<TMap<FReactionDataKey, FReactionData>>(f.References.ReactionComponent, TEXT("ReactionDataMap")).Reset();
		if (!TestTrue(TEXT("Normal dodge started"), f.Actions->ApplyActionDecision(f.MakeStart()))) return false;
		const uint64 generation = f.Actions->GetActiveActionGeneration();
		auto* anim = f.Player->GetMesh()->GetAnimInstance();
		auto* instance = anim->GetMontageInstanceForID(f.Dodge->GetActiveMontageInstanceId());
		if (!TestNotNull(TEXT("Owned normal dodge instance"), instance)) return false;
		f.Player->GetHealthComp()->TakeDamage(1.f);
		TestTrue(TEXT("Nonlethal health change preserves dodge"), f.Dodge->IsActive());
		TestEqual(TEXT("Nonlethal health change preserves generation"), f.Actions->GetActiveActionGeneration(), generation);
		if (scenario == 0)
		{
			f.Actions->CancelActiveActionForSystem();
			TestTrue(TEXT("Living cancellation retains normal montage blend-out"), instance->IsPlaying() && instance->IsStopped());
			continue;
		}
		if (scenario == 3) instance->Stop(FAlphaBlend(.4f), false);
		auto* movement = f.Player->GetCharacterMovement();
		const auto mode = movement->MovementMode;
		movement->Velocity = FVector(500.f, 120.f, -90.f);
		movement->RootMotionParams.Set(FTransform(FVector(10.f, 2.f, 0.f)));
		if (scenario == 2) f.Player->GetHealthComp()->TryKill();
		else
		{
			auto lethal = f.Damage();
			lethal.DamageSpec.BaseDamage = 1000.f;
			lethal.DamageRequestAmount.RequestDamage = 1000.f;
			lethal.DamageSpec.bCanDodge = false;
			f.Player->TakeDamage(1000.f, lethal, f.Controller, f.Attacker);
		}
		TestTrue(TEXT("Player died without a Dead reaction"), f.Player->GetHealthComp()->IsDead());
		TestFalse(TEXT("Dodge executor ends synchronously"), f.Dodge->IsActive());
		TestFalse(TEXT("Action is no longer active"), f.Actions->IsActive());
		TestEqual(TEXT("Action generation cleared"), f.Actions->GetActiveActionGeneration(), uint64(0));
		TestFalse(TEXT("Owned normal montage cannot advance, including blend-out"), instance->IsPlaying());
		TestFalse(TEXT("Pending root motion cleared"), movement->RootMotionParams.bHasRootMotion);
		TestTrue(TEXT("Horizontal momentum cleared"), FVector2D(movement->Velocity).IsNearlyZero());
		TestEqual(TEXT("Vertical fall velocity preserved"), movement->Velocity.Z, -90.0);
		TestEqual(TEXT("Movement mode preserved"), movement->MovementMode, mode);
		TestFalse(TEXT("Dodge immunity ended"), f.Defense->IsDodgeInvulnerabilityActive());
		TestNull(TEXT("No counter opportunity created"), f.Defense->GetCounterRushTarget());
		TestFalse(TEXT("Repeated kill is harmless"), f.Player->GetHealthComp()->TryKill());
	}
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPerfectDodgePlayerDeathTest, "Portfolio.Combat.Dodge.PlayerDeathStopsRootMotion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPerfectDodgePlayerDeathTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	// Alive interruption, lethal damage, direct kill, and death during an existing blend-out.
	for (int32 scenario = 0; scenario < 4; ++scenario)
	{
		FFixture f;
		if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
		f.Player->DispatchBeginPlay();
		Field<FDefenseDodgeTuning>(f.Defense, TEXT("DodgeTuning")).PerfectEnd = .18f;
		FReactionData data;
		data.ReactionDataKey.MatchMode = EReactionDataMatchMode::Global;
		data.ReactionDataKey.ReactionType = EReactionType::PerfectDodge;
		data.ReactionExecutorKey = UCReaction_PerfectDodge::StaticClass();
		data.Montage = f.Montage;
		auto& reactions = Field<TMap<FReactionDataKey, FReactionData>>(f.References.ReactionComponent, TEXT("ReactionDataMap"));
		reactions.Reset(); // No Dead reaction may be required for movement cleanup.
		reactions.Add(data.ReactionDataKey, data);
		if (!TestTrue(TEXT("Dodge setup"), f.Actions->ApplyActionDecision(f.MakeStart()))) return false;
		f.Target->RequestCombatDamageTarget(10.f, f.Damage(), f.Controller, f.Attacker);
		auto* reaction = f.References.ReactionComponent->GetActiveReactionExecutor();
		if (!TestNotNull(TEXT("Perfect dodge started"), reaction)) return false;
		const uint64 generation = f.References.ReactionComponent->GetActiveReactionGeneration();
		auto* anim = f.Player->GetMesh()->GetAnimInstance();
		auto* instance = anim->GetMontageInstanceForID(reaction->GetActiveMontageInstanceId());
		if (!TestNotNull(TEXT("Owned montage instance"), instance)) return false;
		f.Player->GetHealthComp()->TakeDamage(1.f);
		TestTrue(TEXT("Nonlethal HP change preserves perfect dodge"), reaction->IsActive());
		if (scenario == 0)
		{
			f.References.ReactionComponent->CancelActiveReactionForSystem();
			TestTrue(TEXT("Alive interruption retains normal montage blend-out"), instance->IsPlaying());
			continue;
		}
		if (scenario == 3) instance->Stop(FAlphaBlend(.4f), false);
		auto* movement = f.Player->GetCharacterMovement();
		movement->Velocity = FVector(500.f, 120.f, -90.f);
		movement->RootMotionParams.Set(FTransform(FVector(10.f, 2.f, 0.f)));
		if (scenario == 2) f.Player->GetHealthComp()->TryKill();
		else
		{
			auto lethal = f.Damage();
			lethal.DamageSpec.BaseDamage = 1000.f;
			lethal.DamageRequestAmount.RequestDamage = 1000.f;
			lethal.DamageSpec.bCanDodge = false;
			f.Player->TakeDamage(1000.f, lethal, f.Controller, f.Attacker);
		}
		TestTrue(TEXT("Player died"), f.Player->GetHealthComp()->IsDead());
		TestFalse(TEXT("Reaction ends before damage call returns"), reaction->IsActive());
		TestTrue(TEXT("Stopped reaction generation invalidated"), f.References.ReactionComponent->GetActiveReactionGeneration() != generation);
		TestFalse(TEXT("Owned montage cannot advance after death, including blend-out"), instance->IsPlaying());
		TestFalse(TEXT("Pending movement root motion cleared"), movement->RootMotionParams.bHasRootMotion);
		TestTrue(TEXT("Horizontal momentum cleared"), FVector2D(movement->Velocity).IsNearlyZero());
		TestEqual(TEXT("Existing vertical fall velocity preserved"), movement->Velocity.Z, -90.0);
		TestFalse(TEXT("Perfect dodge state ended"), f.Defense->IsPerfectDodgeExecutionActive());
		TestNull(TEXT("No counter opportunity survives death"), f.Defense->GetCounterRushTarget());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCounterRushPlayerDeathTest, "Portfolio.Combat.CounterRush.PlayerDeathWithoutReaction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCounterRushPlayerDeathTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	for (const bool directKill : { false, true })
	{
		FFixture f;
		if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
		// Exercise the player's real lifecycle subscription, not a direct call to the death handler.
		f.Player->DispatchBeginPlay();
		f.Attacker->SetActorLocation(FVector(400, 0, 0));
		Field<FDefenseDodgeTuning>(f.Defense, TEXT("DodgeTuning")).PerfectEnd = .18f;
		FReactionData data;
		data.ReactionDataKey.MatchMode = EReactionDataMatchMode::Global;
		data.ReactionDataKey.ReactionType = EReactionType::PerfectDodge;
		data.ReactionExecutorKey = UCReaction_PerfectDodge::StaticClass();
		data.Montage = f.Montage;
		auto& reactions = Field<TMap<FReactionDataKey, FReactionData>>(f.References.ReactionComponent, TEXT("ReactionDataMap"));
		reactions.Reset(); // Deliberately no Dead reaction: this was the failure condition.
		reactions.Add(data.ReactionDataKey, data);
		if (!TestTrue(TEXT("Dodge setup"), f.Actions->ApplyActionDecision(f.MakeStart()))) return false;
		f.Target->RequestCombatDamageTarget(10.f, f.Damage(), f.Controller, f.Attacker);
		if (!TestNotNull(TEXT("Perfect dodge reaction"), f.References.ReactionComponent->GetActiveReactionExecutor())) return false;
		f.Player->GetMesh()->GetAnimInstance()->Montage_SetPosition(data.Montage, .9f);
		f.References.ReactionComponent->GetActiveReactionExecutor()->Complete();

		auto* rush = NewObject<UCAction_CounterRush>(f.Actions);
		rush->InitializeReferences(f.References);
		auto request = f.MakeStart();
		request.ResolvedContext.ActionDataKey.ActionType = EActionType::CounterRush;
		request.ResolvedContext.ActionRequestSerial = 17;
		request.ResolvedContext.ActionExecutor = rush;
		request.ResolvedContext.ActionData.ActionDataKey = request.ResolvedContext.ActionDataKey;
		request.ResolvedContext.ActionData.ActionExecutorKey = rush->GetClass();
		if (!TestTrue(TEXT("Rush started"), f.Actions->ApplyActionDecision(request))) return false;
		auto* movement = f.Player->GetCharacterMovement();
		auto source = movement->GetRootMotionSource(TEXT("CounterRush"));
		TestTrue(TEXT("Rush movement source installed"), source.IsValid());
		f.Player->GetHealthComp()->TakeDamage(1.f);
		TestTrue(TEXT("Nonlethal HP change preserves rush"), rush->IsActive());
		if (directKill)
			TestTrue(TEXT("Direct kill succeeds"), f.Player->GetHealthComp()->TryKill());
		else
		{
			auto lethal = f.Damage();
			lethal.DamageSpec.BaseDamage = 1000.f;
			lethal.DamageRequestAmount.RequestDamage = 1000.f;
			lethal.DamageSpec.bCanDodge = false;
			f.Player->TakeDamage(1000.f, lethal, f.Controller, f.Attacker);
		}
		TestTrue(TEXT("Player is dead"), f.Player->GetHealthComp()->IsDead());
		TestFalse(TEXT("Action ends synchronously without a world tick"), f.Actions->IsActive());
		TestFalse(TEXT("Rush executor stops synchronously"), rush->IsActive());
		TestEqual(TEXT("Action generation invalidated"), f.Actions->GetActiveActionGeneration(), uint64(0));
		TestTrue(TEXT("Rush source removed or marked for removal"), !source.IsValid()
			|| source->Status.HasFlag(ERootMotionSourceStatusFlags::MarkedForRemoval)
			|| !movement->GetRootMotionSource(TEXT("CounterRush")).IsValid());
		TestFalse(TEXT("Repeated kill is harmless"), f.Player->GetHealthComp()->TryKill());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCounterInputPriorityTest, "Portfolio.Combat.CounterRush.InputPriority",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCounterInputPriorityTest::RunTest(const FString& Parameters)
{
	using EIntent = ECombatActionIntent;
	TestTrue(TEXT("No opportunity"), FCounterInputChoice::SelectIntent(0, 0, false, false) == EIntent::None);
	TestTrue(TEXT("First rush"), FCounterInputChoice::SelectIntent(1, 0, true, false) == EIntent::CounterRush);
	TestTrue(TEXT("Newer usable rush wins"), FCounterInputChoice::SelectIntent(3, 2, true, true) == EIntent::CounterRush);
	TestTrue(TEXT("Tie keeps combo"), FCounterInputChoice::SelectIntent(2, 2, true, true) == EIntent::CounterAttack);
	TestTrue(TEXT("Newer combo wins"), FCounterInputChoice::SelectIntent(2, 3, true, true) == EIntent::CounterAttack);
	TestTrue(TEXT("Unavailable rush cannot displace combo"), FCounterInputChoice::SelectIntent(3, 2, false, true) == EIntent::CounterAttack);
	TestTrue(TEXT("Only rush usable"), FCounterInputChoice::SelectIntent(2, 3, true, false) == EIntent::CounterRush);
	TestTrue(TEXT("Keep disabled combo during window"), FCounterInputChoice::SelectIntent(0, 2, false, false) == EIntent::CounterAttack);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCounterRushFollowupTest, "Portfolio.Combat.CounterRush.Followup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCounterRushFollowupTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	// The fixture dispatches the player's BeginPlay without starting game play on its world.
	FEditorScriptExecutionGuard scriptExecutionGuard;
	enum class ECase { Parry, Cancel, Insufficient, Completed, FailedStart, LostTarget, Chained, BelowCost, ExactCost,
		PrematureCommit, ReplaceRequest, LostRange, OwnerDeath, StaleReaction, Retarget };
	for (const ECase scenario : { ECase::Parry, ECase::Cancel, ECase::Insufficient, ECase::Completed, ECase::FailedStart, ECase::LostTarget, ECase::Chained,
		ECase::BelowCost, ECase::ExactCost, ECase::PrematureCommit, ECase::ReplaceRequest, ECase::LostRange, ECase::OwnerDeath,
		ECase::StaleReaction, ECase::Retarget })
	{
		FFixture f;
		if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;

		Field<int32>(f.Player, TEXT("MaxBurstGauge")) = 1600;
		const bool bCustomCost = scenario == ECase::BelowCost || scenario == ECase::ExactCost;
		if (bCustomCost)
		{
			Field<int32>(f.Player, TEXT("CounterAttackBurstCost")) = 725;
			Field<int32>(f.Player, TEXT("BurstGaugePerPerfectDodge")) = 200;
		}
		const int32 initialBU = bCustomCost ? (scenario == ECase::BelowCost ? 524 : 525)
			: (scenario == ECase::Insufficient ? 0 : 800);
		f.Player->PrepareTrainingEnergy(0, initialBU);
		f.Player->DispatchBeginPlay();
		f.Attacker->SetActorLocation(f.Player->GetActorLocation() + FVector(125.f, 0.f, 0.f));
		Field<EWeaponType>(f.References.WeaponComponent, TEXT("CurrentWeaponType")) = EWeaponType::Sword;
		f.References.ActionOrchestratorComponent->InitializeReferences(f.References);
		FActionData attackData;
		attackData.ActionDataKey.ActionType = EActionType::CounterAttack;
		attackData.ActionDataKey.ActionIndex = 0;
		attackData.ActionExecutorKey = UCAction_CounterAttack::StaticClass();
		attackData.Montage = scenario == ECase::FailedStart ? NewObject<UAnimMontage>() : DuplicateObject<UAnimMontage>(f.Montage, GetTransientPackage());
		Field<TMap<FActionDataKey, FActionData>>(f.Actions, TEXT("ActionDataMap")).Add(attackData.ActionDataKey, attackData);

		const bool bParry = scenario == ECase::Parry;
		auto damage = f.Damage();
		damage.DamageSpec.bCanParry = bParry;
		FReactionData reactionData;
		reactionData.ReactionDataKey.MatchMode = bParry ? EReactionDataMatchMode::DamageSpec : EReactionDataMatchMode::Global;
		reactionData.ReactionDataKey.ReactionType = bParry ? EReactionType::Parry : EReactionType::PerfectDodge;
		if (bParry) reactionData.ReactionDataKey.DamageSpecKey = damage.DamageSpecKey;
		reactionData.ReactionExecutorKey = bParry ? UCReaction_Parry::StaticClass() : UCReaction_PerfectDodge::StaticClass();
		reactionData.Montage = f.Montage;
		Field<TMap<FReactionDataKey, FReactionData>>(f.References.ReactionComponent, TEXT("ReactionDataMap"))
			.Add(reactionData.ReactionDataKey, reactionData);

		if (bParry)
		{
			auto* guard = NewObject<UCAction_Guard>(f.Actions);
			guard->InitializeReferences(f.References);
			auto guardStart = f.MakeStart();
			auto& guardContext = guardStart.ResolvedContext;
			guardContext.ActionDataKey.ActionType = EActionType::Guard;
			guardContext.ActionDataKey.ActionIndex = GetGuardActionPhaseIndex(EGuardActionPhase::In);
			guardContext.ActionRequestSerial = 15;
			guardContext.ActionExecutor = guard;
			guardContext.ActionData.ActionDataKey = guardContext.ActionDataKey;
			guardContext.ActionData.ActionExecutorKey = guard->GetClass();
			if (!TestTrue(TEXT("Guard In starts"), f.Actions->ApplyActionDecision(guardStart))) return false;
			Field<bool>(f.Defense, TEXT("bCanParry")) = true;
		}
		else
		{
			Field<FDefenseDodgeTuning>(f.Defense, TEXT("DodgeTuning")).PerfectEnd = .18f;
			if (!TestTrue(TEXT("Dodge begins"), f.Actions->ApplyActionDecision(f.MakeStart()))) return false;
		}

		f.Target->RequestCombatDamageTarget(10.f, damage, f.Controller, f.Attacker);
		UCReaction* reaction = f.References.ReactionComponent->GetActiveReactionExecutor();
		if (!TestNotNull(TEXT("Defense reaction started"), reaction)) return false;
		f.Player->GetMesh()->GetAnimInstance()->Montage_SetPosition(reactionData.Montage, .9f);
		FReactionExecutionContext previousReaction;
		if (!TestTrue(TEXT("Snapshot actual defense reaction"), f.References.ReactionComponent->GetActiveReactionContext(previousReaction))) return false;
		reaction->Complete();
		if (bParry)
		{
			TestTrue(TEXT("Contact was parried"), f.LastPacket.Result.DefenseOutcome == EDamageDefenseOutcome::Parry);
			TestEqual(TEXT("Parry alone cannot open a follow-up"), f.Player->GetReadyCounterAttackSerial(), uint64(0));
			TestFalse(TEXT("Parry alone rejects counter attack"), f.Player->HandleCombatAction(ECombatActionIntent::CounterAttack).IsAccepted());
			TestEqual(TEXT("Parry preserves BU"), f.Player->GetCurrentBurstGauge(), 800);
			continue;
		}

		TestTrue(TEXT("Contact was a perfect dodge"), f.LastPacket.Result.DefenseOutcome == EDamageDefenseOutcome::PerfectDodge);
		const uint64 opportunitySerial = f.Defense->GetCounterRushSerial();
		if (!TestTrue(TEXT("Perfect dodge opened the rush"), opportunitySerial != 0)) return false;

		auto* movement = f.Player->GetCharacterMovement();
		movement->Activate(true);
		movement->bRunPhysicsWithNoController = true;
		movement->SetMovementMode(MOVE_Flying);
		f.Player->GetMesh()->GetAnimInstance()->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
		auto* rush = NewObject<UCAction_CounterRush>(f.Actions);
		rush->InitializeReferences(f.References);
		auto rushStart = f.MakeStart();
		auto& rushContext = rushStart.ResolvedContext;
		rushContext.ActionDataKey.ActionType = EActionType::CounterRush;
		rushContext.ActionRequestSerial = 17;
		rushContext.ActionExecutor = rush;
		rushContext.ActionData.ActionDataKey = rushContext.ActionDataKey;
		rushContext.ActionData.ActionExecutorKey = rush->GetClass();
		if (!TestTrue(TEXT("Rush started"), f.Actions->ApplyActionDecision(rushStart))) return false;
		TestTrue(TEXT("Rush retains its original target"), rush->GetRushTarget() == f.Attacker);
		TestEqual(TEXT("Rush retains the dodge result serial"), rush->GetRushOpportunitySerial(), opportunitySerial);
		TestTrue(TEXT("Player is alive after the dodge"), f.Player->GetHealthComp()->IsAlive());
		TestFalse(TEXT("Early attack leaves rush running"), f.Player->HandleCombatAction(ECombatActionIntent::CounterAttack).IsAccepted());
		TestEqual(TEXT("Window is closed before motion and strike end"), f.Player->GetReadyCounterAttackSerial(), uint64(0));

		TestFalse(TEXT("No combo icon during movement"), f.Player->QueryCounterInput().Intent == ECombatActionIntent::CounterAttack);
		const bool bStrikeFirst = scenario == ECase::Insufficient;
		if (bStrikeFirst)
		{
			f.Actions->HandleActionCollisionWindowEnd();
			TestEqual(TEXT("Closing collision alone cannot open the window during movement"), f.Player->GetReadyCounterAttackSerial(), uint64(0));
		}
		for (int32 frame = 0; frame < 30; ++frame)
		{
			movement->TickComponent(1.f / 60.f, LEVELTICK_All, &movement->PrimaryComponentTick);
			rush->Tick(1.f / 60.f);
		}
		if (!bStrikeFirst)
		{
			TestEqual(TEXT("Movement alone cannot open the window before the strike ends"), f.Player->GetReadyCounterAttackSerial(), uint64(0));
			f.Actions->HandleActionCollisionWindowEnd();
		}
		TestEqual(TEXT("Running rush opens follow-up when movement and strike end"), f.Player->GetReadyCounterAttackSerial(), opportunitySerial);

		const int32 before = f.Player->GetCurrentBurstGauge();
		const FCounterInputChoice choice = f.Player->QueryCounterInput();
		TestTrue(TEXT("Open window selects combo even without BU"), choice.Intent == ECombatActionIntent::CounterAttack);
		const int32 cost = bCustomCost ? 725 : 800;
		TestEqual(TEXT("Use configured BU cost"), choice.BurstCost, cost);
		TestEqual(TEXT("Affordability follows balance"), choice.bCanAfford, before >= cost);
		TestEqual(TEXT("Only funded combo is ready"), choice.bCanExecute, before >= cost);
		TestEqual(TEXT("Repeat query is stable"), f.Player->QueryCounterInput().bCanExecute, choice.bCanExecute);
		TestEqual(TEXT("Queries do not spend BU"), f.Player->GetCurrentBurstGauge(), before);
		if (scenario == ECase::Cancel || scenario == ECase::Completed)
		{
			if (scenario == ECase::Cancel) f.Actions->CancelActiveActionForSystem();
			else rush->Complete();
			TestEqual(TEXT("Ended rush closes its opportunity"), f.Player->GetReadyCounterAttackSerial(), uint64(0));
			TestTrue(TEXT("Closing window clears choice"), f.Player->QueryCounterInput().Intent == ECombatActionIntent::None);
			TestFalse(TEXT("R after completion or cancel cannot chain"), f.Player->HandleCombatAction(ECombatActionIntent::CounterAttack).IsAccepted());
			TestEqual(TEXT("Ending a rush without chaining preserves BU"), f.Player->GetCurrentBurstGauge(), before);
			continue;
		}

		if (scenario == ECase::PrematureCommit || scenario == ECase::ReplaceRequest || scenario == ECase::LostRange
			|| scenario == ECase::OwnerDeath || scenario == ECase::StaleReaction)
		{
			constexpr uint32 firstRequest = 99;
			constexpr uint32 nextRequest = 100;
			auto* counter = Cast<UCAction_CounterAttack>(f.Actions->ResolveActionExecutor(attackData));
			if (!TestNotNull(TEXT("Counter executor"), counter)) return false;
			auto cleanup = counter->MakeApplyCleanup(firstRequest);
			TestFalse(TEXT("Empty request cannot reserve"), f.Player->ReserveCounterAttack(0));
			if (!TestTrue(TEXT("Open window reserves exactly once"), f.Player->ReserveCounterAttack(firstRequest))) return false;
			TestFalse(TEXT("A pending reservation cannot be overwritten"), f.Player->ReserveCounterAttack(nextRequest));
			AActor* target = nullptr;
			TestEqual(TEXT("Reserved opportunity"), f.Player->GetReservedCounterAttackSerial(firstRequest, &target), opportunitySerial);
			TestTrue(TEXT("Reserved target is the rushing target"), target == f.Attacker);
			TestFalse(TEXT("Wrong opportunity cannot spend"), f.Player->TryCommitCounterAttack(opportunitySerial + 1, firstRequest));

			if (scenario == ECase::PrematureCommit)
			{
				TestFalse(TEXT("Rush is not a started combo"), f.Player->TryCommitCounterAttack(opportunitySerial, firstRequest));
			}
			else if (scenario == ECase::ReplaceRequest)
			{
				cleanup();
				if (!TestTrue(TEXT("New request after failed transition"), f.Player->ReserveCounterAttack(nextRequest))) return false;
				cleanup();
				TestFalse(TEXT("Old request cannot consume newer reservation"), f.Player->TryCommitCounterAttack(opportunitySerial, firstRequest));
				TestEqual(TEXT("Stale cleanup preserves new request"), f.Player->GetReservedCounterAttackSerial(nextRequest), opportunitySerial);
				f.Player->EndCounterAttackTransition(nextRequest);
			}
			else if (scenario == ECase::LostRange)
			{
				const FVector original = f.Attacker->GetActorLocation();
				f.Attacker->SetActorLocation(f.Player->GetActorLocation() + FVector(171.f, 0.f, 0.f));
				TestEqual(TEXT("Distance invalidates reserved target"), f.Player->GetReservedCounterAttackSerial(firstRequest, &target), uint64(0));
				TestNull(TEXT("No stale target output"), target);
				TestFalse(TEXT("No charge after leaving range"), f.Player->TryCommitCounterAttack(opportunitySerial, firstRequest));
				cleanup();
				f.Attacker->SetActorLocation(original);
				TestEqual(TEXT("Reentering range cannot restore old request"), f.Player->GetReservedCounterAttackSerial(firstRequest), uint64(0));
			}
			else if (scenario == ECase::OwnerDeath)
			{
				TestTrue(TEXT("Direct death during handoff"), f.Player->GetHealthComp()->TryKill());
				f.Player->GetHealthComp()->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::FillToMax);
				TestTrue(TEXT("Owner is alive again"), f.Player->GetHealthComp()->IsAlive());
				TestEqual(TEXT("Death clears reservation before revive"), f.Player->GetReservedCounterAttackSerial(firstRequest), uint64(0));
			}
			else
			{
				FReactionExecutionLifecycleEvent staleEvent;
				staleEvent.EventType = EReactionExecutionLifecycleEventType::Started;
				staleEvent.Context = previousReaction;
				f.References.ReactionComponent->OnReactionExecutionLifecycleEvent.Broadcast(staleEvent);
				TestEqual(TEXT("A finished reaction cannot cancel a newer handoff"), f.Player->GetReservedCounterAttackSerial(firstRequest), opportunitySerial);

				rush->Complete();
				FReactionData hitData;
				const FDefaultDamageEvent hit = f.Damage();
				hitData.ReactionDataKey.MatchMode = EReactionDataMatchMode::DamageSpec;
				hitData.ReactionDataKey.DamageSpecKey = hit.DamageSpecKey;
				hitData.ReactionDataKey.ReactionType = EReactionType::Hit;
				hitData.ReactionExecutorKey = UCReaction_Hit::StaticClass();
				hitData.Montage = DuplicateObject<UAnimMontage>(f.Montage, GetTransientPackage());
				Field<TMap<FReactionDataKey, FReactionData>>(f.References.ReactionComponent, TEXT("ReactionDataMap"))
					.Add(hitData.ReactionDataKey, hitData);
				f.Target->RequestCombatDamageTarget(10.f, hit, f.Controller, f.Attacker);
				TestTrue(TEXT("A new hit reaction starts"), f.References.ReactionComponent->GetActiveReactionType() == EReactionType::Hit);
				TestEqual(TEXT("Current reaction cancels pending handoff"), f.Player->GetReservedCounterAttackSerial(firstRequest), uint64(0));
			}
			cleanup();
			TestEqual(TEXT("No remaining handoff"), f.Player->GetReservedCounterAttackSerial(firstRequest), uint64(0));
			TestEqual(TEXT("No spend before a matching combo starts"), f.Player->GetCurrentBurstGauge(), before);
			continue;
		}

		if (scenario == ECase::LostTarget)
		{
			constexpr uint32 requestSerial = 99;
			TestTrue(TEXT("Reserve before losing target"), f.Player->ReserveCounterAttack(requestSerial));
			TestEqual(TEXT("Reservation is free"), f.Player->GetCurrentBurstGauge(), before);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(f.World);
			TestTrue(TEXT("Destroy reserved target"), f.Attacker->Destroy());
			GEngine->DestroyWorldContext(f.World);
			TestFalse(TEXT("Lost target closes input"), f.Player->QueryCounterInput().bCanExecute);
			TestFalse(TEXT("Cannot commit after target loss"), f.Player->TryCommitCounterAttack(opportunitySerial, requestSerial));
			f.Player->EndCounterAttackTransition(requestSerial);
			TestEqual(TEXT("Target loss preserves BU"), f.Player->GetCurrentBurstGauge(), before);
			continue;
		}

		const FVector inRange = f.Attacker->GetActorLocation();
		f.Attacker->SetActorLocation(f.Player->GetActorLocation() + FVector(170.f, 0.f, 0.f));
		TestTrue(TEXT("170 cm is inside the window"), f.Player->QueryCounterInput().Intent == ECombatActionIntent::CounterAttack);
		f.Attacker->SetActorLocation(f.Player->GetActorLocation() + FVector(171.f, 0.f, 0.f));
		TestTrue(TEXT("171 cm closes the choice"), f.Player->QueryCounterInput().Intent == ECombatActionIntent::None);
		TestEqual(TEXT("A target outside the follow-up range cannot be used"), f.Player->GetReadyCounterAttackSerial(), uint64(0));
		f.Attacker->SetActorLocation(inRange);

		if (scenario == ECase::Retarget)
		{
			auto* other = f.World->SpawnActor<AActor>();
			TestTrue(TEXT("Switch selection during rush"), f.References.CombatTargetComponent->RequestSetCombatTarget(
				other, ECombatTargetChangeReason::PlayerSelection));
		}

		int32 spendNotifications = 0;
		auto& changed = f.Player->GetCombatResourceComp()->OnBurstGaugeValuesChanged;
		const FDelegateHandle observer = changed.AddLambda([&spendNotifications]() { ++spendNotifications; });
		const FActionRequestResult attack = f.Player->HandleCombatAction(ECombatActionIntent::CounterAttack);
		changed.Remove(observer);
		TestEqual(TEXT("Only a successful follow-up notifies once"), spendNotifications, attack.IsAccepted() ? 1 : 0);
		if (scenario == ECase::Insufficient || scenario == ECase::BelowCost)
		{
			TestEqual(TEXT("Insufficient balance after dodge"), before, bCustomCost ? 724 : 400);
			TestFalse(TEXT("Insufficient BU rejects the follow-up"), attack.IsAccepted());
			TestTrue(TEXT("Rejected cost leaves rush active"), rush->IsActive());
			TestEqual(TEXT("Energy rejection preserves BU"), f.Player->GetCurrentBurstGauge(), before);
			continue;
		}

		if (scenario == ECase::FailedStart)
		{
			TestFalse(TEXT("Montage play failure rejects the follow-up"), attack.IsAccepted());
			TestFalse(TEXT("Montage failure was reached after rush intervention"), rush->IsActive());
			TestEqual(TEXT("Failed start releases reservation"), f.Player->GetReservedCounterAttackSerial(attack.ActionRequestSerial), uint64(0));
			TestEqual(TEXT("Failed start preserves BU"), f.Player->GetCurrentBurstGauge(), before);
			continue;
		}

		if (!TestTrue(TEXT("New R request starts during rush recovery"), attack.IsAccepted())) return false;
		TestTrue(TEXT("Counter attack owns execution after intervention"), f.Actions->GetActiveActionType() == EActionType::CounterAttack);
		const auto* counter = Cast<UCAction_CounterAttack>(f.Actions->GetActiveActionExecutor());
		if (!TestNotNull(TEXT("Active counter executor"), counter)) return false;
		TestTrue(TEXT("Combo faces the original attacker after rush cleanup"), counter->GetFacingTarget() == f.Attacker);
		TestEqual(TEXT("Commit releases reservation"), f.Player->GetReservedCounterAttackSerial(attack.ActionRequestSerial), uint64(0));
		TestFalse(TEXT("Succeeded chain interrupts the rush"), rush->IsActive());
		TestEqual(TEXT("Started attack spends configured BU"), f.Player->GetCurrentBurstGauge(), before - cost);
		if (bCustomCost) TestEqual(TEXT("Exactly 725 BU consumed"), before, 725);
		TestEqual(TEXT("The opportunity was consumed"), f.Player->GetReadyCounterAttackSerial(), uint64(0));
		TestFalse(TEXT("A repeated request cannot spend again"), f.Player->TryCommitCounterAttack(opportunitySerial, attack.ActionRequestSerial));
		TestEqual(TEXT("Repeated request preserves the remaining BU"), f.Player->GetCurrentBurstGauge(), before - cost);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCounterRushMovementTest, "Portfolio.Combat.CounterRush.MovementAndWall",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCounterRushMovementTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	for (bool blocked : {false, true})
	{
		FFixture f;
		if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
		f.Attacker->SetActorLocation(FVector(400,0,0));
		Field<FDefenseDodgeTuning>(f.Defense, TEXT("DodgeTuning")).PerfectEnd = .18f;
		FReactionData data;
		data.ReactionDataKey.MatchMode = EReactionDataMatchMode::Global;
		data.ReactionDataKey.ReactionType = EReactionType::PerfectDodge;
		data.ReactionExecutorKey = UCReaction_PerfectDodge::StaticClass();
		data.Montage = f.Montage;
		Field<TMap<FReactionDataKey, FReactionData>>(f.References.ReactionComponent, TEXT("ReactionDataMap")).Add(data.ReactionDataKey, data);
		TestTrue(TEXT("Dodge setup"), f.Actions->ApplyActionDecision(f.MakeStart()));
		f.Target->RequestCombatDamageTarget(10.f, f.Damage(), f.Controller, f.Attacker);
		f.Player->GetMesh()->GetAnimInstance()->Montage_SetPosition(data.Montage, .9f);
		f.References.ReactionComponent->GetActiveReactionExecutor()->Complete();
		auto& tuning = Field<FCounterRushTuning>(f.Actions, TEXT("CounterRushTuning"));
		tuning.MaxTravelDistance = 200.f;
		tuning.Duration = .25f;
		if (blocked)
		{
			AActor* wall = f.World->SpawnActor<AActor>();
			auto* box = NewObject<UBoxComponent>(wall);
			wall->SetRootComponent(box);
			box->SetBoxExtent(FVector(10,200,200));
			box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			box->SetCollisionObjectType(ECC_WorldStatic);
			box->SetCollisionResponseToAllChannels(ECR_Block);
			box->RegisterComponent();
			wall->SetActorLocation(FVector(120,0,0));
		}
		auto* movement = f.Player->GetCharacterMovement();
		movement->Activate(true);
		movement->bRunPhysicsWithNoController = true;
		movement->SetMovementMode(MOVE_Flying);
		f.Player->GetMesh()->GetAnimInstance()->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
		auto* rush = NewObject<UCAction_CounterRush>(f.Actions);
		rush->InitializeReferences(f.References);
		auto request = f.MakeStart();
		request.ResolvedContext.ActionDataKey.ActionType = EActionType::CounterRush;
		request.ResolvedContext.ActionRequestSerial = 17;
		request.ResolvedContext.ActionExecutor = rush;
		request.ResolvedContext.ActionData.ActionDataKey = request.ResolvedContext.ActionDataKey;
		request.ResolvedContext.ActionData.ActionExecutorKey = rush->GetClass();
		if (!TestTrue(TEXT("Rush started"), f.Actions->ApplyActionDecision(request))) return false;
		const FCounterRushPlan plan = rush->GetRushPlan();
		for (int32 i = 0; i < 30; ++i)
		{
			movement->TickComponent(1.f/60.f, LEVELTICK_All, &movement->PrimaryComponentTick);
			rush->Tick(1.f/60.f);
		}
		const float actual = FVector::Dist2D(plan.Origin, f.Player->GetActorLocation());
		TestTrue(TEXT("Movement happened"), actual > 1.f);
		if (blocked)
		{
			TestTrue(TEXT("Wall stops capsule before wall face"), f.Player->GetActorLocation().X + f.Player->GetCapsuleComponent()->GetScaledCapsuleRadius() <= 111.f);
			TestTrue(TEXT("Blocked displacement below planned travel"), actual < plan.TravelDistance - 10.f);
		}
		else TestTrue(TEXT("Open movement reaches capped endpoint without drift"), FMath::IsNearlyEqual(actual, plan.TravelDistance, 2.f));
	}
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTargetedGroundDashTest, "Portfolio.Combat.GroundDash.Targeted",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTargetedGroundDashTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	const FEditorScriptExecutionGuard scriptGuard;
	for (bool blocked : {false, true})
	{
		FFixture f;
		if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
		const auto addBlocker = [&f](const FVector& InLocation, const FVector& InExtent)
		{
			AActor* actor = f.World->SpawnActor<AActor>();
			auto* box = NewObject<UBoxComponent>(actor);
			actor->SetRootComponent(box);
			box->SetBoxExtent(InExtent);
			box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			box->SetCollisionObjectType(ECC_WorldStatic);
			box->SetCollisionResponseToAllChannels(ECR_Block);
			box->RegisterComponent();
			actor->SetActorLocation(InLocation);
		};
		addBlocker(FVector(0, 0, -20), FVector(2000, 2000, 20));
		if (blocked) addBlocker(FVector(0, 120, 120), FVector(200, 10, 120));

		auto* movement = f.Player->GetCharacterMovement();
		movement->Activate(true);
		movement->bRunPhysicsWithNoController = true;
		const FVector origin(0, 0, f.Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.f);
		f.Player->SetActorLocation(origin);
		f.Attacker->SetActorLocation(origin + FVector(0, 600, 0));
		movement->SetMovementMode(MOVE_Walking);
		f.Player->GetMesh()->GetAnimInstance()->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
		Field<bool>(f.Actions, TEXT("bGroundDashTargetsCombatTarget")) = true;
		Field<EWeaponType>(f.References.WeaponComponent, TEXT("CurrentWeaponType")) = EWeaponType::Sword;

		auto request = f.MakeStart();
		auto& context = request.ResolvedContext;
		context.ActionRequestSerial = 21;
		context.ActionDataKey.ActionType = EActionType::GroundDash;
		context.ActionData.ActionDataKey = context.ActionDataKey;
		context.ActionData.ActionExecutorKey = UCAction_GroundDash::StaticClass();
		auto* dash = Cast<UCAction_GroundDash>(f.Actions->ResolveActionExecutor(context.ActionData));
		if (!TestNotNull(TEXT("Runtime action component creates Q executor"), dash)) return false;
		context.ActionExecutor = dash;
		context.GroundDashAxis = FVector2D(-1, 0);
		FExecutionDecisionQuery query;
		query.Snapshot.ExecutionState = EExecutionState::Idle;
		query.IncomingPart.bIsValid = true;
		query.IncomingPart.ParticipantDomain = EExecutionDomain::Action;
		query.IncomingPart.ActionContext = context;
		TestTrue(TEXT("No target rejects"), dash->ResolveExecutionDecision(query).Decision == EExecutionDecision::Reject);
		TestFalse(TEXT("No-target commit also fails"), f.Actions->ApplyActionDecision(request));
		TestFalse(TEXT("Rejected action owns no root motion"), movement->GetRootMotionSource(TEXT("GroundDash")).IsValid());

		f.References.CombatTargetComponent->RequestSetCombatTarget(f.Attacker, ECombatTargetChangeReason::PlayerSelection);
		TestTrue(TEXT("Live but out-of-range target rejects"), dash->ResolveExecutionDecision(query).Decision == EExecutionDecision::Reject);
		TestFalse(TEXT("Out-of-range commit also fails"), f.Actions->ApplyActionDecision(request));
		TestEqual(TEXT("Rejected Q leaves the cooldown unset"), dash->GetCooldownEndTime(), 0.);
		const float spacing = f.Player->GetCapsuleComponent()->GetScaledCapsuleRadius()
			+ f.Attacker->GetCapsuleComponent()->GetScaledCapsuleRadius();
		f.Attacker->SetActorLocation(origin + FVector(0, spacing + f.Actions->GetGroundDashDistance(), 0));
		TestTrue(TEXT("Target at travel limit immediately accepted"), dash->ResolveExecutionDecision(query).Decision == EExecutionDecision::Accept);
		if (!TestTrue(TEXT("Dash starts"), f.Actions->ApplyActionDecision(request))) return false;
		TestEqual(TEXT("Q reports the actual configured duration"), dash->GetCooldownDuration(), f.Actions->GetGroundDashCooldown());
		TestEqual(TEXT("Successful Q sets the cooldown deadline"), dash->GetCooldownEndTime(),
			static_cast<double>(f.World->GetTimeSeconds()) + f.Actions->GetGroundDashCooldown());
		TestTrue(TEXT("Yaw points at target"), f.Player->GetActorForwardVector().Equals(FVector::RightVector, .01f));
		f.References.MovementComponent->SetMovementRotationMode(EMovementRotationMode::ControllerDesired);
		TestTrue(TEXT("Changed policy cannot turn committed dash"),
			f.References.MovementComponent->GetCurrentMovementRotationMode() == EMovementRotationMode::FixedFacing);
		f.Attacker->SetActorLocation(origin + FVector(-500, -500, 0));
		TestTrue(TEXT("Repeated Q rejected"), dash->ResolveExecutionDecision(query).Decision == EExecutionDecision::Reject);

		const int32 movementTicks = blocked ? 20 : 5;
		for (int32 frame = 0; frame < movementTicks; ++frame)
		{
			movement->TickComponent(1.f / 60.f, LEVELTICK_All, &movement->PrimaryComponentTick);
		}
		const FVector displacement = f.Player->GetActorLocation() - origin;
		TestTrue(TEXT("Dash advances along original heading"), FMath::Abs(displacement.X) < 1.f && displacement.Y > 20.f);
		if (blocked)
		{
			TestTrue(TEXT("Wall stops capsule"), displacement.Y + f.Player->GetCapsuleComponent()->GetScaledCapsuleRadius() <= 111.f);
			dash->Complete();
		}
		else
		{
			FActorSpawnParameters spawn;
			spawn.bDeferConstruction = true;
			auto* weapon = f.World->SpawnActor<ACWeaponActor>(spawn);
			weapon->PivotSocketName = NAME_None;
			weapon->FinishSpawning(FTransform::Identity);
			weapon->SetOwner(f.Player);
			weapon->InitializeReferences(f.References);
			auto* shape = NewObject<UBoxComponent>(weapon);
			Field<TArray<UShapeComponent*>>(weapon, TEXT("Collisions_Cached")).Add(shape);
			Field<ACWeaponActor*>(f.References.WeaponComponent, TEXT("WeaponActor")) = weapon;
			f.Actions->HandleActionCollisionWindowBegin(NAME_None);
			TestTrue(TEXT("Q owns an open weapon collision window"), weapon->IsHitWindowOpened());

			FReactionData reaction;
			reaction.ReactionDataKey.MatchMode = EReactionDataMatchMode::DamageSpec;
			const FDefaultDamageEvent hit = f.Damage();
			reaction.ReactionDataKey.DamageSpecKey = hit.DamageSpecKey;
			reaction.ReactionDataKey.ReactionType = EReactionType::Hit;
			reaction.ReactionExecutorKey = UCReaction_Hit::StaticClass();
			reaction.Montage = DuplicateObject<UAnimMontage>(f.Montage, GetTransientPackage());
			auto& filter = reaction.WantInterventionRules.AddDefaulted_GetRef().ParticipantFilters.AddDefaulted_GetRef();
			filter.Domain = EExecutionDomain::Action;
			filter.ActionType = EActionType::All;
			Field<TMap<FReactionDataKey, FReactionData>>(f.References.ReactionComponent, TEXT("ReactionDataMap"))
				.Add(reaction.ReactionDataKey, reaction);
			f.Target->RequestCombatDamageTarget(10.f, hit, f.Controller, f.Attacker);
			TestTrue(TEXT("Hit reaction interrupts dash"), f.References.ReactionComponent->GetActiveReactionType() == EReactionType::Hit);
			TestFalse(TEXT("Interrupted collision window closes"), weapon->IsHitWindowOpened());
		}
		TestFalse(TEXT("Dash ended"), f.Actions->IsActive());
		const TSharedPtr<FRootMotionSource> remainingDash = movement->GetRootMotionSource(TEXT("GroundDash"));
		TestTrue(TEXT("Ended dash no longer contributes root motion"),
			!remainingDash.IsValid() || remainingDash->Status.HasFlag(ERootMotionSourceStatusFlags::MarkedForRemoval)
			|| remainingDash->Status.HasFlag(ERootMotionSourceStatusFlags::Finished));
		movement->TickComponent(1.f / 60.f, LEVELTICK_All, &movement->PrimaryComponentTick);
		TestFalse(TEXT("Movement tick removes ended dash"), movement->GetRootMotionSource(TEXT("GroundDash")).IsValid());
		TestTrue(TEXT("Latest requested rotation mode restored"),
			f.References.MovementComponent->GetCurrentMovementRotationMode() == EMovementRotationMode::ControllerDesired);
		TestTrue(TEXT("Ended dash remains on cooldown"), dash->ResolveExecutionDecision(query).Decision == EExecutionDecision::Reject);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCounterOpportunityOwnershipTest, "Portfolio.Combat.Dodge.CounterOpportunityOwnership",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCounterOpportunityOwnershipTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	for (const bool authored : { false, true })
	for (const bool bCheckUnownedConsumer : { false, true })
	{
		FFixture f;
		if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
		auto& tuning = Field<FDefenseDodgeTuning>(f.Defense, TEXT("DodgeTuning"));
		tuning.PerfectEnd = .18f;
		tuning.CounterGraceSeconds = 0.f;
		tuning.bUseMontageCounterWindow = authored;
		FReactionData data;
		data.ReactionDataKey.MatchMode = EReactionDataMatchMode::Global;
		data.ReactionDataKey.ReactionType = EReactionType::PerfectDodge;
		data.ReactionExecutorKey = UCReaction_PerfectDodge::StaticClass();
		data.Montage = DuplicateObject<UAnimMontage>(f.Montage, GetTransientPackage());
		Field<TMap<FReactionDataKey, FReactionData>>(f.References.ReactionComponent, TEXT("ReactionDataMap")).Add(data.ReactionDataKey, data);
		TestTrue(TEXT("Dodge begins"), f.Actions->ApplyActionDecision(f.MakeStart()));
		f.Target->RequestCombatDamageTarget(10.f, f.Damage(), f.Controller, f.Attacker);
		auto* reaction = f.References.ReactionComponent->GetActiveReactionExecutor();
		if (!TestNotNull(TEXT("Perfect reaction"), reaction)) return false;
		const uint64 generation = f.References.ReactionComponent->GetActiveReactionGeneration();
		const int32 instance = reaction->GetActiveMontageInstanceId();
		f.Player->GetMesh()->GetAnimInstance()->Montage_SetPosition(data.Montage, .9f);
		if (authored)
		{
			TestNull(TEXT("Numeric threshold cannot open authored opportunity"), f.Defense->GetCounterRushTarget());
			TestFalse(TEXT("Old generation rejected"), f.Defense->SetCounterOpportunityWindow(true, generation + 1, instance));
			TestFalse(TEXT("Old instance rejected"), f.Defense->SetCounterOpportunityWindow(true, generation, instance + 1));
			TestTrue(TEXT("Open current opportunity"), f.Defense->SetCounterOpportunityWindow(true, generation, instance));
			TestTrue(TEXT("Close current opportunity"), f.Defense->SetCounterOpportunityWindow(false, generation, instance));
			TestNull(TEXT("Closed opportunity unavailable"), f.Defense->GetCounterRushTarget());
			auto* marker = NewObject<UCAnimNotify_CounterOpportunity>();
			FAnimNotifyEventReference stale;
			stale.AddContextData<UE::Anim::FAnimNotifyMontageInstanceContext>(instance + 1);
			marker->Notify(f.Player->GetMesh(), data.Montage, stale);
			TestNull(TEXT("Stale point marker cannot reopen"), f.Defense->GetCounterRushTarget());
			FAnimNotifyEventReference current;
			current.AddContextData<UE::Anim::FAnimNotifyMontageInstanceContext>(instance);
			marker->Notify(f.Player->GetMesh(), data.Montage, current);
			TestNotNull(TEXT("Current point marker opens"), f.Defense->GetCounterRushTarget());
		}
		const uint64 serial = f.Defense->GetCounterRushSerial();
		TestTrue(TEXT("Opportunity exists"), serial != 0);
		const uint32 requestSerial = 17;
		TestFalse(TEXT("Unnumbered reservation rejected"), f.Defense->BeginCounterRushTransition(0));
		TestTrue(TEXT("Reserve before interruption"), f.Defense->BeginCounterRushTransition(requestSerial));
		TestFalse(TEXT("Nested reservation rejected"), f.Defense->BeginCounterRushTransition(requestSerial + 1));
		reaction->Stop(EReactionStopReason::Interrupted);
		TestEqual(TEXT("Zero grace preserves authorized handoff"), f.Defense->GetCounterRushSerial(), serial);
		TestNotNull(TEXT("Matching request sees reserved target"), f.Defense->GetReservedCounterRushTarget(requestSerial));
		TestNull(TEXT("Other request cannot see reserved target"), f.Defense->GetReservedCounterRushTarget(requestSerial + 1));
		f.Defense->EndCounterRushTransition(requestSerial + 1);
		TestNotNull(TEXT("Other request cannot clear reservation"), f.Defense->GetReservedCounterRushTarget(requestSerial));
		if (bCheckUnownedConsumer)
		{
			TestFalse(TEXT("No active rush cannot consume"), f.Defense->ConsumeCounterRush(serial, requestSerial, generation, instance));
		}
		f.Defense->EndCounterRushTransition(requestSerial);
		TestNull(TEXT("Nothing leaks after transaction"), f.Defense->GetCounterRushTarget());
		TestFalse(TEXT("Expired owner cannot reopen"), f.Defense->SetCounterOpportunityWindow(true, generation, instance));
	}
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBodyGlowOwnershipTest, "Portfolio.Combat.Presentation.BodyGlowOwnership",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBodyGlowOwnershipTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	for (int32 scenario = 0; scenario < 6; ++scenario)
	{
		FFixture f(CombatTestMeshes::QuinnDefaults());
		if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
		auto* feedback = f.References.ReactionFeedbackComponent;
		feedback->InitializeReferences(f.References);
		auto* glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/07_FX/Shared/Overlay/Materials/MI_Fresnel"));
		if (!TestNotNull(TEXT("Body glow material"), glow)) return false;
		feedback->PerfectBodyMaterial = feedback->CounterWeaponMaterial = glow;
		Field<FDefenseDodgeTuning>(f.Defense, TEXT("DodgeTuning")).PerfectEnd = .18f;
		FReactionData data;
		data.ReactionDataKey.MatchMode = EReactionDataMatchMode::Global;
		data.ReactionDataKey.ReactionType = EReactionType::PerfectDodge;
		data.ReactionExecutorKey = UCReaction_PerfectDodge::StaticClass();
		data.Montage = DuplicateObject<UAnimMontage>(f.Montage, GetTransientPackage());
		Field<TMap<FReactionDataKey, FReactionData>>(f.References.ReactionComponent, TEXT("ReactionDataMap")).Add(data.ReactionDataKey, data);
		TestTrue(TEXT("Dodge begins"), f.Actions->ApplyActionDecision(f.MakeStart()));
		f.Target->RequestCombatDamageTarget(10.f, f.Damage(), f.Controller, f.Attacker);
		auto* reaction = f.References.ReactionComponent->GetActiveReactionExecutor();
		if (!TestNotNull(TEXT("Perfect reaction owns body cue"), reaction)) return false;
		const uint64 generation = f.References.ReactionComponent->GetActiveReactionGeneration();
		const int32 instance = reaction->GetActiveMontageInstanceId();
		TestFalse(TEXT("Success alone does not start body"), feedback->BodyEnvelopeState.bRunning);
		auto* marker = NewObject<UCAnimNotify_BodyGlow>();
		marker->FadeIn = 2.f;
		marker->FadeOut = .25f;
		marker->PeakWeight = .6f;
		marker->SafetyTimeout = 8.f;
		FAnimNotifyEventReference stale;
		stale.AddContextData<UE::Anim::FAnimNotifyMontageInstanceContext>(instance + 1);
		marker->Notify(f.Player->GetMesh(), data.Montage, stale);
		TestFalse(TEXT("Stale montage Start rejected"), feedback->BodyEnvelopeState.bRunning);
		FAnimNotifyEventReference current;
		current.AddContextData<UE::Anim::FAnimNotifyMontageInstanceContext>(instance);
		marker->Notify(f.Player->GetMesh(), data.Montage, current);
		TestTrue(TEXT("Current Start sustains body"), feedback->BodyEnvelopeState.bRunning && feedback->BodyEnvelopeState.bSustain);
		TestEqual(TEXT("Marker peak applied"), feedback->BodyPeakWeight, .6f);
		const double deadline = feedback->BodySafetyDeadline;
		const double started = feedback->BodyEnvelopeState.StartedAt;
		marker->Notify(f.Player->GetMesh(), data.Montage, current);
		TestEqual(TEXT("Duplicate Start preserves watchdog"), feedback->BodySafetyDeadline, deadline);
		TestEqual(TEXT("Duplicate Start preserves fade"), feedback->BodyEnvelopeState.StartedAt, started);
		feedback->EndBodyGlow(generation + 1, instance, 0.f);
		feedback->EndBodyGlow(generation, instance + 1, 0.f);
		TestFalse(TEXT("Stale End cannot release current body"), feedback->BodyEnvelopeState.bReleased);
		if (scenario == 0)
		{
			feedback->BodyEnvelopeState.StartedAt = FPlatformTime::Seconds() - 1.;
			marker->bStart = false;
			marker->Notify(f.Player->GetMesh(), data.Montage, current);
			TestTrue(TEXT("Point End releases partial fade"), feedback->BodyEnvelopeState.bReleased);
			TestTrue(TEXT("Release begins at current weight, not full peak"), FMath::IsNearlyEqual(feedback->BodyEnvelopeState.ReleasedWeight, .5f, .02f));
			TestEqual(TEXT("End clears safety deadline"), feedback->BodySafetyDeadline, 0.);
			marker->bStart = true;
			marker->Notify(f.Player->GetMesh(), data.Montage, current);
			TestTrue(TEXT("Duplicate Start cannot undo release"), feedback->BodyEnvelopeState.bReleased);
			feedback->BodyEnvelopeState.ReleasedAt = FPlatformTime::Seconds() - 1.;
			feedback->TickComponent(0.f, LEVELTICK_All, nullptr);
			TestNull(TEXT("Fade restores original empty overlay"), f.Player->GetMesh()->GetOverlayMaterial());
			marker->Notify(f.Player->GetMesh(), data.Montage, current);
			TestFalse(TEXT("Same execution cannot restart completed cue"), feedback->BodyEnvelopeState.bRunning);
		}
		else if (scenario == 1)
		{
			feedback->BodyEnvelopeState.Profile.FadeOut = 0.f;
			feedback->BodySafetyDeadline = FPlatformTime::Seconds() - 1.;
			feedback->TickComponent(0.f, LEVELTICK_All, nullptr);
			TestFalse(TEXT("Missing End expires and restores"), feedback->BodyEnvelopeState.bRunning);
			marker->Notify(f.Player->GetMesh(), data.Montage, current);
			TestFalse(TEXT("Timeout cannot be rearmed by duplicate marker"), feedback->BodyEnvelopeState.bRunning);
		}
		else if (scenario == 2)
		{
			f.References.ReactionComponent->CancelActiveReactionForSystem();
			TestTrue(TEXT("Reaction cancellation releases body"), feedback->BodyEnvelopeState.bReleased);
			TestTrue(TEXT("Successor dodge begins"), f.Actions->ApplyActionDecision(f.MakeStart()));
			f.Target->RequestCombatDamageTarget(10.f, f.Damage(), f.Controller, f.Attacker);
			auto* successor = f.References.ReactionComponent->GetActiveReactionExecutor();
			if (!TestNotNull(TEXT("Successor perfect reaction"), successor)) return false;
			const uint64 nextGeneration = f.References.ReactionComponent->GetActiveReactionGeneration();
			const int32 nextInstance = successor->GetActiveMontageInstanceId();
			feedback->StartBodyGlow(nextGeneration, nextInstance, 1.f, .08f, .22f, 8.f);
			TestTrue(TEXT("New execution can start after old owner ended"), feedback->BodyEnvelopeState.bRunning);
			feedback->EndBodyGlow(generation, instance, 0.f);
			feedback->EndBodyGlowOwner(generation);
			TestFalse(TEXT("Old owner End cannot release successor"), feedback->BodyEnvelopeState.bReleased);
			TestEqual(TEXT("Successor retains ownership"), feedback->BodyOwnerGeneration, nextGeneration);
		}
		else if (scenario == 3)
		{
			UClass* weaponClass = CombatTestMeshes::WeaponClass(f.PlayerDefaults);
			if (!TestNotNull(TEXT("Weapon class for transfer"), weaponClass)) return false;
			Field<ACWeaponActor*>(f.References.WeaponComponent, TEXT("WeaponActor")) = f.World->SpawnActor<ACWeaponActor>(weaponClass);
			feedback->StartWeaponGlow(false, generation, 1.f, .08f, .18f, 8.f);
			feedback->BeginWeaponGlowTransfer(f.LastPacket.ResultSerial, 19);
			reaction->Complete();
			TestTrue(TEXT("Counter handoff releases body owner"), feedback->BodyEnvelopeState.bReleased);
			TestFalse(TEXT("Counter handoff preserves weapon independently"), feedback->WeaponEnvelopeState.bReleased);
			feedback->FinishWeaponGlowTransfer(19);
		}
		else if (scenario == 4)
		{
			f.References.HealthComponent->TryKill();
			feedback->TickComponent(0.f, LEVELTICK_All, nullptr);
			TestFalse(TEXT("Death clears body immediately"), feedback->BodyEnvelopeState.bRunning);
			TestNull(TEXT("Death restores mesh overlay"), f.Player->GetMesh()->GetOverlayMaterial());
		}
		else
		{
			// The isolated fixture does not begin the world; establish the native component lifecycle first.
			if (!feedback->IsRegistered()) feedback->RegisterComponent();
			feedback->RegisterAllComponentTickFunctions(true);
			feedback->BeginPlay();
			feedback->EndPlay(EEndPlayReason::Destroyed);
			TestFalse(TEXT("EndPlay clears body"), feedback->BodyEnvelopeState.bRunning);
			TestEqual(TEXT("EndPlay clears body watchdog"), feedback->BodySafetyDeadline, 0.);
			TestNull(TEXT("EndPlay restores mesh overlay"), f.Player->GetMesh()->GetOverlayMaterial());
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FComboCancelRangesTest, "Portfolio.Combat.ComboCancel.Ranges",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FComboCancelRangesTest::RunTest(const FString&)
{
	using namespace CombatDodgeTest;
	FEditorScriptExecutionGuard scriptExecutionGuard;
	FFixture f;
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
	auto* defaults = f.PlayerDefaults->GetActionComp();
	if (!TestNotNull(TEXT("Authored actions"), defaults)) return false;

	// Play the fixture montage while retaining the saved keys, executors and cancel ranges.
	auto& rows = Field<TArray<FActionData>>(f.Actions, TEXT("ActionDatas"));
	rows = Field<TArray<FActionData>>(defaults, TEXT("ActionDatas"));
	for (FActionData& row : rows)
	{
		row.Montage = f.Montage;
		row.StartSectionName = NAME_None;
	}
	f.Player->DispatchBeginPlay();
	Field<EWeaponType>(f.References.WeaponComponent, TEXT("CurrentWeaponType")) = EWeaponType::Sword;

	FActorSpawnParameters spawn;
	spawn.bDeferConstruction = true;
	auto* weapon = f.World->SpawnActor<ACWeaponActor>(spawn);
	weapon->PivotSocketName = NAME_None;
	weapon->FinishSpawning(FTransform::Identity);
	weapon->SetOwner(f.Player);
	weapon->InitializeReferences(f.References);
	Field<ACWeaponActor*>(f.References.WeaponComponent, TEXT("WeaponActor")) = weapon;

	// Montage positions are floats. A saved double boundary can fall between adjacent positions.
	const auto firstAtOrAbove = [](double InTime)
	{
		const float nearest = static_cast<float>(InTime);
		return nearest < InTime ? std::nextafter(nearest, std::numeric_limits<float>::infinity()) : nearest;
	};
	FExecutionInterventionQuery query;
	query.StopReason = EExecutionStopReason::Interrupted;
	query.ActivePart.bIsValid = true;
	query.ActivePart.ParticipantDomain = EExecutionDomain::Action;
	query.IncomingPart.bIsValid = true;
	query.IncomingPart.ParticipantDomain = EExecutionDomain::Action;
	const FActionDataKey keys[] = {
		{ EActionType::Dodge, 0 }, { EActionType::Guard, GetGuardActionPhaseIndex(EGuardActionPhase::In) },
		{ EActionType::Triplet, 0 }, { EActionType::Slash, 0 }, { EActionType::Shockwave, 0 }, { EActionType::ShieldBreaker, 0 }
	};
	for (int32 index = 0; index < 4; ++index)
	{
		FActionExecutionContext authored;
		if (!TestTrue(TEXT("Authored combo step"), f.Actions->FindPreparedActionContext({ EActionType::ComboAttack, index }, authored))) return false;
		const FVector2D& defense = authored.ActionData.DefenseCancelRecoveryRange;
		const FVector2D& beta = authored.ActionData.BetaCancelRecoveryRange;
		if (!TestTrue(TEXT("Both Stellar ranges configured"), defense.Y > defense.X && beta.Y > beta.X)) return false;

		enum class ERangeCase { Authored, DefenseOff, BetaOff, Disjoint };
		for (const auto mode : { ERangeCase::Authored, ERangeCase::DefenseOff, ERangeCase::BetaOff, ERangeCase::Disjoint })
		{
			FActionExecutionResult start = f.MakeStart();
			start.ResolvedContext = authored;
			start.ResolvedContext.ActionRequestSerial = 100 + index * 4 + static_cast<int32>(mode);
			FActionData& data = start.ResolvedContext.ActionData;
			if (mode == ERangeCase::DefenseOff) data.DefenseCancelRecoveryRange = FVector2D::ZeroVector;
			if (mode == ERangeCase::BetaOff) data.BetaCancelRecoveryRange = FVector2D::ZeroVector;
			if (mode == ERangeCase::Disjoint)
			{
				data.DefenseCancelRecoveryRange = FVector2D(.25, .50);
				data.BetaCancelRecoveryRange = FVector2D(.625, .875);
			}
			if (!TestTrue(TEXT("Combo active"), f.Actions->ApplyActionDecision(start))) return false;

			query.ActivePart.ActionContext = start.ResolvedContext;
			auto* combo = Cast<UCAction_ComboAttack>(authored.ActionExecutor);
			if (!TestNotNull(TEXT("Combo executor"), combo)) return false;
			auto* instance = f.Player->GetMesh()->GetAnimInstance()->GetMontageInstanceForID(combo->GetActiveMontageInstanceId());
			if (!TestNotNull(TEXT("Active combo montage"), instance)) return false;

			for (const FActionDataKey& key : keys)
			{
				if (!TestTrue(TEXT("Incoming action"), f.Actions->FindPreparedActionContext(key, query.IncomingPart.ActionContext))) return false;
				const bool bDefense = key.ActionType == EActionType::Guard || key.ActionType == EActionType::Dodge;
				const bool bEnabled = mode != (bDefense ? ERangeCase::DefenseOff : ERangeCase::BetaOff);
				const FActionData& ranges = bEnabled ? data : authored.ActionData;
				const FVector2D& range = bDefense ? ranges.DefenseCancelRecoveryRange : ranges.BetaCancelRecoveryRange;
				const float begin = firstAtOrAbove(range.X);
				const float end = firstAtOrAbove(range.Y);
				const FString label = FString::Printf(TEXT("Step %d %s mode=%d"), index + 1,
					*UEnum::GetValueAsString(key.ActionType), static_cast<int32>(mode));

				instance->SetPosition(std::nextafter(begin, -1.f));
				TestFalse(label + TEXT(" before start"), combo->AllowIntervention(query));
				instance->SetPosition(begin);
				TestEqual(label + TEXT(" start"), combo->AllowIntervention(query), bEnabled);
				Field<bool>(weapon, TEXT("bHitWindowOpened")) = true;
				TestFalse(label + TEXT(" hit window overrides recovery"), combo->AllowIntervention(query));
				Field<bool>(weapon, TEXT("bHitWindowOpened")) = false;
				instance->SetPosition(std::nextafter(end, -1.f));
				TestEqual(label + TEXT(" before end"), combo->AllowIntervention(query), bEnabled);
				instance->SetPosition(end);
				TestFalse(label + TEXT(" end"), combo->AllowIntervention(query));
			}
			f.Actions->CancelActiveActionForSystem();
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FComboBetaRewardTest, "Portfolio.Combat.Resource.ComboBetaReward",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FComboBetaRewardTest::RunTest(const FString&)
{
	using namespace CombatDodgeTest;
	FEditorScriptExecutionGuard scriptExecutionGuard;

	for (int32 finisherReward : { 0, 100 })
	{
		FFixture f;
		if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
		Field<int32>(f.Player, TEXT("MaxBetaEnergy")) = 1200;
		Field<int32>(f.Player, TEXT("BetaEnergyPerBasicHit")) = 50;
		Field<int32>(f.Player, TEXT("BetaEnergyPerComboFinisher")) = finisherReward;
		f.Player->DispatchBeginPlay();

		auto& committed = f.References.CombatSignalSourceComponent->OnDamageCommitted;
		FDamageSpecKey key;
		key.WeaponType = EWeaponType::Sword;
		key.ActionType = EActionType::Slash;
		key.ActionIndex = 0;
		committed.Broadcast(key, 1, 1);
		TestEqual(TEXT("A skill cannot claim a combo reward"), f.Player->GetCurrentBetaEnergy(), 0);

		key.ActionType = EActionType::ComboAttack;
		const int32 expectedTotals[] = { 50, 100, 150, finisherReward == 100 ? 250 : 200 };
		for (int32 index = 0; index < 4; ++index)
		{
			key.ActionIndex = index;
			const uint64 generation = index + 1;
			committed.Broadcast(key, 3, generation);
			committed.Broadcast(key, 4, generation);

			TestEqual(FString::Printf(TEXT("One reward at step %d with finisher %d"), index + 1, finisherReward),
				f.Player->GetCurrentBetaEnergy(), expectedTotals[index]);
		}

		f.Player->PrepareTrainingEnergy(0, 0);
		key.ActionIndex = 0;
		committed.Broadcast(key, 2, 0);
		TestEqual(TEXT("Missing generation cannot grant BE"), f.Player->GetCurrentBetaEnergy(), 0);
		committed.Broadcast(key, 5, 1);
		TestEqual(TEXT("Late damage from a previous step is ignored"), f.Player->GetCurrentBetaEnergy(), 0);
		committed.Broadcast(key, 5, 5);
		TestEqual(TEXT("A new opening step can grant BE again"), f.Player->GetCurrentBetaEnergy(), 50);

		f.Player->PrepareTrainingEnergy(1200, 0);
		committed.Broadcast(key, 6, 6);
		f.Player->PrepareTrainingEnergy(800, 0);
		committed.Broadcast(key, 7, 6);
		TestEqual(TEXT("A hit at capacity still claims the step"), f.Player->GetCurrentBetaEnergy(), 800);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatBetaResourceTest, "Portfolio.Combat.Resource.BetaLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatBetaResourceTest::RunTest(const FString&)
{
	using namespace CombatDodgeTest;
	FEditorScriptExecutionGuard scriptExecutionGuard;
	FFixture f;
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
	Field<int32>(f.Player, TEXT("MaxBetaEnergy")) = 1200;
	Field<int32>(f.Player, TEXT("BetaEnergyPerBasicHit")) = 50;
	Field<int32>(f.Player, TEXT("TripletBetaEnergyCost")) = 400;
	f.Player->DispatchBeginPlay();

	UCCombatResourceComponent* resources = f.Player->GetCombatResourceComp();
	if (!TestNotNull(TEXT("Player resources"), resources)) return false;
	auto* presenter = NewObject<UCCombatHUDPresenterComponent>(f.Controller);
	presenter->SetControlledPlayer(f.Player);
	presenter->SetControlledPlayer(f.Player);
	auto& changed = resources->OnBetaEnergyValuesChanged;
	int32 notifications = 0;
	const FDelegateHandle handle = changed.AddLambda([&notifications]() { ++notifications; });
	const auto checkValues = [&](int32 InBalance, int32 InNotifications)
	{
		TestEqual(TEXT("Player balance"), f.Player->GetCurrentBetaEnergy(), InBalance);
		TestEqual(TEXT("Displayed BE"), presenter->GetViewData().PlayerBetaEnergy.Current, static_cast<float>(InBalance));
		TestEqual(TEXT("BE notifications"), notifications, InNotifications);
	};

	checkValues(0, 0);
	TestEqual(TEXT("Displayed capacity"), presenter->GetViewData().PlayerBetaEnergy.Maximum, 1200.f);
	f.Player->PrepareTrainingEnergy(399, 0);
	TestFalse(TEXT("Insufficient BE"), f.Player->TrySpendBetaEnergy(EActionType::Triplet, 1));
	checkValues(399, 1);
	f.Player->PrepareTrainingEnergy(400, 0);
	TestTrue(TEXT("Affordable on HUD"), presenter->GetViewData().Actions.Triplet.bCanAfford);
	checkValues(400, 2);
	TestTrue(TEXT("Spend at the exact cost"), f.Player->TrySpendBetaEnergy(EActionType::Triplet, 2));
	TestFalse(TEXT("No second spend without BE"), f.Player->TrySpendBetaEnergy(EActionType::Triplet, 3));
	TestFalse(TEXT("Spent on HUD"), presenter->GetViewData().Actions.Triplet.bCanAfford);
	checkValues(0, 3);

	f.Player->PrepareTrainingEnergy(1190, 0);
	resources->InitializeReferences(f.References);
	resources->InitializeReferences(f.References);
	checkValues(1190, 4);
	f.Player->PrepareTrainingEnergy(1190, 0);
	TestEqual(TEXT("No duplicate on identical setup"), notifications, 4);

	FDamageSpecKey key;
	key.WeaponType = EWeaponType::Sword;
	key.ActionType = EActionType::ComboAttack;
	key.ActionIndex = 0;
	f.References.CombatSignalSourceComponent->OnDamageCommitted.Broadcast(key, 4, 1);
	f.References.CombatSignalSourceComponent->OnDamageCommitted.Broadcast(key, 5, 2);
	checkValues(1200, 5);
	TestEqual(TEXT("One HUD binding"), changed.RemoveAll(presenter), 1);
	presenter->SetControlledPlayer(f.Player);

	f.Player->PrepareTrainingEnergy(600, 0);
	f.References.HealthComponent->CommitSeparatedCombatDamage(1000.f, 1000.f);
	TestTrue(TEXT("Dead"), f.References.HealthComponent->IsDead());
	f.References.CombatSignalSourceComponent->OnDamageCommitted.Broadcast(key, 6, 3);
	TestFalse(TEXT("No spending on death"), f.Player->TrySpendBetaEnergy(EActionType::Triplet, 7));
	checkValues(600, 6);

	ACPlayer* next = f.World->SpawnActor<ACPlayer>(FVector(2000.f, 0.f, 0.f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Replacement player"), next))
	{
		changed.Remove(handle);
		return false;
	}
	Field<int32>(next, TEXT("MaxBetaEnergy")) = 1200;
	next->GetHealthComp()->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::ClampCurrent);
	FCharacterComponentReferences nextReferences;
	nextReferences.OwnerCharacter = next;
	nextReferences.HealthComponent = next->GetHealthComp();
	next->GetCombatResourceComp()->InitializeReferences(nextReferences);
	presenter->SetControlledPlayer(next);
	TestFalse(TEXT("Old HUD binding removed"), changed.IsBoundToObject(presenter));
	TestEqual(TEXT("Fresh pawn"), next->GetCurrentBetaEnergy(), 0);
	TestEqual(TEXT("HUD on replacement"), presenter->GetViewData().PlayerBetaEnergy.Current, 0.f);
	next->PrepareTrainingEnergy(1500, 0);
	TestEqual(TEXT("Training clamps to maximum"), presenter->GetViewData().PlayerBetaEnergy.Current, 1200.f);
	next->PrepareTrainingEnergy(-50, 0);
	TestEqual(TEXT("Training clamps to zero"), presenter->GetViewData().PlayerBetaEnergy.Current, 0.f);
	presenter->SetControlledPlayer(nullptr);
	TestFalse(TEXT("Detached HUD"), presenter->GetViewData().bHasPlayer);
	changed.Remove(handle);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOverdriveStartTest, "Portfolio.Combat.TimedEffect.OverdriveStart",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOverdriveStartTest::RunTest(const FString&)
{
	using namespace CombatDodgeTest;
	FEditorScriptExecutionGuard scriptExecutionGuard;
	FFixture f;
	if (!TestNotNull(TEXT("Playback fixture"), f.Montage)) return false;

	Field<int32>(f.Player, TEXT("MaxBurstGauge")) = 1200;
	f.Player->DispatchBeginPlay();
	Field<EWeaponType>(f.References.WeaponComponent, TEXT("CurrentWeaponType")) = EWeaponType::Sword;
	auto* overdrive = NewObject<UCAction_Overdrive>(f.Actions);
	overdrive->InitializeReferences(f.References);

	// Drive the apply stage directly, including requests whose eligibility changed after selection.
	const auto start = [&](uint32 InSerial)
	{
		FActionExecutionResult result = f.MakeStart();
		auto& context = result.ResolvedContext;
		context.ActionDataKey.ActionType = EActionType::Overdrive;
		context.ActionExecutor = overdrive;
		context.ActionRequestSerial = InSerial;
		context.ActionData.ActionDataKey = context.ActionDataKey;
		context.ActionData.ActionExecutorKey = overdrive->GetClass();
		return f.Actions->ApplyActionDecision(result);
	};

	f.Player->PrepareTrainingEnergy(0, 600);
	auto* mesh = f.Player->GetMesh();
	mesh->SetAnimInstanceClass(nullptr);
	TestFalse(TEXT("Missing playback rejects the start"), start(71));
	TestFalse(TEXT("Playback failure clears the action"), f.Actions->IsActive());
	TestEqual(TEXT("No cost before playback"), f.Player->GetCurrentBurstGauge(), 600);
	TestEqual(TEXT("No effect before playback"), f.Player->GetOverdriveSecondsRemaining(), 0.f);
	mesh->SetAnimInstanceClass(UCMontageProbeAnimInstance::StaticClass());
	mesh->InitAnim(true);

	f.Player->PrepareTrainingEnergy(0, 599);
	TestFalse(TEXT("Recheck BU at commit"), start(72));
	TestFalse(TEXT("Commit failure clears the action"), f.Actions->IsActive());
	TestEqual(TEXT("Failed commit preserves BU"), f.Player->GetCurrentBurstGauge(), 599);
	TestEqual(TEXT("Failed commit has no effect"), f.Player->GetOutgoingHPDamageMultiplier(), 1.f);
	f.Actions->CancelActiveActionForSystem();

	f.Player->PrepareTrainingEnergy(0, 1200);
	int32 charges = 0;
	auto& changed = f.Player->GetCombatResourceComp()->OnBurstGaugeValuesChanged;
	const FDelegateHandle handle = changed.AddLambda([&]()
	{
		++charges;
		TestEqual(TEXT("Cost visible to listener"), f.Player->GetCurrentBurstGauge(), 600);
		TestEqual(TEXT("Boost visible to listener"), f.Player->GetOutgoingHPDamageMultiplier(), 1.25f);
		TestEqual(TEXT("Listener sees current cast"), f.Actions->GetActiveActionRequestSerial(), 73u);
		TestFalse(TEXT("No recursive charge"), f.Player->TryActivateOverdrive(73));
	});
	const bool bStarted = start(73);
	changed.Remove(handle);
	if (!TestTrue(TEXT("Start without activation notify"), bStarted)) return false;
	TestEqual(TEXT("One charge before start returns"), charges, 1);
	TestEqual(TEXT("Cast starts boosted"), f.Player->GetOutgoingHPDamageMultiplier(), 1.25f);
	TestEqual(TEXT("Full time during cast"), f.Player->GetOverdriveSecondsRemaining(), 14.f);
	TestTrue(TEXT("Interrupt immediately"), f.Actions->CancelActiveActionForSystem());
	TestEqual(TEXT("Interruption retains full duration"), f.Player->GetOverdriveSecondsRemaining(), 14.f);
	TestFalse(TEXT("No second cast during countdown"), start(74));
	TestEqual(TEXT("No second expense"), f.Player->GetCurrentBurstGauge(), 600);
	TestEqual(TEXT("Blocked cast preserves bonus"), f.Player->GetBasicAttackSpeedMultiplier(), 1.10f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatBurstResourceTest, "Portfolio.Combat.Resource.BurstLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatBurstResourceTest::RunTest(const FString&)
{
	using namespace CombatDodgeTest;
	FEditorScriptExecutionGuard scriptExecutionGuard;
	FFixture f;
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
	Field<int32>(f.Player, TEXT("MaxBetaEnergy")) = 1200;
	Field<int32>(f.Player, TEXT("MaxBurstGauge")) = 1200;
	Field<int32>(f.Player, TEXT("BurstGaugePerPerfectDodge")) = 200;
	Field<int32>(f.Player, TEXT("CounterAttackBurstCost")) = 600;
	Field<int32>(f.Player, TEXT("OverdriveBurstCost")) = 600;
	f.Player->DispatchBeginPlay();

	auto* resources = f.Player->GetCombatResourceComp();
	if (!TestNotNull(TEXT("Player resources"), resources)) return false;
	auto* presenter = NewObject<UCCombatHUDPresenterComponent>(f.Controller);
	presenter->SetControlledPlayer(f.Player);
	presenter->SetControlledPlayer(f.Player);
	auto& changed = resources->OnBurstGaugeValuesChanged;
	int32 notifications = 0;
	const FDelegateHandle handle = changed.AddLambda([&notifications]() { ++notifications; });
	const auto checkValues = [&](int32 InBalance, int32 InNotifications)
	{
		TestEqual(TEXT("Player BU"), f.Player->GetCurrentBurstGauge(), InBalance);
		TestEqual(TEXT("Displayed BU"), presenter->GetViewData().PlayerBurstGauge.Current, static_cast<float>(InBalance));
		TestEqual(TEXT("BU notifications"), notifications, InNotifications);
	};

	checkValues(0, 0);
	TestEqual(TEXT("Displayed BU capacity"), presenter->GetViewData().PlayerBurstGauge.Maximum, 1200.f);
	int32 burstSeenOnBetaChange = -1;
	const FDelegateHandle betaHandle = resources->OnBetaEnergyValuesChanged.AddLambda([&]()
	{
		burstSeenOnBetaChange = f.Player->GetCurrentBurstGauge();
	});
	f.Player->PrepareTrainingEnergy(400, 599);
	resources->OnBetaEnergyValuesChanged.Remove(betaHandle);
	TestEqual(TEXT("Both training balances ready on first notification"), burstSeenOnBetaChange, 599);
	TestFalse(TEXT("599 rejects counter"), f.Player->CanAffordCounterAttack());
	TestFalse(TEXT("599 rejects activation"), f.Player->TryActivateOverdrive(1));
	checkValues(599, 1);

	FCombatSignalTargetPacket packet;
	packet.ResultSerial = 1;
	packet.Context.TargetActor = f.Player;
	packet.Result.DefenseOutcome = EDamageDefenseOutcome::PerfectDodge;
	packet.Result.bAccepted = false;
	f.Target->OnCombatSignalTargetAccepted.Broadcast(packet);
	checkValues(599, 1);
	packet.Result.bAccepted = true;
	f.Target->OnCombatSignalTargetAccepted.Broadcast(packet);
	checkValues(799, 2);
	f.Player->PrepareTrainingEnergy(0, 1190);
	packet.ResultSerial = 2;
	f.Target->OnCombatSignalTargetAccepted.Broadcast(packet);
	packet.ResultSerial = 3;
	f.Target->OnCombatSignalTargetAccepted.Broadcast(packet);
	checkValues(1200, 4);

	resources->InitializeReferences(f.References);
	resources->InitializeReferences(f.References);
	TestFalse(TEXT("Zero request rejected"), f.Player->TryActivateOverdrive(0));
	checkValues(1200, 4);
	TestTrue(TEXT("Activation consumes 600"), f.Player->TryActivateOverdrive(2));
	TestFalse(TEXT("Repeated activation rejected with enough BU"), f.Player->TryActivateOverdrive(2));
	TestTrue(TEXT("600 permits counter cost"), f.Player->CanAffordCounterAttack());
	checkValues(600, 5);
	f.Player->PrepareTrainingEnergy(100, 600);
	checkValues(600, 5);
	TestEqual(TEXT("One BU HUD binding"), changed.RemoveAll(presenter), 1);
	presenter->SetControlledPlayer(f.Player);

	f.References.HealthComponent->CommitSeparatedCombatDamage(1000.f, 1000.f);
	TestTrue(TEXT("Dead"), f.References.HealthComponent->IsDead());
	packet.ResultSerial = 4;
	f.Target->OnCombatSignalTargetAccepted.Broadcast(packet);
	TestFalse(TEXT("Cannot spend on death"), f.Player->TryActivateOverdrive(3));
	checkValues(600, 5);
	changed.Remove(handle);

	ACPlayer* next = f.World->SpawnActor<ACPlayer>(FVector(2000.f, 0.f, 0.f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Replacement player"), next)) return false;
	Field<int32>(next, TEXT("MaxBurstGauge")) = 1200;
	next->GetHealthComp()->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::ClampCurrent);
	FCharacterComponentReferences nextReferences;
	nextReferences.OwnerCharacter = next;
	nextReferences.HealthComponent = next->GetHealthComp();
	next->GetCombatResourceComp()->InitializeReferences(nextReferences);
	presenter->SetControlledPlayer(next);
	TestFalse(TEXT("Old BU HUD binding removed"), changed.IsBoundToObject(presenter));
	TestEqual(TEXT("Fresh BU"), presenter->GetViewData().PlayerBurstGauge.Current, 0.f);
	next->PrepareTrainingEnergy(0, 1400);
	TestEqual(TEXT("Training clamps BU to maximum"), presenter->GetViewData().PlayerBurstGauge.Current, 1200.f);
	next->PrepareTrainingEnergy(0, -1);
	TestEqual(TEXT("Training clamps BU to zero"), presenter->GetViewData().PlayerBurstGauge.Current, 0.f);
	presenter->SetControlledPlayer(nullptr);
	TestFalse(TEXT("Detached BU HUD"), next->GetCombatResourceComp()->OnBurstGaugeValuesChanged.IsBoundToObject(presenter));
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGuardOutNotifyOwnershipTest, "Portfolio.Combat.Guard.OutNotifyOwnership",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FGuardOutNotifyOwnershipTest::RunTest(const FString& Parameters)
{
	using namespace CombatDodgeTest;
	FEditorScriptExecutionGuard scriptExecutionGuard;
	ACPlayer* defaults = CombatTestMeshes::StellarDefaults();
	if (!TestNotNull(TEXT("Main Stellar defaults"), defaults)) return false;
	FFixture f(defaults);
	if (!TestNotNull(TEXT("Fixture montage"), f.Montage)) return false;
	auto* source = defaults->GetActionComp();
	if (!TestNotNull(TEXT("Authored guard actions"), source)) return false;

	f.Player->DispatchBeginPlay();
	Field<EWeaponType>(f.References.WeaponComponent, TEXT("CurrentWeaponType")) = EWeaponType::Sword;
	f.References.ActionOrchestratorComponent->InitializeReferences(f.References);
	f.References.ObservableOverlayComponent->InitializeReferences(f.References);

	auto& actions = Field<TMap<FActionDataKey, FActionData>>(f.Actions, TEXT("ActionDataMap"));
	UAnimMontage* guardOut = nullptr;
	UAnimMontage* dodgeMontage = nullptr;
	for (const FActionData& data : Field<TArray<FActionData>>(source, TEXT("ActionDatas")))
	{
		if (data.ActionDataKey.ActionType == EActionType::Dodge && data.ActionDataKey.ActionIndex == 0)
			dodgeMontage = data.Montage;
		if (data.ActionDataKey.ActionType != EActionType::Guard) continue;
		actions.Add(data.ActionDataKey, data);
		if (ResolveGuardActionPhase(data.ActionDataKey) == EGuardActionPhase::Out)
			guardOut = data.Montage;
	}
	if (!TestNotNull(TEXT("Guard Out montage"), guardOut)) return false;

	const FAnimNotifyEvent* allow = nullptr;
	const FAnimNotifyEvent* complete = nullptr;
	for (const FAnimNotifyEvent& event : guardOut->Notifies)
	{
		if (!event.Notify) continue;
		if (event.Notify->IsA<UCAnimNotify_AllowGuardStart>()) allow = &event;
		if (event.Notify->IsA<UCAnimNotify_CompleteAction>()) complete = &event;
	}
	if (!TestNotNull(TEXT("AllowGuardStart"), allow) || !TestNotNull(TEXT("CompleteAction"), complete)) return false;

	auto deliver = [&](const FAnimNotifyEvent& InEvent, TOptional<int32> InInstance)
	{
		FAnimNotifyEventReference reference(&InEvent, guardOut);
		if (InInstance.IsSet())
			reference.AddContextData<UE::Anim::FAnimNotifyMontageInstanceContext>(InInstance.GetValue());
		InEvent.Notify->Notify(f.Player->GetMesh(), guardOut, reference);
	};
	auto release = [&]()
	{
		UCAction* guard = f.Actions->GetActiveActionExecutor();
		if (!IsValid(guard)) return false;
		guard->Complete();
		return f.Player->HandleCombatAction(ECombatActionIntent::Guard, EActionIntentEvent::Completed).IsAccepted()
			&& f.Actions->GetActiveActionIndex() == GetGuardActionPhaseIndex(EGuardActionPhase::Out);
	};

	if (!TestTrue(TEXT("Guard In starts"), f.Player->HandleCombatAction(ECombatActionIntent::Guard).IsAccepted())) return false;
	if (!TestTrue(TEXT("First release"), release())) return false;
	UCAction* executor = f.Actions->GetActiveActionExecutor();
	if (!TestNotNull(TEXT("Guard executor"), executor)) return false;
	const int32 first = executor->GetActiveMontageInstanceId();
	deliver(*allow, first);
	TestTrue(TEXT("Current Out unlocks re-entry"), f.Defense->CanStartGuard());
	if (!TestTrue(TEXT("Guard In replaces unlocked Out"), f.Player->HandleCombatAction(ECombatActionIntent::Guard).IsAccepted())) return false;
	const uint64 guardInGeneration = f.Actions->GetActiveActionGeneration();
	deliver(*allow, first);
	TestFalse(TEXT("Old unlock cannot affect Guard In"), f.Defense->CanStartGuard());

	deliver(*complete, first);
	TestTrue(TEXT("Old completion cannot end Guard In"), f.Actions->IsCurrentActionExecution(executor, guardInGeneration));

	// Give each invalid sender its own locked Out, even when a previous delivery failed.
	for (TOptional<int32> sender : { TOptional<int32>(first), TOptional<int32>(), TOptional<int32>(INDEX_NONE) })
	{
		if (!TestTrue(TEXT("Release the new guard"), release())) return false;
		const int32 current = executor->GetActiveMontageInstanceId();
		const uint64 generation = f.Actions->GetActiveActionGeneration();
		if (!TestTrue(TEXT("New playback starts locked"), executor == f.Actions->GetActiveActionExecutor()
			&& current != INDEX_NONE && current != first && !f.Defense->CanStartGuard())) return false;

		const FString label = sender.IsSet() ? FString::FromInt(sender.GetValue()) : TEXT("missing");
		deliver(*allow, sender);
		TestFalse(FString::Printf(TEXT("Sender %s cannot unlock the next Out"), *label), f.Defense->CanStartGuard());
		deliver(*complete, sender);
		TestTrue(FString::Printf(TEXT("Sender %s cannot end the next Out"), *label),
			f.Actions->IsCurrentActionExecution(executor, generation));
		TestFalse(TEXT("A rejected sender leaves intent and windows closed"),
			f.Defense->WantsGuarding() || f.Defense->HasGuardOverlay());

		if (f.Actions->IsCurrentActionExecution(executor, generation))
		{
			const int32 energy = f.Player->GetCurrentBetaEnergy();
			deliver(*allow, current);
			deliver(*allow, current);
			TestEqual(TEXT("Unlock grants no parry energy"), f.Player->GetCurrentBetaEnergy(), energy);
			TestTrue(TEXT("Duplicate valid unlock only opens the gate"), f.Defense->CanStartGuard()
				&& !f.Defense->CanParry() && !f.Defense->CanGuard() && f.Actions->IsCurrentActionExecution(executor, generation));
			deliver(*complete, current);
			deliver(*complete, current);
		}
		TestFalse(TEXT("Completion ends Out"), f.Actions->IsActive());
		TestTrue(TEXT("Completion leaves guard released"), f.Defense->CanStartGuard() && !f.Defense->HasGuardOverlay());
		if (!TestTrue(TEXT("New guard after completion"), f.Player->HandleCombatAction(ECombatActionIntent::Guard).IsAccepted())) return false;
	}

	if (!TestTrue(TEXT("Release before replacement"), release())) return false;
	const int32 last = executor->GetActiveMontageInstanceId();
	deliver(*allow, last);
	ACActionFacingCharacterProbe* probe = CastChecked<ACActionFacingCharacterProbe>(f.Player);
	f.Actions->OnActionTypeChanged.AddDynamic(probe, &ACActionFacingCharacterProbe::RestartGuardOnExit);
	deliver(*complete, last);
	f.Actions->OnActionTypeChanged.RemoveDynamic(probe, &ACActionFacingCharacterProbe::RestartGuardOnExit);
	TestTrue(TEXT("Exit callback starts Guard In"), f.Actions->GetActiveActionType() == EActionType::Guard
		&& f.Actions->GetActiveActionIndex() == GetGuardActionPhaseIndex(EGuardActionPhase::In));
	TestTrue(TEXT("Old completion preserves the replacement's lock, pose and parry window"),
		!f.Defense->CanStartGuard() && f.Defense->IsGuardingPose() && f.Defense->CanParry());

	if (!TestTrue(TEXT("Release before death"), release())) return false;
	const int32 interrupted = executor->GetActiveMontageInstanceId();
	f.References.HealthComponent->TryKill();
	deliver(*allow, interrupted);
	deliver(*complete, interrupted);
	TestFalse(TEXT("Late notifications after death cannot restore guard"), f.Defense->HasGuardRuntimeState());
	TestFalse(TEXT("Death stops Out"), f.Actions->IsActive());

	f.References.HealthComponent->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::FillToMax);
	if (!TestNotNull(TEXT("Stellar dodge montage"), dodgeMontage)) return false;
	f.Montage = dodgeMontage;
	if (!TestTrue(TEXT("Dodge after health reset"), f.Actions->ApplyActionDecision(f.MakeStart()))) return false;
	const uint64 dodgeGeneration = f.Actions->GetActiveActionGeneration();
	deliver(*allow, interrupted);
	deliver(*complete, interrupted);
	TestTrue(TEXT("A late Out cannot end a different action"), f.Actions->IsCurrentActionExecution(f.Dodge, dodgeGeneration));
	TestFalse(TEXT("A late Out cannot change guard state during dodge"), f.Defense->HasGuardRuntimeState());
	return true;
}

#endif
