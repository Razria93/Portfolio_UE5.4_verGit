#pragma once

#include "CoreMinimal.h"
#include "CActionTypes.generated.h"

// Enum

UENUM(BlueprintType)
enum class EActionType : uint8
{
	None = 0,

	Idle,

	Equip,
	Unequip,

	ComboAttack,
	Execution,

	Guard,
	Dodge,

	All,

	CounterRush = 10,
	CounterAttack = 14,
	Max = 9,
};

UENUM(BlueprintType)
enum class EGuardActionPhase : uint8
{
	None = 0,

	In,
	Out,
	Hold,
	Hit,
	Parry,

	Max,
};

UENUM(BlueprintType)
enum class EActionNotifyCommand : uint8
{
	None = 0,

	Complete = 1,

	PushHitContext = 2,
	ClearHitContext = 3,

	OpenReserveChainWindow = 4,
	CloseReserveChainWindow = 5,
	ConsumeChain = 6,

	SwitchToGuard,
	AllowGuardStart,
	CommitExecution,

	CommitEquipWeapon,
	CommitUnequipWeapon,

	Max,
};

UENUM(BlueprintType)
enum class EActionEventType : uint8
{
	None = 0,

	ReserveChainWindowOpened,
	ReserveChainWindowClosed,

	ActionStarted,
	ActionCompleted,

	ActionChained,

	ActionInterrupted,
	ActionIgnored,

	Max,
};
