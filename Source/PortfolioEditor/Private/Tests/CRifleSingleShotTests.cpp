#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

#include "Action/CAction.h"
#include "Character/Enemy/CEnemy.h"
#include "Component/CActionComponent.h"
#include "Component/CCombatSignalTargetComponent.h"
#include "Component/CHealthComponent.h"
#include "Component/CWeaponComponent.h"
#include "Weapon/CRifleWeapon.h"
#include "Weapon/CRifleRound.h"

#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/BlendSpace.h"
#include "BrainComponent.h"
#include "Components/BoxComponent.h"
#include "Components/MaterialBillboardComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Tests/AutomationEditorCommon.h"

namespace RifleReviewTests
{
	enum class EStage { Interrupt, Cover, Clear, Buried, Sidestep, Settle, Chase, Death };

	class FExerciseShot : public IAutomationLatentCommand
	{
	public:
		explicit FExerciseShot(FAutomationTestBase& InTest) : Test(InTest) {}

		bool Update() override
		{
			UWorld* world = GEditor->PlayWorld;
			if (FPlatformTime::Seconds() > Deadline)
			{
				Test.AddError(FString::Printf(TEXT("Timed out in stage %d, rounds %d, contacts %d"),
					static_cast<int32>(Stage), Shots, Contacts));
				return Finish();
			}
			if (!world) return false;
			ACharacter* player = UGameplayStatics::GetPlayerCharacter(world, 0);
			if (!IsValid(player)) return false;
			if (Stage == EStage::Death)
			{
				if (!Shooter.IsValid())
				{
					if (RemovalTime < 0.) RemovalTime = world->GetTimeSeconds();
					if (world->GetTimeSeconds() - RemovalTime < .5) return false;
					Test.TestFalse(TEXT("Owner destruction removed its equipped rifle"), DyingGun.IsValid());
					Test.TestEqual(TEXT("Lethal interruption released no additional round"), Shots, DeathShots);
					if (!FParse::Param(FCommandLine::Get(), TEXT("NullRHI")))
					{
						Test.TestTrue(TEXT("Body and equipped rifle shared intermediate dissolve values"), SyncedSamples > 1 && MaxAmountError < .001f);
						Test.TestTrue(TEXT("Static mesh particle effect sampled the rifle with the material threshold"), EffectSamples == SyncedSamples && MaxEffectError < .001f);
					}
					else
						Test.AddInfo(TEXT("No renderer: visual material progression is checked in the rendered PIE run."));
					Test.AddInfo(FString::Printf(TEXT("Death: %d simultaneous intermediate samples, max scalar difference %.6f, %d additional shots"), SyncedSamples, MaxAmountError, Shots - DeathShots));
					Test.AddInfo(FString::Printf(TEXT("Rifle-only Niagara: %d active material-matched samples, max difference %.6f"), EffectSamples, MaxEffectError));
					return Finish();
				}
				if (DyingMesh.IsValid())
				{
					auto* gunMID = Cast<UMaterialInstanceDynamic>(DyingMesh->GetMaterial(0));
					auto* bodyMID = Cast<UMaterialInstanceDynamic>(Shooter->GetMesh()->GetMaterial(0));
					float gunAmount, bodyAmount;
					if (gunMID && bodyMID && gunMID->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Amount")), gunAmount)
						&& bodyMID->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Amount")), bodyAmount) && bodyAmount > .01f && bodyAmount < .99f)
					{
						++SyncedSamples;
						MaxAmountError = FMath::Max(MaxAmountError, FMath::Abs(gunAmount - bodyAmount));
						if (DyingEffect.IsValid() && DyingEffect->IsActive() && DyingEffect->GetAttachParent() == DyingMesh.Get())
						{
							++EffectSamples;
							const float value = DyingEffect->GetOverrideParameters().GetParameterValueOrDefault<float>(
								FNiagaraVariableBase(FNiagaraTypeDefinition::GetFloatDef(), TEXT("User.Amount")), -1.f);
							MaxEffectError = FMath::Max(MaxEffectError, FMath::Abs(gunAmount - value));
						}
					}
				}
				return false;
			}
			if (!Shooter.IsValid())
			{
				for (TActorIterator<ACEnemy> it(world); it; ++it)
				{
					if (it->ActorHasTag(TEXT("RifleReviewShooter"))) Shooter = *it;
					if (it->ActorHasTag(TEXT("WhiteMeleeReview"))) Ally = *it;
				}
				if (!Test.TestTrue(TEXT("Skirmish has both placed droids"), Shooter.IsValid() && Ally.IsValid())) return Finish();
				auto* allyController = Cast<AAIController>(Ally->GetController());
				if (!Test.TestTrue(TEXT("White droid has a running AI controller"), allyController && allyController->GetBrainComponent())) return Finish();
				allyController->GetBrainComponent()->StopLogic(TEXT("Isolate the single-shot firing lane"));
				allyController->StopMovement();
				AllyStart = Ally->GetActorLocation();

				// The six-metre measurement starts at the muzzle and ends at the player's capsule.
				const FVector origin = Shooter->GetActorLocation();
				Shooter->SetActorRotation(FRotator::ZeroRotator);
				player->SetActorLocation(FVector(origin.X + 745., origin.Y, player->GetActorLocation().Z),
					false, nullptr, ETeleportType::TeleportPhysics);
				TestWorld = world;
				StartPosition = player->GetActorLocation();
				auto* receiver = player->FindComponentByClass<UCCombatSignalTargetComponent>();
				if (!Test.TestNotNull(TEXT("Playable combat receiver"), receiver)) return true;
				Receiver = receiver;
				Accepted = receiver->OnCombatSignalTargetAccepted.AddLambda([this](const FCombatSignalTargetPacket& Packet)
				{
					if (Packet.Result.DamageSpecKey.WeaponType == EWeaponType::Rifle && Packet.Result.HasAppliedDamage()) ++Contacts;
				});
				Spawned = world->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([this](AActor* Actor)
				{
					if (!Actor->IsA<ACRifleRound>()) return;
					++Shots;
					Launch = Actor->GetActorLocation();
					FlightAxis = Actor->GetActorForwardVector();
					LaunchTime = Actor->GetWorld()->GetTimeSeconds();
				}));
				Destroyed = world->AddOnActorDestroyedHandler(FOnActorDestroyed::FDelegate::CreateLambda([this](AActor* Actor)
				{
					if (!Actor->IsA<ACRifleRound>()) return;
					++Stops;
					LastStop = Actor->GetActorLocation();
					FlightSeconds = Actor->GetWorld()->GetTimeSeconds() - LaunchTime;
				}));
			}
			auto* actions = Shooter->GetActionComp();
			auto* gun = Shooter->FindComponentByClass<UCWeaponComponent>()->GetWeaponActor();
			auto* guide = IsValid(gun) ? Cast<UStaticMeshComponent>(gun->GetDefaultSubobjectByName(TEXT("AimGuide"))) : nullptr;
			const bool bPreparing = actions->GetActiveActionType() == EActionType::ComboAttack;
			const uint64 generation = actions->GetActiveActionGeneration();
			auto getPosition = [&]()
			{
				const UCAction* active = actions->GetActiveActionExecutor();
				return bPreparing && active ? Shooter->GetMesh()->GetAnimInstance()->Montage_GetPosition(active->GetActiveData().Montage) : -1.f;
			};
			if (Stage == EStage::Interrupt && bPreparing)
			{
				const float position = getPosition();
				if (position < .10f) return false;
				Test.TestTrue(TEXT("Hit inside the montage before release"), position < .5f);
				if (!Test.TestTrue(TEXT("Tracking draws a laser"), guide && !guide->bHiddenInGame)) return Finish();
				Test.TestNull(TEXT("Rifle carries no player marker"), gun->FindComponentByClass<UMaterialBillboardComponent>());
				FDefaultDamageEvent hit;
				hit.SourceActor = player;
				hit.TargetActor = Shooter.Get();
				hit.DamageSpecKey.WeaponType = EWeaponType::Sword;
				hit.DamageSpecKey.ActionType = EActionType::ComboAttack;
				hit.DamageSpecKey.ActionIndex = 0;
				hit.DamageSpec.BaseDamage = 12.f;
				hit.DamageRequestAmount.RequestDamage = 12.f;
				FDamageDeliveryReceipt receipt;
				hit.DeliveryReceipt = &receipt;
				Shooter->TakeDamage(12.f, hit, player->GetController(), player);
				Test.TestTrue(TEXT("Shooter sustained damage"), receipt.bAppliedDamage);
				Test.TestTrue(TEXT("Interrupted shot immediately clears laser"), guide->bHiddenInGame);
				Test.TestFalse(TEXT("Damaged windup ended"), actions->IsActive() && actions->GetActiveActionGeneration() == generation);
				InterruptGeneration = generation;
				Test.AddInfo(FString::Printf(TEXT("Pre-fire hit at %.3fs, generation %llu"), position, generation));
				Stage = EStage::Cover;
			}
			else if (Stage == EStage::Cover && bPreparing && generation != InterruptGeneration && !Wall.IsValid())
			{
				Test.TestEqual(TEXT("Interrupted shot produced zero rounds"), Shots, 0);
				Wall = AddWall(world, (Shooter->GetActorLocation() + player->GetActorLocation()) * .5, FVector(12.f, 140.f, 145.f));
			}
			else if (Stage == EStage::Cover && Wall.IsValid() && getPosition() > .16f && getPosition() < .45f)
			{
				Test.TestTrue(TEXT("Laser stops at front cover"), guide && !guide->bHiddenInGame &&
					FMath::Abs(GuideEnd(guide).X - Wall->GetActorLocation().X + 14.) < 4.);
				if (!bCheckedCover)
				{
					if (!guide || guide->bHiddenInGame) return Finish();
					const FVector lane = guide->GetComponentLocation();
					Ally->SetActorLocation(FVector(lane.X, lane.Y, AllyStart.Z), false, nullptr, ETeleportType::TeleportPhysics);
					AllyInitialHP = Ally->GetHealthComp()->GetCurrentHP();
					AllyInitialShield = Ally->GetHealthComp()->GetCurrentShield();
				}
				bCheckedCover = true;
			}
			else if (Stage == EStage::Cover && Stops == 1 && Wall.IsValid())
			{
				Test.TestTrue(TEXT("Sampled covered windup"), bCheckedCover);
				Test.TestEqual(TEXT("Wall contact with zero player damage"), Contacts, 0);
				Test.TestTrue(TEXT("Projectile stopped on near face of cover"), FMath::Abs(LastStop.X - Wall->GetActorLocation().X + 14.) < 4.);
				Test.AddInfo(FString::Printf(TEXT("Wall contact after %.1f cm, %d player receipts"), FVector::Distance(LastStop, Launch), Contacts));
				// Keep the same cover beside the path to test an exposed shot past its edge.
				Wall->AddActorWorldOffset(FVector(0, 180, 0));
				Backstop = AddWall(world, player->GetActorLocation() + FVector(455,0,0), FVector(12,65,120));
				Stage = EStage::Clear;
			}
			else if (Stage == EStage::Clear && getPosition() > .12f && getPosition() < .44f)
			{
				if (!Test.TestTrue(TEXT("Laser visible through target"), guide && !guide->bHiddenInGame && Backstop.IsValid())) return Finish();
				const FVector end = GuideEnd(guide);
				if (!bCheckedAllyLane)
				{
					const FVector start = 2. * guide->GetComponentLocation() - end;
					const auto* collision = CastChecked<UPrimitiveComponent>(GetDefault<ACRifleRound>()->GetRootComponent());
					FHitResult hit;
					FCollisionQueryParams query(SCENE_QUERY_STAT(RifleTestAlliedPawn), false, Shooter.Get());
					query.AddIgnoredActor(gun);
					bCheckedAllyLane = world->SweepSingleByChannel(hit, start, end, FlightAxis.Rotation().Quaternion(),
						collision->GetCollisionObjectType(), FCollisionShape::MakeBox(FVector(2.)), query,
						FCollisionResponseParams(collision->GetCollisionResponseToChannels())) && hit.GetActor() == Ally.Get();
				}
				LaserBeyondPlayer = end.X - player->GetActorLocation().X;
				Test.TestTrue(TEXT("Laser crosses player and stops at rear cover"), LaserBeyondPlayer > 400. &&
					FMath::Abs(end.X - Backstop->GetActorLocation().X + 14.) < 4.);
			}
			else if (Stage == EStage::Clear && Stops >= 2)
			{
				Test.TestEqual(TEXT("Exactly two released rounds"), Shots, 2);
				Test.TestEqual(TEXT("One applied damage receipt on clear shot"), Contacts, 1);
				Test.TestTrue(TEXT("Unfiltered sweep encounters the ally before the player"), bCheckedAllyLane);
				Test.TestTrue(TEXT("The allied droid kept its HP and shield"),
					Ally.IsValid() && Ally->GetHealthComp()->GetCurrentHP() == AllyInitialHP
					&& Ally->GetHealthComp()->GetCurrentShield() == AllyInitialShield);
				const double distance = FVector::Distance(LastStop, Launch);
				Test.TestTrue(TEXT("Clear lane near six meters"), FMath::Abs(distance - 600.) < 15.);
				Test.TestTrue(TEXT("Flight time matches 2000 cm/s within two game frames"), FMath::Abs(FlightSeconds - distance / 2000.) < .035);
				Test.AddInfo(FString::Printf(TEXT("Clear shot %.1f cm in %.3fs, %d applied damage receipt"), distance, FlightSeconds, Contacts));
				Test.TestTrue(TEXT("Rear cover measured before actual impact"), LaserBeyondPlayer > 400.);
				Test.AddInfo(FString::Printf(TEXT("Guide ended %.1f cm behind player while same shot applied damage once"), LaserBeyondPlayer));
				Backstop->Destroy();
				Wall->Destroy();
				Ally->SetActorLocation(AllyStart, false, nullptr, ETeleportType::TeleportPhysics);
				LastGeneration = generation;
				Stage = EStage::Buried;
			}
			else if (Stage == EStage::Buried && bPreparing && generation != LastGeneration && getPosition() > .32f)
			{
				auto* weapon = Shooter->FindComponentByClass<UCWeaponComponent>()->GetWeaponActor();
				TInlineComponentArray<UStaticMeshComponent*> parts(weapon);
				for (auto* part : parts)
				{
					if (!part->DoesSocketExist(TEXT("Muzzle"))) continue;
					const FVector muzzle = part->GetSocketLocation(TEXT("Muzzle"));
					FVector base = Shooter->GetActorLocation();
					base.Z = muzzle.Z;
					Wall = AddWall(world, FMath::Lerp(base, muzzle, .70), FVector(3, 70, 120));
					break;
				}
				if (!Test.TestTrue(TEXT("Muzzle protrudes past temporary cover"), Wall.IsValid())) return Finish();
				LastGeneration = generation;
			}
			else if (Stage == EStage::Buried && Wall.IsValid() && (getPosition() > .62f || !bPreparing))
			{
				Test.TestEqual(TEXT("No projectile spawned across thin wall"), Shots, 2);
				Test.TestEqual(TEXT("No damage behind muzzle cover"), Contacts, 1);
				Wall->Destroy();
				Stage = EStage::Sidestep;
			}
			else if (Stage == EStage::Sidestep)
			{
				if (!bStepping && bPreparing && generation != LastGeneration && getPosition() >= .315f)
				{
					auto* weapon = Shooter->FindComponentByClass<UCWeaponComponent>()->GetWeaponActor();
					TInlineComponentArray<UStaticMeshComponent*> parts(weapon);
					for (auto* part : parts)
						if (part->DoesSocketExist(TEXT("Muzzle"))) LockedAxis = part->GetSocketRotation(TEXT("Muzzle")).Vector();
					StartPosition = player->GetActorLocation();
					Test.TestTrue(TEXT("Laser visible at direction lock"), guide && !guide->bHiddenInGame);
					bStepping = true;
				}
				if (bStepping && Shots < 3 && guide)
				{
					Test.TestTrue(TEXT("Laser stays on locked direction while player leaves"), guide->GetUpVector().Equals(LockedAxis,.005) && !guide->bHiddenInGame);
				}
				if (bStepping && Shots < 3) player->AddMovementInput(FVector::RightVector, 1.f, true);
				if (Stops < 3) return false;
				Test.TestEqual(TEXT("Stepping off the locked line avoided all damage"), Contacts, 1);
				const double lateral = FMath::Abs(player->GetActorLocation().Y - StartPosition.Y);
				const double angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(FlightAxis, LockedAxis), -1., 1.)));
				const double deviation = FVector::CrossProduct(LastStop - Launch, FlightAxis).Size();
				Test.TestTrue(TEXT("Player moved laterally out of the path"), lateral > 40.);
				Test.TestTrue(TEXT("Release followed pre-step muzzle direction"), angle < .5);
				Test.TestTrue(TEXT("Final projectile location lies on the initial ray"), deviation < 1.);
				Test.AddInfo(FString::Printf(TEXT("Locked shot: lateral %.1f cm, axis error %.3f deg, flight deviation %.3f cm"), lateral, angle, deviation));
				SettleTime = world->GetTimeSeconds() + .10;
				Stage = EStage::Settle;
			}
			else if (Stage == EStage::Settle && world->GetTimeSeconds() >= SettleTime)
			{
				Test.TestEqual(TEXT("No repeated damage after despawn"), Contacts, 1);
				ChaseStart = Shooter->GetActorLocation();
				FVector farther = ChaseStart + FVector(1270., 0., 0.);
				farther.Z = player->GetActorLocation().Z;
				player->SetActorLocation(farther);
				SettleTime = world->GetTimeSeconds() + 8.;
				Stage = EStage::Chase;
			}
			else if (Stage == EStage::Chase)
			{
				const double traveled = FVector::Dist2D(ChaseStart, Shooter->GetActorLocation());
				const auto* mesh = Shooter->GetMesh();
				const FVector feet = mesh->GetSocketTransform(TEXT("foot_l"), RTS_Component).GetLocation()
					- mesh->GetSocketTransform(TEXT("foot_r"), RTS_Component).GetLocation();
				if (Shooter->GetVelocity().Size2D() > 30.)
				{
					PeakWalkSpeed = FMath::Max(PeakWalkSpeed, Shooter->GetVelocity().Size2D());
					if (!bSampledWalk) FirstFeet = feet;
					bSampledWalk = true;
					Stride = FMath::Max(Stride, FVector::Distance(FirstFeet, feet));
				}
				if (world->GetTimeSeconds() < SettleTime && (getPosition() < .08f || traveled < 60.)) return false;
				Test.TestTrue(TEXT("AI closed distance with a changing gait"), traveled > 60. && Stride > 12.);
				auto* blend = LoadObject<UBlendSpace>(nullptr, TEXT("/Game/00_UnitTest/Combat/DroidReview/Rifle/BS_Military_Ironsights.BS_Military_Ironsights"));
				Test.TestTrue(TEXT("Actual approach speed matches the authored walking sample"), blend && FMath::Abs(PeakWalkSpeed - blend->GetBlendParameter(1).Max) < 2.);
				Test.TestTrue(TEXT("Shooter settled at the start of the next windup"), bPreparing && Shooter->GetVelocity().Size2D() < 5.);
				Test.AddInfo(FString::Printf(TEXT("Locomotion: AI traveled %.1f cm, peak %.1f cm/s, foot separation vector changed %.1f cm, windup speed %.1f cm/s"), traveled, PeakWalkSpeed, Stride, Shooter->GetVelocity().Size2D()));
				if (!Test.TestTrue(TEXT("Enemy is aiming before lethal interruption"), guide && !guide->bHiddenInGame && IsValid(gun))) return Finish();
				DyingGun = gun;
				DyingMesh = Cast<UStaticMeshComponent>(gun->GetDefaultSubobjectByName(TEXT("RifleMesh")));
				DyingEffect = Cast<UNiagaraComponent>(gun->GetDefaultSubobjectByName(TEXT("RifleDissolveParticles")));
				Test.TestTrue(TEXT("Rifle dissolve emitter is prepared and inactive during aim"), DyingEffect.IsValid() && DyingEffect->GetAsset() && !DyingEffect->IsActive());
				DeathShots = Shots;
				FDefaultDamageEvent lethal;
				lethal.SourceActor = player;
				lethal.TargetActor = Shooter.Get();
				lethal.DamageSpecKey.WeaponType = EWeaponType::Sword;
				lethal.DamageSpecKey.ActionType = EActionType::ComboAttack;
				lethal.DamageSpec.BaseDamage = 100000.f;
				lethal.DamageRequestAmount.RequestDamage = 100000.f;
				Shooter->TakeDamage(100000.f, lethal, player->GetController(), player);
				Test.TestTrue(TEXT("Lethal hit entered death lifecycle"), Shooter->FindComponentByClass<UCHealthComponent>()->IsDead());
				for (const FName name : { FName(TEXT("AimGuide")), FName(TEXT("MuzzleGlint")) })
				{
					auto* part = Cast<UStaticMeshComponent>(gun->GetDefaultSubobjectByName(name));
					Test.TestTrue(TEXT("Death immediately hides the rifle cue"), part && part->bHiddenInGame);
				}
				Stage = EStage::Death;
			}
			return false;
		}

	private:
		static FVector GuideEnd(const UStaticMeshComponent* InGuide)
		{
			return InGuide->GetComponentLocation() + InGuide->GetUpVector() * InGuide->GetComponentScale().Z * 50.;
		}

		AActor* AddWall(UWorld* InWorld, const FVector& InPosition, const FVector& InExtent)
		{
			AActor* wall = InWorld->SpawnActor<AActor>();
			auto* box = NewObject<UBoxComponent>(wall);
			wall->SetRootComponent(box);
			box->InitBoxExtent(InExtent);
			box->SetCollisionProfileName(TEXT("BlockAll"));
			box->RegisterComponent();
			if (FParse::Param(FCommandLine::Get(), TEXT("RifleReviewCapture")))
			{
				auto* visual = NewObject<UStaticMeshComponent>(wall);
				visual->SetupAttachment(box);
				visual->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
				visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				visual->SetRelativeScale3D(InExtent / 50.);
				visual->RegisterComponent();
			}
			wall->SetActorLocation(InPosition);
			return wall;
		}

		bool Finish()
		{
			if (TestWorld.IsValid())
			{
				TestWorld->RemoveOnActorSpawnedHandler(Spawned);
				TestWorld->RemoveOnActorDestroyededHandler(Destroyed);
			}
			if (Receiver.IsValid()) Receiver->OnCombatSignalTargetAccepted.Remove(Accepted);
			if (Wall.IsValid()) Wall->Destroy();
			if (Backstop.IsValid()) Backstop->Destroy();
			return true;
		}

		FAutomationTestBase& Test;
		const double Deadline = FPlatformTime::Seconds() + (FParse::Param(FCommandLine::Get(), TEXT("RifleReviewCapture")) ? 750. : 100.);
		TWeakObjectPtr<UWorld> TestWorld;
		TWeakObjectPtr<ACEnemy> Shooter;
		TWeakObjectPtr<ACEnemy> Ally;
		FVector AllyStart = FVector::ZeroVector;
		float AllyInitialHP = 0.f;
		float AllyInitialShield = 0.f;
		TWeakObjectPtr<AActor> Wall;
		TWeakObjectPtr<UCCombatSignalTargetComponent> Receiver;
		FDelegateHandle Spawned, Destroyed, Accepted;
		EStage Stage = EStage::Interrupt;
		uint64 InterruptGeneration = 0;
		uint64 LastGeneration = 0;
		bool bStepping = false;
		bool bCheckedCover = false;
		bool bCheckedAllyLane = false;
		TWeakObjectPtr<AActor> Backstop;
		double LaserBeyondPlayer = 0.;
		TWeakObjectPtr<UNiagaraComponent> DyingEffect;
		int32 EffectSamples = 0;
		float MaxEffectError = 0.f;
		TWeakObjectPtr<AActor> DyingGun;
		TWeakObjectPtr<UStaticMeshComponent> DyingMesh;
		int32 DeathShots = 0, SyncedSamples = 0;
		float MaxAmountError = 0.f;
		double RemovalTime = -1.;
		FVector LockedAxis = FVector::ZeroVector, FlightAxis = FVector::ZeroVector, StartPosition = FVector::ZeroVector;
		FVector ChaseStart = FVector::ZeroVector, FirstFeet = FVector::ZeroVector;
		double Stride = 0.;
		double PeakWalkSpeed = 0.;
		bool bSampledWalk = false;
		int32 Shots = 0, Stops = 0, Contacts = 0;
		FVector Launch = FVector::ZeroVector, LastStop = FVector::ZeroVector;
		double LaunchTime = 0., FlightSeconds = 0., SettleTime = 0.;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRifleReviewTest, "Portfolio.Combat.Rifle.SingleShotPIE",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRifleReviewTest::RunTest(const FString& Parameters)
{
	const FString map = TEXT("/Game/99_Environment/Droids/Maps/L_Droid_Skirmish");
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(FPackageName::LongPackageNameToFilename(map, FPackageName::GetMapPackageExtension())));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(RifleReviewTests::FExerciseShot(*this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}
#endif
