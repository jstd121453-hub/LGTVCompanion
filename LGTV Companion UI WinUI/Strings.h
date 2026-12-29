#pragma once

// Help texts shown by the "Learn more" links.
// Kept in one place so they can move to a shared file in Common\ eventually
namespace strings
{
	inline constexpr wchar_t HelpDevice[] =
		L"名称会显示在应用中，也用于在命令行和脚本中引用该电视。\n\n"
		L"IP 地址和 MAC 地址用于在局域网中识别电视。如果扫描结果有误，请在电视的网络设置中核对。两者均为必填项：IP 地址用于连接控制，MAC 地址用于唤醒电视。\n\n"
		L"提示：建议在路由器中为电视设置固定 IP（DHCP 静态绑定），避免重启后 IP 变化。";

	inline constexpr wchar_t HelpNetwork[] =
		L"电视通过 Wake-on-LAN（网络唤醒）数据包开机。绝大多数网络环境选择“自动”即可，仅在电视无法唤醒时尝试其他选项。\n\n"
		L"\u2022 电视 IP 地址：将数据包直接发送到电视 IP。\n"
		L"\u2022 子网广播：发送到本地局域网子网广播地址。\n"
		L"\u2022 全局广播 (255.255.255.255)：发送到全局广播地址。在多网卡电脑（例如开了 VPN）上可能失效，因为数据包可能走错网卡。\n\n"
		L"如果子网掩码检测不正确，可在命令提示符运行 \"ipconfig /all\" 查看。\n\n如果电脑有多个网卡，也可以手动指定发送唤醒包的网卡。";

	inline constexpr wchar_t HelpConnection[] =
		L"保持连接打开：“每次命令时连接”在大多数系统上表现良好；在电视开机期间保持长连接可加快命令响应速度，但若网络间歇性中断（如笔记本现代待机或 Wi-Fi 不稳）可能会引发连接问题。\n\n"
		L"保活会每 60 秒检查一次连接，便于更早发现掉线。如果电视空闲时经常断开连接，建议开启保活。\n\n"
		L"固件版本：除非电视运行 2022 年或更早的固件，否则请选择“2023 及更新 (SSL)”。";

	inline constexpr wchar_t HelpSourceInput[] =
		L"电脑连接的 HDMI 输入：此电脑所连接的电视 HDMI 接口。\n\n"
		L"电视用于其他用途时不关机：当你在使用其他输入源（例如观看 Netflix 或玩主机游戏）时，不会关闭或黑屏电视。\n\n"
		L"开机时自动切换到电脑的 HDMI 输入：应用开启电视后自动切换到电脑所在的 HDMI 接口。如果电视刚开机未就绪导致忽略切换，可适当增加延迟时间。";

	inline constexpr wchar_t HelpShutdownTiming[] =
		L"设置在 Windows 关机或重启过程中何时执行操作。大多数系统使用“默认”即可。\n\n"
		L"\u2022 提前：在关机流程更早阶段收到通知，有更充裕的时间向电视发命令。若关机时电视没能关闭可尝试此项，但重启识别准确度会下降。\n"
		L"\u2022 延迟：先等待约 4 秒，让 Windows 有时间报告是否为重启操作。若重启时电视意外关机可尝试此项，关机耗时将增加几秒。\n\n"
		L"如果非英文版 Windows 在重启时导致电视关机，请先检查下方的“重启检测”设置。";

	inline constexpr wchar_t HelpRestartStringsAutomatic[] =
		L"Windows 会在关机或重启时向事件日志写入记录。本应用通过读取该记录区分关机与重启，从而实现关机时关闭电视、重启时保持电视开启。\n\n"
		L"应用已内置识别当前系统语言的关键词，无需手动配置。";

	inline constexpr wchar_t HelpRestartStringsManualFlyout[] =
		L"Windows 会在关机或重启时向事件日志写入记录。本应用通过读取该记录区分关机与重启，从而实现关机时关闭电视、重启时保持电视开启。\n\n"
		L"当前电脑的 Windows 语言尚未内置自动识别。请在列表中勾选所有表示“重启”的词语（例如德语的 \"Neustart\"），并取消勾选其他词语。未设置前，重启电脑时电视可能会关机。\n\n"
		L"你可以帮助完善未来版本的语言支持：点击下方链接在 Google 表格中提交对应的词语。";

	inline constexpr wchar_t HelpRestartStringsManual[] =
		L"本应用依赖 Windows 事件日志中的本地化文本来判断用户发起的是重启还是关机。\n\n"
		L"当前系统语言尚未内置自动识别，需要你手动勾选表示“重启”的词语或短语。\n\n"
		L"请勾选列表中所有表示“重启”或“重新启动”的项，并确保其他项均未勾选。\n\n"
		L"是否愿意在未来版本中贡献该语言的自动识别？点击“是”将打开 Google 表格供你提交。";

	inline constexpr wchar_t HelpPowerOn[] =
		L"开机超时时间设置应用尝试唤醒设备的最长秒数。如果电脑启动期间需要更长时间与 webOS 设备建立连接，请适当调大此值。";
	inline constexpr wchar_t HelpUpdates[] =
		L"开启新版本自动通知或静默安装，可确保 LGTV Companion 始终保持最新。";

	inline constexpr wchar_t HelpLogging[] =
		L"日志记录了 LGTV Companion 的运行动作，包括电源事件和发送给每台电视的命令。\n\n"
		L"“调试”级别记录最详细的信息：复现问题前请先开启，并在提交反馈时附上日志。日常使用选择“信息、警告和错误”即可。\n\n"
		L"页面底部的守护进程日志仅在守护进程运行期间保留。";

