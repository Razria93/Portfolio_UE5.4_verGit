#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

#include "Action/CAction.h"
#include "Component/CActionComponent.h"
#include "Component/CCombatSignalTargetComponent.h"
#include "Component/CExecutionCollaborationComponent.h"
#include "Component/CHealthComponent.h"
#include "Notify/CAnimNotify_CommitExecution.h"

#include "Animation/ActiveMontageInstanceScope.h"
#include "Animation/AnimMontage.h"
#include "Editor.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Tests/AutomationEditorCommon.h"

namespace ExecutionCommitTests
{
	const TCHAR* const Map = TEXT("/Game/99_Environment/SciFi/Maps/Training/L_Combat_TrainingRoom");

	class FCheckCommit final : public IAutomationLatentCommand
	{
	public:
		FCheckCommit(FAutomationTestBase& InTest, bool bInLethal)
			: Test(InTest), bLethal(bInLethal)
		{
		}

		bool Update() override
		{
			if (FPlatformTime::Seconds() > Deadline)
			{
				Test.AddError(FString::Printf(TEXT("Execution timeout: lethal=%d, stage=%d"), bLethal, int32(Stage)));
				return Finish();
			}

			UWorld* world = GEditor->PlayWorld;
			if (!world || !world->HasBegunPlay()) return false;
			if (Stage == EStage::Load)
			{
				InitialWorld = world;
				Stage = EStage::Ready;
				const TCHAR* options = bLethal
					? TEXT("TrainingTake=19,145,1500,-10,1,100,0,100,100,0,0,1")
					: TEXT("TrainingTake=18,145,1500,-10,100,100,0,100,100,0,0,1");
				UGameplayStatics::OpenLevel(world, FName(Map), true, options);
				return false;
			}
			if (world == InitialWorld.Get()) return false;

			ACharacter* player = UGameplayStatics::GetPlayerCharacter(world, 0);
			if (!IsValid(player)) return false;
			if (Stage == EStage::Ready)
			{
				auto* source = player->FindComponentByClass<UCExecutionCollaborationComponent>();
				EExecutionAvailabilityBlock block;
				if (!source || !source->QueryCombatExecutionAvailability(block)) return false;
				return ExerciseRestart(player, source) ? false : Finish();
			}

			if (*Outcomes == 0) return false;
			if (!Test.TestTrue(TEXT("Target health retained through commit"), Health.IsValid())) return Finish();
			const float expectedHP = bLethal ? 0.f : 23500.f;
			const float expectedArmor = bLethal ? 0.f : 18.f;
			const auto* actions = player->FindComponentByClass<UCActionComponent>();
			const auto* executor = actions ? actions->GetActiveActionExecutor() : nullptr;
			if (!Test.TestTrue(TEXT("Duplicate during the second playback"),
				IsValid(executor) && executor->GetActiveMontageInstanceId() == SecondInstance)) return Finish();
			Test.TestEqual(TEXT("One natural outcome"), *Outcomes, 1);
			Test.TestEqual(TEXT("Authored damage"), Health->GetCurrentHP(), expectedHP);
			Test.TestEqual(TEXT("Armor only on standard boss execution"), Health->GetArmorBreakSecondsRemaining(), expectedArmor);
			Deliver(player, SecondInstance);
			Test.TestEqual(TEXT("Duplicate cannot publish a second outcome"), *Outcomes, 1);
			Test.TestEqual(TEXT("Duplicate cannot repeat damage"), Health->GetCurrentHP(), expectedHP);
			Test.TestEqual(TEXT("Duplicate cannot change armor"), Health->GetArmorBreakSecondsRemaining(), expectedArmor);
			Test.TestEqual(TEXT("Armor activation notifications"), *ArmorActivations, bLethal ? 0 : 1);
			Test.AddInfo(FString::Printf(TEXT("CommitPIE lethal=%d instance=%d outcomes=%d armorChanges=%d HP=%.1f armor=%.2f"),
				bLethal, SecondInstance, *Outcomes, *ArmorActivations, Health->GetCurrentHP(), Health->GetArmorBreakSecondsRemaining()));
			return Finish();
		}

