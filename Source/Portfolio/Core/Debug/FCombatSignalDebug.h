#pragma once

#include "CoreMinimal.h"
#include "Type/CCombatSignalTypes.h"
#include "Type/CCombatHitTypes.h"
#include "Type/CCombatResultTypes.h"
#include "Type/CCombatSignalSourceTypes.h"
#include "Type/CCombatSignalTargetTypes.h"

class PORTFOLIO_API FCombatSignalDebug
{
public:
	// Gate
	static bool ShouldAuditCombatSignal();
	static bool ShouldPrintCombatSignalDebug();

public:
	// Weapon Actor Diagnostic Hook
	static void RecordWeaponCollisionWindowForAudit(const AActor* InOwnerActor, const AActor* InWeaponActor, FName InCollisionName, int32 InHitWindowId, int32 InCollisionCount, const TCHAR* InEvent, const TCHAR* InReason = nullptr);
	static void RecordWeaponOverlapAcceptedForAudit(const FHitContext& InHitContext, const TCHAR* InEvent);
	static void RecordWeaponOverlapRejectedForAudit(const AActor* InOwnerActor, const AActor* InWeaponActor, const UPrimitiveComponent* InOverlappedComponent, const AActor* InOtherActor, const UPrimitiveComponent* InOtherComponent, int32 InHitWindowId, const TCHAR* InEvent, const TCHAR* InReason);
	static void RecordWeaponOverlapIgnoredForAudit(const AActor* InOwnerActor, const AActor* InWeaponActor, const UPrimitiveComponent* InOverlappedComponent, const AActor* InOtherActor, const UPrimitiveComponent* InOtherComponent, int32 InHitWindowId, const TCHAR* InEvent, const TCHAR* InReason);
	static void RecordProjectileForAudit(const AActor* InProjectile, EWeaponType InWeaponType, const TCHAR* InEvent, uint64 InGeneration, const FHitResult* InHit = nullptr);
	static void RecordShockwaveLaunchBlockedForAudit(const AActor* InOwner, uint64 InGeneration, int32 InReleaseIndex, const FHitResult& InHit);

public:
	// Weapon Actor Debug Dump
	static void PrintWeaponHitContextDebug(const FHitContext& InHitContext);

public:
	// Source Diagnostic Hook
	static void RecordSourceHitRequestRejectedForAudit(const FHitContext& InHitContext, const TCHAR* InReason);

	static void RecordSourceAcceptedForAudit(const FCombatSignalSourceContext& InContext);
	static void RecordSourceRejectedForAudit(const FCombatSignalSourceContext& InContext);

	static void RecordCueAcceptedForAudit(const FCombatSignal& InSignal);
	static void RecordCueRejectedForAudit(const FCombatSignal& InSignal, const TCHAR* InReason);

public:
	// Source Debug Dump
	static void PrintSourceContextDebug(const FCombatSignalSourceContext& InContext);

public:
	// Target Diagnostic Hook
	static void RecordTargetDamageRequestRejectedForAudit(float InDamageAmount, const FDamageEvent& InDamageEvent, AController* InEventInstigator, AActor* InDamageCauser, const TCHAR* InReason);

	static void RecordTargetAcceptedForAudit(const FCombatSignalTargetPacket& InPacket);
	static void RecordTargetRejectedForAudit(const FCombatSignalTargetPacket& InPacket);

	static void RecordTimingCueAcceptedForAudit(const FCombatSignal& InSignal);
	static void RecordTimingCueRejectedForAudit(const FCombatSignal& InSignal, const TCHAR* InReason);

public:
	// Target Debug Dump
	static void PrintTargetPacketDebug(const FCombatSignalTargetPacket& InPacket);

public:
	// Shared Dispatch Diagnostic Hook
	static void RecordCombatResultDispatchForAudit(const FCombatSignalTargetPacket& InTargetPacket, const FCombatResultPacket& InResultPacket, const AActor* InReceiverActor, const TCHAR* InEvent);

	// Beta Energy Diagnostic Hook
	static void RecordBetaEnergyForAudit(const AActor* InOwner, const TCHAR* InEvent, int32 InPrevious, int32 InCurrent, uint64 InSerial, EActionType InActionType = EActionType::None);

	// Burst Gauge Diagnostic Hook
	static void RecordBurstGaugeForAudit(const AActor* InOwner, int32 InPrevious, int32 InCurrent, uint64 InResultSerial);

	// Counter Attack Diagnostic Hook
	static void RecordCounterAttackForAudit(const AActor* InOwner, const TCHAR* InEvent, uint64 InOpportunitySerial, uint32 InActionRequestSerial, int32 InPrevious, int32 InCurrent);
};
