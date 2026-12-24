#include "Action/CAction_Triplet.h"

#include "Component/CActionComponent.h"

bool UCAction_Triplet::TryBeginHitWindow(uint64 InGeneration, int32 InHitIndex)
{
	if (InHitIndex <= 0 || !IsValid(ActionComp_Injected)
		|| !ActionComp_Injected->IsCurrentActionExecution(this, InGeneration)) return false;

	// Hit-stop can re-enter a branching state at the end of the same window.
	if (InGeneration == CollisionGeneration && InHitIndex <= LastCollisionHitIndex) return false;

	CollisionGeneration = InGeneration;
	LastCollisionHitIndex = InHitIndex;
	return true;
}

void UCAction_Triplet::ClearRuntime()
{
	CollisionGeneration = 0;
	LastCollisionHitIndex = 0;
	Super::ClearRuntime();
}
