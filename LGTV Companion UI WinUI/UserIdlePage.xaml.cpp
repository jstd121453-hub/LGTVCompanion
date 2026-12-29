#include "pch.h"
#include "UserIdlePage.xaml.h"
#if __has_include("UserIdlePage.g.cpp")
#include "UserIdlePage.g.cpp"
#endif

#include "AppState.h"
#include "Dialogs.h"
#include "Helpers.h"
#include "Strings.h"
#include "../Common/tools.h"
#include <shobjidl.h>

using namespace winrt;
using namespace winrt::Windows::Foundation;
using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

namespace
{
	bool isChecked(CheckBox const& box)
	{
		auto value = box.IsChecked();
		return value && value.Value();
	}
	std::wstring fileNameOf(std::wstring const& path)
	{
		size_t slash = path.find_last_of(L"\\/");
		return slash == std::wstring::npos ? path : path.substr(slash + 1);
	}
	// When the screen blanking is disabled for a program, in words
	std::wstring describeRules(Preferences::ProcessList const& item)
	{
		if (!item.process_control_disable_while_running)
			return L"未启用";
		std::wstring rules;
		auto add = [&](wchar_t const* rule) { rules += rules.empty() ? L"仅在" : L"且"; rules += rule; };
		if (item.process_control_disable_while_running_foreground) add(L"位于前台");
		if (item.process_control_disable_while_running_fullscreen) add(L"全屏");
		if (item.process_control_disable_while_running_display_lock) add(L"阻止息屏");
		return rules.empty() ? L"运行时" : rules + L"时";
	}
	// The summary of the collapsed process control card
	std::wstring describeProgramCount(size_t count)
	{
		if (count == 0)
			return L"尚未添加任何程序。";
		return L"已配置 " + std::to_wstring(count) + L" 个程序。";
	}
	// Lets the user pick an executable. Returns its full path, or empty.
	std::wstring browseForExecutable(HWND owner)
	{
		std::wstring result;
		com_ptr<IFileOpenDialog> dialog;
		if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(dialog.put()))))
			return result;
		COMDLG_FILTERSPEC filters[] = { { L"可执行文件", L"*.exe" }, { L"所有文件", L"*.*" } };
		dialog->SetFileTypes(2, filters);
		DWORD options = 0;
		dialog->GetOptions(&options);
		dialog->SetOptions(options | FOS_FILEMUSTEXIST);
		if (FAILED(dialog->Show(owner)))
			return result;
		com_ptr<IShellItem> item;
		PWSTR path = nullptr;
		if (SUCCEEDED(dialog->GetResult(item.put())) && SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path)
		{
			result = path;
			CoTaskMemFree(path);
		}
		return result;
	}
}

namespace winrt::LGTVCompanionUI::implementation
{
	UserIdlePage::UserIdlePage()
	{
		InitializeComponent();
		Load();
	}

	void UserIdlePage::Load()
	{
		Preferences& prefs = AppState::Get().prefs;
		loading_ = true;
		IdleSwitch().IsOn(prefs.user_idle_mode_);
		DelayBox().Value(std::clamp(prefs.user_idle_mode_delay_, 1, 240));
		MuteSwitch().IsOn(prefs.user_idle_mode_mute_speakers_);
		FallbackSwitch().IsOn(prefs.user_idle_mode_ignore_system_wide_fallback_);
		FullscreenSwitch().IsOn(prefs.user_idle_mode_disable_while_fullscreen_);
		VideoSwitch().IsOn(prefs.user_idle_mode_disable_while_video_wake_lock_);
		VideoForegroundSwitch().IsOn(prefs.user_idle_mode_disable_while_video_wake_lock_foreground_);
		VideoFullscreenSwitch().IsOn(prefs.user_idle_mode_disable_while_video_wake_lock_fullscreen_);
		ProcessSwitch().IsOn(prefs.user_idle_mode_process_control_);
		KeysSwitch().IsOn(prefs.user_idle_mode_ignored_keys_);
		BuildProcessList();
		BuildKeyList();
		UpdateEnabledControls();
		loading_ = false;
	}