	private:
		enum class EStage { Load, Ready, Commit };
		FAutomationTestBase& Test;
		const bool bLethal;
		const double Deadline = FPlatformTime::Seconds() + 90.;
		EStage Stage = EStage::Load;
		TWeakObjectPtr<UWorld> InitialWorld;
		TWeakObjectPtr<UAnimMontage> Montage;
		TWeakObjectPtr<UCHealthComponent> Health;
		TWeakObjectPtr<UCCombatSignalTargetComponent> Signal;
		FDelegateHandle OutcomeHandle;
		FDelegateHandle ArmorHandle;
		TSharedRef<int32> ArmorActivations = MakeShared<int32>(0);
		TSharedRef<int32> Outcomes = MakeShared<int32>(0);
		int32 CommitIndex = INDEX_NONE;
		int32 SecondInstance = INDEX_NONE;

		bool ExerciseRestart(ACharacter* InPlayer, UCExecutionCollaborationComponent* InSource)
		{
			auto* actions = InPlayer->FindComponentByClass<UCActionComponent>();
			if (!Test.TestNotNull(TEXT("Player actions"), actions)
				|| !Test.TestTrue(TEXT("First execution starts"), InSource->RequestCombatExecution())) return false;

			const auto first = InSource->GetExecutionCollaborationRuntimeSnapshot().CollaborationContext;
			AActor* target = first.TargetSnapshot.TargetActor;
			if (!Test.TestTrue(TEXT("Session target"), IsValid(target))) return false;
			Health = target->FindComponentByClass<UCHealthComponent>();
			Signal = target->FindComponentByClass<UCCombatSignalTargetComponent>();
			auto* partner = target->FindComponentByClass<UCExecutionCollaborationComponent>();
			if (!Test.TestTrue(TEXT("Target components"), Health.IsValid() && Signal.IsValid() && IsValid(partner))) return false;
			OutcomeHandle = Signal->OnExecutionOutcomeApplied.AddLambda([count = Outcomes](const FExecutionOutcomePacket&) { ++*count; });
			ArmorHandle = Health->OnHealthValuesChanged.AddLambda([count = ArmorActivations, health = Health]
			{
				if (health.IsValid() && health->GetArmorBreakSecondsRemaining() > 0.f) ++*count;
			});

			FActionData data;
			if (!Test.TestTrue(TEXT("Execution data"), actions->GetActiveActionData(data) && IsValid(data.Montage))) return false;
			Montage = data.Montage;
			CommitIndex = Montage->Notifies.IndexOfByPredicate([](const FAnimNotifyEvent& InEvent)
			{
				return IsValid(InEvent.Notify) && InEvent.Notify->IsA<UCAnimNotify_CommitExecution>();
			});
			if (!Test.TestTrue(TEXT("Authored commit notify"), CommitIndex != INDEX_NONE)) return false;
			const FAnimNotifyEvent& event = Montage->Notifies[CommitIndex];
			Test.TestTrue(TEXT("Commit remains queued"), event.MontageTickType == EMontageNotifyTickType::Queued);
			Test.TestTrue(TEXT("Authored timing"), FMath::IsNearlyEqual(event.GetTriggerTime(), bLethal ? 3.117f : 0.600f, 0.001f));

			const auto* executor = actions->GetActiveActionExecutor();
			if (!Test.TestNotNull(TEXT("First executor"), executor)) return false;
			const int32 firstInstance = executor->GetActiveMontageInstanceId();
			const uint64 generation = actions->GetActiveActionGeneration();
			const float hp = Health->GetCurrentHP();
			if (!Test.TestTrue(TEXT("First playback ID"), firstInstance != INDEX_NONE)
				|| !Test.TestTrue(TEXT("Interrupt before commit"), actions->CancelActiveActionForSystem())) return false;
			Test.TestFalse(TEXT("Source released"), InSource->HasActiveExecutionSession());
			Test.TestFalse(TEXT("Target released"), partner->HasActiveExecutionSession());
			Deliver(InPlayer, firstInstance);
			CheckUnchanged(TEXT("Interrupted"), hp);

			if (!Test.TestTrue(TEXT("Same frame restart"), InSource->RequestCombatExecution())) return false;
			const auto second = InSource->GetExecutionCollaborationRuntimeSnapshot().CollaborationContext;
			const auto* next = actions->GetActiveActionExecutor();
			if (!Test.TestTrue(TEXT("Same authored montage"), next && actions->GetActiveActionData(data) && data.Montage == Montage.Get())) return false;
			SecondInstance = next->GetActiveMontageInstanceId();
			Test.TestTrue(TEXT("New playback ID"), SecondInstance != INDEX_NONE && SecondInstance != firstInstance);
			Test.TestTrue(TEXT("New generation"), actions->GetActiveActionGeneration() != generation);
			Test.TestTrue(TEXT("New session"), second.SessionId.Serial != first.SessionId.Serial);
			Test.TestEqual(TEXT("Session owns the action"), actions->GetActiveActionRequestSerial(), second.SessionId.Serial);
			Test.TestTrue(TEXT("Same target"), second.TargetSnapshot.TargetActor == target);
			Test.AddInfo(FString::Printf(TEXT("RestartPIE lethal=%d event=%.6f instances=%d/%d generations=%llu/%llu sessions=%u/%u"),
				bLethal, event.GetTriggerTime(), firstInstance, SecondInstance, generation, actions->GetActiveActionGeneration(),
				first.SessionId.Serial, second.SessionId.Serial));
			Test.TestFalse(TEXT("Stale session"), InSource->HandleSourceExecutionCommit(first.SessionId.Serial, data.StandardExecutionDamage));
			Test.TestFalse(TEXT("Wrong role"), partner->HandleSourceExecutionCommit(second.SessionId.Serial, data.StandardExecutionDamage));
			CheckUnchanged(TEXT("Session guards"), hp);
			Deliver(InPlayer, firstInstance);
			CheckUnchanged(TEXT("Previous playback"), hp);
			if (*Outcomes != 0) return false;
			Deliver(InPlayer, INDEX_NONE);
			CheckUnchanged(TEXT("Missing context"), hp);
			if (*Outcomes != 0) return false;
			actions->HandleActionNotifyCommand(EActionNotifyCommand::CommitExecution);
			CheckUnchanged(TEXT("Unattributed command"), hp);
			if (*Outcomes != 0) return false;
			Stage = EStage::Commit;
			return true;
		}

