#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

#include "Character/Enemy/CEnemy.h"
#include "Character/Player/CPlayer.h"
#include "Component/CBalanceComponent.h"
#include "Component/CCombatSignalTargetComponent.h"
#include "Component/CCombatTargetComponent.h"
#include "Component/CCombatTimedEffectComponent.h"
#include "Component/CDefenseComponent.h"
#include "Component/CHealthComponent.h"
#include "Weapon/CRifleRound.h"
#include "Weapon/CShockwaveProjectile.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/PackageName.h"
#include "Tests/AutomationEditorCommon.h"

namespace RifleReflectionTests
{
	enum class ECase { Hit, WhiteInLane, Wall, Miss, LastBalance, Exposed, LiveShot, Guard, Dodge, Unprotected, Shockwave, BoostBeforeReturn, BoostAfterReturn };

	class FReflectionCase : public IAutomationLatentCommand
	{
	public:
		FReflectionCase(FAutomationTestBase& InTest, ECase InCase, const TCHAR* InName)
			: Test(InTest), Case(InCase), Name(InName) {}

		bool Update() override
		{
			UWorld* world = GEditor->PlayWorld;
			APlayerController* controller = world ? world->GetFirstPlayerController() : nullptr;
			ACPlayer* player = controller ? Cast<ACPlayer>(controller->GetPawn()) : nullptr;
			if (FPlatformTime::Seconds() >= Deadline)
			{
				Test.AddError(FString::Printf(TEXT("Reflection case timed out: %s"), Name));
				return Finish();
			}
			if (!player || world->GetTimeSeconds() < .20f) return false;
			const float time = world->GetTimeSeconds();
			if (!Shooter.IsValid())
			{
				if (!SetUp(*world, *controller, *player, time)) return Finish();
				return false;
			}

			if (Case == ECase::Guard && !bInput && time - StartAt >= 1.65f)
			{
				bInput = true;
				Test.TestTrue(TEXT("Early guard input starts the guard action"), player->HandleCombatAction(ECombatActionIntent::Guard).IsAccepted());
			}
			if (!bFired && time - StartAt >= 1.65f && (Case != ECase::Guard || player->GetDefenseComp()->CanGuard()))
			{
				if (!Fire(*world)) return Finish();
				bFired = true;
			}
			if (Incoming.IsValid() && !bInput && ShouldPressDefense(*player, time))
			{
				bInput = true;
				if (Case == ECase::BoostBeforeReturn)
					Test.TestTrue(TEXT("Boost after incoming launch"), player->TryActivateOverdrive(701));
				if (ExpectsReflection())
					Test.TestTrue(TEXT("Parry input starts the guard action"), player->HandleCombatAction(ECombatActionIntent::Guard).IsAccepted());
				if (Case == ECase::Dodge) player->HandleCombatAction(ECombatActionIntent::Dodge);
			}
			if (Reflected.IsValid() && !bMeasuredReflection)
			{
				bMeasuredReflection = true;
				ImpactAndFlightCheck(*world, *player);
				if (Case == ECase::BoostBeforeReturn)
				{
					auto* effects = player->FindComponentByClass<UCCombatTimedEffectComponent>();
					if (!Test.TestNotNull(TEXT("Timed effects"), effects)) return Finish();
					effects->ResetEffects();
				}
				if (Case == ECase::BoostAfterReturn)
					Test.TestTrue(TEXT("Boost after return launch"), player->TryActivateOverdrive(702));
			}
			if (FiredAt >= 0.f && time - FiredAt >= (Case == ECase::Shockwave ? 2.8f : 1.45f))
			{
				CheckResult(*player);
				return Finish();
			}
			if (FiredAt < 0.f && time - StartAt >= 4.f)
			{
				Test.AddError(FString::Printf(TEXT("No shot in case %s; guard=%d parry=%d"), Name,
					player->GetDefenseComp()->CanGuard(), player->GetDefenseComp()->CanParry()));
				return Finish();
			}
			return false;
		}

	private:
		bool ExpectsReflection() const
		{
			return Case != ECase::Guard && Case != ECase::Dodge && Case != ECase::Unprotected;
		}

