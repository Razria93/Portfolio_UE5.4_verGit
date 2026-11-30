#include "Action/CAction_ShieldBreaker.h"

#include "Component/CActionComponent.h"
#include "Weapon/CShieldBreakerKick.h"

#include "Engine/World.h"
#include "GameFramework/Character.h"

void UCAction_ShieldBreaker::BeginKick(const FShieldBreakerKickSettings& InSettings)
{
	if (IsValid(Kick) || !IsActive() || !IsValid(OwnerCharacter_Injected) || !IsValid(ActionComp_Injected)) return;

	FActorSpawnParameters spawn;
	spawn.Owner = OwnerCharacter_Injected;
	spawn.Instigator = OwnerCharacter_Injected;
	spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector origin = OwnerCharacter_Injected->GetActorLocation();
	Kick = OwnerCharacter_Injected->GetWorld()->SpawnActor<ACShieldBreakerKick>(origin, FRotator::ZeroRotator, spawn);
	if (!IsValid(Kick)) return;

	if (!Kick->BeginKick(*OwnerCharacter_Injected, *ActionComp_Injected, *this, InSettings)) EndKick();
}

void UCAction_ShieldBreaker::EndKick()
{
	if (ACShieldBreakerKick* kick = Kick.Get())
	{
		Kick = nullptr;
		if (IsValid(kick)) kick->Destroy();
	}
}

void UCAction_ShieldBreaker::CleanupRuntimeEffects()
{
	EndKick();
	Super::CleanupRuntimeEffects();
}
