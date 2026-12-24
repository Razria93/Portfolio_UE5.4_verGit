#if WITH_DEV_AUTOMATION_TESTS
#include "FPortfolioDebugOverlayEditorCVarAccess.h"

#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPortfolioDebugOverlayCVarAccessTest,
	"Portfolio.DebugOverlay.Editor.CVarAccess",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPortfolioDebugOverlayCVarAccessTest::RunTest(const FString& InParameters)
{
	namespace CVarAccess = PortfolioDebugOverlayEditorCVarAccess;

	const TCHAR* name = TEXT("Portfolio.DebugOverlay.Test.CVarAccess");
	IConsoleManager& consoleManager = IConsoleManager::Get();

	TestNull(TEXT("Unregistered variable is unavailable"), CVarAccess::FindCVar(name));
	IConsoleVariable* consoleVariable = consoleManager.RegisterConsoleVariable(name, 1, TEXT("Debug Overlay test variable."));
	TestEqual(TEXT("Late registration is visible"), CVarAccess::GetInt(name), 1);

	consoleVariable->Set(3, ECVF_SetByConsole);
	TestEqual(TEXT("External changes are visible"), CVarAccess::GetInt(name), 3);
	CVarAccess::SetInt(name, 4);
	TestEqual(TEXT("Panel writes reach the live variable"), consoleVariable->GetInt(), 4);

	consoleManager.UnregisterConsoleObject(consoleVariable, false);
	TestNull(TEXT("Unregistration invalidates the cached variable"), CVarAccess::FindCVar(name));

	consoleVariable = consoleManager.RegisterConsoleVariable(name, 7, TEXT("Replacement Debug Overlay test variable."));
	TestEqual(TEXT("The replacement variable supplies the current value"), CVarAccess::GetInt(name), 7);
	consoleManager.UnregisterConsoleObject(consoleVariable, false);
	return true;
}
#endif
