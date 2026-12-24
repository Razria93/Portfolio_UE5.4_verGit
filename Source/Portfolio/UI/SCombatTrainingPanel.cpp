#include "UI/SCombatTrainingPanel.h"

#include "System/Combat/CCombatTrainingRoom.h"

#include "Engine/Font.h"
#include "Brushes/SlateColorBrush.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FLinearColor TrainingPanelInk(0.84f, 0.91f, 0.94f);
	const FLinearColor Secondary(0.55f, 0.68f, 0.72f);
	const FLinearColor Accent(0.35f, 0.89f, 0.78f);
	const FLinearColor Surface(0.012f, 0.025f, 0.035f, 0.97f);
}

void SCombatTrainingPanel::Construct(const FArguments& InArgs)
{
	Room = InArgs._Room;
	const TWeakPtr<SCombatTrainingPanel> weakPanel = SharedThis(this);
	StartButtonStyle.SetNormal(FSlateColorBrush(Accent))
		.SetHovered(FSlateColorBrush(FLinearColor(0.56f, 1.f, 0.89f)))
		.SetPressed(FSlateColorBrush(FLinearColor(0.24f, 0.66f, 0.58f)))
		.SetDisabled(FSlateColorBrush(FLinearColor(0.24f, 0.31f, 0.33f)));
	auto rows = SNew(SVerticalBox);
	auto add = [&rows](TSharedRef<SWidget> widget, float before)
	{
		rows->AddSlot().AutoHeight().Padding(0.f, before, 0.f, 0.f)[widget];
	};
	add(Text(FText::FromString(TEXT("전투 촬영실")), 28, TrainingPanelInk), 0);
	add(Text(FText::FromString(TEXT("촬영 장면")), 14, Secondary), 16);
	add(Picker(true), 3);
	add(Text(FText::FromString(TEXT("시연 항목")), 14, Secondary), 10);
	add(Picker(false), 3);
	add(Text(TAttribute<FText>::CreateLambda([weakPanel] {
		const auto* room = ResolveRoom(weakPanel);
		if (!room) return FText::GetEmpty();

		return FText::FromString(FString::Printf(TEXT("%.2f m   ·   %s   ·   준비 %.1f초"), room->Draft.Distance / 100.f,
			room->Draft.bLock ? TEXT("락온") : TEXT("자유 시점"), room->Draft.DelayMs / 1000.f));
	}), 16, Accent), 12);
	add(Text(TAttribute<FText>::CreateLambda([weakPanel] {
		const auto* scene = SelectedScene(ResolveRoom(weakPanel));
		return scene ? FText::FromString(scene->Cue) : FText::GetEmpty();
	}), 15, TrainingPanelInk), 4);
	add(Text(TAttribute<FText>::CreateLambda([weakPanel] {
		const auto* room = ResolveRoom(weakPanel);
		if (!room) return FText::GetEmpty();

		return FText::FromString(FString::Printf(TEXT("BE  %d     BU  %d     적 HP  %d%%"),
			room->Draft.Beta, room->Draft.Burst, room->Draft.TargetHP));
	}), 15, Secondary), 4);
	add(SNew(SButton).IsFocusable(false).OnClicked_Lambda([weakPanel] {
		auto* room = ResolveRoom(weakPanel);
		if (!room) return FReply::Unhandled();

		room->bExpanded = !room->bExpanded;
		return FReply::Handled();
	})[Text(TAttribute<FText>::CreateLambda([weakPanel] {
		const auto* room = ResolveRoom(weakPanel);
		if (!room) return FText::GetEmpty();

		return FText::FromString(room->bExpanded ? TEXT("−   시작 조건 접기") : TEXT("+   시작 조건 조정"));
	}), 15, TrainingPanelInk)], 12);
	add(Advanced(), 3);
	add(Text(TAttribute<FText>::CreateLambda([weakPanel] {
		const auto* room = ResolveRoom(weakPanel);
		return room ? room->Status : FText::GetEmpty();
	}), 14, Secondary), 7);
	add(SNew(SButton).ButtonStyle(&StartButtonStyle).IsFocusable(false).HAlign(HAlign_Center).ContentPadding(FMargin(8, 8))
		.IsEnabled_Lambda([weakPanel] {
			const auto* room = ResolveRoom(weakPanel);
			return room && room->TakeState != ACCombatTrainingRoom::ETakeState::Setup
				&& room->TakeState != ACCombatTrainingRoom::ETakeState::Reloading;
		})
		.OnClicked_Lambda([weakPanel] {
			auto* room = ResolveRoom(weakPanel);
			if (!SelectedScene(room)) return FReply::Unhandled();

			room->StartTake();
			return FReply::Handled();
		})
		[Text(FText::FromString(TEXT("촬영 시작     Home")), 19, FLinearColor(0.012f, 0.028f, 0.03f))], 8);
	add(SNew(SHorizontalBox)
		+SHorizontalBox::Slot().AutoWidth()[SNew(SButton).IsFocusable(false).OnClicked_Lambda([weakPanel] {
			auto* room = ResolveRoom(weakPanel);
			if (!room) return FReply::Unhandled();

			room->RetryTake();
			return FReply::Handled();
		})[Text(FText::FromString(TEXT("재시도  End")), 14, TrainingPanelInk)]]
		+SHorizontalBox::Slot().HAlign(HAlign_Right)[SNew(SButton).IsFocusable(false).OnClicked_Lambda([weakPanel] {
			auto* room = ResolveRoom(weakPanel);
			if (!room) return FReply::Unhandled();

			room->SetPanelVisible(false);
			return FReply::Handled();
		})[Text(FText::FromString(TEXT("닫기  Insert")), 14, Secondary)]], 6);
	ChildSlot[SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(FMargin(28.f, 8.f))
		[SNew(SBox).WidthOverride(410.f).MaxDesiredHeight(800.f)
			[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Surface).Padding(FMargin(18,14))
				[SNew(SScrollBox)+SScrollBox::Slot()[rows]]]]];
}

