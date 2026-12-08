#include "Core/Debug/FReactionComponentDebug.h"

#include "Core/Debug/FLog.h"
#include "Reaction/CReaction.h"

#include "Animation/AnimMontage.h"
#include "HAL/IConsoleManager.h"

namespace
{
#if !UE_BUILD_SHIPPING
	TAutoConsoleVariable<int32> CVarReactionComponentAudit(
		TEXT("Portfolio.Debug.ReactionComponentAudit"),
		0,
		TEXT("Print reaction component data/executor/notify/runtime diagnostic hook logs. 0: disabled, 1: enabled."),
		ECVF_Default);

	TAutoConsoleVariable<int32> CVarReactionComponentDump(
		TEXT("Portfolio.Debug.ReactionComponentDump"),
		0,
		TEXT("Print reaction component debug dump logs. 0: disabled, 1: enabled."),
		ECVF_Default);
#endif

	FString FormatReactionComponentDamageSpecKey(const FDamageSpecKey& InSpecKey)
	{
		return FString::Printf(
			TEXT("WeaponType=%s | ActionType=%s | ActionIndex=%d"),
			*UEnum::GetValueAsString(InSpecKey.WeaponType),
			*UEnum::GetValueAsString(InSpecKey.ActionType),
			InSpecKey.ActionIndex);
	}

	FString FormatReactionComponentDataKey(const FReactionDataKey& InDataKey)
	{
		if (InDataKey.MatchMode == EReactionDataMatchMode::Global)
		{
			return FString::Printf(
				TEXT("MatchMode=Global | ReactionType=%s | ReactionIndex=%d"),
				*UEnum::GetValueAsString(InDataKey.ReactionType),
				InDataKey.ReactionIndex);
		}

		return FString::Printf(
			TEXT("MatchMode=DamageSpec | ReactionType=%s | ReactionIndex=%d | %s"),
			*UEnum::GetValueAsString(InDataKey.ReactionType),
			InDataKey.ReactionIndex,
			*FormatReactionComponentDamageSpecKey(InDataKey.DamageSpecKey));
	}

	FString FormatReactionComponentData(const FReactionData& InData)
	{
		return FString::Printf(
			TEXT("%s | ExecutorKey=%s | Montage=%s | Priority=%d | CanMove=%s"),
			*FormatReactionComponentDataKey(InData.ReactionDataKey),
			*GetNameSafe(InData.ReactionExecutorKey.Get()),
			*GetNameSafe(InData.Montage),
			InData.Priority,
			InData.bCanMove ? TEXT("true") : TEXT("false"));
	}

	FString FormatReactionComponentExecutionResult(const FReactionExecutionResult& InResult)
	{
		return FString::Printf(
			TEXT("Decision=%s | Relationship=%s | ApplyMode=%s | RejectReason=%s | %s"),
			*UEnum::GetValueAsString(InResult.Decision),
			*UEnum::GetValueAsString(InResult.Relationship),
			*UEnum::GetValueAsString(InResult.ApplyMode),
			*UEnum::GetValueAsString(InResult.RejectReason),
			*FormatReactionComponentDataKey(InResult.ResolvedContext.ReactionDataKey));
	}
}

// Gate

bool FReactionComponentDebug::ShouldAuditReactionComponent()
{
#if !UE_BUILD_SHIPPING
	return CVarReactionComponentAudit.GetValueOnGameThread() != 0;
#else
	return false;
#endif
}

bool FReactionComponentDebug::ShouldPrintReactionComponentDebug()
{
#if !UE_BUILD_SHIPPING
	return CVarReactionComponentDump.GetValueOnGameThread() != 0;
#else
	return false;
#endif
}

// Data / Executor Diagnostic Hook

void FReactionComponentDebug::RecordReactionDataDuplicateForAudit(const AActor* InOwnerActor, const FReactionData& InData, bool bInRebuildAll)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Component|DataDuplicate] Owner=%s | RebuildAll=%s | %s"),
		*GetNameSafe(InOwnerActor),
		bInRebuildAll ? TEXT("true") : TEXT("false"),
		*FormatReactionComponentData(InData)));
}

void FReactionComponentDebug::RecordReactionDataResolvedForAudit(const AActor* InOwnerActor, const FReactionDataKey& InRequestKey, const FReactionData& InResolvedData, int32 InCandidateIndex)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Component|DataResolved] Owner=%s | CandidateIndex=%d | Request=%s | Resolved=%s"),
		*GetNameSafe(InOwnerActor),
		InCandidateIndex,
		*FormatReactionComponentDataKey(InRequestKey),
		*FormatReactionComponentData(InResolvedData)));
}

void FReactionComponentDebug::RecordReactionDataResolveFailedForAudit(const AActor* InOwnerActor, const FReactionDataKey& InDataKey, const TCHAR* InReason)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Component|DataResolveFailed] Reason=%s | Owner=%s | %s"),
		InReason ? InReason : TEXT("Unknown"),
		*GetNameSafe(InOwnerActor),
		*FormatReactionComponentDataKey(InDataKey)));
}

