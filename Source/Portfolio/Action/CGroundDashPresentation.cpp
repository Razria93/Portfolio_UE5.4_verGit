#include "Action/CGroundDashPresentation.h"

#include "Component/CWeaponComponent.h"
#include "Component/CWeaponTrailComponent.h"
#include "DataAsset/CWeaponTrailDataAsset.h"
#include "Notify/CAnimNotifyState_Collision.h"
#include "Type/CCombatSignalTargetTypes.h"
#include "Weapon/CWeaponActor.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "MaterialShared.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "ProceduralMeshComponent.h"

namespace
{
	constexpr float AdvanceEpsilon = .45f;
	constexpr float BlockedTravelRatio = .75f;
	constexpr float TailFadeSeconds = .20f;
	constexpr float ImpactTravelSeconds = 16.f / 60.f;
	constexpr float ImpactLifetime = 22.f / 60.f;
	constexpr float CounterRushFocusLeadSeconds = 1.f / 60.f;
	const FName FadeName(TEXT("Fade"));

	struct FStripMesh
	{
		TArray<FVector> Vertices;
		TArray<FVector2D> UVs;
		TArray<int32> Indices;

		void AddStrip(const TArray<FVector>& InPoints, int32 InColumns)
		{
			const int32 start = Vertices.Num();
			const int32 rows = InPoints.Num() / InColumns;
			if (rows < 2) return;
			Vertices.Append(InPoints);
			for (int32 row = 0; row < rows; ++row)
			{
				for (int32 col = 0; col < InColumns; ++col)
				{
					UVs.Emplace(double(row) / (rows - 1), double(col) / (InColumns - 1));
					if (row == 0 || col == 0) continue;
					const int32 index = start + row * InColumns + col;
					Indices.Append({index - InColumns - 1, index - InColumns, index,
						index - InColumns - 1, index, index - 1});
				}
			}
		}

		void Draw(UProceduralMeshComponent& InMesh) const
		{
			if (Indices.IsEmpty()) return;
			TArray<FVector> local = Vertices;
			for (FVector& vertex : local)
				vertex = InMesh.GetComponentTransform().InverseTransformPosition(vertex);
			InMesh.CreateMeshSection_LinearColor(0, local, Indices, {}, UVs, {}, {}, false);
		}
	};

	void DestroyEffect(TObjectPtr<UNiagaraComponent>& InOutComponent)
	{
		if (IsValid(InOutComponent)) InOutComponent->DestroyComponent();
		InOutComponent = nullptr;
	}
}

ACGroundDashPresentation::ACGroundDashPresentation()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	ArmTails = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ArmTails"));
	LegTails = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("LegTails"));
	ImpactSurface = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ImpactSurface"));
	for (UProceduralMeshComponent* mesh : {ArmTails.Get(), LegTails.Get(), ImpactSurface.Get()})
	{
		mesh->SetupAttachment(GetRootComponent());
		mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		mesh->SetCastShadow(false);
	}
	ArmTails->TranslucencySortPriority = 2;
	LegTails->TranslucencySortPriority = 1;
	ImpactSurface->TranslucencySortPriority = 4;
}

void ACGroundDashPresentation::BeginPlay()
{
	Super::BeginPlay();

	if (bUsePreparedFocusBlendable && FocusMaterial)
	{
		FocusMaterial->EnsureIsComplete();
	}
}

void ACGroundDashPresentation::Tick(float InDeltaTime)
{
	Super::Tick(InDeltaTime);
	ACharacter* player = Player.Get();
	APlayerController* controller = player ? Cast<APlayerController>(player->GetController()) : nullptr;
	if (!IsValid(controller) || !IsValid(controller->PlayerCameraManager))
	{
		Clear();
		return;
	}

	const float now = GetWorld()->GetTimeSeconds();
	if (Generation) UpdateRush(*player, *controller, now, InDeltaTime);

	if (StopTime >= 0.f)
	{
		const float fade = 1.f - (now - StopTime) / TailFadeSeconds;
		if (fade > 0.f)
		{
			UpdateTails(controller->PlayerCameraManager->GetCameraLocation(), fade);
		}
		else
		{
			ArmTails->ClearAllMeshSections();
			LegTails->ClearAllMeshSections();
			for (auto& path : LimbPaths) path.Reset();
			StopTime = -1.f;
		}
	}
	if (Launch && now - LaunchTime > 1.08f) DestroyEffect(Launch);
	if (PendingContactWeapon.IsValid()) TryPlayCounterRushContact();
	if (ImpactTime >= 0.f) UpdateImpact(now);
	if (!Generation && StopTime < 0.f && !Launch && ImpactTime < 0.f) Clear();
}

