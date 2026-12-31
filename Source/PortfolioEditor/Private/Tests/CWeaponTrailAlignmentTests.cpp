#include "Misc/AutomationTest.h"
#include "Tests/CCombatTestMeshes.h"
#include "Component/CWeaponTrailComponent.h"
#include "DataAsset/CWeaponTrailDataAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GameFramework/Actor.h"
#include "Weapon/CWeaponActor.h"
#include "Type/CActionFeedbackTypes.h"
#include "UObject/UnrealType.h"
#include "Misc/App.h"
#include "NiagaraEmitterInstance.h"
#include "NiagaraSystem.h"
#include "NiagaraSystemInstanceController.h"
#include "RHI.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponTrailSocketAttachmentTest, "Portfolio.Weapon.Trail.SocketAttachment",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FWeaponTrailSocketAttachmentTest::RunTest(const FString& Parameters)
{
	auto* weaponClass = CombatTestMeshes::WeaponClass(CombatTestMeshes::StellarDefaults());
	if (!TestNotNull(TEXT("Sci-fi sword BP"), weaponClass)) return false;
	auto* defaults = weaponClass->GetDefaultObject<ACWeaponActor>();
	auto* component = defaults->GetWeaponMeshComponent();
	auto* sword = component ? component->GetSkeletalMeshAsset() : nullptr;
	const auto* dataProperty = FindFProperty<FObjectPropertyBase>(weaponClass, TEXT("WeaponTrailDataAsset"));
	if (!TestNotNull(TEXT("Sword mesh"), sword) || !TestNotNull(TEXT("Trail data property"), dataProperty)) return false;
	auto* asset = Cast<UWeaponTrailDataAsset>(dataProperty->GetObjectPropertyValue_InContainer(defaults));
	if (!TestNotNull(TEXT("Sword trail data"), asset)) return false;
	AddInfo(FString::Printf(TEXT("Sword mesh=%s trail=%s"), *GetNameSafe(sword), *GetNameSafe(asset)));
	const auto* definition = asset->FindTrailDefinition(TEXT("CounterRush_Trail"));
	if (!TestNotNull(TEXT("Counter entry"), definition)) return false;
	TestFalse(TEXT("Default is legacy"), FWeaponTrailDefinition().bAttachToSocket);
	UWorld* world = UWorld::CreateWorld(EWorldType::Game, false);
	AActor* actor = world->SpawnActor<AActor>();
	auto* mesh = NewObject<USkeletalMeshComponent>(actor);
	actor->SetRootComponent(mesh);
	mesh->RegisterComponent();
	mesh->SetSkeletalMesh(sword);
	auto* trail = NewObject<UWeaponTrailComponent>(actor);
	trail->SetAutoActivate(false);
	trail->RegisterComponent();
	trail->ConfigureAttachment(mesh, *definition);
	trail->SetComponentTickEnabled(false);
	TestTrue(TEXT("Real socket resolves"), trail->IsTrailAttachmentValid());
	for (const float angle : {0.f, 90.f, 173.f})
	{
		mesh->SetWorldTransform(FTransform(FRotator(angle, angle * .3f, 30.f), FVector(angle, 20, 30), FVector(2.f)));
		// No trail update call: scene attachment must propagate with Niagara tick disabled.
		const FTransform expected = FTransform(definition->RelativeRotation, definition->RelativeLocation)
			* mesh->GetSocketTransform(definition->bAttachToSocket ? definition->AttachmentSocket : NAME_None);
		TestTrue(TEXT("Follows socket without Niagara Tick"), trail->GetComponentTransform().Equals(expected, .001));
	}
	FWeaponTrailDefinition offset = *definition;
	offset.RelativeLocation = FVector(1, 2, 3);
	offset.RelativeRotation = FRotator(10, 20, 30);
	trail->ConfigureAttachment(mesh, offset);
	mesh->AddWorldOffset(FVector(50, 30, 10));
	TestTrue(TEXT("Designer offsets follow attachment"), trail->GetComponentTransform().Equals(
		FTransform(offset.RelativeRotation, offset.RelativeLocation) * mesh->GetSocketTransform(offset.bAttachToSocket ? offset.AttachmentSocket : NAME_None), .001));
	FWeaponTrailDefinition missing = *definition;
	missing.bAttachToSocket = true;
	missing.AttachmentSocket = TEXT("MissingSocket");
	trail->ConfigureAttachment(mesh, missing);
	TestFalse(TEXT("Missing socket fails closed"), trail->IsTrailAttachmentValid());
	missing.AttachmentSocket = NAME_None;
	trail->ConfigureAttachment(mesh, missing);
	TestFalse(TEXT("Empty explicit socket fails closed"), trail->IsTrailAttachmentValid());
	trail->ConfigureAttachment(mesh, FWeaponTrailDefinition());
	mesh->AddWorldOffset(FVector(10, 0, 0));
	TestTrue(TEXT("Legacy attachment valid"), trail->IsTrailAttachmentValid());
	TestTrue(TEXT("Legacy follows mesh origin"), trail->GetComponentTransform().Equals(mesh->GetComponentTransform(), .001));
	world->DestroyWorld(false);
	return true;
}