	void UserIdlePage::UpdateEnabledControls()
	{
		// Everything below the master switch is unavailable while automatic screen blanking is off. IsEnabled is
		// inherited, so the rules below for single controls still apply once it is turned on again.
		bool idle = IdleSwitch().IsOn();
		IdleOptions().IsEnabled(idle);
		IdleOptions().Opacity(idle ? 1.0 : 0.5);
		ExceptionsExpander().IsEnabled(idle);
		ProcessExpander().IsEnabled(idle);
		KeysOptions().IsEnabled(idle);
		KeysOptions().Opacity(idle ? 1.0 : 0.5);

		bool video = VideoSwitch().IsOn();
		VideoForegroundSwitch().IsEnabled(video);
		VideoFullscreenSwitch().IsEnabled(video);
		// the collapsed cards say what is turned on
		std::wstring exceptions;
		if (FullscreenSwitch().IsOn())
			exceptions = L"有全屏应用运行";
		if (video)
		{
			if (!exceptions.empty())
				exceptions += L"或";
			exceptions += L"浏览器播放视频";
			// with both limits, either one is enough (the daemon checks them one after the other)
			bool foreground = VideoForegroundSwitch().IsOn(), fullscreen = VideoFullscreenSwitch().IsOn();
			if (foreground && fullscreen)
				exceptions += L"（前台或全屏）";
			else if (foreground)
				exceptions += L"（仅前台）";
			else if (fullscreen)
				exceptions += L"（仅全屏）";
		}
		ExceptionsSummary().Text(exceptions.empty() ? hstring(L"无例外：只要电脑空闲就会黑屏。")
			: hstring(L"当" + exceptions + L"时保持屏幕常亮。"));
		ProcessSummary().Text(hstring(describeProgramCount(AppState::Get().prefs.user_idle_mode_process_control_list_.size())));
		AddProgramButton().IsEnabled(ProcessSwitch().IsOn());
		ProcessList().Opacity(ProcessSwitch().IsOn() ? 1.0 : 0.5);
		AddKeyButton().IsEnabled(KeysSwitch().IsOn());
		KeyList().Opacity(KeysSwitch().IsOn() ? 1.0 : 0.5);
	}

	void UserIdlePage::Commit()
	{
		UpdateEnabledControls();
		if (loading_)
			return;
		AppState& state = AppState::Get();
		Preferences& prefs = state.prefs;
		bool changed = false;
		helpers::Set(prefs.user_idle_mode_, IdleSwitch().IsOn(), changed);
		double delay = DelayBox().Value();
		if (!std::isnan(delay))
			helpers::Set(prefs.user_idle_mode_delay_, std::clamp((int)delay, 1, 240), changed);
		helpers::Set(prefs.user_idle_mode_mute_speakers_, MuteSwitch().IsOn(), changed);
		helpers::Set(prefs.user_idle_mode_ignore_system_wide_fallback_, FallbackSwitch().IsOn(), changed);
		helpers::Set(prefs.user_idle_mode_disable_while_fullscreen_, FullscreenSwitch().IsOn(), changed);
		helpers::Set(prefs.user_idle_mode_disable_while_video_wake_lock_, VideoSwitch().IsOn(), changed);
		helpers::Set(prefs.user_idle_mode_disable_while_video_wake_lock_foreground_, VideoForegroundSwitch().IsOn(), changed);
		helpers::Set(prefs.user_idle_mode_disable_while_video_wake_lock_fullscreen_, VideoFullscreenSwitch().IsOn(), changed);
		helpers::Set(prefs.user_idle_mode_process_control_, ProcessSwitch().IsOn(), changed);
		helpers::Set(prefs.user_idle_mode_ignored_keys_, KeysSwitch().IsOn(), changed);
		if (changed)
			state.MarkDirty();
	}

	fire_and_forget UserIdlePage::OnIdleToggled(IInspectable const&, RoutedEventArgs const&)
	{
		if (loading_)
			co_return;
		auto strong = get_strong();
		if (IdleSwitch().IsOn() && !(co_await dialogs::ConfirmRepairingAsync(XamlRoot())))
		{
			loading_ = true;
			IdleSwitch().IsOn(false);
			loading_ = false;
			co_return;
		}
		Commit();
	}
	void UserIdlePage::OnToggled(IInspectable const&, RoutedEventArgs const&) { Commit(); }
	void UserIdlePage::OnNumberChanged(NumberBox const&, NumberBoxValueChangedEventArgs const&) { Commit(); }

	// ---- process control

