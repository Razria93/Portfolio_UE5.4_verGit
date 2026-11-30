#if WITH_DEV_AUTOMATION_TESTS
#include "AI/Blackboard/CAIKeyRegistry.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChaseTargetBlackboardCompatibilityTest,
	"Portfolio.AI.ChaseTarget.BlackboardCompatibility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FChaseTargetBlackboardCompatibilityTest::RunTest(const FString& InParameters)
{
	struct FTreeCase
	{
		const TCHAR* Path;
		bool bExpectChaseTargetKeys;
	};

	const FTreeCase treeCases[] =
	{
		{ TEXT("/Game/02_Controller/02_Enemy/AI/BehaviorTree/BT_Default.BT_Default"), true },
		{ TEXT("/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/BT_AIPerf_Default.BT_AIPerf_Default"), false },
	};
	const UWorld::InitializationValues worldValues = UWorld::InitializationValues()
		.AllowAudioPlayback(false).CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(true);
	UWorld* world = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &worldValues);
	if (!TestNotNull(TEXT("World for the existing behavior trees"), world)) return false;

	for (const FTreeCase& treeCase : treeCases)
	{
		UBehaviorTree* tree = LoadObject<UBehaviorTree>(nullptr, treeCase.Path);
		if (!TestNotNull(treeCase.Path, tree)) continue;

		UBlackboardData* blackboard = tree->BlackboardAsset;
		if (!TestNotNull(TEXT("Behavior tree has its stored Blackboard"), blackboard)) continue;
		TestTrue(FString::Printf(TEXT("%s passes the controller's required-key validation"), *blackboard->GetName()),
			CAIKeyRegistry::ValidateRequiredKeys(blackboard));
		TestEqual(FString::Printf(TEXT("%s selects the expected Chase behavior"), *blackboard->GetName()),
			CAIKeyRegistry::HasChaseTargetKeys(blackboard), treeCase.bExpectChaseTargetKeys);

		AAIController* controller = world->SpawnActor<AAIController>();
		if (!TestNotNull(TEXT("AI controller"), controller)) continue;
		TestTrue(FString::Printf(TEXT("%s starts with its stored Blackboard"), *tree->GetName()), controller->RunBehaviorTree(tree));
		const UBehaviorTreeComponent* behaviorComp = Cast<UBehaviorTreeComponent>(controller->GetBrainComponent());
		TestTrue(TEXT("The behavior tree is running"), IsValid(behaviorComp) && behaviorComp->IsRunning());
	}
	world->DestroyWorld(false);

	UBlackboardData* chaseKeys = NewObject<UBlackboardData>();
	TestFalse(TEXT("No Chase keys selects the existing behavior"), CAIKeyRegistry::HasChaseTargetKeys(chaseKeys));

	FBlackboardEntry& sight = chaseKeys->Keys.AddDefaulted_GetRef();
	sight.EntryName = CAIKey::Chase::bHasCombatTargetSight.KeyName;
	sight.KeyType = NewObject<UBlackboardKeyType_Bool>(chaseKeys);
	TestFalse(TEXT("A single Chase key cannot activate the new behavior"), CAIKeyRegistry::HasChaseTargetKeys(chaseKeys));

	FBlackboardEntry& location = chaseKeys->Keys.AddDefaulted_GetRef();
	location.EntryName = CAIKey::Chase::ChaseLastSeenLocation.KeyName;
	location.KeyType = NewObject<UBlackboardKeyType_Bool>(chaseKeys);
	TestFalse(TEXT("Chase location requires a vector key"), CAIKeyRegistry::HasChaseTargetKeys(chaseKeys));

	location.KeyType = NewObject<UBlackboardKeyType_Vector>(chaseKeys);
	TestTrue(TEXT("Both correctly typed Chase keys activate the new behavior"), CAIKeyRegistry::HasChaseTargetKeys(chaseKeys));
	return true;
}
#endif
