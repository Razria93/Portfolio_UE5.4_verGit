#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

#include "Character/Enemy/CEnemy.h"
#include "Character/Player/CPlayer.h"
#include "Component/CActionComponent.h"
#include "Component/CCombatSignalTargetComponent.h"
#include "Component/CCombatTimedEffectComponent.h"
#include "Component/CHealthComponent.h"
#include "Component/CHitFeedbackComponent.h"
#include "Type/CExecutionCollaborationTypes.h"
#include "Weapon/CShockwaveProjectile.h"

#include "Editor.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "UObject/UObjectIterator.h"
#include "Tests/AutomationEditorCommon.h"

namespace ProjectileDamageTiming
{
	const TCHAR* const Training = TEXT("/Game/99_Environment/SciFi/Maps/Training/L_Combat_TrainingRoom");

	enum class ECase { ActivateInFlight, RemoveInFlight, NearAndRange };

	class FCheckDamage : public IAutomationLatentCommand
	{
	public:
		FCheckDamage(FAutomationTestBase& InTest, ECase InCase)
			: Test(InTest), Case(InCase)
		{
		}

		bool Update() override
		{
			if (FPlatformTime::Seconds() > Deadline)
			{
				Test.AddError(TEXT("Timed out waiting for projectile contact"));
				return Finish();
			}

			UWorld* world = GEditor->PlayWorld;
			if (!world || !world->HasBegunPlay()) return false;
			if (!bLoaded)
			{
				Initial = world;
				bLoaded = true;
				UGameplayStatics::OpenLevel(world, FName(Training), true, TEXT("TrainingTake=3,850,1500,-10,100,100,18,100,100,400,600,1"));
				return false;
			}
			if (world == Initial.Get() || world->GetTimeSeconds() < 4.5f) return false;

			auto* player = Cast<ACPlayer>(UGameplayStatics::GetPlayerCharacter(world, 0));
			auto* boss = Cast<ACEnemy>(UGameplayStatics::GetActorOfClass(world, ACEnemy::StaticClass()));
			if (!IsValid(player) || !IsValid(boss)) return false;
			auto* health = boss->GetHealthComp();
			if (!Test.TestNotNull(TEXT("Health"), health)) return Finish();

			if (StartTime < 0.)
			{
				StartTime = world->GetTimeSeconds();
				Receiver = boss->FindComponentByClass<UCCombatSignalTargetComponent>();
				if (!Test.TestTrue(TEXT("Boss receiver"), Receiver.IsValid() && health->UsesBossBreakRules())) return Finish();
				Handle = Receiver->OnCombatSignalTargetAccepted.AddLambda([this](const FCombatSignalTargetPacket& InPacket)
				{
					if (InPacket.Payload.DamageSpecKey.ActionType != EActionType::Shockwave) return;
					++Hits;
					Requested = InPacket.Payload.RequestedDamage;
					Shield = InPacket.Payload.DamageSpec.ShieldDamage;
					Committed = InPacket.Result.CommittedDamage;

					const UNiagaraSystem* impact = InPacket.Payload.HitVFXOverride;
					Test.TestTrue(TEXT("Released wave keeps its white hit effect"),
						IsValid(impact) && impact->GetFName() == FName(TEXT("NS_Stellar_Sword_Hit_White")));
					if (Case != ECase::NearAndRange) return;
					WhiteImpact = InPacket.Payload.HitVFXOverride;

					const auto* feedback = Receiver->GetOwner()->FindComponentByClass<UCHitFeedbackComponent>();
					if (!Test.TestTrue(TEXT("Target feedback"), IsValid(feedback))) return;

					FCombatSignalTargetPayload other = InPacket.Payload;
					other.HitVFXOverride = nullptr;
					other.DamageCauser = other.SourceActor;
					feedback->CaptureOutgoingContactOverrides(other);
					Test.TestNull(TEXT("Key alone does not identify a shockwave"), other.HitVFXOverride);

					other.DamageCauser = InPacket.Payload.DamageCauser;
					++other.DamageSpecKey.ActionIndex;
					feedback->CaptureOutgoingContactOverrides(other);
					Test.TestNull(TEXT("Projectile alone does not select a different damage key"), other.HitVFXOverride);
				});
				Session.SourceActor = player;
				Session.Serial = 700;
				if (Case == ECase::NearAndRange)
				{
					ShortShot = SpawnShot(*player, *boss, 600.f, 100.f);
					if (!Test.TestTrue(TEXT("Short-range shot launched"), ShortShot.IsValid())) return Finish();
					return false;
				}

				if (Case == ECase::RemoveInFlight)
				{
					Test.TestTrue(TEXT("Boost at launch"), player->TryActivateOverdrive(703));
					Test.TestTrue(TEXT("Debuff at launch"), health->TryApplyExecutionArmorBreak(Session));
				}
				if (!Test.TestTrue(TEXT("Start authored Shockwave"), player->HandleCombatAction(ECombatActionIntent::Shockwave).IsAccepted()))
					return Finish();
				return false;
			}

			const double elapsed = world->GetTimeSeconds() - StartTime;
			if (!bChanged)
			{
				if (Case == ECase::NearAndRange)
				{
					if (elapsed < .4) return false;
					Test.TestFalse(TEXT("Range expires without contact"), ShortShot.IsValid());
					Test.TestEqual(TEXT("No distant damage"), Hits, 0);
					Test.TestTrue(TEXT("Near shot launched"), IsValid(SpawnShot(*player, *boss, 80.f, 350.f)));
				}
				else
				{
					if (!UGameplayStatics::GetActorOfClass(world, ACShockwaveProjectile::StaticClass())) return false;
					Test.TestTrue(TEXT("Cancel after first release"), player->GetActionComp()->CancelActiveActionForSystem());
				}

				Test.TestEqual(TEXT("Change before contact"), Hits, 0);
				if (Case == ECase::ActivateInFlight)
				{
					health->CommitSeparatedCombatDamage(0.f, health->GetCurrentShield());
					Test.TestTrue(TEXT("Apply armor break in flight"), health->TryApplyExecutionArmorBreak(Session));
					Test.TestTrue(TEXT("Activate overdrive in flight"), player->TryActivateOverdrive(704));
				}
				else if (Case == ECase::RemoveInFlight)
				{
					auto* sourceEffects = player->FindComponentByClass<UCCombatTimedEffectComponent>();
					auto* targetEffects = boss->FindComponentByClass<UCCombatTimedEffectComponent>();
					if (!Test.TestNotNull(TEXT("Source effects"), sourceEffects) || !Test.TestNotNull(TEXT("Target effects"), targetEffects))
						return Finish();
					sourceEffects->ResetEffects();
					targetEffects->ResetArmorBreak();
				}
				HealthBefore = health->GetCurrentHP();
				ShieldBefore = health->GetCurrentShield();
				bChanged = true;
				return false;
			}
			if (elapsed < 2.f) return false;

			const float hpDamage = HealthBefore - health->GetCurrentHP();
			const float shieldDamage = ShieldBefore - health->GetCurrentShield();
			Test.TestEqual(TEXT("Only one applied hit"), Hits, 1);
			Test.TestEqual(TEXT("HP agrees with the delivery receipt"), hpDamage, Committed);
			Test.TestEqual(TEXT("Launch multiplier"), Requested, Case == ECase::RemoveInFlight ? 200.f : 160.f);
			Test.TestEqual(TEXT("Unscaled shield request"), Shield, 12.f);
			Test.TestEqual(TEXT("Shield evaluated at contact"), shieldDamage, Case == ECase::ActivateInFlight ? 0.f : 12.f);
			const float expected = Case == ECase::ActivateInFlight ? 208.f : Case == ECase::RemoveInFlight ? 80.f : 64.f;
			Test.TestEqual(TEXT("Incoming multiplier evaluated at contact"), hpDamage, expected);
			if (Case == ECase::NearAndRange && FApp::CanEverRender()
				&& Test.TestTrue(TEXT("White effect still loaded"), WhiteImpact.IsValid()))
				CheckDefenseFeedback(*player, *boss, WhiteImpact.Get());

			Test.AddInfo(FString::Printf(TEXT("Shot case %d | hits %d | request %.2f | HP %.2f | SH %.2f"),
				int32(Case), Hits, Requested, hpDamage, shieldDamage));
			return Finish();
		}

