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
	GroundDash = 11,
	Slash = 12,
	Triplet = 13,
	CounterAttack = 14,
	Shockwave = 15,
	ShieldBreaker = 16,
	Overdrive = 17,
	Max = 9,
};

namespace CActionTypes
{
	inline bool IsBetaSkill(EActionType InType)
	{
		return InType == EActionType::Triplet || InType == EActionType::Slash
			|| InType == EActionType::Shockwave || InType == EActionType::ShieldBreaker;
	}
}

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