	void UserIdlePage::BuildProcessList()
	{
		auto const& list = AppState::Get().prefs.user_idle_mode_process_control_list_;
		weak_ref<UserIdlePage> weak = get_weak();
		ProcessList().Children().Clear();
		ProcessSummary().Text(hstring(describeProgramCount(list.size())));
		for (int i = 0; i < (int)list.size(); i++)
		{
			Border divider;
			divider.Style(helpers::ResourceStyle(L"RowDividerStyle"));
			ProcessList().Children().Append(divider);

			Grid row;
			row.Style(helpers::ResourceStyle(L"RowStyle"));
			for (int column = 0; column < 3; column++)
			{
				ColumnDefinition definition;
				definition.Width(column == 0 ? GridLengthHelper::FromValueAndType(1, GridUnitType::Star) : GridLengthHelper::Auto());
				row.ColumnDefinitions().Append(definition);
			}
			StackPanel text;
			text.VerticalAlignment(VerticalAlignment::Center);
			TextBlock name;
			name.Text(list[i].friendly_name);
			name.Style(helpers::ResourceStyle(L"BodyStrongTextBlockStyle"));
			text.Children().Append(name);
			TextBlock details;
			details.Text(list[i].binary + L"  ·  " + describeRules(list[i]));
			details.Style(helpers::ResourceStyle(L"RowDescriptionStyle"));
			text.Children().Append(details);
			row.Children().Append(text);

			Button edit;
			edit.Content(box_value(L"编辑"));
			edit.VerticalAlignment(VerticalAlignment::Center);
			edit.Click([weak, i](IInspectable const&, RoutedEventArgs const&)
			{
				if (auto self = weak.get())
					self->EditProgram(i);
			});
			Grid::SetColumn(edit, 1);
			row.Children().Append(edit);

			Button remove;
			FontIcon bin;
			bin.Glyph(L"\xE74D");
			bin.FontSize(16);
			bin.Foreground(helpers::ResourceBrush(L"SystemFillColorCriticalBrush"));
			remove.Content(bin);
			remove.VerticalAlignment(VerticalAlignment::Center);
			ToolTipService::SetToolTip(remove, box_value(L"删除"));
			Automation::AutomationProperties::SetName(remove, L"删除");
			remove.Click([weak, i](IInspectable const&, RoutedEventArgs const&)
			{
				if (auto self = weak.get())
					self->DeleteProgram(i);
			});
			Grid::SetColumn(remove, 2);
			row.Children().Append(remove);

			ProcessList().Children().Append(row);
		}
	}

	void UserIdlePage::OnAddProgramClick(IInspectable const&, RoutedEventArgs const&)
	{
		EditProgram(-1);
	}

