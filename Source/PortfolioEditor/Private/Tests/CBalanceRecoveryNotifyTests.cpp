#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

#include "Component/CBalanceComponent.h"
#include "Component/CExecutionCollaborationComponent.h"
#include "Component/CHealthComponent.h"
#include "Component/CReactionComponent.h"
#include "Notify/CAnimNotify_ResetBalanceLifecycle.h"
#include "Reaction/CReaction.h"
#include "Type/CCombatResultTypes.h"

#include "Animation/ActiveMontageInstanceScope.h"
#include "Animation/AnimMontage.h"
#include "Editor.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Tests/AutomationEditorCommon.h"

namespace BalanceRecoveryTests
{
	const TCHAR* const Map = TEXT("/Game/99_Environment/SciFi/Maps/Training/L_Combat_TrainingRoom");

	struct FCounts
	{
		int32 Commands = 0;
		int32 Returns = 0;
	};

	class FCheckRecovery final : public IAutomationLatentCommand
	{
	public:
		FCheckRecovery(FAutomationTestBase& InTest, int32 InThreshold)
			: Test(InTest), Threshold(InThreshold)
		{
		}

		bool Update() override
		{
			if (FPlatformTime::Seconds() > Deadline)
			{
				Test.AddError(FString::Printf(TEXT("Recovery timeout threshold=%d step=%d"), Threshold, int32(Step)));
				return Finish();
			}

			UWorld* world = GEditor->PlayWorld;
			if (!world || !world->HasBegunPlay()) return false;
			if (Step == EStep::Load)
			{
				InitialWorld = world;
				const TCHAR* options = Threshold == 18
					? TEXT("TrainingTake=18,145,1500,-10,100,100,0,100,100,0,0,1")
					: TEXT("TrainingTake=22,145,1500,-10,100,100,3,100,100,0,0,1");
				Step = EStep::Prepare;
				UGameplayStatics::OpenLevel(world, FName(Map), true, options);
				return false;
			}
			if (world == InitialWorld.Get()) return false;

			ACharacter* player = UGameplayStatics::GetPlayerCharacter(world, 0);
			if (!IsValid(player)) return false;
			if (Step == EStep::Prepare)
			{
				if (world->GetTimeSeconds() < (Threshold == 18 ? 1.f : 6.f)) return false;
				return Prepare(world, player) ? false : Finish();
			}
			if (!Test.TestTrue(TEXT("Recovery participants retained"), Balance.IsValid() && Reaction.IsValid() && Target.IsValid()))
				return Finish();

			const auto state = Balance->GetBalanceLifecycleState();
			switch (Step)
			{
			case EStep::Interrupt:
				if (state != EBalanceLifecycleState::CollapseOutActive) return false;
				return Interrupt() ? false : Finish();
			case EStep::Replay:
				if (state != EBalanceLifecycleState::CollapseOutActive) return false;
				return CheckReplay() ? false : Finish();
			case EStep::Natural:
			{
				if (state != EBalanceLifecycleState::Accumulating) return false;
				if (!Test.TestEqual(TEXT("Natural return via notify"), Balance->GetLastAbortReason(), EBalanceAbortReason::None))
					return Finish();
				Test.TestEqual(TEXT("One natural return"), Counts->Returns, 1);
				Test.TestEqual(TEXT("One natural reset command"), Counts->Commands, 1);
				const auto* current = Reaction->GetActiveReactionExecutor();
				if (!Test.TestTrue(TEXT("Replay duplicate before montage end"),
					current && current->GetActiveMontageInstanceId() == CurrentInstance)) return Finish();
				if (!CheckDamage(player, TEXT("Natural duplicate"))) return Finish();
				Step = EStep::NextCollapse;
				return false;
			}
			case EStep::NextCollapse:
				if (Reaction->IsActive()) return false;
				Test.TestEqual(TEXT("Old playback completion preserves new loss"), Balance->GetCurrentBalanceCount(), 1);
				Balance->PrepareTrainingBalance(0);
				Step = EStep::Execute;
				return false;
			case EStep::Execute:
				if (state != EBalanceLifecycleState::CollapseLoopActive) return false;
				if (auto* source = player->FindComponentByClass<UCExecutionCollaborationComponent>())
				{
					EExecutionAvailabilityBlock block;
					EExecutionOutcomePolicy preview;
				if (!source->QueryCombatExecutionAvailability(block, preview)) return false;
				if (Threshold == 3)
				{
					auto* health = Target->FindComponentByClass<UCHealthComponent>();
					if (!Test.TestNotNull(TEXT("Droid health"), health)) return Finish();
					if (!Test.TestEqual(TEXT("Authored droid HP"), health->GetCurrentHP(), 330.f)) return Finish();
					if (!Test.TestTrue(TEXT("Default droid execution is lethal"), preview == EExecutionOutcomePolicy::Lethal)) return Finish();

					// Keep the same PIE target alive for the ordinary execution recovery path.
					health->InitializeHealth(800.f, 800.f, EMaxHPUpdatePolicy::FillToMax);
					if (!Test.TestTrue(TEXT("Durable droid remains eligible"), source->QueryCombatExecutionAvailability(block, preview))) return Finish();
				}
				if (!Test.TestTrue(TEXT("Ordinary recovery requires a standard preview"), preview == EExecutionOutcomePolicy::Standard)) return Finish();
					if (!Test.TestTrue(TEXT("Start ordinary execution"), source->RequestCombatExecution())) return Finish();
					Step = EStep::Recovery;
				}
				return false;
			case EStep::Recovery:
				if (state != EBalanceLifecycleState::ExecutionRecoveryActive) return false;
				*Counts = {};
				Deliver(CurrentInstance);
				Record(TEXT("During execution recovery"));
				Test.TestEqual(TEXT("Execution recovery does not accept reset command"), Counts->Commands, 0);
				Test.TestEqual(TEXT("Wait for recovery completion"), Balance->GetCurrentBalanceCount(), Threshold);
				Step = EStep::Complete;
				return false;
			case EStep::Complete:
				if (state != EBalanceLifecycleState::Accumulating) return false;
				Test.TestEqual(TEXT("One return on execution recovery completion"), Counts->Returns, 1);
				Test.TestEqual(TEXT("No recovery abort"), Balance->GetLastAbortReason(), EBalanceAbortReason::None);
				CheckDamage(player, TEXT("After execution recovery"));
				return Finish();
			default:
				return false;
			}
		}

