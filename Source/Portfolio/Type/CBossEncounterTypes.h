#pragma once

#include "CoreMinimal.h"

struct FBossVictoryRecord
{
	int64 ClearCentiseconds = 0;
	int32 Parries = 0;
	int32 PerfectDodges = 0;
	int32 StandardExecutions = 0;
	int32 LethalExecutions = 0;
};