		bool ExpectsShooterHit() const
		{
			return Case == ECase::Hit || Case == ECase::WhiteInLane || Case == ECase::LastBalance
				|| Case == ECase::Exposed || Case == ECase::LiveShot
				|| Case == ECase::BoostBeforeReturn || Case == ECase::BoostAfterReturn;
		}

		bool ShouldPressDefense(const ACPlayer& InPlayer, float InTime) const
		{
			if (Case != ECase::LiveShot) return InTime - FiredAt >= .24f;
			const FVector toPlayer = InPlayer.GetActorLocation() - Incoming->GetActorLocation();
			const double distanceToCapsule = (toPlayer | IncomingAxis) - InPlayer.GetCapsuleComponent()->GetScaledCapsuleRadius();
			return distanceToCapsule <= 130.;
		}

		bool SetUp(UWorld& InWorld, APlayerController& InController, ACPlayer& InPlayer, float InTime)
		{
			for (TActorIterator<ACEnemy> it(&InWorld); it; ++it)
			{
				if (auto* ai = Cast<AAIController>(it->GetController()))
				{
					if (auto* brain = ai->GetBrainComponent()) brain->StopLogic(TEXT("Isolate rifle reflection"));
					ai->StopMovement();
				}
				if (it->ActorHasTag(TEXT("Ranger"))) Shooter = *it;
				if (it->ActorHasTag(TEXT("Striker"))) Striker = *it;
			}
			if (!Test.TestTrue(TEXT("Both placed review enemies exist"), Shooter.IsValid() && Striker.IsValid())) return false;

			const FVector origin = Shooter->GetActorLocation();
			ShotStart = origin + FVector(25., 0., 30.);
			const double playerZ = InPlayer.GetActorLocation().Z;
			InPlayer.SetActorLocation(FVector(origin.X + 665., origin.Y, playerZ), false, nullptr, ETeleportType::TeleportPhysics);
			InController.SetControlRotation(FRotator(0., 180., 0.));
			InPlayer.SetActorRotation(FRotator(0., 180., 0.));
			const FVector whiteOffset = Case == ECase::WhiteInLane ? FVector(345., 0., 0.) : FVector(345., 200., 0.);
			Striker->SetActorLocation(origin + whiteOffset, false, nullptr, ETeleportType::TeleportPhysics);
			WhiteHP = Striker->GetHealthComp()->GetCurrentHP();
			WhiteShield = Striker->GetHealthComp()->GetCurrentShield();
			WhiteBalance = Striker->GetBalanceComp()->GetCurrentBalanceCount();
			PlayerHP = InPlayer.GetHealthComp()->GetCurrentHP();
			PlayerShield = InPlayer.GetHealthComp()->GetCurrentShield();
			if (Case == ECase::BoostBeforeReturn || Case == ECase::BoostAfterReturn)
				InPlayer.PrepareTrainingEnergy(0, 600);
			Beta = InPlayer.GetCurrentBetaEnergy();
			if (Case == ECase::Exposed)
			{
				UCHealthComponent* health = Shooter->GetHealthComp();
				health->InitializeHealth(200.f, 200.f, EMaxHPUpdatePolicy::ClampCurrent);
				health->CommitCombatDamage(health->GetCurrentShield(), true);
				Test.TestEqual(TEXT("Exposed target starts with an empty shield"), health->GetCurrentShield(), 0.f);
			}
			ShooterHP = Shooter->GetHealthComp()->GetCurrentHP();
			ShooterShield = Shooter->GetHealthComp()->GetCurrentShield();

			if (Case == ECase::LastBalance)
			{
				FCombatResultPacket parry;
				parry.SourceActor = Shooter.Get();
				parry.TargetActor = &InPlayer;
				parry.DefenseOutcome = EDamageDefenseOutcome::Parry;
				for (int32 i = 1; i < Shooter->GetBalanceComp()->GetBalanceThreshold(); ++i)
				{
					parry.CombatSignalResultSerial = 1000 + i;
					Shooter->ReceiveCombatResultPacket(parry);
				}
				Test.TestEqual(TEXT("Begin with one Balance cell remaining"), Shooter->GetBalanceComp()->GetCurrentBalanceCount(),
					Shooter->GetBalanceComp()->GetBalanceThreshold() - 1);
			}
			ShooterBalance = Shooter->GetBalanceComp()->GetCurrentBalanceCount();

			World = &InWorld;
			PlayerReceiver = InPlayer.FindComponentByClass<UCCombatSignalTargetComponent>();
			ShooterReceiver = Shooter->FindComponentByClass<UCCombatSignalTargetComponent>();
			if (!Test.TestTrue(TEXT("Both combat receivers exist"), PlayerReceiver.IsValid() && ShooterReceiver.IsValid())) return false;
			PlayerAccepted = PlayerReceiver->OnCombatSignalTargetAccepted.AddLambda([this](const FCombatSignalTargetPacket& Packet)
			{
				if (Packet.Result.DamageSpecKey.WeaponType != EWeaponType::Rifle) return;
				++PlayerContacts;
				IncomingRequest = Packet.Payload.RequestedDamage;
				PlayerDefense = Packet.Result.DefenseOutcome;
			});
			ShooterAccepted = ShooterReceiver->OnCombatSignalTargetAccepted.AddLambda([this](const FCombatSignalTargetPacket& Packet)
			{
				const auto* round = Cast<ACRifleRound>(Packet.Payload.DamageCauser);
				if (round && round->IsReflectedHitAgainst(Shooter.Get()) && Packet.Result.HasAppliedDamage())
				{
					++ReflectedHits;
					ReturnRequest = Packet.Payload.RequestedDamage;
					ReturnShield = Packet.Payload.DamageSpec.ShieldDamage;
					bReturnCanParry = Packet.Payload.DamageSpec.bCanParry;
				}
				if (Case == ECase::Shockwave && Packet.Result.DamageSpecKey.ActionType == EActionType::Shockwave
					&& Packet.Result.HasAppliedDamage()) ++ShockwaveHits;
			});
			Spawned = InWorld.AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([this, &InPlayer](AActor* Actor)
			{
				auto* round = Cast<ACRifleRound>(Actor);
				if (!round)
				{
					if (Case == ECase::Shockwave && Actor->GetOwner() == &InPlayer && Actor->IsA<ACShockwaveProjectile>()) ++Shockwaves;
					return;
				}
				if (round->GetOwner() == &InPlayer)
				{
					Reflected = round;
					++Reflections;
				}
				else if (round->GetOwner() == Shooter.Get())
				{
					Incoming = round;
					FiredAt = Actor->GetWorld()->GetTimeSeconds();
					IncomingAxis = Actor->GetActorForwardVector();
				}
			}));
			Destroyed = InWorld.AddOnActorDestroyedHandler(FOnActorDestroyed::FDelegate::CreateLambda([this](AActor* Actor)
			{
				if (Reflected.Get(true) == Actor) ReflectedStop = Actor->GetActorLocation();
			}));
			InPlayer.HandleEquipmentAction(EEquipmentActionIntent::Equip);
			StartAt = InTime;
			return true;
		}