	private:
		enum class EStep { Load, Prepare, Interrupt, Replay, Natural, NextCollapse, Execute, Recovery, Complete };
		FAutomationTestBase& Test;
		const int32 Threshold;
		const double Deadline = FPlatformTime::Seconds() + 120.;
		EStep Step = EStep::Load;
		TWeakObjectPtr<UWorld> InitialWorld;
		TWeakObjectPtr<ACharacter> Target;
		TWeakObjectPtr<UCBalanceComponent> Balance;
		TWeakObjectPtr<UCReactionComponent> Reaction;
		TWeakObjectPtr<UAnimMontage> Montage;
		int32 NotifyIndex = INDEX_NONE;
		int32 PreviousInstance = INDEX_NONE;
		int32 CurrentInstance = INDEX_NONE;
		uint64 FirstGeneration = 0;
		uint32 FirstLifecycle = 0;
		uint64 ParrySerial = 0;
		FDelegateHandle StateHandle;
		FDelegateHandle CommandHandle;
		TSharedRef<FCounts> Counts = MakeShared<FCounts>();

		bool Prepare(UWorld* InWorld, ACharacter* InPlayer)
		{
			TArray<AActor*> characters;
			UGameplayStatics::GetAllActorsOfClass(InWorld, ACharacter::StaticClass(), characters);
			for (AActor* actor : characters)
			{
				if (actor == InPlayer) continue;
				auto* balance = actor->FindComponentByClass<UCBalanceComponent>();
				if (!balance || balance->GetBalanceThreshold() != Threshold) continue;
				Target = Cast<ACharacter>(actor);
				Balance = balance;
				Reaction = actor->FindComponentByClass<UCReactionComponent>();
				break;
			}
			if (!Test.TestTrue(TEXT("Training opponent"), Balance.IsValid() && Reaction.IsValid())) return false;
			StateHandle = Balance->OnBalanceLifecycleStateChanged.AddLambda(
				[counts = Counts](EBalanceLifecycleState, EBalanceLifecycleState InNext)
				{
					if (InNext == EBalanceLifecycleState::Accumulating) ++counts->Returns;
				});
			CommandHandle = Reaction->OnReactionExecutionNotifyCommand.AddLambda(
				[counts = Counts](const FReactionExecutionContext&, EReactionNotifyCommand InCommand)
				{
					if (InCommand == EReactionNotifyCommand::ResetBalance) ++counts->Commands;
				});
			if (Threshold == 3) Balance->PrepareTrainingBalance(0);
			Step = EStep::Interrupt;
			return true;
		}

