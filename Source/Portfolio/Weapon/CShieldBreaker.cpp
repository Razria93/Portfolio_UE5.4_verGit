#include "Weapon/CShieldBreaker.h"

#include "Action/CAction.h"
#include "Component/CActionComponent.h"
#include "Component/CCombatSignalSourceComponent.h"
#include "Component/CCombatSignalTargetComponent.h"

#include "Animation/AnimCompositeBase.h"
#include "Animation/AnimCurveTypes.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AttributesRuntime.h"
#include "BoneContainer.h"
#include "BonePose.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

#include <cmath>

namespace
{
	constexpr int32 HitWindowId = 0;

	// The authored hit window spans five source key intervals, including both clipped endpoints.
	constexpr int32 MaxHitIntervals = 5;
	using FHitPath = TArray<FVector, TInlineAllocator<MaxHitIntervals + 1>>;

	bool CanReconstructPath(const FAnimMontageInstance& InInstance, float InPriorTime, const ACharacter& InOwner)
	{
		if (InPriorTime < 0.f || !InInstance.IsPlaying() || InInstance.GetDeltaMoved() <= 0.f
			|| InInstance.GetPosition() <= InInstance.GetPreviousPosition()
			|| !FMath::IsNearlyEqual(InInstance.GetPreviousPosition(), InPriorTime)
			|| !FMath::IsNearlyEqual(InInstance.GetDeltaMoved(), InInstance.GetPosition() - InPriorTime,
				UE_KINDA_SMALL_NUMBER)) return false;

		const auto* movement = InOwner.GetCharacterMovement();
		return IsValid(movement) && !movement->bJustTeleported && !movement->bTeleportedSinceLastUpdate
			&& movement->GetLastUpdateLocation().Equals(InOwner.GetActorLocation(), UE_KINDA_SMALL_NUMBER);
	}

	bool SampleHitPath(const FAnimMontageInstance& InInstance, const FShieldBreakerSettings& InSettings,
		const USkeletalMeshComponent& InMesh, const FTransform& InPriorMesh, const FVector& InPriorFoot,
		const FVector& InCurrentFoot, FHitPath& OutPoints)
	{
		const UAnimMontage* montage = InInstance.Montage;
		if (!IsValid(montage) || montage->SlotAnimTracks.Num() != 1) return false;

		// Sample only [open, close). Montage positions are floats, authored limits are doubles.
		const float previous = InInstance.GetPreviousPosition();
		const float current = InInstance.GetPosition();
		float start = FMath::Max(previous, static_cast<float>(InSettings.HitTime.X));
		float end = FMath::Min(current, static_cast<float>(InSettings.HitTime.Y));
		if (start < InSettings.HitTime.X) start = std::nextafter(start, current);
		if (end >= InSettings.HitTime.Y) end = std::nextafter(end, previous);
		if (start >= end) return false;

		const FAnimTrack& track = montage->SlotAnimTracks[0].AnimTrack;
		const FAnimSegment* segment = track.GetSegmentAtTime(start);
		if (!segment || !segment->IsValid() || segment != track.GetSegmentAtTime(end)
			|| segment->LoopingCount != 1 || segment->GetValidPlayRate() <= 0.f) return false;

		float firstTime = 0.f;
		float lastTime = 0.f;
		const auto* sequence = Cast<UAnimSequence>(segment->GetAnimationData(start, firstTime));
		if (!IsValid(sequence) || sequence->IsValidAdditive()
			|| sequence != segment->GetAnimationData(end, lastTime) || lastTime <= firstTime) return false;

		const FFrameRate rate = sequence->GetSamplingFrameRate();
		if (!rate.IsValid()) return false;
		const double firstFrame = firstTime * rate.AsDecimal();
		const double lastFrame = lastTime * rate.AsDecimal();
		const int32 firstInterior = FMath::FloorToInt(firstFrame + UE_KINDA_SMALL_NUMBER) + 1;
		const int32 endExclusive = FMath::CeilToInt(lastFrame - UE_KINDA_SMALL_NUMBER);
		const int32 intervals = 1 + FMath::Max(0, endExclusive - firstInterior);
		if (intervals > MaxHitIntervals) return false;
		if (intervals == 1 && start == previous && end == current)
		{
			OutPoints.Add(InPriorFoot);
			OutPoints.Add(InCurrentFoot);
			return true;
		}

		FTransform offset;
		int32 boneIndex = INDEX_NONE;
		if (!InMesh.GetSocketInfoByName(InSettings.FootSocket, offset, boneIndex))
		{
			boneIndex = InMesh.GetBoneIndex(InSettings.FootSocket);
			offset = FTransform::Identity;
		}
		const FBoneContainer& bones = InMesh.GetAnimInstance()->GetRequiredBones();
		if (boneIndex == INDEX_NONE || !bones.IsValid()
			|| bones.GetSkeletalMeshAsset() != InMesh.GetSkeletalMeshAsset()) return false;
		const FCompactPoseBoneIndex foot = bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(boneIndex));
		if (!foot.IsValid()) return false;