void ACGroundDashPresentation::EndPlay(const EEndPlayReason::Type InReason)
{
	Clear();
	Super::EndPlay(InReason);
}

ACGroundDashPresentation* ACGroundDashPresentation::Find(const AActor& InOwner)
{
	UWorld* world = InOwner.GetWorld();
	if (!world) return nullptr;
	for (TActorIterator<ACGroundDashPresentation> actor(world); actor; ++actor)
		return *actor;
	return nullptr;
}

UAnimMontage* ACGroundDashPresentation::ResolveMontage(const UAnimMontage* InMontage) const
{
	return SourceMontage && InMontage == SourceMontage && LaunchSystem && ImpactRingSystem && WeaponTrails
		&& TailMaterial && ImpactMaterial && FocusMaterial ? ReviewMontage.Get() : nullptr;
}

bool ACGroundDashPresentation::SupportsCounterRush() const
{
	return bUseCounterRushPresentation && bUsePreparedFocusBlendable && LaunchSystem && ImpactRingSystem
		&& TailMaterial && ImpactMaterial && FocusMaterial;
}

void ACGroundDashPresentation::Start(ACharacter& InOwner, AActor& InTarget, uint64 InGeneration,
	int32 InMontageId, const FVector& InDirection, float InTravelSpeed, UAnimMontage* InCounterRushMontage)
{
	Clear();
	Player = &InOwner;
	Target = &InTarget;
	Generation = InGeneration;
	MontageId = InMontageId;
	Direction = InDirection;
	Origin = LastLocation = InOwner.GetActorLocation();
	DistanceWeight = FVector::DistSquared(Origin, InTarget.GetActorLocation()) < FMath::Square(400.) ? .69f : 1.f;
	TravelSpeed = InTravelSpeed;
	bBladeStarted = bImpacted = false;
	CounterRushMontage = InCounterRushMontage;
	CounterRushStrikeStart = 0.f;
	if (InCounterRushMontage)
	{
		CounterRushStrikeStart = InCounterRushMontage->GetPlayLength();
		for (const FAnimNotifyEvent& notify : InCounterRushMontage->Notifies)
		{
			if (Cast<UCAnimNotifyState_Collision>(notify.NotifyStateClass))
				CounterRushStrikeStart = FMath::Min(CounterRushStrikeStart, notify.GetTriggerTime());
		}
	}

	ArmMaterial = UMaterialInstanceDynamic::Create(TailMaterial, this);
	LegMaterial = UMaterialInstanceDynamic::Create(TailMaterial, this);
	ImpactInstance = UMaterialInstanceDynamic::Create(ImpactMaterial, this);
	ArmTails->SetMaterial(0, ArmMaterial);
	LegTails->SetMaterial(0, LegMaterial);
	ImpactSurface->SetMaterial(0, ImpactInstance);
	FocusCamera = InOwner.FindComponentByClass<UCameraComponent>();
	if (FocusCamera.IsValid() && !bUsePreparedFocusBlendable)
	{
		FocusInstance = UMaterialInstanceDynamic::Create(FocusMaterial, this);
		FocusCamera->AddOrUpdateBlendable(FocusInstance, 1.f);
	}
	SampleLimbs(InOwner);
	SetActorTickEnabled(true);
}

void ACGroundDashPresentation::Stop(uint64 InGeneration)
{
	if (!InGeneration || Generation != InGeneration) return;
	Generation = 0;
	PendingContactWeapon.Reset();
	PendingContactTarget.Reset();
	if (bUsePreparedFocusBlendable) ReleaseFocus(FocusCamera.Get(), FocusInstance);
	else if (FocusInstance) FocusInstance->SetScalarParameterValue(TEXT("Focus"), 0.f);
	DestroyEffect(Blade);
	if (LaunchTime >= 0.f && StopTime < 0.f && !LimbPaths[0].IsEmpty())
		StopTime = GetWorld()->GetTimeSeconds();
}

