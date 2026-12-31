#include "Type/CCombatHitTypes.h"

#include "Components/ShapeComponent.h"
#include "GameFramework/Actor.h"

bool FOverlapContext::IsValidMinimal() const
{
	return IsValid(OwnerActor) && IsValid(DamageCauser) && IsValid(OtherActor);
}

void FHitContext::SetSweepContact(AActor& InDamageCauser, UShapeComponent* InShape, int32 InHitWindowId, const FHitResult& InHit)
{
	OverlapContext.OwnerActor = InDamageCauser.GetOwner();
	OverlapContext.DamageCauser = &InDamageCauser;
	OverlapContext.OverlappedComponent = InShape;
	OverlapContext.OverlapShape = InShape;
	OverlapContext.OtherActor = InHit.GetActor();
	OverlapContext.OtherComponent = InHit.GetComponent();
	OverlapContext.OtherBodyIndex = InHit.Item;
	OverlapContext.bFromSweep = true;
	OverlapContext.SweepResult = InHit;
	OverlapContext.HitWindowId = InHitWindowId;

	HitImpactContext.bHasHitResult = true;
	HitImpactContext.Source = EHitImpactContextSource::SweepResult;
	HitImpactContext.HitResult = InHit;
}
