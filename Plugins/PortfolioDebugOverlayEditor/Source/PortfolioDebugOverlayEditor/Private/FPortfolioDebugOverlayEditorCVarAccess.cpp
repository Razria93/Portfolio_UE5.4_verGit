#include "FPortfolioDebugOverlayEditorCVarAccess.h"

#include "HAL/IConsoleManager.h"
#include "Modules/ModuleManager.h"
#include "UObject/UObjectGlobals.h"

#define LOCTEXT_NAMESPACE "FPortfolioDebugOverlayEditorCVarAccess"

namespace
{
	TMap<FName, IConsoleVariable*> CachedConsoleVariables;
	FDelegateHandle ConsoleObjectUnregisteredHandle;
	FDelegateHandle ReloadCompleteHandle;
}

void PortfolioDebugOverlayEditorCVarAccess::Initialize()
{
	ConsoleObjectUnregisteredHandle = IConsoleManager::Get().OnConsoleObjectUnregistered().AddLambda(
		[](const TCHAR* InName, IConsoleObject*)
		{
			CachedConsoleVariables.Remove(FName(InName, FNAME_Find));
		});
	ReloadCompleteHandle = FCoreUObjectDelegates::ReloadCompleteDelegate.AddLambda(
		[](EReloadCompleteReason)
		{
			CachedConsoleVariables.Reset();
		});
}

void PortfolioDebugOverlayEditorCVarAccess::Shutdown()
{
	IConsoleManager::Get().OnConsoleObjectUnregistered().Remove(ConsoleObjectUnregisteredHandle);
	FCoreUObjectDelegates::ReloadCompleteDelegate.Remove(ReloadCompleteHandle);
	ConsoleObjectUnregisteredHandle.Reset();
	ReloadCompleteHandle.Reset();
	CachedConsoleVariables.Reset();
}

IConsoleVariable* PortfolioDebugOverlayEditorCVarAccess::FindCVar(const TCHAR* InName)
{
	if (!InName || !*InName) return nullptr;

	if (!ConsoleObjectUnregisteredHandle.IsValid() || IsReloadActive())
	{
		return IConsoleManager::Get().FindConsoleVariable(InName);
	}

	const FName name(InName);
	if (IConsoleVariable* consoleVariable = CachedConsoleVariables.FindRef(name))
	{
		return consoleVariable;
	}

	IConsoleVariable* consoleVariable = IConsoleManager::Get().FindConsoleVariable(InName);
	// Ini placeholders can be replaced when the owning module registers its CVar.
	if (consoleVariable && !consoleVariable->TestFlags(ECVF_CreatedFromIni))
	{
		CachedConsoleVariables.Add(name, consoleVariable);
	}

	return consoleVariable;
}

bool PortfolioDebugOverlayEditorCVarAccess::GetBool(const TCHAR* InName)
{
	if (const IConsoleVariable* consoleVariable = FindCVar(InName)) return consoleVariable->GetInt() != 0;
	return false;
}

void PortfolioDebugOverlayEditorCVarAccess::SetBool(const TCHAR* InName, const bool bInValue)
{
	if (IConsoleVariable* consoleVariable = FindCVar(InName)) consoleVariable->Set(bInValue ? 1 : 0, ECVF_SetByConsole);
}

int32 PortfolioDebugOverlayEditorCVarAccess::GetInt(const TCHAR* InName)
{
	if (const IConsoleVariable* consoleVariable = FindCVar(InName)) return consoleVariable->GetInt();
	return 0;
}

void PortfolioDebugOverlayEditorCVarAccess::SetInt(const TCHAR* InName, const int32 InValue)
{
	if (IConsoleVariable* consoleVariable = FindCVar(InName)) consoleVariable->Set(InValue, ECVF_SetByConsole);
}

float PortfolioDebugOverlayEditorCVarAccess::GetFloat(const TCHAR* InName)
{
	if (const IConsoleVariable* consoleVariable = FindCVar(InName)) return consoleVariable->GetFloat();
	return 0.f;
}

void PortfolioDebugOverlayEditorCVarAccess::SetFloat(const TCHAR* InName, const float InValue)
{
	if (IConsoleVariable* consoleVariable = FindCVar(InName)) consoleVariable->Set(InValue, ECVF_SetByConsole);
}

FString PortfolioDebugOverlayEditorCVarAccess::GetString(const TCHAR* InName)
{
	if (const IConsoleVariable* consoleVariable = FindCVar(InName)) return consoleVariable->GetString();
	return FString();
}

void PortfolioDebugOverlayEditorCVarAccess::SetString(const TCHAR* InName, const FString& InValue)
{
	if (IConsoleVariable* consoleVariable = FindCVar(InName)) consoleVariable->Set(*InValue, ECVF_SetByConsole);
}

FText PortfolioDebugOverlayEditorCVarAccess::GetAvailabilityText(const TCHAR* InName)
{
	return FindCVar(InName)
		? LOCTEXT("AvailableCVar", "")
		: LOCTEXT("UnavailableCVar", "Unavailable");
}

#undef LOCTEXT_NAMESPACE
