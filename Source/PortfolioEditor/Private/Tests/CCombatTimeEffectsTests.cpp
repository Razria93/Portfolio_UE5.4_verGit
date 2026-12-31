#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Tests/CCombatTestMeshes.h"
#include "Tests/CMontageNotifyProbe.h"
#include "Component/CHitFeedbackComponent.h"
#include "System/Combat/CWorldSubsystem_CombatFeedback.h"
#include "Type/CCharacterComponentReferenceTypes.h"
#include "Type/CCombatSignalTargetTypes.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "HAL/PlatformProcess.h"
#include "HAL/IConsoleManager.h"
#include "Misc/OutputDevice.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/ScopeLock.h"
#include "UObject/UnrealType.h"
#include <limits>

namespace CombatTimeEffectsTest
{
	struct FHitStopAuditCapture : FOutputDevice
	{
		IConsoleVariable* Audit = IConsoleManager::Get().FindConsoleVariable(TEXT("Portfolio.Debug.FeedbackAudit"));
		int32 Previous = 0;
		FCriticalSection Mutex;
		TArray<FString> Events;
		FHitStopAuditCapture()
		{
			if (Audit) { Previous = Audit->GetInt(); Audit->Set(1, ECVF_SetByCode); }
			if (GLog) GLog->AddOutputDevice(this);
		}
		~FHitStopAuditCapture()
		{
			if (GLog) GLog->RemoveOutputDevice(this);
			if (Audit) Audit->Set(Previous, ECVF_SetByCode);
		}
		void Serialize(const TCHAR* Message, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			if (FCString::Strstr(Message, TEXT("[CombatFeedback|SharedDispatch|HitStop")))
			{
				FScopeLock lock(&Mutex);
				Events.Add(Message);
			}
		}
		TArray<FString> Snapshot()
		{
			// The engine may dispatch output on its primary logging thread after UE_LOG returns.
			// Drain synchronously before observing; do not hold Mutex across the drain.
			if (GLog) GLog->FlushThreadedLogs();
			FScopeLock lock(&Mutex);
			return Events;
		}
		int32 Count(const TCHAR* Text)
		{
			return Snapshot().FilterByPredicate([Text](const FString& Event) { return Event.Contains(Text); }).Num();
		}
	};

	struct FFixture
	{
		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
		AActor* Player = World->SpawnActor<AActor>();
		AActor* Attacker = World->SpawnActor<AActor>();
		AActor* Bystander = World->SpawnActor<AActor>();
		UCWorldSubsystem_CombatFeedback* Feedback = World->GetSubsystem<UCWorldSubsystem_CombatFeedback>();