		void Deliver(ACharacter* InPlayer, int32 InInstanceId)
		{
			if (!Test.TestTrue(TEXT("Notify still available"), Montage.IsValid() && Montage->Notifies.IsValidIndex(CommitIndex))) return;
			const auto& event = Montage->Notifies[CommitIndex];
			FAnimNotifyEventReference reference(&event, Montage.Get());
			if (InInstanceId != INDEX_NONE)
				reference.AddContextData<UE::Anim::FAnimNotifyMontageInstanceContext>(InInstanceId);
			event.Notify->Notify(InPlayer->GetMesh(), Montage.Get(), reference);
		}

		void CheckUnchanged(const FString& InStage, float InHP)
		{
			Test.AddInfo(FString::Printf(TEXT("BoundaryPIE %s lethal=%d outcomes=%d armorChanges=%d HP=%.1f"),
				*InStage, bLethal, *Outcomes, *ArmorActivations, Health->GetCurrentHP()));
			Test.TestEqual(InStage + TEXT(" armor notifications"), *ArmorActivations, 0);
			Test.TestEqual(InStage + TEXT(" outcomes"), *Outcomes, 0);
			Test.TestEqual(InStage + TEXT(" HP"), Health->GetCurrentHP(), InHP);
			Test.TestEqual(InStage + TEXT(" armor"), Health->GetArmorBreakSecondsRemaining(), 0.f);
		}

		bool Finish()
		{
			if (Health.IsValid()) Health->OnHealthValuesChanged.Remove(ArmorHandle);
			if (Signal.IsValid()) Signal->OnExecutionOutcomeApplied.Remove(OutcomeHandle);
			return true;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FExecutionCommitOwnershipTest, "Portfolio.Combat.Execution.CommitOwnershipPIE",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FExecutionCommitOwnershipTest::RunTest(const FString& Parameters)
{
	using namespace ExecutionCommitTests;
	const FString map = FPackageName::LongPackageNameToFilename(Map, FPackageName::GetMapPackageExtension());
	for (bool bLethal : {false, true})
	{
		ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(map));
		ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
		ADD_LATENT_AUTOMATION_COMMAND(FCheckCommit(*this, bLethal));
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	}
	return true;
}
#endif
