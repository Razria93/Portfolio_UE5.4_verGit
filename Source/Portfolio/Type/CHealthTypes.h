#pragma once

#include "CoreMinimal.h"
#include "CHealthTypes.generated.h"

// Enum

UENUM(BlueprintType)
enum class EDeadState : uint8
{
	Alive = 0,
	Dead = 2,
};

UENUM(BlueprintType)
enum class EMaxHPUpdatePolicy : uint8
{
	ClampCurrent = 0,
	FillToMax
};

USTRUCT()
struct FShieldDamageResult
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	float Before = 0.f;

	UPROPERTY(Transient)
	float After = 0.f;

	UPROPERTY(Transient)
	float Absorbed = 0.f;

	UPROPERTY(Transient)
	float AppliedBonus = 0.f;

	bool IsBroken() const { return Before > 0.f && After == 0.f; }
};

struct FHealthDamageCommit
{
	FShieldDamageResult Shield;
	float HealthAfter = 0.f;
	float CommittedDamage = 0.f;
	EDeadState DeadStateAfter = EDeadState::Alive;
};