bool ACGroundDashPresentation::TryPlayImpact(const FCombatSignalTargetPacket& InPacket)
{
	const auto& payload = InPacket.Payload;
	ACharacter* player = Player.Get();
	if (!Generation || Generation != payload.SourceActionGeneration || !player || player != payload.SourceActor)
		return false;
	const EActionType action = CounterRushMontage.IsValid() ? EActionType::CounterRush : EActionType::GroundDash;
	if (payload.DamageSpecKey.ActionType != action) return false;
	if (bImpacted) return true;
	const auto* targetCapsule = IsValid(payload.TargetActor) ? payload.TargetActor->FindComponentByClass<UCapsuleComponent>() : nullptr;
	if (!targetCapsule) return false;

	bImpacted = true;
	const UCapsuleComponent& source = *player->GetCapsuleComponent();
	const FVector sourceCenter = source.GetComponentLocation();
	const FVector targetCenter = targetCapsule->GetComponentLocation();
	const double gap = FVector::Dist2D(sourceCenter, targetCenter);
	const double sourceRadius = source.GetScaledCapsuleRadius();
	const double targetRadius = targetCapsule->GetScaledCapsuleRadius();
	const FVector line = (targetCenter - sourceCenter).GetSafeNormal2D(UE_SMALL_NUMBER, Direction);
	ImpactAxis = -Direction;
	ImpactOrigin = sourceCenter + line * FMath::Clamp((gap + sourceRadius - targetRadius) * .5, 0., gap);
	const float halfHeight = targetCapsule->GetScaledCapsuleHalfHeight();
	ImpactOrigin.Z = targetCenter.Z + halfHeight * .28f;
	ImpactRadius = FMath::Max(52., targetRadius * 1.10);
	ImpactHeight = halfHeight * .65f;
	ImpactTravel = FMath::Max(1., (sourceCenter - ImpactOrigin).Dot(ImpactAxis)) + sourceRadius + 44.;
	ImpactTime = GetWorld()->GetTimeSeconds();
	if (bUsePreparedFocusBlendable) ReleaseFocus(FocusCamera.Get(), FocusInstance);
	else if (FocusInstance) FocusInstance->SetScalarParameterValue(TEXT("Focus"), 0.f);
	ImpactRing = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, ImpactRingSystem, ImpactOrigin,
		ImpactAxis.Rotation(), FVector(.68, .84, .79), false, false, ENCPoolMethod::None, false);
	if (ImpactRing)
	{
		ImpactRing->SetEmitterEnable(TEXT("Small_Wave"), false);
		ImpactRing->SetEmitterEnable(TEXT("Large_Wave"), false);
		ImpactRing->Activate(true);
	}
	if (action == EActionType::CounterRush && CounterRushContactSystem && InPacket.Context.HitImpactContext.IsValidMinimal())
	{
		const auto* weapon = Cast<ACWeaponActor>(payload.DamageCauser);
		const auto* victim = Cast<ACharacter>(payload.TargetActor);
		auto* mesh = weapon ? weapon->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
		if (victim && mesh && mesh->DoesSocketExist(TEXT("TrailStart")) && mesh->DoesSocketExist(TEXT("TrailEnd")))
		{
			PendingContactWeapon = mesh;
			PendingContactTarget = victim->GetMesh();
			TryPlayCounterRushContact();
		}
	}

	UpdateImpact(ImpactTime);
	return true;
}

void ACGroundDashPresentation::UpdatePreparedFocus(UCameraComponent* InCamera, UMaterialInterface* InMaterial,
	TObjectPtr<UMaterialInstanceDynamic>& InOutInstance, float InStrength)
{
	const UWorld* world = IsValid(InCamera) ? InCamera->GetWorld() : nullptr;
	if (!world || !IsValid(InMaterial) || !FMath::IsFinite(InStrength) || InStrength <= KINDA_SMALL_NUMBER)
	{
		ReleaseFocus(InCamera, InOutInstance);
		return;
	}

	const FMaterialResource* resource = InMaterial->GetMaterialResource(world->GetFeatureLevel());
	const FMaterialShaderMap* shaderMap = resource ? resource->GetGameThreadShaderMap() : nullptr;
	if (!shaderMap || !shaderMap->IsCompilationFinalized() || !shaderMap->IsValidForRendering())
	{
		ReleaseFocus(InCamera, InOutInstance);
		return;
	}

	if (InOutInstance)
	{
		InOutInstance->SetScalarParameterValue(TEXT("Focus"), InStrength);
		return;
	}

	InOutInstance = UMaterialInstanceDynamic::Create(InMaterial, InCamera);
	if (InOutInstance)
	{
		InOutInstance->SetScalarParameterValue(TEXT("Focus"), InStrength);
		InCamera->AddOrUpdateBlendable(InOutInstance, 1.f);
	}
}

