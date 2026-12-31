#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

#include "Type/CCombatHitTypes.h"

#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatSweepContactTest, "Portfolio.Combat.Contact.SweepContext",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCombatSweepContactTest::RunTest(const FString& InParameters)
{
	UWorld* world = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Contact test world"), world)) return false;
	ON_SCOPE_EXIT
	{
		world->DestroyWorld(false);
	};

	AActor* owner = world->SpawnActor<AActor>();
	AActor* causer = world->SpawnActor<AActor>();
	AActor* target = world->SpawnActor<AActor>();
	if (!TestTrue(TEXT("Distinct contact participants"), owner && causer && target)) return false;
	causer->SetOwner(owner);
	auto* targetShape = NewObject<UBoxComponent>(target);

	// Synthetic hits isolate the packet contract from the world's collision setup.
	auto checkContact = [&](UShapeComponent* InShape, int32 InWindow, int32 InIndex,
		EWeaponType InWeapon, EActionType InAction, int32 InActionIndex, bool bStartInside)
	{
		PushContext(UEnum::GetValueAsString(InAction));
		FHitResult hit(target, targetShape, FVector(20., 3., 4.), FVector::UpVector);
		hit.bBlockingHit = true;
		hit.bStartPenetrating = bStartInside;
		hit.PenetrationDepth = bStartInside ? 2.f : 0.f;
		hit.Time = bStartInside ? 0.f : .375f;
		hit.Item = 7;
		hit.BoneName = TEXT("ContactBone");
		hit.Location = FVector(20., 3., 8.);
		hit.Normal = FVector::ForwardVector;

		FHitContext context;
		context.ActionDataKey.ActionType = InAction;
		context.ActionDataKey.ActionIndex = InActionIndex;
		context.SourceActionGeneration = 0x100000002ull;
		context.WeaponContext.WeaponType = InWeapon;
		context.HitIndex = InIndex;
		context.SetSweepContact(*causer, InShape, InWindow, hit);

		const FOverlapContext& overlap = context.OverlapContext;
		TestTrue(TEXT("Causer and owner"), overlap.OwnerActor == owner && overlap.DamageCauser == causer);
		TestTrue(TEXT("Source shape"), overlap.OverlappedComponent == InShape && overlap.OverlapShape == InShape);
		TestTrue(TEXT("Contact target"), overlap.OtherActor == target && overlap.OtherComponent == targetShape);
		TestEqual(TEXT("Body item"), overlap.OtherBodyIndex, hit.Item);
		TestEqual(TEXT("Window"), overlap.HitWindowId, InWindow);
		TestTrue(TEXT("Sweep source"), overlap.bFromSweep && context.HitImpactContext.bHasHitResult
			&& context.HitImpactContext.Source == EHitImpactContextSource::SweepResult);

		auto matches = [&hit](const FHitResult& InCopy)
		{
			return InCopy.GetActor() == hit.GetActor() && InCopy.GetComponent() == hit.GetComponent()
				&& InCopy.Item == hit.Item && InCopy.BoneName == hit.BoneName && InCopy.Time == hit.Time
				&& InCopy.Location == hit.Location && InCopy.ImpactPoint == hit.ImpactPoint
				&& InCopy.Normal == hit.Normal && InCopy.ImpactNormal == hit.ImpactNormal
				&& InCopy.bBlockingHit == hit.bBlockingHit && InCopy.bStartPenetrating == hit.bStartPenetrating
				&& InCopy.PenetrationDepth == hit.PenetrationDepth;
		};
		TestTrue(TEXT("Overlap retains sweep"), matches(overlap.SweepResult));
		TestTrue(TEXT("Impact retains sweep"), matches(context.HitImpactContext.HitResult));
		TestTrue(TEXT("Caller retains attack identity"), context.ActionDataKey.ActionType == InAction
			&& context.ActionDataKey.ActionIndex == InActionIndex && context.SourceActionGeneration == 0x100000002ull
			&& context.WeaponContext.WeaponType == InWeapon && context.HitIndex == InIndex);
		PopContext();
	};

	checkContact(NewObject<USphereComponent>(causer), 0, 1, EWeaponType::Sword, EActionType::ShieldBreaker, 0, true);
	checkContact(NewObject<UBoxComponent>(causer), 1, 0, EWeaponType::Sword, EActionType::Shockwave, 0, false);
	checkContact(NewObject<UBoxComponent>(causer), 1, 0, EWeaponType::Rifle, EActionType::Guard,
		CActionIndexConstants::GuardParryActionIndex, false);
	return !HasAnyErrors();
}
#endif
