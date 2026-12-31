#pragma once

#if WITH_DEV_AUTOMATION_TESTS
#include "Character/Player/CPlayer.h"
#include "Component/CWeaponComponent.h"
#include "Weapon/CWeaponActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "UObject/UnrealType.h"

namespace CombatTestMeshes
{
	inline ACPlayer* StellarDefaults()
	{
		UClass* playerClass = LoadClass<ACPlayer>(nullptr,
			TEXT("/Game/01_Character/01_Player/Stellar/BP_Player_Stellar.BP_Player_Stellar_C"));
		return playerClass ? playerClass->GetDefaultObject<ACPlayer>() : nullptr;
	}

	inline ACPlayer* QuinnDefaults()
	{
		UClass* playerClass = LoadClass<ACPlayer>(nullptr,
			TEXT("/Game/01_Character/01_Player/Quinn/BP_Player_Quinn.BP_Player_Quinn_C"));
		return playerClass ? playerClass->GetDefaultObject<ACPlayer>() : nullptr;
	}

	// Montage probes drive the character's leader. Cosmetic follower meshes are not animation sources.
	inline USkeletalMesh* Leader(const ACPlayer* InDefaults)
	{
		const USkeletalMeshComponent* mesh = InDefaults ? InDefaults->GetMesh() : nullptr;
		return mesh ? mesh->GetSkeletalMeshAsset() : nullptr;
	}

	inline UClass* WeaponClass(const ACPlayer* InDefaults)
	{
		const auto* weapons = InDefaults ? InDefaults->FindComponentByClass<UCWeaponComponent>() : nullptr;
		if (!weapons) return nullptr;

		const auto* property = FindFProperty<FObjectPropertyBase>(weapons->GetClass(), TEXT("WeaponActorClass"));
		auto* weaponClass = property ? Cast<UClass>(property->GetObjectPropertyValue_InContainer(weapons)) : nullptr;
		return weaponClass && weaponClass->IsChildOf(ACWeaponActor::StaticClass()) ? weaponClass : nullptr;
	}
}
#endif