		bool Interrupt()
		{
			const auto* executor = Reaction->GetActiveReactionExecutor();
			FReactionData data;
			if (!Test.TestTrue(TEXT("Collapse montage"), executor && Reaction->GetActiveReactionData(data) && IsValid(data.Montage)))
				return false;
			Montage = data.Montage;
			NotifyIndex = Montage->Notifies.IndexOfByPredicate([](const FAnimNotifyEvent& InEvent)
			{
				return IsValid(InEvent.Notify) && InEvent.Notify->IsA<UCAnimNotify_ResetBalanceLifecycle>();
			});
			if (!Test.TestTrue(TEXT("Reset notify authored"), NotifyIndex != INDEX_NONE)) return false;
			const auto& event = Montage->Notifies[NotifyIndex];
			Test.TestTrue(TEXT("Reset timing"), FMath::IsNearlyEqual(event.GetTriggerTime(), Threshold == 18 ? 1.733f : 1.500f, 0.001f));
			Test.AddInfo(FString::Printf(TEXT("RecoveryPIE asset=%s time=%.6f queued=%d"),
				*Montage->GetName(), event.GetTriggerTime(), event.MontageTickType == EMontageNotifyTickType::Queued));
			PreviousInstance = executor->GetActiveMontageInstanceId();
			FirstGeneration = Reaction->GetActiveReactionGeneration();
			FirstLifecycle = Balance->GetBalanceLifecycleSerial();
			if (!Test.TestTrue(TEXT("Cancel before reset"), Reaction->CancelActiveReactionForSystem())) return false;
			Test.TestEqual(TEXT("Existing interruption cleanup"), Balance->GetLastAbortReason(), EBalanceAbortReason::CollapseOutInterrupted);
			Deliver(PreviousInstance);
			Record(TEXT("Interrupted"));
			Test.TestEqual(TEXT("No command after interruption"), Counts->Commands, 0);
			Test.TestEqual(TEXT("One abort cleanup"), Counts->Returns, 1);
			*Counts = {};
			Balance->PrepareTrainingBalance(0);
			Step = EStep::Replay;
			return true;
		}