		const FTransform& currentMesh = InMesh.GetComponentTransform();
		for (int32 i = 0; i <= intervals; ++i)
		{
			if (i == 0 && start == previous)
			{
				OutPoints.Add(InPriorFoot);
				continue;
			}
			if (i == intervals && end == current)
			{
				OutPoints.Add(InCurrentFoot);
				continue;
			}

			// Evaluate the slot without moving the live mesh or replaying its notifies.
			double time = start;
			if (i == intervals)
				time = end;
			else if (i > 0)
				time += (firstInterior + i - 1 - firstFrame) / (rate.AsDecimal() * segment->GetValidPlayRate());

			FMemMark mark(FMemStack::Get());
			FCompactPose pose;
			pose.SetBoneContainer(&bones);
			FBlendedCurve curve;
			curve.InitFrom(bones);
			UE::Anim::FStackAttributeContainer attributes;
			FAnimationPoseData data(pose, curve, attributes);
			track.GetAnimationPose(data, FAnimExtractContext(time));

			FCSPose<FCompactPose> componentPose;
			componentPose.InitPose(MoveTemp(pose));
			const FTransform socket = offset * componentPose.GetComponentSpaceTransform(foot);
			const double alpha = (time - previous) / (current - previous);
			FTransform meshTransform;
			meshTransform.Blend(InPriorMesh, currentMesh, alpha);
			const FVector point = meshTransform.TransformPosition(socket.GetTranslation());
			if (point.ContainsNaN()) return false;
			OutPoints.Add(point);
		}
		return true;
	}
}

ACShieldBreaker::ACShieldBreaker()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	StrikeShape = CreateDefaultSubobject<USphereComponent>(TEXT("FootStrikeShape"));
	StrikeShape->SetupAttachment(GetRootComponent());
	StrikeShape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ACShieldBreaker::Tick(float InDeltaTime)
{
	Super::Tick(InDeltaTime);
	const auto* owner = Cast<ACharacter>(GetOwner());
	const FAnimMontageInstance* instance = GetOwnedMontage();
	if (!IsValid(owner) || !instance)
	{
		Destroy();
		return;
	}

	const auto* mesh = SourceMesh.Get();
	const float montageTime = instance->GetPosition();
	const FVector position = mesh->GetSocketLocation(Settings.FootSocket);
	StrikeShape->SetWorldLocation(position);
	if (montageTime >= Settings.HitTime.X && PriorTime < Settings.HitTime.Y)
	{
		FHitPath points;
		const bool bContinuous = CanReconstructPath(*instance, PriorTime, *owner);
		if (bContinuous && SampleHitPath(*instance, Settings, *mesh, PriorMesh, PriorFoot, position, points))
		{
			for (int32 i = 1; i < points.Num(); ++i)
			{
				if (!ScanContacts(points[i - 1], points[i], *owner)) return;
			}
		}
		else if (montageTime < Settings.HitTime.Y)
		{
			// Never connect unrelated poses or extrapolate across an unsupported boundary.
			const bool bUsePriorFoot = bContinuous && PriorTime >= Settings.HitTime.X;
			if (!ScanContacts(bUsePriorFoot ? PriorFoot : position, position, *owner)) return;
		}
	}
	PriorFoot = position;
	PriorMesh = mesh->GetComponentTransform();
	PriorTime = montageTime;
}

void ACShieldBreaker::EndPlay(const EEndPlayReason::Type InReason)
{
	if (Generation != 0 && CombatSource.IsValid())
		CombatSource->NotifyHitWindowClosed(this, HitWindowId);

	Super::EndPlay(InReason);
}