void FReactionComponentDebug::RecordReactionExecutorResolveFailedForAudit(const AActor* InOwnerActor, const FReactionData& InData, const TCHAR* InReason)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Component|ExecutorResolveFailed] Reason=%s | Owner=%s | %s"),
		InReason ? InReason : TEXT("Unknown"),
		*GetNameSafe(InOwnerActor),
		*FormatReactionComponentData(InData)));
}

void FReactionComponentDebug::RecordReactionExecutorMapBuildFailedForAudit(const AActor* InOwnerActor, const FReactionData& InData, const TCHAR* InReason)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Component|ExecutorMapBuildFailed] Reason=%s | Owner=%s | %s"),
		InReason ? InReason : TEXT("Unknown"),
		*GetNameSafe(InOwnerActor),
		*FormatReactionComponentData(InData)));
}

// Execution Diagnostic Hook

void FReactionComponentDebug::RecordReactionDecisionAppliedForAudit(const AActor* InOwnerActor, const FReactionExecutionResult& InResult, const TCHAR* InEvent)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Component|%sApplied] Owner=%s | %s"),
		InEvent ? InEvent : TEXT("Decision"),
		*GetNameSafe(InOwnerActor),
		*FormatReactionComponentExecutionResult(InResult)));
}

void FReactionComponentDebug::RecordReactionDecisionRejectedForAudit(const AActor* InOwnerActor, const FReactionExecutionResult& InResult, const TCHAR* InEvent, const TCHAR* InReason)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Component|%sRejected] Reason=%s | Owner=%s | %s"),
		InEvent ? InEvent : TEXT("Decision"),
		InReason ? InReason : TEXT("Rejected"),
		*GetNameSafe(InOwnerActor),
		*FormatReactionComponentExecutionResult(InResult)));
}

void FReactionComponentDebug::RecordReactionRuntimeAcceptedForAudit(const AActor* InOwnerActor, const FReactionExecutionContext& InContext, const TCHAR* InEvent)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Component|%sAccepted] Owner=%s | %s | Executor=%s"),
		InEvent ? InEvent : TEXT("Runtime"),
		*GetNameSafe(InOwnerActor),
		*FormatReactionComponentDataKey(InContext.ReactionDataKey),
		*GetNameSafe(InContext.ReactionExecutor)));
}

void FReactionComponentDebug::RecordReactionRuntimeRejectedForAudit(const AActor* InOwnerActor, const FReactionExecutionContext& InContext, const TCHAR* InEvent, const TCHAR* InReason)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Component|%sRejected] Reason=%s | Owner=%s | %s | Executor=%s"),
		InEvent ? InEvent : TEXT("Runtime"),
		InReason ? InReason : TEXT("Rejected"),
		*GetNameSafe(InOwnerActor),
		*FormatReactionComponentDataKey(InContext.ReactionDataKey),
		*GetNameSafe(InContext.ReactionExecutor)));
}

void FReactionComponentDebug::RecordNormalHitRecoveryForAudit(const AActor* InOwner, const TCHAR* InEvent,
	uint64 InResultSerial, double InTime, double InDeadline)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|NormalHitRecovery|%s] Owner=%s | ResultSerial=%llu | Time=%.3f | Deadline=%.3f"),
		InEvent, *GetNameSafe(InOwner), InResultSerial, InTime, InDeadline));
}

// Notify Diagnostic Hook

void FReactionComponentDebug::RecordReactionNotifyIgnoredForAudit(const AActor* InOwnerActor, const UObject* InReactionExecutor, const TCHAR* InEvent, FName InKey, const TCHAR* InReason)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Component|%sIgnored] Reason=%s | Owner=%s | Executor=%s | Key=%s"),
		InEvent ? InEvent : TEXT("Notify"),
		InReason ? InReason : TEXT("Ignored"),
		*GetNameSafe(InOwnerActor),
		*GetNameSafe(InReactionExecutor),
		*InKey.ToString()));
}

void FReactionComponentDebug::RecordReactionNotifyCommandIgnoredForAudit(const AActor* InOwnerActor, const UObject* InReactionExecutor, EReactionNotifyCommand InCommand, const TCHAR* InReason)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Component|NotifyCommandIgnored] Reason=%s | Owner=%s | Executor=%s | Command=%s"),
		InReason ? InReason : TEXT("Ignored"),
		*GetNameSafe(InOwnerActor),
		*GetNameSafe(InReactionExecutor),
		*UEnum::GetValueAsString(InCommand)));
}

// Reaction Executor Diagnostic Hook