	private:
		// Exercise the presentation boundary after measuring the real projectile, without another damage commit.
		void CheckDefenseFeedback(ACPlayer& InPlayer, ACEnemy& InBoss, UNiagaraSystem* InWhiteImpact)
		{
			auto* feedback = InBoss.FindComponentByClass<UCHitFeedbackComponent>();
			if (!Test.TestTrue(TEXT("Defense feedback"), IsValid(feedback))) return;

			const auto countWhite = [&]()
			{
				int32 count = 0;
				for (TObjectIterator<UNiagaraComponent> it; it; ++it)
				{
					if (it->GetWorld() == InBoss.GetWorld() && it->GetAsset() == InWhiteImpact && it->IsActive())
						++count;
				}
				return count;
			};

			FCombatSignalTargetPacket packet;
			packet.Context.SourceActor = &InPlayer;
			packet.Context.TargetActor = &InBoss;
			packet.Payload.SourceActor = &InPlayer;
			packet.Payload.DamageSpecKey.WeaponType = EWeaponType::Sword;
			packet.Payload.DamageSpecKey.ActionType = EActionType::Shockwave;
			packet.Payload.DamageSpecKey.ActionIndex = CActionIndexConstants::FirstActionIndex;
			packet.Payload.HitVFXOverride = InWhiteImpact;

			const int32 initial = countWhite();
			const auto checkFeedback = [&](const TCHAR* InLabel, EDamageDefenseOutcome InDefense, bool bInAccepted,
				bool bInCommit, float InDamage, int32 InExpected)
			{
				packet.Result.DefenseOutcome = InDefense;
				packet.Result.bAccepted = bInAccepted;
				packet.Result.bShouldCommitDamage = bInCommit;
				packet.Result.CommittedDamage = InDamage;
				feedback->PlayHitFeedback(packet);
				Test.TestEqual(InLabel, countWhite() - initial, InExpected);
			};
			checkFeedback(TEXT("Rejected contact"), EDamageDefenseOutcome::None, false, true, 20.f, 0);
			checkFeedback(TEXT("No applied damage"), EDamageDefenseOutcome::None, true, true, 0.f, 0);
			checkFeedback(TEXT("Guard with damage"), EDamageDefenseOutcome::Guard, true, true, 10.f, 0);
			checkFeedback(TEXT("Parry"), EDamageDefenseOutcome::Parry, true, false, 0.f, 0);
			checkFeedback(TEXT("Dodge"), EDamageDefenseOutcome::Dodge, true, false, 0.f, 0);
			checkFeedback(TEXT("Perfect dodge"), EDamageDefenseOutcome::PerfectDodge, true, false, 0.f, 0);
			checkFeedback(TEXT("Undefended damage"), EDamageDefenseOutcome::None, true, true, 20.f, 1);
			Test.AddInfo(TEXT("Checked seven feedback outcomes using the released wave's white effect"));
		}