void ACGroundDashPresentation::ReleaseFocus(UCameraComponent* InCamera, TObjectPtr<UMaterialInstanceDynamic>& InOutInstance)
{
	if (IsValid(InCamera) && InOutInstance) InCamera->RemoveBlendable(InOutInstance);
	InOutInstance = nullptr;
}

void ACGroundDashPresentation::Clear()
{
	ReleaseFocus(FocusCamera.Get(), FocusInstance);
	FocusCamera.Reset();
	DestroyEffect(Blade);
	DestroyEffect(Launch);
	DestroyEffect(ImpactRing);
	ArmTails->ClearAllMeshSections();
	LegTails->ClearAllMeshSections();
	ImpactSurface->ClearAllMeshSections();
	PendingContactWeapon.Reset();
	PendingContactTarget.Reset();
	for (auto& path : LimbPaths) path.Reset();
	Player.Reset();
	Target.Reset();
	CounterRushMontage.Reset();
	LaunchTime = StopTime = ImpactTime = -1.f;
	Generation = 0;
	MontageId = INDEX_NONE;
	SetActorTickEnabled(false);
}

void ACGroundDashPresentation::UpdateRush(const ACharacter& InOwner, APlayerController& InController,
	float InTime, float InDeltaTime)
{
	UAnimInstance* anim = InOwner.GetMesh()->GetAnimInstance();
	const FAnimMontageInstance* montage = anim ? anim->GetMontageInstanceForID(MontageId) : nullptr;
	const UAnimMontage* counterMontage = CounterRushMontage.Get();
	const bool bIsCounterRush = counterMontage != nullptr;
	const UAnimMontage* expectedMontage = bIsCounterRush ? counterMontage : ReviewMontage.Get();
	if (!montage || montage->Montage != expectedMontage)
	{
		Stop(Generation);
		return;
	}

	const float position = montage->GetPosition();
	const FVector current = InOwner.GetActorLocation();
	const double advance = (current - LastLocation).Dot(Direction);
	LastLocation = current;
	// A wall can consume part of the movement step before the capsule comes to a stop.
	const double minimumAdvance = LaunchTime < 0.f ? AdvanceEpsilon
		: FMath::Max(AdvanceEpsilon, TravelSpeed * InDeltaTime * BlockedTravelRatio);
	const bool bInTravelWindow = bIsCounterRush ? TravelSpeed > 0.f && position < CounterRushStrikeStart : position <= .23f;
	const bool bAdvancing = bInTravelWindow && StopTime < 0.f && !LimbPaths[0].IsEmpty()
		&& advance > minimumAdvance && !bImpacted;
	if (bAdvancing)
	{
		if (LaunchTime < 0.f) PlayLaunch();
		SampleLimbs(InOwner);
		UpdateTails(InController.PlayerCameraManager->GetCameraLocation(), 1.f);
	}
	else if (LaunchTime >= 0.f && StopTime < 0.f && !LimbPaths[0].IsEmpty())
	{
		StopTime = InTime;
	}

	float focus = 0.f;
	const float focusEnd = bIsCounterRush ? CounterRushStrikeStart - CounterRushFocusLeadSeconds : .164f;
	const float focusCutoff = bIsCounterRush ? focusEnd : .158f;
	if (bAdvancing && position < focusCutoff && LaunchTime >= 0.f)
	{
		const float rampIn = .5f + (InTime - LaunchTime) * 30.f;
		const float rampOut = FMath::Max(0.f, (focusEnd - position) / .036f);
		focus = FocusStrength * DistanceWeight * FMath::Min3(1.f, rampIn, rampOut);
	}
	SetFocus(InController, InOwner, focus);

	if (!bIsCounterRush && !bBladeStarted && position >= BladeWindow.X && position <= BladeWindow.Y)
		StartBlade(InOwner);
	if (Blade && position > BladeWindow.Y) DestroyEffect(Blade);
}

