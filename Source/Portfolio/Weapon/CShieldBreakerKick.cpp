#include "Weapon/CShieldBreakerKick.h"

#include "Action/CAction.h"
#include "Component/CActionComponent.h"
#include "Component/CCombatSignalSourceComponent.h"
#include "Component/CCombatSignalTargetComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "ProceduralMeshComponent.h"

namespace
{
	constexpr int32 KickWindowId = 0;
}

ACShieldBreakerKick::ACShieldBreakerKick()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	StrikeShape = CreateDefaultSubobject<USphereComponent>(TEXT("FootStrikeShape"));
	StrikeShape->SetupAttachment(GetRootComponent());
	StrikeShape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Trail = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("FootTrail"));
	Trail->SetupAttachment(GetRootComponent());
	Trail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Trail->SetCastShadow(false);
	Trail->TranslucencySortPriority = 1;
}

void ACShieldBreakerKick::Tick(float InDeltaTime)
{
	Super::Tick(InDeltaTime);
	const auto* owner = Cast<ACharacter>(GetOwner());
	const auto* actions = Actions.Get();
	const auto* action = Action.Get();
	const auto* mesh = SourceMesh.Get();
	if (!IsValid(owner) || !IsValid(actions) || !IsValid(action) || !IsValid(mesh)
		|| !action->IsActive() || actions->GetActiveActionExecutor() != action
		|| actions->GetActiveActionGeneration() != Generation)
	{
		Destroy();
		return;
	}
	UAnimInstance* anim = mesh->GetAnimInstance();
	const FAnimMontageInstance* instance = IsValid(anim) ? anim->GetMontageInstanceForID(MontageId) : nullptr;
	if (!instance || instance->IsStopped())
	{
		Destroy();
		return;
	}

	const float montageTime = instance->GetPosition();
	const FVector position = mesh->GetSocketLocation(Settings.FootSocket);
	StrikeShape->SetWorldLocation(position);
	if (montageTime >= Settings.HitTime.X && montageTime < Settings.HitTime.Y)
	{
		ScanContacts(PriorFoot, position, *owner);
		if (IsActorBeingDestroyed()) return;
	}
	if (!Settings.RibbonAnchorBone.IsNone())
		DrawLegRibbon(position, *mesh, montageTime);
	else
		DrawTrail(position, *owner, montageTime);
	UpdateOuterWind(*owner, montageTime);
	PriorFoot = position;
}

void ACShieldBreakerKick::EndPlay(const EEndPlayReason::Type InReason)
{
	if (Generation != 0 && CombatSource.IsValid())
		CombatSource->NotifyHitWindowClosed(this, KickWindowId);

	if (IsValid(OuterWind)) OuterWind->DestroyComponent();
	OuterWind = nullptr;

	Super::EndPlay(InReason);
}

bool ACShieldBreakerKick::BeginKick(ACharacter& InOwner, UCActionComponent& InActions, UCAction& InAction,
	const FShieldBreakerKickSettings& InSettings)
{
	USkeletalMeshComponent* mesh = InOwner.GetMesh();
	UCCombatSignalSourceComponent* source = InOwner.FindComponentByClass<UCCombatSignalSourceComponent>();
	if (!IsValid(mesh) || !mesh->DoesSocketExist(InSettings.FootSocket) || !IsValid(source)
		|| !FMath::IsFinite(InSettings.Radius) || InSettings.Radius <= 0.f || InSettings.HitTime.ContainsNaN()
		|| InSettings.HitTime.X < 0. || InSettings.HitTime.X >= InSettings.HitTime.Y) return false;

	Settings = InSettings;
	Actions = &InActions;
	Action = &InAction;
	SourceMesh = mesh;
	CombatSource = source;
	ActionKey = InAction.GetActiveDataKey();
	Generation = InActions.GetActiveActionGeneration();
	MontageId = InAction.GetActiveMontageInstanceId();
	PriorFoot = mesh->GetSocketLocation(Settings.FootSocket);
	if (!Generation || MontageId == INDEX_NONE) return false;

	StrikeShape->SetSphereRadius(Settings.Radius);
	StrikeShape->SetWorldLocation(PriorFoot);
	AddTickPrerequisiteComponent(mesh);
	if (IsValid(Settings.TrailMaterial))
	{
		TrailMaterial = UMaterialInstanceDynamic::Create(Settings.TrailMaterial, this);
		Trail->SetMaterial(0, TrailMaterial);
	}
	source->NotifyHitWindowOpened(this, KickWindowId);
	return true;
}

