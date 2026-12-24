#include "Core/Debug/FDebugOverlayDisplayConfig.h"

#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING
namespace
{
	// ===== Overlay Panel CVars =====

	TAutoConsoleVariable<int32> CVarDebugOverlayEventLogVisible(TEXT("Portfolio.DebugOverlay.EventLog.Visible"), 1, TEXT("Show the Event Log panel in the Debug Overlay HUD. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayWorldSummaryVisible(TEXT("Portfolio.DebugOverlay.WorldSummary.Visible"), 1, TEXT("Show the World Summary panel in the Debug Overlay HUD. 0: hidden, 1: shown."), ECVF_Default);

	// ===== Main Panel Section CVars =====

	TAutoConsoleVariable<int32> CVarDebugOverlayPlayerEnabled(TEXT("Portfolio.DebugOverlay.Player.Enabled"), 1, TEXT("Show the Player section in the Debug Overlay main panel. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayPlayerStatusEnabled(TEXT("Portfolio.DebugOverlay.Player.Status.Enabled"), 1, TEXT("Show Player status details in the Debug Overlay main panel. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayPlayerTargetingEnabled(TEXT("Portfolio.DebugOverlay.Player.Targeting.Enabled"), 1, TEXT("Show Player targeting details in the Debug Overlay main panel. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayPlayerLocomotionEnabled(TEXT("Portfolio.DebugOverlay.Player.Locomotion.Enabled"), 1, TEXT("Show Player locomotion details in the Debug Overlay main panel. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayPlayerKnockbackEnabled(TEXT("Portfolio.DebugOverlay.Player.Knockback.Enabled"), 1, TEXT("Show Player Knockback details in Character Details."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayPlayerAttackFacingEnabled(TEXT("Portfolio.DebugOverlay.Player.AttackFacing.Enabled"), 1, TEXT("Show Player Attack Facing details in Character Details."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayPlayerExecutionSessionEnabled(TEXT("Portfolio.DebugOverlay.Player.ExecutionSession.Enabled"), 1, TEXT("Show Player Execution Session details in Character Details. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayPlayerRecentActionReactionEnabled(TEXT("Portfolio.DebugOverlay.Player.RecentActionReaction.Enabled"), 1, TEXT("Show Player recent Action / Reaction details in Character Details. 0: hidden, 1: shown."), ECVF_Default);

	TAutoConsoleVariable<int32> CVarDebugOverlayEnemyEnabled(TEXT("Portfolio.DebugOverlay.Enemy.Enabled"), 1, TEXT("Show the Enemy section in the Debug Overlay main panel. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayEnemyFocusEnabled(TEXT("Portfolio.DebugOverlay.Enemy.Focus.Enabled"), 1, TEXT("Show Enemy focus details in the Debug Overlay main panel. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayEnemyStatusEnabled(TEXT("Portfolio.DebugOverlay.Enemy.Status.Enabled"), 1, TEXT("Show Enemy status details in the Debug Overlay main panel. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayEnemyKnockbackEnabled(TEXT("Portfolio.DebugOverlay.Enemy.Knockback.Enabled"), 1, TEXT("Show focused Enemy Knockback details in Character Details."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayEnemyAttackFacingEnabled(TEXT("Portfolio.DebugOverlay.Enemy.AttackFacing.Enabled"), 1, TEXT("Show focused Enemy Attack Facing details in Character Details."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayEnemyBalanceCollapseEnabled(TEXT("Portfolio.DebugOverlay.Enemy.BalanceCollapse.Enabled"), 1, TEXT("Show Enemy Balance and Collapse details in the Debug Overlay main panel. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayEnemyCombatTargetFacingEnabled(TEXT("Portfolio.DebugOverlay.Enemy.CombatTargetFacing.Enabled"), 1, TEXT("Show Enemy Combat Target Facing details in the Debug Overlay main panel. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayEnemyExecutionSessionEnabled(TEXT("Portfolio.DebugOverlay.Enemy.ExecutionSession.Enabled"), 1, TEXT("Show Enemy Execution Session details in Character Details. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayEnemyCombatParticipationEnabled(TEXT("Portfolio.DebugOverlay.Enemy.CombatParticipation.Enabled"), 1, TEXT("Show Enemy Combat Participation details in the Debug Overlay main panel. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayEnemyDeathLifecycleEnabled(TEXT("Portfolio.DebugOverlay.Enemy.DeathLifecycle.Enabled"), 1, TEXT("Show Enemy death lifecycle details in the Debug Overlay main panel. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayEnemyRecentActionReactionEnabled(TEXT("Portfolio.DebugOverlay.Enemy.RecentActionReaction.Enabled"), 1, TEXT("Show Enemy recent Action / Reaction details in Character Details. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayEnemyCurrentAIEnabled(TEXT("Portfolio.DebugOverlay.Enemy.CurrentAI.Enabled"), 1, TEXT("Show Enemy current AI details in the Debug Overlay main panel. 0: hidden, 1: shown."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarDebugOverlayEnemyRecentAIEventEnabled(TEXT("Portfolio.DebugOverlay.Enemy.RecentAIEvent.Enabled"), 1, TEXT("Show Enemy recent AI event details in the Debug Overlay main panel. 0: hidden, 1: shown."), ECVF_Default);

	// ===== World Summary Section CVars =====

	TAutoConsoleVariable<int32> CVarDebugOverlayWorldSummaryCombatParticipationEnabled(TEXT("Portfolio.DebugOverlay.WorldSummary.CombatParticipation.Enabled"), 1, TEXT("Show Combat Participation in the Debug Overlay World Summary panel. 0: hidden, 1: shown."), ECVF_Default);
}
#endif

bool DebugOverlayDisplayConfig::IsCharacterSectionVisible(const bool bInEnemy)
{
#if !UE_BUILD_SHIPPING
	return (bInEnemy ? CVarDebugOverlayEnemyEnabled : CVarDebugOverlayPlayerEnabled).GetValueOnGameThread() != 0;
#else
	return true;
#endif
}

FDebugOverlayPanelVisibility DebugOverlayDisplayConfig::GetPanelVisibility()
{
	FDebugOverlayPanelVisibility visibility;

#if !UE_BUILD_SHIPPING
	visibility.bShowEventLogPanel = CVarDebugOverlayEventLogVisible.GetValueOnGameThread() != 0;
	visibility.bShowWorldSummaryPanel = CVarDebugOverlayWorldSummaryVisible.GetValueOnGameThread() != 0;

	visibility.bShowPlayer = IsCharacterSectionVisible(false);
	visibility.bShowPlayerStatus = CVarDebugOverlayPlayerStatusEnabled.GetValueOnGameThread() != 0;
	visibility.bShowPlayerTargeting = CVarDebugOverlayPlayerTargetingEnabled.GetValueOnGameThread() != 0;
	visibility.bShowPlayerLocomotion = CVarDebugOverlayPlayerLocomotionEnabled.GetValueOnGameThread() != 0;
	visibility.bShowPlayerKnockback = CVarDebugOverlayPlayerKnockbackEnabled.GetValueOnGameThread() != 0;
	visibility.bShowPlayerAttackFacing = CVarDebugOverlayPlayerAttackFacingEnabled.GetValueOnGameThread() != 0;
	visibility.bShowPlayerExecutionSession = CVarDebugOverlayPlayerExecutionSessionEnabled.GetValueOnGameThread() != 0;
	visibility.bShowPlayerRecentActionReaction = CVarDebugOverlayPlayerRecentActionReactionEnabled.GetValueOnGameThread() != 0;

	visibility.bShowEnemy = IsCharacterSectionVisible(true);
	visibility.bShowEnemyFocus = CVarDebugOverlayEnemyFocusEnabled.GetValueOnGameThread() != 0;
	visibility.bShowEnemyStatus = CVarDebugOverlayEnemyStatusEnabled.GetValueOnGameThread() != 0;
	visibility.bShowEnemyKnockback = CVarDebugOverlayEnemyKnockbackEnabled.GetValueOnGameThread() != 0;
	visibility.bShowEnemyAttackFacing = CVarDebugOverlayEnemyAttackFacingEnabled.GetValueOnGameThread() != 0;
	visibility.bShowEnemyBalanceCollapse = CVarDebugOverlayEnemyBalanceCollapseEnabled.GetValueOnGameThread() != 0;
	visibility.bShowEnemyCombatTargetFacing = CVarDebugOverlayEnemyCombatTargetFacingEnabled.GetValueOnGameThread() != 0;
	visibility.bShowEnemyExecutionSession = CVarDebugOverlayEnemyExecutionSessionEnabled.GetValueOnGameThread() != 0;
	visibility.bShowEnemyCombatParticipation = CVarDebugOverlayEnemyCombatParticipationEnabled.GetValueOnGameThread() != 0;
	visibility.bShowEnemyDeathLifecycle = CVarDebugOverlayEnemyDeathLifecycleEnabled.GetValueOnGameThread() != 0;
	visibility.bShowEnemyRecentActionReaction = CVarDebugOverlayEnemyRecentActionReactionEnabled.GetValueOnGameThread() != 0;
	visibility.bShowEnemyCurrentAI = CVarDebugOverlayEnemyCurrentAIEnabled.GetValueOnGameThread() != 0;
	visibility.bShowEnemyRecentAIEvent = CVarDebugOverlayEnemyRecentAIEventEnabled.GetValueOnGameThread() != 0;
	visibility.bShowWorldSummaryCombatParticipation = CVarDebugOverlayWorldSummaryCombatParticipationEnabled.GetValueOnGameThread() != 0;
#endif

	return visibility;
}
