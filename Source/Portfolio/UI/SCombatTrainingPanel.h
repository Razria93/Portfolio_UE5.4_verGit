#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class ACCombatTrainingRoom;
class SComboButton;
struct FTrainingScene;
struct FTrainingSetup;

class SCombatTrainingPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCombatTrainingPanel) {}
		SLATE_ARGUMENT(ACCombatTrainingRoom*, Room)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	void Detach();

private:
	static ACCombatTrainingRoom* ResolveRoom(const TWeakPtr<SCombatTrainingPanel>& InPanel);
	static const FTrainingScene* SelectedScene(const ACCombatTrainingRoom* InRoom);
	TSharedRef<SWidget> Text(TAttribute<FText> InText, int32 InSize, FLinearColor InColor) const;
	TSharedRef<SWidget> Picker(bool bGroup);
	TSharedRef<SWidget> Menu(bool bGroup);
	TSharedRef<SWidget> Field(const TCHAR* InLabel, int32 FTrainingSetup::* InValue, int32 InMin, int32 InMax);
	TSharedRef<SWidget> Advanced();

	TWeakObjectPtr<ACCombatTrainingRoom> Room;
	TWeakPtr<SComboButton> GroupPicker;
	TWeakPtr<SComboButton> ScenePicker;
	FButtonStyle StartButtonStyle;
};
