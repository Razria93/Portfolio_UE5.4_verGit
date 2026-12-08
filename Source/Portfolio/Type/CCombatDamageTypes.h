#pragma once

#include "CoreMinimal.h"
#include "Engine/DamageEvents.h"
#include "DamageEventId.h"
#include "Type/CWeaponTypes.h"
#include "Type/CActionTypes.h"
#include "Type/CCombatHitTypes.h"
#include "Type/CCombatKnockbackTypes.h"
#include "CCombatDamageTypes.generated.h"

// Enum

UENUM(BlueprintType)
enum class EDamageDefenseOutcome : uint8
{
	None = 0,

	Guard,
	Parry,
	Dodge = 4,
	PerfectDodge = 5,

	Max = 3, // Preserve the existing serialized sentinel; not an element count.
};

UENUM(BlueprintType)
enum class EDamageReactionOutcome : uint8
{
	None = 0,

	Hit,
	BlockHit,
	Parry,
	CollapseHit,
	Dead,
	PerfectDodge = 7,
	Stagger = 8,

	Max = 6,
};

// Key / Identifier

USTRUCT(BlueprintType)
struct FDamageSpecKey
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere)
	EWeaponType WeaponType = EWeaponType::Max;

	UPROPERTY(EditAnywhere)
	EActionType ActionType = EActionType::Max;

	UPROPERTY(EditAnywhere)
	int32 ActionIndex = INDEX_NONE;

public:
	FDamageSpecKey() = default;

public:
	bool IsValidMinimal() const
	{
		return WeaponType != EWeaponType::None
			&& WeaponType != EWeaponType::Max
			&& ActionType != EActionType::None
			&& ActionType != EActionType::Max;
	}

public:
	bool operator==(const FDamageSpecKey& InOther) const
	{
		return WeaponType == InOther.WeaponType
			&& ActionType == InOther.ActionType
			&& ActionIndex == InOther.ActionIndex;
	}
};

FORCEINLINE uint32 GetTypeHash(const FDamageSpecKey& InOther)
{
	uint32 H = 0;

	H = HashCombine(H, GetTypeHash(static_cast<uint8>(InOther.WeaponType)));
	H = HashCombine(H, GetTypeHash(static_cast<uint8>(InOther.ActionType)));
	H = HashCombine(H, GetTypeHash(InOther.ActionIndex));

	return H;
}

// Global GetTypeHash keeps ADL available for this map key.

// Data / Config

USTRUCT(BlueprintType)
struct FDamageSpec
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere)
	float BaseDamage = 0.f;

	// First entry corresponds to the authored hit index 1.
	UPROPERTY(EditAnywhere)
	TArray<float> DamageByHitIndex;

	UPROPERTY(EditAnywhere, Category = "Shield", meta = (ClampMin = "0.0"))
	float ShieldDamage = 0.f;

	// First entry corresponds to the authored hit index 1.
	UPROPERTY(EditAnywhere, Category = "Shield")
	TArray<float> ShieldDamageByHitIndex;

	UPROPERTY(EditAnywhere)
	FCombatKnockbackSpec Knockback;

	// Zero applies the knockback to every hit. Positive values select an authored hit window.
	UPROPERTY(EditAnywhere, Category = "Knockback", meta = (ClampMin = "0"))
	int32 KnockbackHitIndex = 0;

	UPROPERTY(EditAnywhere, Category = "Defense")
	bool bCanGuard = true;

	UPROPERTY(EditAnywhere, Category = "Defense")
	bool bCanParry = true;

	UPROPERTY(EditAnywhere, Category = "Defense")
	bool bCanDodge = true;

public:
	FDamageSpec() = default;
};

// Request

USTRUCT(BlueprintType)
struct FDamageRequestAmount
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient)
	float RequestDamage = 0.f;

public:
	FDamageRequestAmount() = default;
};

// Result

// Synchronous TakeDamage delivery receipt. Acceptance is independent of HP loss.
struct FDamageDeliveryReceipt
{
	bool bAccepted = false;
	bool bAppliedDamage = false;
	uint64 ResultSerial = 0;
};

// Packet

USTRUCT(BlueprintType)
struct FDefaultDamageEvent : public FDamageEvent
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient)
	AActor* SourceActor = nullptr;

	UPROPERTY(Transient)
	AActor* TargetActor = nullptr;

	UPROPERTY(Transient)
	FHitImpactContext HitImpactContext = FHitImpactContext();

	UPROPERTY(Transient)
	uint64 SourceActionGeneration = 0;

	UPROPERTY(Transient)
	int32 HitIndex = 0;

	UPROPERTY(Transient)
	FDamageSpecKey DamageSpecKey = FDamageSpecKey();

	UPROPERTY(Transient)
	FDamageSpec DamageSpec = FDamageSpec();

	UPROPERTY(Transient)
	FDamageRequestAmount DamageRequestAmount = FDamageRequestAmount();

public:
	static const int32 ClassID = (int32)EDamageEventTypeId::DefaultDamage;

public:
	FDefaultDamageEvent() = default;

	// Borrowed for the synchronous call only; never retained in packets or runtime state.
	FDamageDeliveryReceipt* DeliveryReceipt = nullptr;

public:
	virtual int32 GetTypeID() const override { return ClassID; }
	virtual bool IsOfType(int32 InID) const override { return InID == ClassID || FDamageEvent::IsOfType(InID); }
};