	inline constexpr wchar_t HelpUserIdle[] =
		L"用户空闲模式会在键盘、鼠标或手柄无操作达到设定时间后黑屏电视（仅关闭画面，电视保持开机）。任意输入即可恢复画面。\n\n"
		L"Windows 自带的屏保和电源计划也能检测空闲，但游戏、播放器、浏览器等软件可能会阻止其生效。用户空闲模式只看你的实际输入，因此能更积极地保护屏幕并省电。\n\n"
		L"备用输入检测：除自身输入检测外，应用还会向 Windows 查询上次输入时间。某些后台软件可能被误判为持续输入，导致屏幕从不黑屏；若遇到此情况可禁用备用检测。某些虚拟桌面或远程桌面需要该机制，使用它们时请保持启用。";

	inline constexpr wchar_t HelpBlankingExceptions[] =
		L"选择即使没有输入也不应黑屏的情况：例如任意应用处于全屏（如游戏或视频播放器），或浏览器正在播放视频。浏览器规则还可以进一步限制为仅在前台或全屏时生效。";

	inline constexpr wchar_t HelpProcessControl[] =
		L"在指定程序（例如电影播放器）运行时防止屏幕黑屏。\n\n"
		L"添加程序时填写显示名称和可执行文件名。文件名支持通配符 (*)：例如 \"*player*.exe\" 可同时匹配 \"Microsoft.Media.Player.exe\"、\"PotPlayerMini64.exe\" 和 \"KMPlayer64.exe\"。\n\n"
		L"还可以要求程序必须位于前台、处于全屏或正在阻止息屏（大多数播放器播放时都会阻止息屏）。\n\n"
		L"UWP（通用 Windows 平台）应用可能无法始终被正确检测。";

	inline constexpr wchar_t HelpIgnoredKeys[] =
		L"按下这些按键不计为用户活动：它们不会重置空闲计时器，也不会唤醒已黑屏的屏幕。";

	inline constexpr wchar_t HelpRemoteStreaming[] =
		L"当此电脑向其他设备串流游戏或桌面时，自动关闭或黑屏电视。支持：Sunshine、Apollo、Vibepollo、NVIDIA GameStream (Moonlight)、Steam Link 和远程桌面 (RDP)。\n\n"
		L"电视会在串流结束前保持关闭或黑屏状态。如果选择了关闭电视，“串流结束后”可设置结束后的行为：开启电视、保持关闭或恢复串流前状态。\n\n"
		L"Sunshine、Apollo 和 Vibepollo 仅在安装版（非便携版）且日志级别为“Info”（默认）或更详细时可被自动检测。\n\n"
		L"你也可以使用 -streaming_connect 和 -streaming_disconnect 命令行参数手动通知串流开始/结束（例如配置在串流软件的前置/后置命令中）。";

	inline constexpr const wchar_t* CrtQuips[] = {
		L"显像管散热中，请稍候。",
		L"你的 OLED 可干不出这事儿。",
		L"老式 CRT 关机时偏转线圈比电子束先停下来就是这样。",
		L"本动画制作过程中没有伤害任何一块 OLED 面板。",
		L"小心，屏幕还烫着呢。",
		L"正在以辉煌的 480i 分辨率放映。",
		L"信号丢失，要不起来活动一下？",
		L"别忘了调一下兔子耳朵天线。",
		L"OLED 像素直接关掉就行，没这么多戏。",
		L"滋——咚。" };

	inline constexpr wchar_t HelpTopology[] =
		L"开启后，每台电视会跟随 Windows 中对应显示器的状态。当你在 Windows 显示设置或显卡控制面板中禁用该显示器时，电视自动关机；重新启用时自动开机。多显示器电脑强烈推荐开启，单显示器也可能有用。\n\n"
		L"开启前请先运行配置向导，将每台电视与其对应显示器配对。\n\n"
		L"在登录界面应用显示器配置：系统启动时按上次已知的配置开关电视，无需等到登录桌面后。\n\n"
		L"需要 2022 年及更新机型（C2、G2 及更新）并在电视设置中开启“随时就绪 (Always Ready)”。\n\n"
		L"更换显卡或增减显示器可能导致匹配失效，此时请重新运行配置向导。";

	inline constexpr wchar_t HelpExternalApi[] =
		L"脚本或其他应用可通过“外部 API”接收电源事件通知并向设备发送控制命令。你可以发挥创意，例如联动控制非 LG 设备、执行脚本、切换 RGB 灯效等。该功能目前处于 BETA 阶段，欢迎在 Discord 的 #external-api 频道交流。\n\n"
		L"当前实现通过命名管道进行进程间通信，示例脚本可在 #external-api 频道获取。";

	inline constexpr wchar_t Donate[] =
		L"本软件完全免费，但非常感谢你的支持。作者在 PayPal 和 GitHub Sponsors 上设有捐赠页面。\n\n"
		L"点击下方按钮前往对应捐赠页面（需要 PayPal 或 GitHub 账号）。\n\n"
		L"https://paypal.me/jpersson77\nhttps://github.com/sponsors/jpersson77";

	inline constexpr wchar_t ScanPrompt[] =
		L"扫描将发现并添加局域网中找到的所有 LG 设备。\n\n"
		L"扫描通过在设备管理器的“数字媒体设备”类别中本地筛选 LG 设备实现。";

	inline constexpr wchar_t TestPrompt[] =
		L"即将测试对此设备的控制能力。\n\n"
		L"点击“是”将关闭该设备。等待约 5 秒（或听到电视内部继电器“咔哒”一声）后，在下一个弹窗中点击“确定”以重新开启设备。";

	inline constexpr wchar_t RepairPrompt[] =
		L"启用此选项将强制所有设备重新配对。\n\n确定要启用此选项吗？";
}