		ACShockwaveProjectile* SpawnShot(ACPlayer& InPlayer, ACEnemy& InBoss, float InDistance, float InRange)
		{
			const FVector direction = (InBoss.GetActorLocation() - InPlayer.GetActorLocation()).GetSafeNormal2D();
			const FVector start = InBoss.GetActorLocation() - direction * InDistance;
			FActorSpawnParameters params;
			params.Owner = &InPlayer;
			params.Instigator = &InPlayer;
			params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			auto* shot = InPlayer.GetWorld()->SpawnActor<ACShockwaveProjectile>(start, direction.Rotation(), params);
			if (!IsValid(shot)) return nullptr;
			FShockwaveLaunchSettings settings;
			settings.Range = InRange;
			FActionDataKey key;
			key.ActionType = EActionType::Shockwave;
			key.ActionIndex = CActionIndexConstants::FirstActionIndex;
			shot->Launch(settings, direction, nullptr, key, 705);
			return shot;
		}

		bool Finish()
		{
			if (Receiver.IsValid()) Receiver->OnCombatSignalTargetAccepted.Remove(Handle);
			return true;
		}

		FAutomationTestBase& Test;
		ECase Case;
		const double Deadline = FPlatformTime::Seconds() + 90.;
		TWeakObjectPtr<UWorld> Initial;
		TWeakObjectPtr<UCCombatSignalTargetComponent> Receiver;
		TWeakObjectPtr<ACShockwaveProjectile> ShortShot;
		TWeakObjectPtr<UNiagaraSystem> WhiteImpact;
		FDelegateHandle Handle;
		FExecutionSessionId Session;
		double StartTime = -1.;
		float HealthBefore = 0.f;
		float ShieldBefore = 0.f;
		float Requested = 0.f;
		float Shield = 0.f;
		float Committed = 0.f;
		int32 Hits = 0;
		bool bLoaded = false;
		bool bChanged = false;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectileDamageTimingTest, "Portfolio.Combat.Projectile.ShockwaveTimingPIE",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FProjectileDamageTimingTest::RunTest(const FString&)
{
	using namespace ProjectileDamageTiming;
	const FString map = FPackageName::LongPackageNameToFilename(Training, FPackageName::GetMapPackageExtension());
	for (const ECase testCase : { ECase::ActivateInFlight, ECase::RemoveInFlight, ECase::NearAndRange })
	{
		ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(map));
		ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
		ADD_LATENT_AUTOMATION_COMMAND(FCheckDamage(*this, testCase));
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	}
	return true;
}
#endif