bool ACShieldBreaker::InitializeHitDetection(ACharacter& InOwner, UCActionComponent& InActions, UCAction& InAction,
	const FShieldBreakerSettings& InSettings)
{
	USkeletalMeshComponent* mesh = InOwner.GetMesh();
	UCCombatSignalSourceComponent* source = InOwner.FindComponentByClass<UCCombatSignalSourceComponent>();
	if (!IsValid(mesh) || !mesh->DoesSocketExist(InSettings.FootSocket) || !IsValid(source)
		|| !FMath::IsFinite(InSettings.Radius) || InSettings.Radius <= 0.f || InSettings.HitTime.ContainsNaN()
		|| InSettings.HitTime.X < 0. || InSettings.HitTime.X >= InSettings.HitTime.Y) return false;

	const uint64 generation = InActions.GetActiveActionGeneration();
	const int32 montageId = InAction.GetActiveMontageInstanceId();
	auto* anim = mesh->GetAnimInstance();
	if (Generation != 0 || !generation || montageId == INDEX_NONE || !IsValid(anim)
		|| !InActions.IsCurrentActionExecution(&InAction, generation)) return false;

	const FAnimMontageInstance* instance = anim->GetMontageInstanceForID(montageId);
	if (!instance || instance->IsStopped()) return false;

	Settings = InSettings;
	Actions = &InActions;
	Action = &InAction;
	SourceMesh = mesh;
	SourceAnim = anim;
	CombatSource = source;
	ActionKey = InAction.GetActiveDataKey();
	Generation = generation;
	MontageId = montageId;
	PriorFoot = mesh->GetSocketLocation(Settings.FootSocket);

	StrikeShape->SetSphereRadius(Settings.Radius);
	StrikeShape->SetWorldLocation(PriorFoot);
	AddTickPrerequisiteComponent(mesh);
	source->NotifyHitWindowOpened(this, HitWindowId);
	return true;
}

const FAnimMontageInstance* ACShieldBreaker::GetOwnedMontage() const
{
	const auto* actions = Actions.Get();
	const auto* action = Action.Get();
	const auto* mesh = SourceMesh.Get();
	auto* anim = SourceAnim.Get();
	if (!IsValid(actions) || !IsValid(action) || !IsValid(mesh) || !IsValid(anim)
		|| mesh->GetAnimInstance() != anim || !action->IsActive()
		|| !actions->IsCurrentActionExecution(action, Generation)
		|| action->GetActiveMontageInstanceId() != MontageId) return nullptr;

	const FAnimMontageInstance* instance = anim->GetMontageInstanceForID(MontageId);
	return instance && !instance->IsStopped() ? instance : nullptr;
}

bool ACShieldBreaker::ScanContacts(const FVector& InFrom, const FVector& InTo, const ACharacter& InOwner)
{
	if (!CombatSource.IsValid()) return false;

	FCollisionQueryParams query(SCENE_QUERY_STAT(ShieldBreaker), false, &InOwner);
	query.AddIgnoredActor(this);
	TArray<FHitResult> hits;
	GetWorld()->SweepMultiByObjectType(hits, InFrom, InTo, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		StrikeShape->GetCollisionShape(), query);
	const auto* actions = Actions.Get();
	const bool bCheckOwnerObstruction = IsValid(actions) && actions->GetShieldBreakerAdvanceDistance() > 0.f;
	const FCollisionObjectQueryParams levelGeometry(ECC_WorldStatic);
	for (const FHitResult& hit : hits)
	{
		AActor* target = hit.GetActor();
		if (!IsValid(target) || !IsValid(hit.GetComponent()) || Contacted.Contains(target)
			|| !target->FindComponentByClass<UCCombatSignalTargetComponent>()) continue;

		if (GetWorld()->LineTraceTestByObjectType(InFrom, hit.ImpactPoint, levelGeometry, query)) continue;
		// A raised foot may already be across the wall when the hit window opens.
		if (bCheckOwnerObstruction
			&& GetWorld()->LineTraceTestByObjectType(InOwner.GetActorLocation(), hit.ImpactPoint, levelGeometry, query)) continue;

		Contacted.Add(target);
		FHitContext context;
		context.ActionDataKey = ActionKey;
		context.SourceActionGeneration = Generation;
		context.WeaponContext.WeaponType = EWeaponType::Sword;
		context.HitIndex = 1;
		context.SetSweepContact(*this, StrikeShape, HitWindowId, hit);
		CombatSource->RequestCombatSignalSource(context);
		if (IsActorBeingDestroyed() || !CombatSource.IsValid() || !GetOwnedMontage()) return false;
	}
	return true;
}
