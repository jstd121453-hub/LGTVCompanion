#include "pch.h"
#include "GeneralPage.xaml.h"
#if __has_include("GeneralPage.g.cpp")
#include "GeneralPage.g.cpp"
#endif

#include "AppState.h"
#include "Dialogs.h"
#include "Helpers.h"
#include "ServiceClient.h"
#include "Strings.h"
#include "../Common/tools.h"

using namespace winrt;
using namespace winrt::Windows::Foundation;
using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

namespace winrt::LGTVCompanionUI::implementation
{
	GeneralPage::GeneralPage()
	{
		InitializeComponent();
		Load();
	}

	// Saves a copy of config.json, the configuration as it was last applied
	fire_and_forget GeneralPage::OnBackupClick(IInspectable const&, RoutedEventArgs const&)
	{
		auto strong = get_strong();
		AppState& state = AppState::Get();
		std::wstring config = tools::widen(state.prefs.data_path_) + CONFIG_FILE;
		if (GetFileAttributes(config.c_str()) == INVALID_FILE_ATTRIBUTES)
		{
			co_await dialogs::MessageAsync(XamlRoot(), L"备份", L"尚无已保存的配置，请先应用更改。");
			co_return;
		}
		// the file dialog is modal: open it after the click has returned
		co_await helpers::ResumeForeground(DispatcherQueue());
		std::wstring target = helpers::PickConfigurationFile(state.hwnd, true);
		if (target.empty())
			co_return;
		if (!CopyFile(config.c_str(), target.c_str(), FALSE))
		{
			co_await dialogs::MessageAsync(XamlRoot(), L"备份", hstring(L"无法将配置保存到 " + target + L"。"));
			co_return;
		}
		std::wstring text = L"配置已保存到 " + target + L"。";
		if (state.dirty)
			text += L"\n\n尚未应用的更改不包含在此次备份中。";
		co_await dialogs::MessageAsync(XamlRoot(), L"备份", hstring(text));
	}

	// Reads a backup into the configuration being edited. Like any other change, it is used once applied.
	fire_and_forget GeneralPage::OnRestoreClick(IInspectable const&, RoutedEventArgs const&)
	{
		auto strong = get_strong();
		AppState& state = AppState::Get();
		co_await helpers::ResumeForeground(DispatcherQueue());	// after the click has returned, as above
		std::wstring source = helpers::PickConfigurationFile(state.hwnd, false);
		if (source.empty())
			co_return;

		// Preferences reads a file of the data folder, so the backup is read from a copy there
		constexpr wchar_t RESTORE_FILE[] = L"config.restore.json";
		std::wstring copy = tools::widen(state.prefs.data_path_) + RESTORE_FILE;
		bool copied = CopyFile(source.c_str(), copy.c_str(), FALSE) != FALSE;
		Preferences restored(RESTORE_FILE);
		DeleteFile(copy.c_str());
		if (!copied || !restored.isInitialised() || restored.version_loaded_ == 0)
		{
			co_await dialogs::MessageAsync(XamlRoot(), L"还原", L"此文件不是有效的 LGTV Companion 配置文件，或无法读取。");
			co_return;
		}
		std::wstring question = L"备份中的设置和 " + std::to_wstring(restored.devices_.size())
			+ L" 台设备将替换当前配置。\n\n在点击“应用”之前不会保存。";
		if (!(co_await dialogs::ConfirmAsync(XamlRoot(), L"还原配置", hstring(question), L"还原", L"取消")))
			co_return;
		// Apply writes config.json, not the temporary copy the backup was read from
		restored.setConfigurationFile(CONFIG_FILE);
		state.prefs = restored;
		state.EnforceTopologyRule();
		state.MarkDirty();
		Load();
	}

	void GeneralPage::Load()
	{
		Preferences& prefs = AppState::Get().prefs;
		loading_ = true;
		UpdateCombo().SelectedIndex(std::clamp(prefs.updater_mode_, 0, 2));
		TimeoutBox().Value(std::clamp(prefs.power_on_timeout_, 5, 100));
		TimingCombo().SelectedIndex(std::clamp(prefs.shutdown_timing_, 0, 2));
		BuildRestartStrings();
		loading_ = false;
	}