void SCombatTrainingPanel::Detach()
{
	// A popup may keep delegates alive after the panel has left the viewport.
	Room.Reset();
	if (auto picker = GroupPicker.Pin()) picker->SetIsOpen(false, false);
	if (auto picker = ScenePicker.Pin()) picker->SetIsOpen(false, false);
}

ACCombatTrainingRoom* SCombatTrainingPanel::ResolveRoom(const TWeakPtr<SCombatTrainingPanel>& InPanel)
{
	const auto panel = InPanel.Pin();
	return panel ? panel->Room.Get() : nullptr;
}

const FTrainingScene* SCombatTrainingPanel::SelectedScene(const ACCombatTrainingRoom* InRoom)
{
	const auto scenes = ACCombatTrainingRoom::Scenes();
	return InRoom && scenes.IsValidIndex(InRoom->Draft.Scene) ? &scenes[InRoom->Draft.Scene] : nullptr;
}

TSharedRef<SWidget> SCombatTrainingPanel::Text(TAttribute<FText> InText, int32 InSize, FLinearColor InColor) const
{
	const auto* room = Room.Get();
	const FSlateFontInfo font = room && room->LabelFont ? FSlateFontInfo(room->LabelFont, InSize) : FCoreStyle::GetDefaultFontStyle("Regular", InSize);
	return SNew(STextBlock).Text(InText).Font(font).ColorAndOpacity(InColor).WrapTextAt(348.f);
}

TSharedRef<SWidget> SCombatTrainingPanel::Picker(bool bGroup)
{
	const TWeakPtr<SCombatTrainingPanel> weakPanel = SharedThis(this);
	auto picker = SNew(SComboButton).IsFocusable(false).ContentPadding(7.f)
		.OnGetMenuContent_Lambda([weakPanel, bGroup]() -> TSharedRef<SWidget> {
			if (auto panel = weakPanel.Pin()) return panel->Menu(bGroup);
			return SNullWidget::NullWidget;
		})
		.ButtonContent()[Text(TAttribute<FText>::CreateLambda([weakPanel, bGroup] {
			const auto* scene = SelectedScene(ResolveRoom(weakPanel));
			return scene ? FText::FromString(bGroup ? scene->Group : scene->Label) : FText::GetEmpty();
		}), 18, TrainingPanelInk)];

	if (bGroup) GroupPicker = picker;
	else ScenePicker = picker;
	return picker;
}