void FReactionComponentDebug::RecordReactionExecutorStartedForAudit(const AActor* InOwnerActor, const UObject* InReactionExecutor, const FReactionData& InData)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Executor|Started] Owner=%s | Executor=%s | %s"),
		*GetNameSafe(InOwnerActor),
		*GetNameSafe(InReactionExecutor),
		*FormatReactionComponentData(InData)));
}

void FReactionComponentDebug::RecordReactionExecutorStoppedForAudit(const AActor* InOwnerActor, const UObject* InReactionExecutor, const FReactionData& InData, const TCHAR* InEvent)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Executor|%s] Owner=%s | Executor=%s | %s"),
		InEvent ? InEvent : TEXT("Stopped"),
		*GetNameSafe(InOwnerActor),
		*GetNameSafe(InReactionExecutor),
		*FormatReactionComponentData(InData)));
}

void FReactionComponentDebug::RecordReactionMontagePlayedForAudit(const AActor* InOwnerActor, const UObject* InReactionExecutor, const FReactionData& InData, float InDuration)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Executor|MontagePlayed] Owner=%s | Executor=%s | Duration=%.3f | %s"),
		*GetNameSafe(InOwnerActor),
		*GetNameSafe(InReactionExecutor),
		InDuration,
		*FormatReactionComponentData(InData)));
}

void FReactionComponentDebug::RecordReactionExecutorRejectedForAudit(const AActor* InOwnerActor, const UObject* InReactionExecutor, const FReactionData& InData, const TCHAR* InEvent, const TCHAR* InReason)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Executor|%sRejected] Reason=%s | Owner=%s | Executor=%s | %s"),
		InEvent ? InEvent : TEXT("Lifecycle"),
		InReason ? InReason : TEXT("Rejected"),
		*GetNameSafe(InOwnerActor),
		*GetNameSafe(InReactionExecutor),
		*FormatReactionComponentData(InData)));
}

void FReactionComponentDebug::RecordReactionMontageRejectedForAudit(const AActor* InOwnerActor, const UObject* InReactionExecutor, const FReactionData& InData, const TCHAR* InEvent, const TCHAR* InReason)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Executor|%sRejected] Reason=%s | Owner=%s | Executor=%s | %s"),
		InEvent ? InEvent : TEXT("Montage"),
		InReason ? InReason : TEXT("Rejected"),
		*GetNameSafe(InOwnerActor),
		*GetNameSafe(InReactionExecutor),
		*FormatReactionComponentData(InData)));
}

void FReactionComponentDebug::RecordReactionMontageIgnoredForAudit(const AActor* InOwnerActor, const UObject* InReactionExecutor, const UAnimMontage* InMontage, uint32 InSerial, uint32 InActiveSerial, const TCHAR* InReason)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Executor|MontageIgnored] Reason=%s | Owner=%s | Executor=%s | Montage=%s | Serial=%u | ActiveSerial=%u"),
		InReason ? InReason : TEXT("Ignored"),
		*GetNameSafe(InOwnerActor),
		*GetNameSafe(InReactionExecutor),
		*GetNameSafe(InMontage),
		InSerial,
		InActiveSerial));
}

// Debug Dump

void FReactionComponentDebug::PrintReactionExecutionContextDebug(const AActor* InOwnerActor, const FReactionExecutionContext& InContext, const TCHAR* InEvent)
{
	if (!ShouldPrintReactionComponentDebug()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Component|%sContextDump] Owner=%s | %s | Executor=%s"),
		InEvent ? InEvent : TEXT("Execution"),
		*GetNameSafe(InOwnerActor),
		*FormatReactionComponentData(InContext.ReactionData),
		*GetNameSafe(InContext.ReactionExecutor)));
}

void FReactionComponentDebug::PrintReactionExecutorRuntimeDebug(const AActor* InOwnerActor, const UObject* InReactionExecutor, const FReactionData& InData, const UAnimMontage* InMontage, uint32 InSerial, const TCHAR* InEvent)
{
	if (!ShouldPrintReactionComponentDebug()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Executor|%sRuntimeDump] Owner=%s | Executor=%s | Montage=%s | Serial=%u | %s"),
		InEvent ? InEvent : TEXT("Reaction"),
		*GetNameSafe(InOwnerActor),
		*GetNameSafe(InReactionExecutor),
		*GetNameSafe(InMontage),
		InSerial,
		*FormatReactionComponentData(InData)));
}

void FReactionComponentDebug::RecordReactionExecutionOwnershipForAudit(const AActor* InOwner, const UObject* InReaction, uint64 InGeneration, int32 InMontageInstanceId, const TCHAR* InEvent)
{
	if (!ShouldAuditReactionComponent()) return;

	FLog::Log(FString::Printf(
		TEXT("[Reaction|Executor|%s] Owner=%s | Executor=%s | Generation=%llu | MontageInstanceId=%d"),
		InEvent, *GetNameSafe(InOwner), *GetNameSafe(InReaction), InGeneration, InMontageInstanceId));
}