	fire_and_forget UserIdlePage::EditProgram(int index)
	{
		auto strong = get_strong();
		AppState& state = AppState::Get();
		bool adding = index < 0;
		if (!adding && index >= (int)state.prefs.user_idle_mode_process_control_list_.size())
			co_return;
		Preferences::ProcessList item;
		if (!adding)
			item = state.prefs.user_idle_mode_process_control_list_[index];

		StackPanel panel;
		panel.Spacing(8);
		panel.Width(420);
		TextBox name;
		name.Header(box_value(L"显示名称"));
		name.Text(item.friendly_name);
		panel.Children().Append(name);

		Grid executable_row;
		executable_row.ColumnSpacing(8);
		ColumnDefinition wide, narrow;
		wide.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
		narrow.Width(GridLengthHelper::Auto());
		executable_row.ColumnDefinitions().Append(wide);
		executable_row.ColumnDefinitions().Append(narrow);
		TextBox executable;
		executable.Header(box_value(L"进程可执行文件名"));
		executable.PlaceholderText(L"player.exe");
		executable.Text(item.binary);
		executable_row.Children().Append(executable);
		Button browse;
		browse.Content(box_value(L"浏览"));
		browse.VerticalAlignment(VerticalAlignment::Bottom);
		browse.Click([name, executable](IInspectable const&, RoutedEventArgs const&)
		{
			std::wstring file = fileNameOf(browseForExecutable(AppState::Get().hwnd));
			if (file.empty())
				return;
			executable.Text(file);
			if (name.Text().empty())
				name.Text(file.substr(0, file.find_last_of(L'.')));
		});
		Grid::SetColumn(browse, 1);
		executable_row.Children().Append(browse);
		panel.Children().Append(executable_row);
		TextBlock wildcards;
		wildcards.Text(L"文件名支持通配符 (*)，例如 *player*.exe。");
		wildcards.Style(helpers::ResourceStyle(L"RowDescriptionStyle"));
		wildcards.Margin({ 0, -4, 0, 0 });	// closer to the box it is about than the panel spacing
		panel.Children().Append(wildcards);

		CheckBox running, foreground, fullscreen, display_lock;
		running.Content(box_value(L"此程序运行时从不黑屏"));
		running.Margin({ 0, 8, 0, 0 });
		TextBlock conditions;
		conditions.Text(L"仅当该程序同时满足：");
		conditions.Margin({ 28, 0, 0, 0 });
		foreground.Content(box_value(L"位于前台"));
		fullscreen.Content(box_value(L"处于全屏"));
		display_lock.Content(box_value(L"阻止息屏（大多数播放器播放时会启用）"));
		running.IsChecked(item.process_control_disable_while_running);
		foreground.IsChecked(item.process_control_disable_while_running_foreground);
		fullscreen.IsChecked(item.process_control_disable_while_running_fullscreen);
		display_lock.IsChecked(item.process_control_disable_while_running_display_lock);
		auto updateRules = [running, conditions, foreground, fullscreen, display_lock]()
		{
			bool enabled = isChecked(running);
			// a TextBlock has no disabled look of its own: grey it like the checkboxes below it
			conditions.Foreground(helpers::ResourceBrush(enabled ? L"TextFillColorPrimaryBrush" : L"TextFillColorDisabledBrush"));
			foreground.IsEnabled(enabled);
			fullscreen.IsEnabled(enabled);
			display_lock.IsEnabled(enabled);
		};
		running.Click([updateRules](IInspectable const&, RoutedEventArgs const&) { updateRules(); });
		updateRules();
		for (CheckBox const& box : { foreground, fullscreen, display_lock })
			box.Margin({ 28, 0, 0, 0 });
		panel.Children().Append(running);
		panel.Children().Append(conditions);
		panel.Children().Append(foreground);
		panel.Children().Append(fullscreen);
		panel.Children().Append(display_lock);

		TextBlock error;
		error.TextWrapping(TextWrapping::Wrap);
		error.Foreground(helpers::ResourceBrush(L"SystemFillColorCriticalBrush"));
		error.Visibility(Visibility::Collapsed);
		panel.Children().Append(error);

		for (;;)
		{
			auto result = co_await dialogs::ShowAsync(XamlRoot(), adding ? L"添加到进程控制" : L"编辑进程控制", panel, adding ? L"添加" : L"保存", L"", L"取消");
			if (result != ContentDialogResult::Primary)
				co_return;

			item.friendly_name = fileNameOf(std::wstring(name.Text()));
			item.binary = tools::tolower(fileNameOf(std::wstring(executable.Text())));
			item.process_control_disable_while_running = isChecked(running);
			item.process_control_disable_while_running_foreground = isChecked(foreground);
			item.process_control_disable_while_running_fullscreen = isChecked(fullscreen);
			item.process_control_disable_while_running_display_lock = isChecked(display_lock);

			auto& list = state.prefs.user_idle_mode_process_control_list_;
			std::wstring problem;
			if (item.friendly_name.empty() || item.binary.empty())
				problem = L"请同时填写显示名称和可执行文件名。";
			else
				for (int i = 0; i < (int)list.size(); i++)
					if (i != index && list[i].friendly_name == item.friendly_name)
						problem = L"已存在同名的程序。";
			if (!problem.empty())
			{
				error.Text(problem);
				error.Visibility(Visibility::Visible);
				continue;
			}
			if (adding)
				list.push_back(item);
			else if (index < (int)list.size())
				list[index] = item;
			state.MarkDirty();
			BuildProcessList();
			co_return;
		}
	}

	fire_and_forget UserIdlePage::DeleteProgram(int index)
	{
		auto strong = get_strong();
		AppState& state = AppState::Get();
		auto& list = state.prefs.user_idle_mode_process_control_list_;
		if (index < 0 || index >= (int)list.size())
			co_return;
		std::wstring text = L"确定要从进程控制中删除“" + list[index].friendly_name + L"”吗？";
		if (!(co_await dialogs::ConfirmAsync(XamlRoot(), L"删除项目", hstring(text), L"删除", L"取消")))
			co_return;
		if (index < (int)list.size())
		{
			list.erase(list.begin() + index);
			state.MarkDirty();
			BuildProcessList();
		}
	}

