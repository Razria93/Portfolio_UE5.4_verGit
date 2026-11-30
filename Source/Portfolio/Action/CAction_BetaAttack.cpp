#include "Action/CAction_BetaAttack.h"
#include "Engine/World.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimInstance.h"
#include "Weapon/CWeaponActor.h"
#include "Weapon/CShockwaveProjectile.h"

#include "Character/Player/CPlayer.h"
#include "Component/CWeaponComponent.h"
#include "Core/Debug/FCombatSignalDebug.h"

// Decision

FExecutionDecisionResult UCAction_BetaAttack::ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const
{
	FExecutionDecisionResult result;
	result.Decision = EExecutionDecision::Reject;
	if (!InQuery.IncomingPart.IsActionParticipant()) return result;

	const FActionExecutionContext& context = InQuery.IncomingPart.GetActionContext();
	const EActionType actionType = context.ActionDataKey.ActionType;
	if (!CActionTypes::IsBetaSkill(actionType)) return result;

	const ACPlayer* player = Cast<ACPlayer>(OwnerCharacter_Injected);
	if (!IsValid(player) || !IsValid(WeaponComp_Injected)) return result;

	const auto recordRejectedRequest = [&](const TCHAR* InReason)
	{
		if (context.ActionRequestSerial == 0) return;

		const int32 current = player->GetCurrentBetaEnergy();
		FCombatSignalDebug::RecordBetaEnergyForAudit(player, InReason, current, current, context.ActionRequestSerial, actionType);
	};

	if (!player->CanSpendBetaEnergy(actionType))
	{
		recordRejectedRequest(TEXT("RejectedEnergy"));
		return result;
	}

	if (!CanResolveIndependentRelationship(InQuery) || InQuery.Snapshot.ObservableOverlay.Guard.HasGuardRuntimeState()
		|| !WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Sword))
	{
		recordRejectedRequest(TEXT("RejectedState"));
		return result;
	}

	result.Decision = EExecutionDecision::Accept;
	result.Relationship = EExecutionRelationship::Independent;
	return result;
}

// Lifecycle

bool UCAction_BetaAttack::CommitStarted(uint64 InGeneration)
{
	ACPlayer* player = Cast<ACPlayer>(OwnerCharacter_Injected);
	if (!IsValid(player) || !IsValid(WeaponComp_Injected)
		|| !WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Sword)) return false;

	const EActionType actionType = GetActiveDataKey().ActionType;
	if (actionType == EActionType::Shockwave)
	{
		UAnimInstance* anim = ActiveMontageAnimInstance_Cached.Get();
		FAnimMontageInstance* instance = IsValid(anim) ? anim->GetMontageInstanceForID(GetActiveMontageInstanceId()) : nullptr;
		if (!instance) return false;

		ReleasedShockwaveMask = 0;
	}

	return player->TrySpendBetaEnergy(actionType, ActionRequestSerial_Cached);
}

void UCAction_BetaAttack::LaunchShockwave(int32 InReleaseIndex, const FShockwaveLaunchSettings& InSettings)
{
	if (!IsActive() || GetActiveDataKey().ActionType != EActionType::Shockwave || InReleaseIndex < 0 || InReleaseIndex > 2
		|| !IsValid(OwnerCharacter_Injected) || !IsValid(ActionComp_Injected) || !IsValid(WeaponComp_Injected)) return;

	const uint8 releaseBit = 1 << InReleaseIndex;
	if ((ReleasedShockwaveMask & releaseBit) != 0) return;

	UWorld* world = OwnerCharacter_Injected->GetWorld();
	const USkeletalMeshComponent* mesh = OwnerCharacter_Injected->GetMesh();
	if (!IsValid(world) || !IsValid(mesh) || !WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Sword)) return;

	const FVector direction = OwnerCharacter_Injected->GetActorForwardVector().GetSafeNormal2D();
	const FVector center = OwnerCharacter_Injected->GetActorLocation();
	const FVector handOffset = mesh->GetSocketLocation(TEXT("Hand_R_Sword")) - center;
	const FVector right = FVector::CrossProduct(FVector::UpVector, direction);
	const float forwardOffset = FMath::Max(45.f, FVector::DotProduct(handOffset, direction) + 20.f);
	const float lateralOffset = FMath::Clamp(FVector::DotProduct(handOffset, right), -30.f, 30.f);
	const FVector origin = center + direction * forwardOffset + right * lateralOffset
		+ FVector::UpVector * FMath::Clamp(handOffset.Z, 0.f, 58.f);
	FRotator rotation = direction.Rotation();
	rotation.Roll = InSettings.BladeRoll;

	const FActionDataKey key = GetActiveDataKey();
	const uint64 generation = ActionComp_Injected->GetActiveActionGeneration();
	ReleasedShockwaveMask |= releaseBit;
	AActor* weapon = WeaponComp_Injected->GetWeaponActor();
	FVector launchStart = center;
	launchStart.Z = origin.Z;
	FHitResult obstruction;
	if (ACShockwaveProjectile::FindLaunchObstruction(OwnerCharacter_Injected, weapon, launchStart, origin,
		rotation.Quaternion(), InSettings.CollisionHalfExtent, obstruction))
	{
		FCombatSignalDebug::RecordShockwaveLaunchBlockedForAudit(OwnerCharacter_Injected, generation, InReleaseIndex, obstruction);
		return;
	}

	FActorSpawnParameters spawnParams;
	spawnParams.Owner = OwnerCharacter_Injected;
	spawnParams.Instigator = OwnerCharacter_Injected;
	spawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACShockwaveProjectile* projectile = world->SpawnActor<ACShockwaveProjectile>(origin, rotation, spawnParams);
	if (!IsValid(projectile)) return;

	projectile->Launch(InSettings, direction, weapon, key, generation);
}

// Intervention

bool UCAction_BetaAttack::AllowIntervention(const FExecutionInterventionQuery& InQuery) const
{
	return InQuery.IsValidMinimal() && InQuery.IncomingPart.IsReactionParticipant();
}