namespace
{
	constexpr float TrailStepSeconds = 1.f / 60.f;

	bool HasTrailStopRequest(const UWeaponTrailComponent& InTrail)
	{
		const auto controller = InTrail.GetSystemInstanceController();
		if (!controller || !controller->IsValid()) return false;

		const auto requested = InTrail.GetRequestedExecutionState();
		return requested == ENiagaraExecutionState::Inactive || requested == ENiagaraExecutionState::Complete;
	}

	void CheckCpuTrailDrain(FAutomationTestBase& InOutTest, UWeaponTrailComponent& InTrail, const FString& InContext)
	{
		const auto controller = InTrail.GetSystemInstanceController();
		if (!InOutTest.TestTrue(InContext + TEXT(" initialized solo simulation"),
			controller && controller->IsValid() && controller->IsSolo())) return;

		auto countParticles = [&controller](int32& OutLive, int32& OutSpawned)
		{
			OutLive = 0;
			OutSpawned = 0;
			for (const auto& emitter : controller->GetSoloSystemInstance()->GetEmitters())
			{
				OutLive += emitter->GetNumParticles();
				OutSpawned += emitter->GetTotalSpawnedParticles();
			}
		};

		int32 liveAtEnd;
		int32 spawnedAtEnd;
		countParticles(liveAtEnd, spawnedAtEnd);
		InOutTest.TestTrue(InContext + TEXT(" particles present at window end"), liveAtEnd > 0 && spawnedAtEnd > 0);

		constexpr int32 maxDrainSteps = 120;
		int32 steps = 0;
		while (!InTrail.IsComplete() && steps < maxDrainSteps)
		{
			InTrail.AdvanceSimulation(1, TrailStepSeconds);
			++steps;
		}

		if (!InOutTest.TestTrue(InContext + TEXT(" retained simulation"), controller->IsValid() && controller->IsSolo()
			&& controller == InTrail.GetSystemInstanceController())) return;

		int32 live;
		int32 spawned;
		countParticles(live, spawned);
		InOutTest.TestTrue(InContext + TEXT(" completed within two seconds"),
			InTrail.IsComplete() && InTrail.GetExecutionState() == ENiagaraExecutionState::Complete);
		InOutTest.TestEqual(InContext + TEXT(" remaining particles"), live, 0);
		InOutTest.TestEqual(InContext + TEXT(" no new emission during drain"), spawned, spawnedAtEnd);
		InOutTest.AddInfo(FString::Printf(TEXT("%s steps=%d live=%d->%d spawned=%d->%d"),
			*InContext, steps, liveAtEnd, live, spawnedAtEnd, spawned));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponTrailFeedbackLifecycleTest, "Portfolio.Weapon.Trail.FeedbackLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FWeaponTrailFeedbackLifecycleTest::RunTest(const FString& Parameters)
{
	auto* weaponClass = CombatTestMeshes::WeaponClass(CombatTestMeshes::StellarDefaults());
	if (!TestNotNull(TEXT("Actual weapon BP"), weaponClass)) return false;
	const auto* dataProperty = FindFProperty<FObjectPropertyBase>(weaponClass, TEXT("WeaponTrailDataAsset"));
	if (!TestNotNull(TEXT("Weapon trail data property"), dataProperty)) return false;
	const auto* data = Cast<UWeaponTrailDataAsset>(dataProperty->GetObjectPropertyValue_InContainer(weaponClass->GetDefaultObject()));
	if (!TestNotNull(TEXT("Configured weapon trail data"), data)) return false;

	// Keep the expected end policy independent of the data being tested.
	const TMap<FName, bool> expectedFinishOnEnd = {
		{ TEXT("ScifiSword_Trail"), false },
		{ TEXT("CounterRush_Trail"), false },
		{ TEXT("CounterAttackTrail"), false },
		{ TEXT("Overdrive_Trail"), false },
		{ TEXT("SlashChargeLeftArc"), true },
		{ TEXT("SlashOverheadRibbon"), true }
	};
	TestEqual(TEXT("Sword trail definition count"), data->TrailDefinitions.Num(), expectedFinishOnEnd.Num());

	const bool bSimulate = FApp::CanEverRender() && !GUsingNullRHI;
	if (!bSimulate) AddInfo(TEXT("Rendering unavailable. Only trail selection, visibility and teardown are checked."));

	int32 expectedCount = 0;
	TSet<FName> keys;
	for (const auto& definition : data->TrailDefinitions)
	{
		if (definition.TriggerKey.IsNone() || keys.Contains(definition.TriggerKey))
		{
			AddError(TEXT("Trail definitions require unique non-empty keys."));
			return false;
		}
		keys.Add(definition.TriggerKey);

		const FString key = definition.TriggerKey.ToString();
		const bool* expected = expectedFinishOnEnd.Find(definition.TriggerKey);
		if (!TestNotNull(key + TEXT(" has a known end policy"), expected)) return false;
		TestEqual(key + TEXT(" lets particles finish"), definition.bLetParticlesFinishOnWindowEnd, *expected);
		if (!TestTrue(key + TEXT(" has configured systems"), !definition.NiagaraSystems.IsEmpty())) return false;

		for (const auto& system : definition.NiagaraSystems)
		{
			if (!TestNotNull(TEXT("Configured Niagara system"), system.Get())) return false;
			if (bSimulate) system->WaitForCompilationComplete(true, false);
			++expectedCount;
		}
	}
	UWorld* world = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(world);
	auto* weapon = world->SpawnActor<ACWeaponActor>(weaponClass);
	weapon->DispatchBeginPlay();
	TArray<UWeaponTrailComponent*> trails;
	weapon->GetComponents(trails);
	TestEqual(TEXT("One component per configured system"), trails.Num(), expectedCount);
	for (auto* trail : trails)
	{
		TestFalse(TEXT("Starts hidden"), trail->IsVisible());
		if (bSimulate && trail->GetAsset() && !trail->GetAsset()->HasAnyGPUEmitters()) trail->SetForceSolo(true);
	}
	for (const auto& definition : data->TrailDefinitions)
	{
		const FString key = definition.TriggerKey.ToString();
		const bool bShouldFinish = expectedFinishOnEnd.FindChecked(definition.TriggerKey);
		FActionFeedbackRequest request;
		request.TriggerKey = definition.TriggerKey;
		request.ActionFeedbackMatchKey = definition.ActionFeedbackMatchKey;
		request.ActionFeedbackTiming = EActionFeedbackTiming::TriggerWindowBegin;
		TestTrue(key + TEXT(" accepts window begin"), weapon->HandleTrailFeedback(request));
		TArray<UWeaponTrailComponent*> active;
		for (auto* trail : trails)
		{
			if (trail->IsVisible()) active.Add(trail);
		}
		TestEqual(TEXT("Only requested definition's systems activate"), active.Num(), definition.NiagaraSystems.Num());
		for (auto* trail : active)
		{
			TestTrue(TEXT("Selected system belongs to requested definition"), definition.NiagaraSystems.Contains(trail->GetAsset()));
		}

		TestTrue(key + TEXT(" accepts repeated begin"), weapon->HandleTrailFeedback(request));
		TArray<UWeaponTrailComponent*> repeated;
		weapon->GetComponents(repeated);
		TestEqual(key + TEXT(" stable component count"), repeated.Num(), trails.Num());
		for (auto* trail : active)
		{
			TestTrue(key + TEXT(" repeated begin reuses selected component"), repeated.Contains(trail) && trail->IsVisible());
			trail->SetComponentTickEnabled(false);
		}
		weapon->SetActorLocationAndRotation(FVector(10, 40, 100), FRotator(40, 70, 10));
		for (auto* trail : active)
		{
			const FTransform expected = FTransform(definition.RelativeRotation, definition.RelativeLocation)
				* trail->GetAttachParent()->GetSocketTransform(definition.bAttachToSocket ? definition.AttachmentSocket : NAME_None);
			TestTrue(TEXT("Authored relative transform follows without Niagara tick"), trail->GetComponentTransform().Equals(expected, .001));
		}

		if (bSimulate)
		{
			for (auto* trail : active)
			{
				trail->SetComponentTickEnabled(true);
				trail->AdvanceSimulation(3, TrailStepSeconds);
				TestTrue(key + TEXT(" running before window end"), trail->IsActive() && !trail->IsComplete()
					&& trail->GetRequestedExecutionState() == ENiagaraExecutionState::Active);
			}
		}

		request.ActionFeedbackTiming = EActionFeedbackTiming::TriggerWindowEnd;
		TestTrue(key + TEXT(" accepts window end"), weapon->HandleTrailFeedback(request));
		for (auto* trail : trails)
		{
			const bool bSelected = active.Contains(trail);
			const FString context = key + TEXT(" / ") + trail->GetName() + TEXT(" / ") + GetNameSafe(trail->GetAsset());
			TestEqual(context + TEXT(" visibility after window end"), trail->IsVisible(), bSelected && bShouldFinish);
			if (!bSimulate || !bSelected || !TestNotNull(context + TEXT(" configured asset"), trail->GetAsset())) continue;

			TestTrue(context + TEXT(" deactivation requested"), HasTrailStopRequest(*trail));

			// GPU particle counts require rendered frames. Check their drain in PIE.
			if (trail->GetAsset()->HasAnyGPUEmitters())
			{
				AddInfo(FString::Printf(TEXT("%s GPU visible=%d requested=%s"), *context, trail->IsVisible(),
					*UEnum::GetValueAsString(trail->GetRequestedExecutionState())));
			}
			else
			{
				CheckCpuTrailDrain(*this, *trail, context);
			}
		}

		request.ActionFeedbackTiming = EActionFeedbackTiming::TriggerWindowBegin;
		TestTrue(key + TEXT(" accepts restart"), weapon->HandleTrailFeedback(request));
		for (auto* trail : active)
		{
			TestTrue(key + TEXT(" visible on restart"), trail->IsVisible());
			if (bSimulate)
			{
				TestTrue(key + TEXT(" active on restart"), trail->IsActive()
					&& trail->GetRequestedExecutionState() == ENiagaraExecutionState::Active);
			}
		}

		weapon->DeactivateAllTrails();
		for (auto* trail : trails)
		{
			TestFalse(key + TEXT(" cancellation hides all trails"), trail->IsVisible());
			if (bSimulate && active.Contains(trail))
			{
				TestTrue(key + TEXT(" cancellation requests deactivation"), HasTrailStopRequest(*trail));
			}
		}
	}
	TestTrue(TEXT("Actor destruction accepted"), weapon->Destroy());
	for (auto* trail : trails) TestFalse(TEXT("Actor teardown unregisters trails"), trail->IsRegistered());
	GEngine->DestroyWorldContext(world);
	world->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponTrailColorTest, "Portfolio.Weapon.Trail.IndependentColor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FWeaponTrailColorTest::RunTest(const FString& Parameters)
{
	auto* weaponClass = CombatTestMeshes::WeaponClass(CombatTestMeshes::StellarDefaults());
	if (!TestNotNull(TEXT("Actual weapon BP"), weaponClass)) return false;
	const auto* dataProperty = FindFProperty<FObjectPropertyBase>(weaponClass, TEXT("WeaponTrailDataAsset"));
	if (!TestNotNull(TEXT("Weapon trail property"), dataProperty)) return false;
	const auto* data = Cast<UWeaponTrailDataAsset>(dataProperty->GetObjectPropertyValue_InContainer(weaponClass->GetDefaultObject()));
	if (!TestNotNull(TEXT("Configured weapon trail data"), data)) return false;

	const TArray<FName> keys = { TEXT("CounterRush_Trail"), TEXT("CounterAttackTrail"), TEXT("Overdrive_Trail"), TEXT("SlashOverheadRibbon") };
	for (const FName key : keys)
	{
		if (!TestNotNull(*key.ToString(), data->FindTrailDefinition(key))) return false;
	}

	const FNiagaraVariableBase parameter(FNiagaraTypeDefinition::GetColorDef(), TEXT("User.Color"));
	UWorld* world = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(world);

	for (const FName editedKey : keys)
	{
		auto* weapon = world->SpawnActor<ACWeaponActor>(weaponClass);
		if (!TestNotNull(TEXT("Weapon instance"), weapon)) break;

		auto* copy = DuplicateObject<UWeaponTrailDataAsset>(data, weapon);
		for (auto& definition : copy->TrailDefinitions)
		{
			if (definition.TriggerKey != editedKey) continue;
			definition.bOverrideTrailColor = true;
			definition.TrailColor = FLinearColor(.125f, .5f, 1.f, .25f);
			definition.TrailIntensity = 4.f;
		}
		dataProperty->SetObjectPropertyValue_InContainer(weapon, copy);
		weapon->DispatchBeginPlay();

		TArray<UWeaponTrailComponent*> trails;
		weapon->GetComponents(trails);
		for (const auto& definition : data->TrailDefinitions)
		{
			if (!keys.Contains(definition.TriggerKey)) continue;
			FActionFeedbackRequest request;
			request.TriggerKey = definition.TriggerKey;
			request.ActionFeedbackMatchKey = definition.ActionFeedbackMatchKey;
			request.ActionFeedbackTiming = EActionFeedbackTiming::TriggerWindowBegin;
			const FString context = editedKey.ToString() + TEXT(" -> ") + request.TriggerKey.ToString();
			TestTrue(context + TEXT(" accepted"), weapon->HandleTrailFeedback(request));

			int32 visible = 0;
			for (auto* trail : trails)
			{
				if (!trail->IsVisible()) continue;
				++visible;
				const auto& defaults = trail->GetAsset()->GetExposedParameters();
				TestTrue(context + TEXT(" exposes User.Color"), defaults.IndexOf(parameter) != INDEX_NONE);
				FLinearColor expected = defaults.GetParameterValueOrDefault<FLinearColor>(parameter, FLinearColor::Black);
				if (request.TriggerKey == editedKey)
					expected = FLinearColor(.5f, 2.f, 4.f, .25f);
				else if (definition.bOverrideTrailColor)
				{
					expected = definition.TrailColor * definition.TrailIntensity;
					expected.A = definition.TrailColor.A;
				}
				const FLinearColor actual = trail->GetOverrideParameters().GetParameterValueOrDefault<FLinearColor>(parameter, FLinearColor::Black);
				TestTrue(context + TEXT(" independent RGB and alpha"), actual.Equals(expected));
			}
			TestEqual(context + TEXT(" visible ribbon count"), visible, 1);
			weapon->DeactivateAllTrails();
		}
		weapon->Destroy();
	}

	GEngine->DestroyWorldContext(world);
	world->DestroyWorld(false);
	return true;
}
#endif