		bool Fire(UWorld& InWorld)
		{
			if (Case == ECase::Shockwave)
			{
				ACPlayer* player = CastChecked<ACPlayer>(InWorld.GetFirstPlayerController()->GetPawn());
				player->PrepareTrainingEnergy(1200, player->GetCurrentBurstGauge());
				if (!Test.TestEqual(TEXT("Shockwave BE ready"), player->GetCurrentBetaEnergy(), 1200)) return false;
				FiredAt = InWorld.GetTimeSeconds();
				return Test.TestTrue(TEXT("The existing Shockwave skill starts"), player->HandleCombatAction(ECombatActionIntent::Shockwave).IsAccepted());
			}
			if (Case == ECase::LiveShot)
			{
				Shooter->GetCombatTargetComp()->RequestSetCombatTarget(InWorld.GetFirstPlayerController()->GetPawn(),
					ECombatTargetChangeReason::PlayerSelection);
				return Test.TestTrue(TEXT("Rifleman starts the single-shot action"),
					Shooter->HandleAICombatAction(ECombatActionIntent::ComboAttack, CActionIndexConstants::FirstActionIndex).IsAccepted());
			}

			UClass* roundClass = LoadClass<ACRifleRound>(nullptr,
				TEXT("/Game/06_Weapon/Rifle/Projectiles/BP_Ranger_Round.BP_Ranger_Round_C"));
			if (!Test.TestNotNull(TEXT("Saved rifle round class"), roundClass)) return false;
			FActorSpawnParameters params;
			params.Owner = Shooter.Get();
			params.Instigator = Shooter.Get();
			params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Incoming = InWorld.SpawnActor<ACRifleRound>(roundClass, ShotStart, FRotator::ZeroRotator, params);
			if (!Test.TestTrue(TEXT("Round spawned on 6m lane"), Incoming.IsValid())) return false;

			FActionDataKey key;
			key.ActionType = EActionType::ComboAttack;
			key.ActionIndex = CActionIndexConstants::FirstActionIndex;
			FProjectileLaunchSettings flight;
			flight.Speed = 2000.f;
			flight.CollisionHalfExtent = FVector(2.);
			flight.Range = 1500.f;
			flight.bSuppressSourceHitStop = true;
			Incoming->LaunchRound(flight, FVector::ForwardVector, nullptr, key, 501);
			Test.TestTrue(TEXT("Saved single shot allows reflection"), Incoming->CanReflectOnParry());
			return true;
		}

