#pragma once

#include "CoreMinimal.h"
#include "Type/CReactionKeyTypes.h"
#include "Type/CExecutionRuleTypes.h"
#include "Type/CExecutionCollaborationTypes.h"
#include "Type/CCombatKnockbackTypes.h"
#include "CReactionDataTypes.generated.h"

// Data / Config

USTRUCT(BlueprintType)
struct FReactionData
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Key")
	FReactionDataKey ReactionDataKey = FReactionDataKey();

	UPROPERTY(EditAnywhere, Category = "Key")
	TSubclassOf<class UCReaction> ReactionExecutorKey = nullptr;

	UPROPERTY(EditAnywhere, Category = "Priority")
	int32 Priority = INDEX_NONE;

	UPROPERTY(EditAnywhere, Category = "Data")
	class UAnimMontage* Montage = nullptr;

	UPROPERTY(EditAnywhere, Category = "Data")
	float PlayRate = 1.f;

	UPROPERTY(EditAnywhere, Category = "Data")
	FName StartSectionName = NAME_None;

	UPROPERTY(EditAnywhere, Category = "Data")
	bool bCanMove = false;

	UPROPERTY(EditAnywhere, Category = "Intervention|Want")
	TArray<FExecutionInterventionWantRule> WantInterventionRules;

	UPROPERTY(EditAnywhere, Category = "Intervention|Allow")
	TArray<FExecutionInterventionAllowRule> AllowInterventionRules;

public:
	FReactionData() = default;

public:
	bool IsValidMinimal() const;
};

// Runtime Context

USTRUCT(BlueprintType)
struct FReactionExecutionContext
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient)
	FExecutionSessionId ExecutionSessionId = FExecutionSessionId();

	UPROPERTY(Transient)
	FReactionDataKey ReactionDataKey = FReactionDataKey();

	UPROPERTY(Transient)
	FReactionData ReactionData = FReactionData();

	UPROPERTY(Transient)
	class UCReaction* ReactionExecutor = nullptr;

	// Source Identity
	UPROPERTY(Transient)
	uint64 CombatSignalResultSerial = 0;

	UPROPERTY(Transient)
	uint32 BalanceLifecycleSerial = 0;

	UPROPERTY(Transient)
	bool bResourceSkillHit = false;

	// Knockback
	UPROPERTY(Transient)
	FCombatKnockbackContext Knockback;

public:
	FReactionExecutionContext() = default;

public:
	bool IsValidMinimal() const;
};