	// ---- ignored keys

	void UserIdlePage::BuildKeyList()
	{
		auto const& keys = AppState::Get().prefs.ignored_keys;
		weak_ref<UserIdlePage> weak = get_weak();
		KeyList().Children().Clear();
		KeyList().Visibility(keys.empty() ? Visibility::Collapsed : Visibility::Visible);
		for (uint32_t key : keys)
		{
			Border chip;
			chip.CornerRadius({ 16, 16, 16, 16 });
			chip.Background(helpers::ResourceBrush(L"ControlFillColorSecondaryBrush"));
			chip.Margin({ 0, 4, 8, 4 });
			chip.Padding({ 12, 0, 2, 0 });
			Grid grid;
			ColumnDefinition wide, narrow;
			wide.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
			narrow.Width(GridLengthHelper::Auto());
			grid.ColumnDefinitions().Append(wide);
			grid.ColumnDefinitions().Append(narrow);
			TextBlock name;
			name.Text(tools::keyNameFromCode(key));
			name.VerticalAlignment(VerticalAlignment::Center);
			name.TextTrimming(TextTrimming::CharacterEllipsis);
			grid.Children().Append(name);
			Button remove;
			FontIcon cross;
			cross.Glyph(L"\xE711");
			cross.FontSize(10);
			remove.Content(cross);
			remove.Padding({ 6, 6, 6, 6 });
			remove.CornerRadius({ 12, 12, 12, 12 });
			remove.BorderThickness({ 0, 0, 0, 0 });
			remove.Background(Media::SolidColorBrush(Microsoft::UI::Colors::Transparent()));
			remove.VerticalAlignment(VerticalAlignment::Center);
			ToolTipService::SetToolTip(remove, box_value(L"移除"));
			Automation::AutomationProperties::SetName(remove, hstring(L"移除 " + tools::keyNameFromCode(key)));
			remove.Click([weak, key](IInspectable const&, RoutedEventArgs const&)
			{
				auto self = weak.get();
				if (!self)
					return;
				AppState& state = AppState::Get();
				auto& keys = state.prefs.ignored_keys;
				keys.erase(std::remove(keys.begin(), keys.end(), key), keys.end());
				state.MarkDirty();
				self->BuildKeyList();
			});
			Grid::SetColumn(remove, 1);
			grid.Children().Append(remove);
			chip.Child(grid);
			KeyList().Children().Append(chip);
		}
	}

	void UserIdlePage::SetKeyCapture(bool pending)
	{
		key_capture_pending_ = pending;
		AddKeyButton().Content(box_value(pending ? L"请按任意键..." : L"添加按键"));
	}
	void UserIdlePage::OnAddKeyClick(IInspectable const&, RoutedEventArgs const&)
	{
		// the next key that is pressed is added; a second click cancels
		SetKeyCapture(!key_capture_pending_);
	}
	void UserIdlePage::OnPageKeyDown(IInspectable const&, Input::KeyRoutedEventArgs const& args)
	{
		if (!key_capture_pending_)
			return;
		args.Handled(true);
		// same value as the scan code and extended-key bits of WM_KEYDOWN, which is what the daemon compares
		auto status = args.KeyStatus();
		uint32_t key = ((status.ScanCode & 0xFF) << 16) | (status.IsExtendedKey ? (1u << 24) : 0);
		SetKeyCapture(false);
		AppState& state = AppState::Get();
		auto& keys = state.prefs.ignored_keys;
		if (std::find(keys.begin(), keys.end(), key) == keys.end())
		{
			keys.push_back(key);
			state.MarkDirty();
			BuildKeyList();
		}
	}

	void UserIdlePage::OnHelpClick(IInspectable const& sender, RoutedEventArgs const&)
	{
		hstring topic = unbox_value_or<hstring>(sender.as<FrameworkElement>().Tag(), L"");
		if (topic == L"process")
			helpers::ShowHelp(sender, L"进程控制", strings::HelpProcessControl);
		else if (topic == L"exceptions")
			helpers::ShowHelp(sender, L"以下情况从不黑屏", strings::HelpBlankingExceptions);
		else if (topic == L"keys")
			helpers::ShowHelp(sender, L"忽略按键", strings::HelpIgnoredKeys);
		else
			helpers::ShowHelp(sender, L"用户空闲模式", strings::HelpUserIdle);
	}
}
