#include "pch.h"
#include "TopologyPage.xaml.h"
#if __has_include("TopologyPage.g.cpp")
#include "TopologyPage.g.cpp"
#endif

#include "AppState.h"
#include "Dialogs.h"
#include "Helpers.h"
#include "Strings.h"
#include "../Common/tools.h"

using namespace winrt;
using namespace winrt::Windows::Foundation;
using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

namespace winrt::LGTVCompanionUI::implementation
{
	TopologyPage::TopologyPage()
	{
		InitializeComponent();
		Load();
	}

	void TopologyPage::Load()
	{
		Preferences& prefs = AppState::Get().prefs;
		loading_ = true;
		TopologySwitch().IsOn(prefs.topology_support_);
		LogonSwitch().IsOn(prefs.topology_keep_on_boot_);
		UpdateStatus();
		loading_ = false;
	}

	void TopologyPage::UpdateStatus()
	{
		auto const& devices = AppState::Get().prefs.devices_;
		size_t matched = 0;
		for (auto const& device : devices)
			if (!device.uniqueDeviceKey.empty())
				matched++;
		if (devices.empty())
			StatusText().Text(L"暂无设备，请先在“设备”页面添加。");
		else if (matched == 0)
			StatusText().Text(L"尚未配置。请运行配置向导将电视与显示器匹配。");
		else
			StatusText().Text(hstring(L"已将 " + std::to_wstring(matched) + L" / " + std::to_wstring(devices.size()) + L" 台电视匹配到显示器。"));

		bool matched_any = matched > 0;
		TopologySwitch().IsEnabled(matched_any);
		TopologyHint().Visibility(matched_any ? Visibility::Collapsed : Visibility::Visible);
		LogonSwitch().IsEnabled(matched_any && TopologySwitch().IsOn());
	}

	void TopologyPage::Commit()
	{
		LogonSwitch().IsEnabled(TopologySwitch().IsEnabled() && TopologySwitch().IsOn());
		if (loading_)
			return;
		AppState& state = AppState::Get();
		bool changed = false;
		helpers::Set(state.prefs.topology_support_, TopologySwitch().IsOn(), changed);
		helpers::Set(state.prefs.topology_keep_on_boot_, LogonSwitch().IsOn(), changed);
		if (changed)
			state.MarkDirty();
	}

	fire_and_forget TopologyPage::OnTopologyToggled(IInspectable const&, RoutedEventArgs const&)
	{
		if (loading_)
			co_return;
		auto strong = get_strong();
		if (TopologySwitch().IsOn())
		{
			bool allowed = co_await dialogs::ConfirmRepairingAsync(XamlRoot());
			if (allowed && !AppState::Get().AnyDeviceMatched())
				allowed = false;	// the switch is disabled until then; this is only a safeguard
			if (!allowed)
			{
				loading_ = true;
				TopologySwitch().IsOn(false);
				loading_ = false;
				co_return;
			}
		}
		Commit();
	}
	void TopologyPage::OnToggled(IInspectable const&, RoutedEventArgs const&) { Commit(); }

	// ---- configuration guide

	void TopologyPage::SetPhase(Phase phase)
	{
		phase_ = phase;
		GuidePanel().Visibility(phase == Phase::Closed ? Visibility::Collapsed : Visibility::Visible);
		GuideStartButton().IsEnabled(phase == Phase::Closed);
		GuideCombo().Visibility(phase == Phase::Matching ? Visibility::Visible : Visibility::Collapsed);
		switch (phase)
		{
		case Phase::Introduction:
			GuideTitle().Text(L"开始之前");
			GuideText().Text(
				L"1.  开启所有 LG 电视（2022 年及更新机型，如 C2、G2），并确保每台电视都在显示此电脑的画面。每台电视设置中都必须开启“随时就绪 (Always Ready)”。\n\n"
				L"2.  有多台电视时，请将 Windows 显示模式设为“扩展”（而非“复制”），确保鼠标可以顺畅移过每块屏幕。\n\n"
				L"3.  点击“开始”。如果无法自动匹配，请逐一手动选择；此窗口会依次移动到各个显示器上。");
			GuideNextButton().Content(box_value(L"开始"));
			break;
		case Phase::Matching:
			GuideTitle().Text(hstring(L"显示器 " + std::to_wstring(display_index_ + 1) + L" / " + std::to_wstring(displays_.size())));
			GuideText().Text(L"请选择当前显示此窗口的电视，然后点击“下一步”。");
			GuideNextButton().Content(box_value(L"下一步"));
			break;
		case Phase::Finish:
			GuideTitle().Text(L"所有显示器已匹配完成");
			GuideText().Text(L"点击“完成”以使用这些匹配结果，或点击“取消”保留原有设置。");
			GuideNextButton().Content(box_value(L"完成"));
			break;
		default:
			break;
		}
		UpdateGuideCrumbs();
	}