		bool CheckReplay()
		{
			const auto* executor = Reaction->GetActiveReactionExecutor();
			FReactionData data;
			if (!Test.TestTrue(TEXT("Same montage"), executor && Reaction->GetActiveReactionData(data) && data.Montage == Montage.Get()))
				return false;
			CurrentInstance = executor->GetActiveMontageInstanceId();
			Test.TestTrue(TEXT("Different execution"), PreviousInstance != INDEX_NONE && CurrentInstance != INDEX_NONE
				&& PreviousInstance != CurrentInstance && FirstGeneration != Reaction->GetActiveReactionGeneration()
				&& FirstLifecycle != Balance->GetBalanceLifecycleSerial());
			Test.AddInfo(FString::Printf(TEXT("RecoveryPIE instances=%d/%d generations=%llu/%llu cycles=%u/%u"),
				PreviousInstance, CurrentInstance, FirstGeneration, Reaction->GetActiveReactionGeneration(),
				FirstLifecycle, Balance->GetBalanceLifecycleSerial()));
			Deliver(PreviousInstance);
			Record(TEXT("Previous instance"));
			Test.TestEqual(TEXT("Old playback cannot restore balance"), Balance->GetCurrentBalanceCount(), Threshold);
			Test.TestEqual(TEXT("Old command rejected"), Counts->Commands, 0);
			if (Counts->Returns) return false;

			Deliver(INDEX_NONE);
			Reaction->HandleReactionNotifyCommand(EReactionNotifyCommand::ResetBalance);
			Record(TEXT("Missing context"));
			Test.TestEqual(TEXT("Missing context rejected"), Counts->Commands, 0);
			Step = EStep::Natural;
			return !Counts->Returns;
		}

		void Deliver(int32 InInstance)
		{
			if (!Test.TestTrue(TEXT("Captured notify remains valid"), Montage.IsValid() && Montage->Notifies.IsValidIndex(NotifyIndex))) return;
			const auto& event = Montage->Notifies[NotifyIndex];
			FAnimNotifyEventReference reference(&event, Montage.Get());
			if (InInstance != INDEX_NONE)
				reference.AddContextData<UE::Anim::FAnimNotifyMontageInstanceContext>(InInstance);
			event.Notify->Notify(Target->GetMesh(), Montage.Get(), reference);
		}

		bool CheckDamage(ACharacter* InPlayer, const TCHAR* InLabel)
		{
			Test.TestEqual(TEXT("Full balance restored"), Balance->GetCurrentBalanceCount(), 0);
			FCombatResultPacket packet;
			packet.TargetActor = InPlayer;
			packet.DefenseOutcome = EDamageDefenseOutcome::Parry;
			packet.CombatSignalResultSerial = ++ParrySerial;
			Balance->AdvanceBalanceFromParry(packet);
			const int32 commands = Counts->Commands;
			Deliver(CurrentInstance);
			Deliver(PreviousInstance);
			Test.TestEqual(TEXT("No duplicate command"), Counts->Commands, commands);
			Record(InLabel);
			Test.TestEqual(TEXT("No repeated return"), Counts->Returns, 1);
			return Test.TestEqual(TEXT("New parry loss preserved"), Balance->GetCurrentBalanceCount(), 1);
		}

		void Record(const TCHAR* InLabel)
		{
			Test.AddInfo(FString::Printf(TEXT("RecoveryPIE %s threshold=%d remaining=%d commands=%d returns=%d"),
				InLabel, Threshold, Threshold - Balance->GetCurrentBalanceCount(), Counts->Commands, Counts->Returns));
		}

		bool Finish()
		{
			if (Balance.IsValid()) Balance->OnBalanceLifecycleStateChanged.Remove(StateHandle);
			if (Reaction.IsValid()) Reaction->OnReactionExecutionNotifyCommand.Remove(CommandHandle);
			return true;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceRecoveryOwnershipTest, "Portfolio.Combat.Recovery.BalanceNotifyPIE",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBalanceRecoveryOwnershipTest::RunTest(const FString& Parameters)
{
	using namespace BalanceRecoveryTests;
	const FString map = FPackageName::LongPackageNameToFilename(Map, FPackageName::GetMapPackageExtension());
	for (int32 threshold : {18, 3})
	{
		ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(map));
		ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
		ADD_LATENT_AUTOMATION_COMMAND(FCheckRecovery(*this, threshold));
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	}
	return true;
}
#endif