TSharedRef<SWidget> SCombatTrainingPanel::Menu(bool bGroup)
{
	const auto* selected = SelectedScene(Room.Get());
	if (!selected) return SNullWidget::NullWidget;

	const TWeakPtr<SCombatTrainingPanel> weakPanel = SharedThis(this);
	const auto weakPicker = bGroup ? GroupPicker : ScenePicker;
	auto menu = SNew(SVerticalBox);
	const FString group = selected->Group;
	TSet<FString> listed;
	for (const auto& scene : ACCombatTrainingRoom::Scenes())
	{
		if (bGroup && listed.Contains(scene.Group)) continue;
		if (!bGroup && group != scene.Group) continue;
		listed.Add(scene.Group);
		menu->AddSlot().AutoHeight()[SNew(SButton).ContentPadding(FMargin(10,5))
			.OnClicked_Lambda([weakPanel, weakPicker, key = FName(scene.Key)] {
				auto* room = ResolveRoom(weakPanel);
				if (!room) return FReply::Unhandled();

				room->SelectTrainingScene(key);
				if (auto picker = weakPicker.Pin()) picker->SetIsOpen(false, false);
				return FReply::Handled();
			})[Text(FText::FromString(bGroup ? scene.Group : scene.Label), 17, TrainingPanelInk)]];
	}
	return menu;
}

TSharedRef<SWidget> SCombatTrainingPanel::Field(const TCHAR* InLabel, int32 FTrainingSetup::* InValue, int32 InMin, int32 InMax)
{
	const TWeakPtr<SCombatTrainingPanel> weakPanel = SharedThis(this);
	return SNew(SHorizontalBox)
		+SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Text(FText::FromString(InLabel), 15, TrainingPanelInk)]
		+SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(98)
			[SNew(SSpinBox<int32>).MinValue(InMin).MaxValue_Lambda([weakPanel, InValue, InMin, InMax]() -> TOptional<int32>
				{
					const auto* room = ResolveRoom(weakPanel);
					if (!room) return InMin;
					if (InValue == &FTrainingSetup::RemainingBalance) return room->SelectedBalanceThreshold;
					if (InValue == &FTrainingSetup::Beta) return room->MaxBetaEnergy;
					if (InValue == &FTrainingSetup::Burst) return room->MaxBurstGauge;
					return InMax;
				}).EnableSlider(false)
				.Value_Lambda([weakPanel, InValue, InMin] {
					const auto* room = ResolveRoom(weakPanel);
					return room ? room->Draft.*InValue : InMin;
				})
				.OnValueChanged_Lambda([weakPanel, InValue](int32 value) {
					if (auto* room = ResolveRoom(weakPanel)) room->Draft.*InValue = value;
				})]];
}

TSharedRef<SWidget> SCombatTrainingPanel::Advanced()
{
	const TWeakPtr<SCombatTrainingPanel> weakPanel = SharedThis(this);
	auto fields = SNew(SVerticalBox).Visibility_Lambda([weakPanel] {
		const auto* room = ResolveRoom(weakPanel);
		return room && room->bExpanded ? EVisibility::Visible : EVisibility::Collapsed;
	});
	auto add = [&fields](TSharedRef<SWidget> widget){fields->AddSlot().AutoHeight().Padding(0,2)[widget];};
	add(Field(TEXT("시작 거리 (cm)"), &FTrainingSetup::Distance, 100, 1400));
	add(Field(TEXT("준비 시간 (ms)"), &FTrainingSetup::DelayMs, 500, 5000));
	add(Field(TEXT("시작 시점 각도 (°)"), &FTrainingSetup::CameraPitch, -45, 30));
	add(SNew(SCheckBox).IsChecked_Lambda([weakPanel] {
		const auto* room = ResolveRoom(weakPanel);
		return room && room->Draft.bLock ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
	})
		.OnCheckStateChanged_Lambda([weakPanel](ECheckBoxState state) {
			if (auto* room = ResolveRoom(weakPanel)) room->Draft.bLock = state == ECheckBoxState::Checked;
		})
		[Text(FText::FromString(TEXT("대상 락온")), 15, TrainingPanelInk)]);
	add(Field(TEXT("적 HP (%)"), &FTrainingSetup::TargetHP, 1, 100));
	add(Field(TEXT("적 실드 (%)"), &FTrainingSetup::TargetShield, 0, 100));
	add(Field(TEXT("남은 Balance (칸)"), &FTrainingSetup::RemainingBalance, 0, 18));
	add(Field(TEXT("플레이어 HP (%)"), &FTrainingSetup::PlayerHP, 1, 100));
	add(Field(TEXT("플레이어 실드 (%)"), &FTrainingSetup::PlayerShield, 0, 100));
	add(Field(TEXT("베타 에너지 (BE)"), &FTrainingSetup::Beta, 0, 1200));
	add(Field(TEXT("버스트 게이지 (BU)"), &FTrainingSetup::Burst, 0, 1200));
	return fields;
}