		void ImpactAndFlightCheck(UWorld& InWorld, const ACPlayer& InPlayer)
		{
			Test.TestTrue(TEXT("Accepted contact reports Parry"), PlayerDefense == EDamageDefenseOutcome::Parry);
			Test.TestEqual(TEXT("Balance preserved during flight"), Shooter->GetBalanceComp()->GetCurrentBalanceCount(), ShooterBalance);
			Test.TestTrue(TEXT("Rifleman is the only eligible target"), Reflected->IsReflectedHitAgainst(Shooter.Get())
				&& !Reflected->IsReflectedHitAgainst(Striker.Get()));
			Test.TestTrue(TEXT("Return flies in the opposite direction"), Reflected->GetActorForwardVector().Equals(-IncomingAxis));
			BetaAfterParry = InPlayer.GetCurrentBetaEnergy();
			Test.TestTrue(TEXT("Parry grants BE before the return hits"), BetaAfterParry > Beta);
			if (Case == ECase::Miss)
			{
				Shooter->AddActorWorldOffset(FVector(0., 170., 0.), false, nullptr, ETeleportType::TeleportPhysics);
			}
			if (Case == ECase::Wall)
			{
				AActor* wall = InWorld.SpawnActor<AActor>();
				auto* box = NewObject<UBoxComponent>(wall);
				wall->SetRootComponent(box);
				box->InitBoxExtent(FVector(12., 100., 145.));
				box->SetCollisionProfileName(TEXT("BlockAll"));
				box->RegisterComponent();
				WallLocation = (Reflected->GetActorLocation() + ShotStart) * .5;
				wall->SetActorLocation(WallLocation);
			}
		}