	void TopologyPage::UpdateGuideCrumbs()
	{
		auto steps = single_threaded_vector<IInspectable>();
		steps.Append(box_value(L"开始之前"));
		if (phase_ == Phase::Matching || phase_ == Phase::Finish)
		{
			size_t shown = phase_ == Phase::Finish ? displays_.size() : display_index_ + 1;
			for (size_t i = 0; i < shown && i < displays_.size(); i++)
				steps.Append(box_value(hstring(L"显示器 " + std::to_wstring(i + 1))));
		}
		if (phase_ == Phase::Finish)
			steps.Append(box_value(L"完成"));
		GuideCrumbs().ItemsSource(steps);
	}
	void TopologyPage::OnGuideCrumbClicked(BreadcrumbBar const&, BreadcrumbBarItemClickedEventArgs const& args)
	{
		if (args.Index() == 0 && phase_ != Phase::Introduction)
			SetPhase(Phase::Introduction);
	}

	bool TopologyPage::StartGuide()
	{
		if (AppState::Get().prefs.devices_.empty())
			return false;
		SetPhase(Phase::Introduction);
		return true;
	}

	void TopologyPage::MoveWindowToDisplay(size_t index)
	{
		HWND hwnd = AppState::Get().hwnd;
		if (!hwnd || index >= displays_.size())
			return;
		AppState& state = AppState::Get();
		if (!state.hasPlacementBeforeGuide)
		{
			state.placementBeforeGuide.length = sizeof(WINDOWPLACEMENT);
			state.hasPlacementBeforeGuide = GetWindowPlacement(hwnd, &state.placementBeforeGuide) != FALSE;
		}
		if (IsZoomed(hwnd))
			ShowWindow(hwnd, SW_RESTORE);
		RECT window{};
		GetWindowRect(hwnd, &window);
		RECT const& area = displays_[index].work_area;
		int x = area.left + ((area.right - area.left) - (window.right - window.left)) / 2;
		int y = area.top + ((area.bottom - area.top) - (window.bottom - window.top)) / 2;
		SetWindowPos(hwnd, NULL, std::max(x, (int)area.left), std::max(y, (int)area.top), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}

	fire_and_forget TopologyPage::OnGuideStartClick(IInspectable const&, RoutedEventArgs const&)
	{
		auto strong = get_strong();
		if (!StartGuide())
			co_await dialogs::MessageAsync(XamlRoot(), L"暂无设备", L"请先在“设备”页面添加电视，然后再运行配置向导。");
	}

	fire_and_forget TopologyPage::OnGuideNextClick(IInspectable const&, RoutedEventArgs const&)
	{
		auto strong = get_strong();
		AppState& state = AppState::Get();
		auto& devices = state.prefs.devices_;

		if (phase_ == Phase::Introduction)
		{
			for (auto& device : devices)
				device.uniqueDeviceKeyTemporary.clear();
			displays_ = displays::QueryLgDisplays();
			display_index_ = 0;
			if (displays_.empty())
			{
				co_await dialogs::MessageAsync(XamlRoot(), L"未找到 LG 电视",
					L"请确保所有 LG 电视均已开机、连接到此电脑并在 Windows 中已启用。多显示器时请将显示模式设为“扩展”而非“复制”。");
				co_return;
			}
			if (devices.size() == 1 && displays_.size() == 1
				&& co_await dialogs::ConfirmAsync(XamlRoot(), L"已自动匹配电视", L"已自动将你的电视与其显示器配对。\n\n是否使用此匹配结果？"))
			{
				if (devices.size() == 1)
					devices[0].uniqueDeviceKeyTemporary = displays_[0].device_path;
				SetPhase(Phase::Finish);
				co_return;
			}
			GuideCombo().Items().Clear();
			for (size_t i = 0; i < devices.size(); i++)
				GuideCombo().Items().Append(box_value(hstring(tools::widen(devices[i].name) + L" (" + tools::widen(devices[i].ip) + L")")));
			GuideCombo().SelectedIndex(0);
			SetPhase(Phase::Matching);
			MoveWindowToDisplay(0);
		}
		else if (phase_ == Phase::Matching)
		{
			int selected = GuideCombo().SelectedIndex();
			if (selected < 0 || selected >= (int)devices.size() || display_index_ >= displays_.size())
				co_return;
			devices[selected].uniqueDeviceKeyTemporary = displays_[display_index_].device_path;
			display_index_++;
			if (display_index_ >= displays_.size())
				SetPhase(Phase::Finish);
			else
			{
				SetPhase(Phase::Matching);
				MoveWindowToDisplay(display_index_);
			}
		}
		else if (phase_ == Phase::Finish)
		{
			// Like the Win32 UI, finishing the guide always counts as a change to apply,
			// also when the same displays were matched again
			for (auto& device : devices)
				device.uniqueDeviceKey = device.uniqueDeviceKeyTemporary;
			state.EnforceTopologyRule();
			state.MarkDirty();
			SetPhase(Phase::Closed);
			loading_ = true;
			TopologySwitch().IsOn(state.prefs.topology_support_);
			loading_ = false;
			UpdateStatus();
		}
	}

	void TopologyPage::OnGuideCancelClick(IInspectable const&, RoutedEventArgs const&)
	{
		SetPhase(Phase::Closed);
	}

	void TopologyPage::OnHelpClick(IInspectable const& sender, RoutedEventArgs const&)
	{
		helpers::ShowHelp(sender, L"多显示器", strings::HelpTopology);
	}
}