void ACShieldBreakerKick::ScanContacts(const FVector& InFrom, const FVector& InTo, const ACharacter& InOwner)
{
	if (!CombatSource.IsValid()) return;

	FCollisionQueryParams query(SCENE_QUERY_STAT(ShieldBreakerKick), false, &InOwner);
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
		context.OverlapContext.OwnerActor = GetOwner();
		context.OverlapContext.DamageCauser = this;
		context.OverlapContext.OverlappedComponent = StrikeShape;
		context.OverlapContext.OverlapShape = StrikeShape;
		context.OverlapContext.OtherActor = target;
		context.OverlapContext.OtherComponent = hit.GetComponent();
		context.OverlapContext.OtherBodyIndex = hit.Item;
		context.OverlapContext.bFromSweep = true;
		context.OverlapContext.SweepResult = hit;
		context.OverlapContext.HitWindowId = KickWindowId;
		context.HitImpactContext.bHasHitResult = true;
		context.HitImpactContext.Source = EHitImpactContextSource::SweepResult;
		context.HitImpactContext.HitResult = hit;
		CombatSource->RequestCombatSignalSource(context);
		if (IsActorBeingDestroyed() || !CombatSource.IsValid()) return;
	}
}

void ACShieldBreakerKick::DrawTrail(const FVector& InPosition, const ACharacter& InOwner, float InMontageTime)
{
	if (!IsValid(TrailMaterial) || Settings.TrailWidth <= 0.f) return;
	if (InMontageTime <= Settings.TrailFadeTime.X
		&& (TrailPositions.IsEmpty() || !TrailPositions.Last().Equals(InPosition, .5f)))
		TrailPositions.Add(InPosition);
	if (TrailPositions.Num() < 2) return;

	const float fade = 1.f - FMath::GetMappedRangeValueClamped(Settings.TrailFadeTime, FVector2D(0., 1.), InMontageTime);
	TrailMaterial->SetScalarParameterValue(TEXT("Fade"), fade);
	TArray<FVector> vertices;
	TArray<FVector2D> uvs;
	TArray<int32> triangles;
	const APlayerController* controller = Cast<APlayerController>(InOwner.GetController());
	const APlayerCameraManager* camera = IsValid(controller) ? controller->PlayerCameraManager.Get() : nullptr;
	const FTransform transform = Trail->GetComponentTransform();
	const int32 last = TrailPositions.Num() - 1;
	for (int32 index = 0; index <= last; ++index)
	{
		const FVector tangent = TrailPositions[FMath::Min(index + 1, last)] - TrailPositions[FMath::Max(0, index - 1)];
		const FVector view = IsValid(camera) ? camera->GetCameraLocation() - TrailPositions[index] : InOwner.GetActorRightVector();
		const FVector offset = FVector::CrossProduct(view, tangent).GetSafeNormal()
			* (Settings.TrailWidth * .5f);
		vertices.Add(transform.InverseTransformPosition(TrailPositions[index] - offset));
		vertices.Add(transform.InverseTransformPosition(TrailPositions[index] + offset));
		uvs.Emplace(double(index) / last, 0.);
		uvs.Emplace(double(index) / last, 1.);
		if (index == 0) continue;
		const int32 edge = index * 2;
		triangles.Append({edge - 2, edge - 1, edge + 1, edge - 2, edge + 1, edge});
	}
	Trail->CreateMeshSection_LinearColor(0, vertices, triangles, {}, uvs, {}, {}, false);
}

