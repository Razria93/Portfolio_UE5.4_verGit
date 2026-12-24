#pragma once

#include "CoreMinimal.h"
#include "Type/CActionKeyTypes.h"
#include "Type/CExecutionRuleTypes.h"
#include "CActionDataTypes.generated.h"

// Data / Config

USTRUCT(BlueprintType)
struct FActionData
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Key")
	FActionDataKey ActionDataKey = FActionDataKey();

	UPROPERTY(EditAnywhere, Category = "Key")
	TSubclassOf<class UCAction> ActionExecutorKey = nullptr;

	UPROPERTY(EditAnywhere, Category = "Priority")
	int32 Priority = INDEX_NONE;

	UPROPERTY(EditAnywhere, Category = "Data")
	class UAnimMontage* Montage = nullptr;

	UPROPERTY(EditAnywhere, Category = "Data")
	float PlayRate = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Data")
	FName StartSectionName = NAME_None;

	UPROPERTY(EditAnywhere, Category = "Data")
	bool bCanMove = false;

	UPROPERTY(EditAnywhere, Category = "Facing")
	bool bFaceCombatTargetOnStart = false;

	UPROPERTY(EditAnywhere, Category = "Facing", meta = (EditCondition = "bFaceCombatTargetOnStart", ClampMin = "0.0", Units = "cm"))
	float StartFacingMaxDistance = 450.f;

	UPROPERTY(EditAnywhere, Category = "Facing", meta = (EditCondition = "bFaceCombatTargetOnStart", ClampMin = "0.0", ClampMax = "180.0", Units = "deg"))
	float StartFacingMaxAngle = 90.f;

	UPROPERTY(EditAnywhere, Category = "Execution", meta = (ClampMin = 0.0))
	float StandardExecutionDamage = 0.f;

	UPROPERTY(EditAnywhere, Category = "Intervention|Want")
	TArray<FExecutionInterventionWantRule> WantInterventionRules;

	UPROPERTY(EditAnywhere, Category = "Intervention|Allow")
	TArray<FExecutionInterventionAllowRule> AllowInterventionRules;

	// Combo montage seconds [start, end). An empty range disables only that group.
	UPROPERTY(EditAnywhere, Category = "Intervention|Allow")
	FVector2D DefenseCancelRecoveryRange = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Intervention|Allow")
	FVector2D BetaCancelRecoveryRange = FVector2D::ZeroVector;

	// Montage seconds. An empty interval leaves the authored intervention rules alone.
	UPROPERTY(EditAnywhere, Category = "Intervention|Allow")
	FVector2D ResourceHitInterventionRange = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Intervention|Allow")
	bool bStopRootMotionOnInterrupt = false;

public:
	FActionData() = default;

public:
	bool IsValidMinimal() const;
};

// Runtime Context

USTRUCT(BlueprintType)
struct FActionExecutionContext
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient)
	FActionDataKey ActionDataKey = FActionDataKey();

	UPROPERTY(Transient)
	uint32 ActionRequestSerial = 0;

	UPROPERTY(Transient)
	FActionData ActionData = FActionData();

	UPROPERTY(Transient)
	class UCAction* ActionExecutor = nullptr;

	UPROPERTY(Transient)
	FVector2D GroundDashAxis = FVector2D::ZeroVector;

public:
	bool IsValidMinimal() const;
};