		FFixture()
		{
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			Player->CustomTimeDilation = .8f;
			Attacker->CustomTimeDilation = .6f;
		}
		~FFixture()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}
		void HitStop(float InDuration, float InDilation)
		{
			FHitStopRequest request;
			request.SourceActor = Player;
			request.TargetActor = Attacker;
			request.HitStopAudience = EFeedbackAudience::Both;
			request.HitStopDuration = InDuration;
			request.HitStopDilation = InDilation;
			Feedback->RequestHitStop(request);
		}
		void AdvanceGame(float InSeconds)
		{
			++GFrameCounter;
			World->Tick(LEVELTICK_All, InSeconds);
			Feedback->Tick(InSeconds);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatTimeEffectsOverlapTest, "Portfolio.Combat.TimeEffects.OverlapAndCancellation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatTimeEffectsOverlapTest::RunTest(const FString& Parameters)
{
	CombatTimeEffectsTest::FFixture f;
	if (!TestNotNull(TEXT("World owns feedback subsystem"), f.Feedback)) return false;
	const uint64 first = f.Feedback->RequestPerfectDodgeSlow(f.Player, f.Attacker, 60.f, .15f);
	TestTrue(TEXT("Slow receives a nonzero ownership token"), first != 0);
	TestEqual(TEXT("Player slowed"), f.Player->CustomTimeDilation, .15f);
	TestEqual(TEXT("Success attacker slowed"), f.Attacker->CustomTimeDilation, .15f);
	TestEqual(TEXT("Uninvolved actor unchanged"), f.Bystander->CustomTimeDilation, 1.f);
	f.HitStop(.1f, .05f);
	const uint64 second = f.Feedback->RequestPerfectDodgeSlow(f.Player, f.Attacker, 60.f, .2f);
	TestTrue(TEXT("Requests have independent ownership"), first != second);
	TestEqual(TEXT("HitStop wins over both slower effects"), f.Player->CustomTimeDilation, .05f);
	f.Feedback->CancelPerfectDodgeSlow(first);
	TestEqual(TEXT("Cancelling slow does not cancel HitStop"), f.Player->CustomTimeDilation, .05f);
	f.AdvanceGame(.2f);
	TestEqual(TEXT("HitStop expiry reveals remaining slow"), f.Player->CustomTimeDilation, .2f);
	f.Feedback->CancelPerfectDodgeSlow(first);
	TestEqual(TEXT("Stale cancellation cannot remove newer slow"), f.Player->CustomTimeDilation, .2f);
	f.Feedback->CancelPerfectDodgeSlow(second);
	TestEqual(TEXT("Player original non-unit baseline restored"), f.Player->CustomTimeDilation, .8f);
	TestEqual(TEXT("Attacker distinct baseline restored"), f.Attacker->CustomTimeDilation, .6f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHitStopAuditTest, "Portfolio.Combat.TimeEffects.HitStopAudit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatHitStopAuditTest::RunTest(const FString& Parameters)
{
	CombatTimeEffectsTest::FFixture f;
	CombatTimeEffectsTest::FHitStopAuditCapture capture;
	if (!TestNotNull(TEXT("Audit CVar exists"), capture.Audit) || !TestNotNull(TEXT("Feedback subsystem"), f.Feedback)) return false;
	FHitStopRequest request;
	request.SourceActor = f.Player;
	request.HitStopAudience = EFeedbackAudience::Source;
	request.HitStopDuration = .1f;
	request.HitStopDilation = .1f;
	f.Feedback->RequestHitStop(request);
	TestEqual(TEXT("Valid request recorded once"), capture.Count(TEXT("HitStopRequested]")), 1);
	TestEqual(TEXT("Accepted application recorded once"), capture.Count(TEXT("HitStopApplied]")), 1);
	const TArray<FString> initialEvents = capture.Snapshot();
	TestTrue(TEXT("Request precedes application"), initialEvents.Num() == 2
		&& initialEvents[0].Contains(TEXT("HitStopRequested]")) && initialEvents[1].Contains(TEXT("HitStopApplied]")));
	f.Feedback->Tick(0.f);
	f.AdvanceGame(.2f);
	const uint64 slow = f.Feedback->RequestPerfectDodgeSlow(f.Player, nullptr, 1.f, .2f);
	f.Feedback->CancelPerfectDodgeSlow(slow);
	TestEqual(TEXT("Ticks, expiry and slow do not repeat HitStop audit"), capture.Snapshot().Num(), 2);
	request.HitStopDuration = std::numeric_limits<float>::quiet_NaN();
	f.Feedback->RequestHitStop(request);
	request.HitStopDuration = .1f;
	request.HitStopDilation = std::numeric_limits<float>::infinity();
	f.Feedback->RequestHitStop(request);
	request.HitStopDilation = .1f;
	request.SourceActor = nullptr;
	f.Feedback->RequestHitStop(request);
	TestEqual(TEXT("Each invalid request rejected once"), capture.Count(TEXT("HitStopRejected]")), 3);
	TestEqual(TEXT("Nonfinite duration reason"), capture.Count(TEXT("Reason=InvalidDuration")), 1);
	TestEqual(TEXT("Nonfinite dilation reason"), capture.Count(TEXT("Reason=InvalidDilation")), 1);
	TestEqual(TEXT("Missing actor reason"), capture.Count(TEXT("Reason=InvalidActor")), 1);
	TestEqual(TEXT("Rejected requests never applied"), capture.Count(TEXT("HitStopApplied]")), 1);
	TestEqual(TEXT("Invalid requests leave restored baseline"), f.Player->CustomTimeDilation, .8f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOutgoingHitStopLimitsTest, "Portfolio.Combat.TimeEffects.OutgoingHitStopLimits",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FOutgoingHitStopLimitsTest::RunTest(const FString&)
{
	CombatTimeEffectsTest::FFixture f;
	CombatTimeEffectsTest::FHitStopAuditCapture capture;
	ACharacter* source = f.World->SpawnActor<ACharacter>();
	ACharacter* target = f.World->SpawnActor<ACharacter>(FVector(300.f, 0.f, 0.f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Source"), source) || !TestNotNull(TEXT("Target"), target)) return false;
	const auto makeFeedback = [](ACharacter* InOwner)
	{
		auto* feedback = NewObject<UCHitFeedbackComponent>(InOwner);
		InOwner->AddInstanceComponent(feedback);
		feedback->RegisterComponent();
		FCharacterComponentReferences references;
		references.OwnerCharacter = InOwner;
		feedback->InitializeReferences(references);
		return feedback;
	};
	auto* sourceFeedback = makeFeedback(source);
	auto* targetFeedback = makeFeedback(target);

	USkeletalMesh* mesh = CombatTestMeshes::Leader(CombatTestMeshes::StellarDefaults());
	UAnimMontage* counter = LoadObject<UAnimMontage>(nullptr,
		TEXT("/Game/04_Montage/Stellar/Counter/Combo/AM_Stellar_CounterAttack_Combo.AM_Stellar_CounterAttack_Combo"));
	UAnimMontage* triplet = LoadObject<UAnimMontage>(nullptr,
		TEXT("/Game/04_Montage/Stellar/Skills/Triplet/AM_Stellar_Triplet_Thrust_StrongLightMiddle_Combat.AM_Stellar_Triplet_Thrust_StrongLightMiddle_Combat"));
	if (!TestNotNull(TEXT("Stellar mesh"), mesh) || !TestNotNull(TEXT("Counter montage"), counter)
		|| !TestNotNull(TEXT("Triplet montage"), triplet)) return false;
	if (!TestTrue(TEXT("Both contact montages use the Stellar leader skeleton"),
		mesh->GetSkeleton() && mesh->GetSkeleton() == counter->GetSkeleton() && mesh->GetSkeleton() == triplet->GetSkeleton())) return false;
	source->GetMesh()->SetSkeletalMesh(mesh);
	AddInfo(FString::Printf(TEXT("Hit stop leader=%s"), *GetNameSafe(source->GetMesh()->GetSkeletalMeshAsset())));
	source->GetMesh()->SetAnimInstanceClass(UCMontageProbeAnimInstance::StaticClass());
	source->GetMesh()->InitAnim(true);
	auto* anim = source->GetMesh()->GetAnimInstance();
	if (!TestNotNull(TEXT("Contact montage animation instance"), anim)) return false;

	const UClass* type = UCHitFeedbackComponent::StaticClass();
	const auto* single = FindFProperty<FStructProperty>(type, TEXT("OutgoingHitStopOverride"));
	const auto* additional = FindFProperty<FArrayProperty>(type, TEXT("AdditionalOutgoingHitStopOverrides"));
	const auto* tuning = FindFProperty<FStructProperty>(type, TEXT("HitStopTuning"));
	if (!TestNotNull(TEXT("Legacy triplet cap"), single) || !TestNotNull(TEXT("Additional cap list"), additional)
		|| !TestNotNull(TEXT("Target hitstop tuning"), tuning)) return false;
	auto& tripletCap = *single->ContainerPtrToValuePtr<FOutgoingHitStopOverride>(sourceFeedback);
	tripletCap.DamageKey.WeaponType = EWeaponType::Sword;
	tripletCap.DamageKey.ActionType = EActionType::Triplet;
	tripletCap.DamageKey.ActionIndex = 0;
	tripletCap.Montage = triplet;
	tripletCap.MontageTimeRange = FVector2D(8. / 60., 25. / 60.);
	tripletCap.DurationLimit = .02f;

	auto& caps = *additional->ContainerPtrToValuePtr<TArray<FOutgoingHitStopOverride>>(sourceFeedback);
	FOutgoingHitStopOverride counterCap = tripletCap;
	counterCap.DamageKey.ActionType = EActionType::CounterAttack;
	counterCap.Montage = counter;
	counterCap.MontageTimeRange = FVector2D(0., 111. / 60.);
	counterCap.DurationLimit = .02f;
	caps.Add(counterCap);
	FOutgoingHitStopOverride looserCap = counterCap;
	looserCap.DurationLimit = .05f;
	caps.Add(looserCap);

	auto& targetTuning = *tuning->ContainerPtrToValuePtr<FHitStopFeedbackTuning>(targetFeedback);
	targetTuning.Audience = EFeedbackAudience::Both;
	targetTuning.Duration = .30f;
	targetTuning.Dilation = .05f;

	FCombatSignalTargetPacket packet;
	packet.Context.SourceActor = source;
	packet.Context.TargetActor = target;
	packet.Payload.SourceActor = source;
	packet.Result.bAccepted = true;
	packet.Result.bShouldCommitDamage = true;
	packet.Result.CommittedDamage = 12.f;
	const auto contact = [&](UAnimMontage* InMontage, int32 InFrame, const FDamageSpecKey& InDamageKey, float InCap)
	{
		anim->Montage_SetPosition(InMontage, InFrame / 60.f);
		packet.Payload.DamageSpecKey = InDamageKey;
		packet.Payload.HitStopDurationLimit = 0.f;
		targetFeedback->CaptureOutgoingContactOverrides(packet.Payload);
		const float duration = InCap > 0.f ? InCap : targetTuning.Duration;
		TestEqual(FString::Printf(TEXT("%s frame %d cap"), *InMontage->GetName(), InFrame), packet.Payload.HitStopDurationLimit, InCap);
		const FString request = FString::Printf(TEXT("Duration=%.3f | Dilation=0.050"), duration);
		const int32 previousRequests = capture.Count(*request);
		targetFeedback->PlayHitFeedback(packet);
		TestTrue(TEXT("The requested hitstop uses the expected duration"), capture.Count(*request) > previousRequests);
		AddInfo(FString::Printf(TEXT("OutgoingContact montage=%s frame=%d duration=%.3fs"), *InMontage->GetName(), InFrame, duration));
	};

	if (!TestTrue(TEXT("Counter montage plays"), anim->Montage_Play(counter) > 0.f)) return false;
	for (const int32 frame : { 10, 20, 35, 47, 69, 78, 97, 107 })
	{
		contact(counter, frame, counterCap.DamageKey, .02f);
	}
	contact(counter, 150, counterCap.DamageKey, 0.f);
	contact(counter, 155, counterCap.DamageKey, 0.f);
	FDamageSpecKey rushKey = counterCap.DamageKey;
	rushKey.ActionType = EActionType::CounterRush;
	contact(counter, 13, rushKey, 0.f);
	if (!TestTrue(TEXT("Triplet montage plays"), anim->Montage_Play(triplet) > 0.f)) return false;
	contact(triplet, 9, tripletCap.DamageKey, .02f);
	contact(triplet, 22, tripletCap.DamageKey, .02f);
	contact(triplet, 38, tripletCap.DamageKey, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatTimeEffectsDeadlineTest, "Portfolio.Combat.TimeEffects.IndependentDeadlines",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatTimeEffectsDeadlineTest::RunTest(const FString& Parameters)
{
	CombatTimeEffectsTest::FFixture f;
	if (!TestNotNull(TEXT("World owns feedback subsystem"), f.Feedback)) return false;
	f.HitStop(.1f, .05f);
	f.HitStop(.5f, .3f);
	f.AdvanceGame(.2f);
	TestEqual(TEXT("Later weaker HitStop does not extend earlier stronger deadline"), f.Player->CustomTimeDilation, .3f);
	const double gameTime = f.World->GetTimeSeconds();
	f.Feedback->RequestPerfectDodgeSlow(f.Player, f.Attacker, .01f, .1f);
	// Real-time expiry must not depend on world/actor animation advancement.
	FPlatformProcess::Sleep(.03f);
	f.Feedback->Tick(0.f);
	TestEqual(TEXT("World time stayed fixed during real-time wait"), f.World->GetTimeSeconds(), gameTime);
	TestEqual(TEXT("Real-time slow expired while game-time HitStop remains"), f.Player->CustomTimeDilation, .3f);
	f.AdvanceGame(.4f);
	TestEqual(TEXT("Final game-time expiry restores baseline"), f.Player->CustomTimeDilation, .8f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatTimeEffectsCleanupTest, "Portfolio.Combat.TimeEffects.ValidationAndCleanup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatTimeEffectsCleanupTest::RunTest(const FString& Parameters)
{
	CombatTimeEffectsTest::FFixture f;
	if (!TestNotNull(TEXT("World owns feedback subsystem"), f.Feedback)) return false;
	f.HitStop(-1.f, .1f);
	f.HitStop(1.f, std::numeric_limits<float>::quiet_NaN());
	f.Feedback->RequestPerfectDodgeSlow(f.Player, f.Attacker, 1.f, 2.f);
	TestEqual(TEXT("Invalid requests leave baseline untouched"), f.Player->CustomTimeDilation, .8f);
	f.Feedback->CancelPerfectDodgeSlow(0);
	f.HitStop(60.f, .05f);
	f.Feedback->RequestPerfectDodgeSlow(f.Player, f.Attacker, 60.f, .15f);
	f.World->CleanupWorld();
	TestEqual(TEXT("World cleanup restores player baseline despite pending effects"), f.Player->CustomTimeDilation, .8f);
	TestEqual(TEXT("World cleanup restores attacker baseline"), f.Attacker->CustomTimeDilation, .6f);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatTimeEnvelopeTest, "Portfolio.Combat.TimeEffects.PresentationEnvelope",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCombatTimeEnvelopeTest::RunTest(const FString& Parameters)
{
	CombatTimeEffectsTest::FFixture f;
	FCombatPresentationEnvelope profile;
	profile.Delay = 60.f;
	const uint64 delayed = f.Feedback->RequestPerfectDodgeSlow(f.Player, f.Attacker, profile, .15f);
	TestTrue(TEXT("Valid envelope token"), delayed != 0);
	TestEqual(TEXT("Delay preserves player baseline"), f.Player->CustomTimeDilation, .8f);
	TestEqual(TEXT("Delay preserves attacker baseline"), f.Attacker->CustomTimeDilation, .6f);
	f.Feedback->CancelPerfectDodgeSlow(delayed);
	profile.Delay = 0.f;
	profile.FadeIn = 60.f;
	profile.BlendCurve = NewObject<UCurveFloat>();
	profile.BlendCurve->FloatCurve.AddKey(0.f, .5f);
	profile.BlendCurve->FloatCurve.AddKey(1.f, .5f);
	const uint64 gradual = f.Feedback->RequestPerfectDodgeSlow(f.Player, f.Attacker, profile, .2f);
	f.Feedback->Tick(0.f);
	TestTrue(TEXT("Envelope blends from individual player baseline"), FMath::IsNearlyEqual(f.Player->CustomTimeDilation, .5f));
	TestTrue(TEXT("Envelope blends from individual attacker baseline"), FMath::IsNearlyEqual(f.Attacker->CustomTimeDilation, .4f));
	f.HitStop(60.f, .05f);
	f.Feedback->CancelPerfectDodgeSlow(gradual);
	TestEqual(TEXT("Cancelling interpolated slow preserves HitStop"), f.Player->CustomTimeDilation, .05f);
	// Use an independent actor to prove real-time expiry while the overlapping HitStop stays active.
	profile.BlendCurve = nullptr;
	profile.FadeIn = 0.f;
	profile.Hold = .001f;
	profile.FadeOut = .001f;
	const double gameTime = f.World->GetTimeSeconds();
	f.Feedback->RequestPerfectDodgeSlow(f.Bystander, nullptr, profile, .1f);
	FPlatformProcess::Sleep(.01f);
	f.Feedback->Tick(0.f);
	TestEqual(TEXT("Envelope expires without game-time advancement"), f.Bystander->CustomTimeDilation, 1.f);
	TestEqual(TEXT("Game clock did not advance"), f.World->GetTimeSeconds(), gameTime);
	profile.FadeOut = -1.f;
	TestEqual(TEXT("Invalid envelope returns no lease"), f.Feedback->RequestPerfectDodgeSlow(f.Bystander, nullptr, profile, .1f), uint64(0));
	return true;
}
#endif