void ACGroundDashPresentation::SampleLimbs(const ACharacter& InOwner)
{
	static const FName joints[] = {TEXT("lowerarm_l"), TEXT("lowerarm_r"), TEXT("calf_l"), TEXT("calf_r")};
	static const FName ends[] = {TEXT("hand_l"), TEXT("hand_r"), TEXT("foot_l"), TEXT("foot_r")};
	const USkeletalMeshComponent& mesh = *InOwner.GetMesh();
	const FVector right = InOwner.GetActorRightVector();
	for (int32 index = 0; index < UE_ARRAY_COUNT(joints); ++index)
	{
		if (!mesh.DoesSocketExist(joints[index]) || !mesh.DoesSocketExist(ends[index])) continue;
		const FVector root = mesh.GetSocketLocation(joints[index]);
		const FVector end = mesh.GetSocketLocation(ends[index]);
		const FVector offset = right * ((index % 2 == 0 ? 1. : -1.) * (index < 2 ? 3. : 1.5));
		LimbPaths[index].Add(FMath::Lerp(root, end, index < 2 ? .11 : .15) + offset);
	}
}

void ACGroundDashPresentation::UpdateTails(const FVector& InCameraPosition, float InFade)
{
	static const double widths[] = {2.30, 2.05, 1.35, 1.18};
	const FVector right(-Direction.Y, Direction.X, 0.);
	FStripMesh arms;
	FStripMesh legs;
	for (int32 index = 0; index < UE_ARRAY_COUNT(widths); ++index)
	{
		const auto& path = LimbPaths[index];
		if (path.Num() < 2) continue;
		TArray<FVector> points = path;
		for (int32 row = 1; row + 1 < path.Num(); ++row)
			points[row] = path[row] * .76 + (path[row - 1] + path[row + 1]) * .12;
		TArray<FVector> strip;
		for (int32 row = 0; row < points.Num(); ++row)
		{
			const FVector& point = points[row];
			const FVector along = points[FMath::Min(row + 1, points.Num() - 1)] - points[FMath::Max(0, row - 1)];
			const FVector across = FVector::CrossProduct(along, InCameraPosition - point)
				.GetSafeNormal(.01, right) * (widths[index] * (.72 + FMath::Min(row, 3) * .10));
			strip.Append({point - across, point + across});
		}
		(index < 2 ? arms : legs).AddStrip(strip, 2);
	}
	arms.Draw(*ArmTails);
	legs.Draw(*LegTails);
	ArmMaterial->SetScalarParameterValue(FadeName, InFade);
	LegMaterial->SetScalarParameterValue(FadeName, InFade * .72f);
}

void ACGroundDashPresentation::SetFocus(APlayerController& InController, const ACharacter& InOwner, float InStrength)
{
	if (bUsePreparedFocusBlendable)
		UpdatePreparedFocus(FocusCamera.Get(), FocusMaterial, FocusInstance, InStrength);
	if (!FocusInstance) return;
	if (InStrength > 0.f && Target.IsValid())
	{
		const FVector center = InOwner.GetActorLocation() * .44 + Target->GetActorLocation() * .56 + FVector(0., 0., 30.);
		FVector2D pixel;
		int32 width = 0;
		int32 height = 0;
		InController.GetViewportSize(width, height);
		if (width > 0 && height > 0 && InController.ProjectWorldLocationToScreen(center, pixel, true))
			FocusInstance->SetVectorParameterValue(TEXT("FocusCenter"),
				FLinearColor(FMath::Clamp(pixel.X / width, .34, .66), FMath::Clamp(pixel.Y / height, .33, .61), 0.f, 0.f));
	}
	if (!bUsePreparedFocusBlendable) FocusInstance->SetScalarParameterValue(TEXT("Focus"), InStrength);
}

void ACGroundDashPresentation::PlayLaunch()
{
	LaunchTime = GetWorld()->GetTimeSeconds();
	Launch = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, LaunchSystem, Origin + FVector(0., 0., 27.),
		Direction.Rotation(), FVector(.99), false, false, ENCPoolMethod::None, false);
	if (!Launch) return;
	Launch->SetForceSolo(true);
	Launch->SetEmitterEnable(TEXT("Spiral"), false);
	Launch->SetEmitterEnable(TEXT("Debris"), false);
	Launch->SetVariableBool(TEXT("User.User_InfiniteWake"), false);
	Launch->SetVariableLinearColor(TEXT("User.User_Color"), FLinearColor(.92f, .94f, .96f, .74f));
	Launch->SetVariableFloat(TEXT("User.User_SpawnRate"), 0.f);
	Launch->Activate(true);
	Launch->AdvanceSimulation(1, 1.f / 60.f);
	Launch->SetVariableFloat(TEXT("User.User_SpawnRate"), 65.f);
	Launch->AdvanceSimulation(1, 1.f / 60.f);
	Launch->SetVariableFloat(TEXT("User.User_SpawnRate"), 0.f);
}