		void CheckResult(const ACPlayer& InPlayer)
		{
			if (Case == ECase::Shockwave)
			{
				Test.TestTrue(TEXT("Ordinary shockwave launches and damages an enemy"), Shockwaves > 0 && ShockwaveHits > 0);
				Test.TestEqual(TEXT("Shockwave has no reflected round"), Reflections, 0);
				Test.AddInfo(FString::Printf(TEXT("Reflection check Shockwave | launched %d | applied %d"), Shockwaves, ShockwaveHits));
				return;
			}

			if (Case == ECase::BoostBeforeReturn || Case == ECase::BoostAfterReturn)
			{
				Test.TestEqual(TEXT("Shooter owns incoming damage"), IncomingRequest, 50.f);
				Test.TestEqual(TEXT("Return uses parrier at launch"), ReturnRequest, Case == ECase::BoostBeforeReturn ? 62.5f : 50.f);
				Test.TestEqual(TEXT("No shield scaling"), ReturnShield, 25.f);
				Test.TestFalse(TEXT("Return cannot be parried"), bReturnCanParry);
				Test.AddInfo(FString::Printf(TEXT("%s | incoming %.2f | return %.2f | SH %.2f"), Name, IncomingRequest, ReturnRequest, ReturnShield));
			}

			Test.TestEqual(TEXT("One reflected round per successful parry"), Reflections, ExpectsReflection() ? 1 : 0);
			Test.TestEqual(TEXT("One applied damage result only on original shooter"), ReflectedHits, ExpectsShooterHit() ? 1 : 0);
			Test.TestEqual(TEXT("Balance changes only on a damaging return"), Shooter->GetBalanceComp()->GetCurrentBalanceCount(),
				ShooterBalance + (ExpectsShooterHit() ? 1 : 0));
			Test.TestEqual(TEXT("Striker HP preserved"), Striker->GetHealthComp()->GetCurrentHP(), WhiteHP);
			Test.TestEqual(TEXT("Striker shield preserved"), Striker->GetHealthComp()->GetCurrentShield(), WhiteShield);
			Test.TestEqual(TEXT("Striker Balance preserved"), Striker->GetBalanceComp()->GetCurrentBalanceCount(), WhiteBalance);
			if (ExpectsReflection())
			{
				Test.TestTrue(TEXT("Observed the return while it was in flight"), bMeasuredReflection);
				Test.TestEqual(TEXT("Original shot contacts once"), PlayerContacts, 1);
				Test.TestEqual(TEXT("Parry protects HP"), InPlayer.GetHealthComp()->GetCurrentHP(), PlayerHP);
				Test.TestEqual(TEXT("Parry protects shield"), InPlayer.GetHealthComp()->GetCurrentShield(), PlayerShield);
				Test.TestEqual(TEXT("Reflected damage grants no additional BE"), InPlayer.GetCurrentBetaEnergy(), BetaAfterParry);
			}
			if (!ExpectsShooterHit())
			{
				Test.TestEqual(TEXT("Shooter HP unchanged on miss or no reflection"), Shooter->GetHealthComp()->GetCurrentHP(), ShooterHP);
				Test.TestEqual(TEXT("Shooter shield unchanged on miss or no reflection"), Shooter->GetHealthComp()->GetCurrentShield(), ShooterShield);
			}
			if (Case == ECase::Wall)
				Test.TestTrue(TEXT("Return ends at the near face of the wall"), FMath::Abs(ReflectedStop.X - WallLocation.X - 14.) < 5.);
			if (Case == ECase::Guard)
				Test.TestTrue(TEXT("Early E resolves as guard"), PlayerDefense == EDamageDefenseOutcome::Guard);
			if (Case == ECase::Dodge)
				Test.TestTrue(TEXT("Dodge evades contact or resolves as dodge"), PlayerContacts == 0
					|| PlayerDefense == EDamageDefenseOutcome::Dodge || PlayerDefense == EDamageDefenseOutcome::PerfectDodge);
			if (Case == ECase::Unprotected)
				Test.TestTrue(TEXT("Unguarded shot applies ordinary damage"), InPlayer.GetHealthComp()->GetCurrentHP() < PlayerHP
					|| InPlayer.GetHealthComp()->GetCurrentShield() < PlayerShield);
			if (Case == ECase::LastBalance)
				Test.TestTrue(TEXT("Last reflected Balance cell starts collapse"), Shooter->GetBalanceComp()->IsCollapseActive());
			if (Case == ECase::Exposed)
				Test.TestTrue(TEXT("Reflected hit damages exposed HP"), Shooter->GetHealthComp()->GetCurrentHP() < ShooterHP);

			Test.AddInfo(FString::Printf(TEXT("Reflection check %s | player contacts %d | def %s | reflected %d | hits %d | BE %d->%d | shooter HP %.1f->%.1f SH %.1f->%.1f Balance %d->%d"),
				Name, PlayerContacts, *UEnum::GetValueAsString(PlayerDefense), Reflections, ReflectedHits, Beta,
				InPlayer.GetCurrentBetaEnergy(), ShooterHP, Shooter->GetHealthComp()->GetCurrentHP(), ShooterShield,
				Shooter->GetHealthComp()->GetCurrentShield(), ShooterBalance, Shooter->GetBalanceComp()->GetCurrentBalanceCount()));
		}