void ACShieldBreakerKick::DrawLegRibbon(const FVector& InFoot, const USkeletalMeshComponent& InMesh, float InMontageTime)
{
	if (!IsValid(TrailMaterial)) return;
	if (InMontageTime <= Settings.RibbonEmissionEnd && InMesh.DoesSocketExist(Settings.RibbonAnchorBone))
	{
		const FVector anchor = InMesh.GetSocketLocation(Settings.RibbonAnchorBone);
		const FVector inner = FMath::Lerp(anchor, InFoot, Settings.RibbonAnchorToFoot);
		if (LegRibbonEdges.IsEmpty() || !LegRibbonEdges.Last().Key.Equals(inner, 1.)
			|| !LegRibbonEdges.Last().Value.Equals(InFoot, 1.))
			LegRibbonEdges.Emplace(inner, InFoot);
	}
	if (LegRibbonEdges.Num() < 2) return;

	const float fade = 1.f - FMath::GetMappedRangeValueClamped(Settings.TrailFadeTime, FVector2D(0., 1.), InMontageTime);
	TrailMaterial->SetScalarParameterValue(TEXT("Fade"), fade);
	const FTransform transform = Trail->GetComponentTransform();
	const int32 last = LegRibbonEdges.Num() - 1;
	TArray<FVector> vertices;
	TArray<FVector2D> uvs;
	TArray<int32> triangles;
	vertices.Reserve(LegRibbonEdges.Num() * 2);
	uvs.Reserve(vertices.Max());
	triangles.Reserve(last * 6);
	for (int32 index = 0; index <= last; ++index)
	{
		const auto& edge = LegRibbonEdges[index];
		vertices.Add(transform.InverseTransformPosition(edge.Key));
		vertices.Add(transform.InverseTransformPosition(edge.Value));
		uvs.Emplace(double(index) / last, 0.);
		uvs.Emplace(double(index) / last, 1.);
		if (index == 0) continue;
		const int32 start = index * 2;
		triangles.Append({start - 2, start - 1, start + 1, start - 2, start + 1, start});
	}
	Trail->CreateMeshSection_LinearColor(0, vertices, triangles, {}, uvs, {}, {}, false);
}

void ACShieldBreakerKick::UpdateOuterWind(const ACharacter& InOwner, float InMontageTime)
{
	if (!IsValid(Settings.OuterWindEffect) || InMontageTime < Settings.OuterWindStart) return;

	const float fade = 1.f - FMath::GetMappedRangeValueClamped(Settings.TrailFadeTime, FVector2D(0., 1.), InMontageTime);
	if (!IsValid(OuterWind) && fade > 0.f)
	{
		const FTransform transform = Settings.OuterWindTransform * InOwner.GetActorTransform();
		OuterWind = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Settings.OuterWindEffect,
			transform.GetLocation(), transform.Rotator(), transform.GetScale3D(), false, false);
		if (IsValid(OuterWind))
		{
			OuterWind->SetForceSolo(true);
			OuterWind->SetAgeUpdateMode(ENiagaraAgeUpdateMode::DesiredAge);
			OuterWind->SetCanRenderWhileSeeking(true);
			OuterWind->SetEmitterEnable(TEXT("spark"), false);
			OuterWind->SetEmitterEnable(TEXT("Slash_M002"), false);
			OuterWind->SetVariableFloat(TEXT("User.Wind_Alpha"), Settings.OuterWindOpacity);
			OuterWind->Activate(true);
		}
	}
	if (IsValid(OuterWind))
	{
		const float peakAge = FMath::Max(0.f, Settings.RibbonEmissionEnd - Settings.OuterWindStart);
		const float swingAge = FMath::Clamp(InMontageTime - Settings.OuterWindStart, 0.f, peakAge);
		OuterWind->SetVariableFloat(TEXT("User.Wind_Alpha"), Settings.OuterWindOpacity * fade);
		OuterWind->SetDesiredAge(swingAge + (1.f - fade) * peakAge);
	}
}