	// The words in the system event log that tell a restart from a shutdown. Only shown when Windows
	// uses words the app does not know; the user then ticks the ones that mean "restart".
	void GeneralPage::BuildRestartStrings()
	{
		Preferences& prefs = AppState::Get().prefs;
		std::vector<std::string> list = prefs.event_log_restart_strings_custom_;
		list.insert(list.end(), prefs.event_log_shutdown_strings_custom_.begin(), prefs.event_log_shutdown_strings_custom_.end());
		std::vector<std::string> known = list;
		known.insert(known.end(), prefs.event_log_restart_strings_.begin(), prefs.event_log_restart_strings_.end());
		known.insert(known.end(), prefs.event_log_shutdown_strings_.begin(), prefs.event_log_shutdown_strings_.end());
		for (auto const& found : helpers::UnknownEventLogStrings(known))
			list.push_back(found);

		restart_strings_.clear();
		RestartStringsList().Children().Clear();
		if (list.empty())
		{
			RestartStringsInfo().Text(L"应用可以在当前系统上自动区分重启与关机。");
			return;
		}
		RestartStringsInfo().Text(L"请勾选所有表示“重启”或“重新启动”的词语或短语，其他项保持未勾选。");
		for (auto const& entry : list)
		{
			CheckBox box;
			box.Content(box_value(hstring(tools::widen(entry))));
			auto const& restart = prefs.event_log_restart_strings_custom_;
			box.IsChecked(std::find(restart.begin(), restart.end(), entry) != restart.end());
			box.Click([weak = get_weak()](IInspectable const&, RoutedEventArgs const&)
			{
				auto self = weak.get();
				if (!self)
					return;
				Preferences& prefs = AppState::Get().prefs;
				prefs.event_log_restart_strings_custom_.clear();
				prefs.event_log_shutdown_strings_custom_.clear();
				for (auto const& [text, check] : self->restart_strings_)
				{
					if (check.IsChecked() && check.IsChecked().Value())
						prefs.event_log_restart_strings_custom_.push_back(text);
					else
						prefs.event_log_shutdown_strings_custom_.push_back(text);
				}
				AppState::Get().MarkDirty();
			});
			RestartStringsList().Children().Append(box);
			restart_strings_.push_back({ entry, box });
		}
	}

	void GeneralPage::Commit()
	{
		if (loading_)
			return;
		AppState& state = AppState::Get();
		bool changed = false;
		if (UpdateCombo().SelectedIndex() >= 0)
			helpers::Set(state.prefs.updater_mode_, UpdateCombo().SelectedIndex(), changed);
		double timeout = TimeoutBox().Value();
		if (!std::isnan(timeout))
			helpers::Set(state.prefs.power_on_timeout_, std::clamp((int)timeout, 5, 100), changed);
		if (TimingCombo().SelectedIndex() >= 0)
			helpers::Set(state.prefs.shutdown_timing_, TimingCombo().SelectedIndex(), changed);
		if (changed)
			state.MarkDirty();	// turning updates on checks for a new version once applied (MainWindow::ApplyAsync)
	}

	void GeneralPage::OnSelectionChanged(IInspectable const&, SelectionChangedEventArgs const&) { Commit(); }
	void GeneralPage::OnNumberChanged(NumberBox const&, NumberBoxValueChangedEventArgs const&) { Commit(); }
	void GeneralPage::OnHelpClick(IInspectable const& sender, RoutedEventArgs const&)
	{
		hstring topic = unbox_value_or<hstring>(sender.as<FrameworkElement>().Tag(), L"");
		if (topic == L"updates")
			helpers::ShowHelp(sender, L"更新", strings::HelpUpdates);
		else if (topic == L"power")
			helpers::ShowHelp(sender, L"开机超时时间", strings::HelpPowerOn);
		else if (topic == L"timing")
			helpers::ShowHelp(sender, L"关机触发时机", strings::HelpShutdownTiming);
		else if (restart_strings_.empty())
			helpers::ShowHelp(sender, L"重启检测", strings::HelpRestartStringsAutomatic);
		else
			helpers::ShowHelp(sender, L"重启检测", strings::HelpRestartStringsManualFlyout, L"贡献词条到字典", RESTARTWORDSLINK);
	}
}