void ACGroundDashPresentation::StartBlade(const ACharacter& InOwner)
{
	bBladeStarted = true;
	const auto* weaponComp = InOwner.FindComponentByClass<UCWeaponComponent>();
	ACWeaponActor* weapon = weaponComp ? weaponComp->GetWeaponActor() : nullptr;
	const auto* counter = WeaponTrails->FindTrailDefinition(TEXT("CounterRush_Trail"));
	const auto* white = WeaponTrails->FindTrailDefinition(TEXT("SlashOverheadRibbon"));
	USkeletalMeshComponent* mesh = weapon ? weapon->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
	if (!counter || !white || !white->NiagaraSystems.IsValidIndex(0) || !mesh
		|| !mesh->DoesSocketExist(counter->AttachmentSocket)) return;

	auto* blade = NewObject<UWeaponTrailComponent>(this);
	blade->SetAutoActivate(false);
	blade->SetAsset(white->NiagaraSystems[0]);
	blade->RegisterComponent();
	blade->ConfigureAttachment(mesh, *counter);
	blade->SetVariableFloat(TEXT("User.Lifetime_Trail"), BladeLifetime);
	blade->Activate(true);
	Blade = blade;
}

void ACGroundDashPresentation::UpdateImpact(float InTime)
{
	const float age = InTime - ImpactTime;
	if (age >= ImpactLifetime)
	{
		ImpactSurface->ClearAllMeshSections();
		PendingContactWeapon.Reset();
		PendingContactTarget.Reset();
		DestroyEffect(ImpactRing);
		ImpactTime = -1.f;
		return;
	}

	const float progress = FMath::Clamp(age / ImpactTravelSeconds, 0.f, 1.f);
	const FVector center = ImpactOrigin + ImpactAxis * (ImpactTravel * progress);
	if (ImpactRing) ImpactRing->SetWorldLocation(center);
	const float spread = .89f + .44f * FMath::Sin(progress * UE_HALF_PI);
	const float fade = FMath::Min3(1.f, .5f + age * 30.f, (ImpactLifetime - age) * 6.f);
	const FVector side(-ImpactAxis.Y, ImpactAxis.X, 0.);
	FStripMesh surface;
	for (int32 flank : {-1, 1})
	{
		TArray<FVector> strip;
		for (int32 row = 0; row <= 28; ++row)
		{
			const double angle = FMath::DegreesToRadians(61. * (2. * row / 28. - 1.));
			const double cosine = FMath::Cos(angle);
			const double dy = flank * cosine * ImpactRadius * spread;
			const double dz = FMath::Sin(angle) * ImpactHeight * spread;
			for (int32 col = 0; col <= 6; ++col)
			{
				const double across = 2. * col / 6. - 1.;
				const double depth = -23. * cosine + across * (14. + 9. * cosine);
				const double radial = 1. + across * .115;
				strip.Add(center + ImpactAxis * depth + side * (dy * radial) + FVector(0., 0., dz * radial));
			}
		}
		surface.AddStrip(strip, 7);
	}
	surface.Draw(*ImpactSurface);
	ImpactInstance->SetScalarParameterValue(FadeName, fade);
}

void ACGroundDashPresentation::TryPlayCounterRushContact()
{
	if (!PendingContactWeapon.IsValid() || !PendingContactTarget.IsValid()) return;

	const FVector base = PendingContactWeapon->GetSocketLocation(TEXT("TrailStart"));
	const FVector tip = PendingContactWeapon->GetSocketLocation(TEXT("TrailEnd"));
	FHitResult bladeHit;
	if (!PendingContactTarget->LineTraceComponent(bladeHit, tip, base, FCollisionQueryParams::DefaultQueryParam)) return;

	PendingContactWeapon.Reset();
	PendingContactTarget.Reset();
	UNiagaraComponent* contact = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, CounterRushContactSystem,
		bladeHit.ImpactPoint, bladeHit.ImpactNormal.Rotation(), FVector::OneVector, true, false);
	if (!contact) return;

	contact->SetVariableFloat(TEXT("User.ColorHue"), CounterRushContactHue);
	contact->SetVariableBool(TEXT("User.AudioOn"), false);
	contact->Activate(true);
}