		bool Finish()
		{
			if (World.IsValid())
			{
				World->RemoveOnActorSpawnedHandler(Spawned);
				World->RemoveOnActorDestroyededHandler(Destroyed);
			}
			if (PlayerReceiver.IsValid()) PlayerReceiver->OnCombatSignalTargetAccepted.Remove(PlayerAccepted);
			if (ShooterReceiver.IsValid()) ShooterReceiver->OnCombatSignalTargetAccepted.Remove(ShooterAccepted);
			return true;
		}

		FAutomationTestBase& Test;
		ECase Case;
		const TCHAR* Name;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ACEnemy> Shooter, Striker;
		TWeakObjectPtr<ACRifleRound> Incoming, Reflected;
		TWeakObjectPtr<UCCombatSignalTargetComponent> PlayerReceiver, ShooterReceiver;
		FDelegateHandle Spawned, Destroyed, PlayerAccepted, ShooterAccepted;
		FVector ShotStart = FVector::ZeroVector, WallLocation = FVector::ZeroVector, ReflectedStop = FVector::ZeroVector;
		FVector IncomingAxis = FVector::ForwardVector;
		const double Deadline = FPlatformTime::Seconds() + 160.;
		float StartAt = 0.f, FiredAt = -1.f;
		float ShooterHP = 0.f, ShooterShield = 0.f, WhiteHP = 0.f, WhiteShield = 0.f, PlayerHP = 0.f, PlayerShield = 0.f;
		int32 ShooterBalance = 0, WhiteBalance = 0, Beta = 0, BetaAfterParry = 0, Reflections = 0, ReflectedHits = 0, PlayerContacts = 0;
		float IncomingRequest = 0.f;
		float ReturnRequest = 0.f;
		float ReturnShield = 0.f;
		bool bReturnCanParry = false;
		int32 Shockwaves = 0, ShockwaveHits = 0;
		EDamageDefenseOutcome PlayerDefense = EDamageDefenseOutcome::None;
		bool bFired = false, bInput = false, bMeasuredReflection = false;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRifleReflectionTest, "Portfolio.Combat.Rifle.ReflectionPIE",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRifleReflectionTest::RunTest(const FString& Parameters)
{
	using namespace RifleReflectionTests;
	const FString map = FPackageName::LongPackageNameToFilename(
		TEXT("/Game/99_Environment/Droids/Maps/L_Droid_Skirmish"), FPackageName::GetMapPackageExtension());
	for (const auto& testCase : {TPair<ECase, const TCHAR*>(ECase::Hit, TEXT("Hit")),
			{ECase::WhiteInLane, TEXT("WhiteInLane")}, {ECase::Wall, TEXT("Wall")}, {ECase::Miss, TEXT("Miss")},
			{ECase::LastBalance, TEXT("LastBalance")}, {ECase::Exposed, TEXT("Exposed")},
			{ECase::LiveShot, TEXT("LiveShot")}, {ECase::Guard, TEXT("Guard")},
			{ECase::Dodge, TEXT("Dodge")}, {ECase::Unprotected, TEXT("Unprotected")}, {ECase::Shockwave, TEXT("Shockwave")}})
	{
		ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(map));
		ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
		ADD_LATENT_AUTOMATION_COMMAND(FReflectionCase(*this, testCase.Key, testCase.Value));
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	}
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReflectionDamageTimingTest, "Portfolio.Combat.Projectile.ReflectionTimingPIE",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FReflectionDamageTimingTest::RunTest(const FString&)
{
	using namespace RifleReflectionTests;
	const FString map = FPackageName::LongPackageNameToFilename(
		TEXT("/Game/99_Environment/Droids/Maps/L_Droid_Skirmish"), FPackageName::GetMapPackageExtension());
	for (const ECase testCase : { ECase::BoostBeforeReturn, ECase::BoostAfterReturn })
	{
		const TCHAR* name = testCase == ECase::BoostBeforeReturn ? TEXT("BoostBeforeReturn") : TEXT("BoostAfterReturn");
		ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(map));
		ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
		ADD_LATENT_AUTOMATION_COMMAND(FReflectionCase(*this, testCase, name));
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	}
	return true;
}
#endif
