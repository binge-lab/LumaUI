# v1.20.29：标题栏图标按钮跟随主题

日期：2026-12-05。适用范围：LumaDemo 标题栏，以及 Window 中与 Caption 外观通知、非聚焦操作和模态保护相关的处理。

## 修改结果

Demo 的右侧现在是 **关于 → 最小化 → 最大化／还原 → 关闭**。最大化和还原共用一个位置，由实际窗口状态决定图标与操作。

这三个窗口动作使用现有的 **`Button.Icon`**：图标由 `Icon::DrawNamed` 绘制，按钮统一处理命中、normal／hover／pressed、Tooltip 和点击。图标区域与按钮是同一个交互目标。左侧应用图标仍是独立的 `Icon` 控件，点击继续打开 LumaUI 的系统菜单。

| 状态 | 最小化、最大化／还原 | 关闭 |
|---|---|---|
| Normal | 透明背景，自动解析主题图标色 | 透明背景，自动解析主题图标色 |
| Hover | 当前主题的透明状态叠色 | 当前 `Theme.Danger`，透明度 0.90 |
| Pressed | 当前主题的按下状态叠色 | 当前 `Theme.Danger`，透明度 1.00 |
| Focus | 不进入焦点／Tab 序列，不绘制焦点框 | 同左 |
| Glass | 正常态直接透出标题栏下方的同一 Glass 背景 | 同左；交互态按上表叠加 |

不设置固定 `Foreground`。Button 根据实际解析的主题／背景选择可读前景色，图标共用这一结果。关闭按钮的交互色通过现有 `CaptionChanged` 回调同步，不增加轮询或计时器。

## 原因与方案选择

此前 Demo 开启 `SystemCaptionButtons=True`：Glass 关闭时由 DWM 绘制三键，Glass 开启时再切换为 Window 的合成绘制。DWM 的标题栏颜色属性并不覆盖项目支持的全部 Windows 版本；Microsoft 文档将 `DWMWA_CAPTION_COLOR` 与 `DWMWA_TEXT_COLOR` 的支持起点列为 Windows 11 Build 22000。原生按钮条与透明自定义标题栏还可能采用不同的背景色来源。

为了使 Demo 在 Glass 开关两种状态下都使用一致的 LumaUI 主题，本版改为：

```xml
<Window CustomCaption="True" SystemCaptionButtons="False" CaptionHeight="44">
  <Window.Caption>
    <StackPanel Orientation="Horizontal" HorizontalAlignment="Right" Spacing="0">
      <Button Name="captionMinimize" Text="" Icon="WindowMinimize"
              Type="Text" Width="46" Height="43" Padding="0" IconGap="0"
              CornerRadius="0" BorderThickness="0" CaptionHitTest="Client"
              Focusable="False" IsTabStop="False" ToolTip="Minimize"/>
      <Button Name="captionMaximize" Text="" Icon="WindowMaximize"
              Type="Text" Width="46" Height="43" Padding="0" IconGap="0"
              CornerRadius="0" BorderThickness="0" CaptionHitTest="Client"
              Focusable="False" IsTabStop="False" ToolTip="Maximize"/>
      <Button Name="captionClose" Text="" Icon="Close"
              Type="Text" Width="46" Height="43" Padding="0" IconGap="0"
              CornerRadius="0" BorderThickness="0" CaptionHitTest="Client"
              Focusable="False" IsTabStop="False" ToolTip="Close"/>
    </StackPanel>
  </Window.Caption>
</Window>
```

此片段展示按钮布局；窗口命令回调和关闭按钮状态色仍需由 C++ 注册。完整示例还包含关于按钮、左侧系统菜单和居中标题，见 [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml) 与 [Main.cpp](../Examples/LumaDemo/Main.cpp)。

当前 Button 通过 `Icon` 属性使用共享图标绘制；它不是通用内容容器，不能写成 `<Button><Icon/></Button>`。`Text=""` 用于关闭默认按钮文字。

## 窗口行为

- 点击操作调用已有的 `Window::Minimize()`、`Maximize()`、`Restore()` 和 `Close()`。
- `OnCaptionChanged()` 根据 `IsWindowMaximized()` 更新 `WindowMaximize`／`WindowRestore` 图标及 Tooltip。标题栏双击、系统菜单和系统窗口状态变化均走这一同步入口。
- `SetTheme()`、`SetThemeAccent()` 和 `ClearThemeAccent()` 也发出 Caption 外观通知，使关闭按钮的状态色随主题更新。
- 正常宽度下，标题左右各预留 184 DIP，右侧容纳四个 46 DIP 动作，标题保持相对整个窗口居中。窄于 368 DIP 时先收缩左侧留白；窄于 184 DIP 时将四个动作等宽压缩，确保关闭按钮保留在右侧可见范围内。
- 非聚焦 Caption 操作按真实父链识别，保留现有编辑焦点；正文、可聚焦 Caption 输入控件以及覆盖在同一屏幕位置的浮层仍遵循各自的焦点规则。
- 存在模态 FloatPanel 时，继续阻止会绕过对话框的标题栏／系统窗口命令。普通窗口销毁和系统结束会话流程未改变。

`SystemCaptionButtons=True` 模式仍供其他应用选择。使用它时，应移除对应的自绘三键并为系统按钮条预留空间；不能同时摆放两套按钮。

**本版 Demo 使用客户端图标按钮，尚未接入 Windows 11 的最大化按钮悬停 Snap 布局菜单。** Microsoft 的 Win32 接入说明要求最大化／还原区域返回 `HTMAXBUTTON`；本版按钮使用 `HTCLIENT` 和普通 LumaUI 输入流程。该行为与主题、最大化和还原命令分开说明。

## 验证与实机检查

执行结果以 [v1.20.29 验证记录](VERIFICATION_V12029.md) 为准。验证覆盖实际 Demo 配色 helper、真实 Button／Theme 绘制代码、Caption 输入与窗口命令，以及完整 Window、Demo 和截图驱动的便携语法检查。

当前环境没有 Windows SDK／MSVC 或 Windows 交互桌面，未声称完成 Windows 编译、DWM／GPU 显示或截图验收。Windows 上应重新生成 LumaUI 和 LumaDemo，并核对：

1. 依次切换十套主题，观察三个动作在 normal／hover／pressed 下的背景与图标。
2. 开启和关闭 Glass，检查正常按钮背景与标题栏连续。
3. 通过按钮、双击标题和系统菜单切换最大化／还原，核对图标和 Tooltip。
4. 在 TextBox 中保留选择后点击最大化／还原，确认焦点和选择未被标题栏操作清除。
5. 打开关于对话框，检查模态保护、关闭对话框后的操作和左侧系统菜单。

两份 Demo XAML 与加密资源 ZIP 已同步，源码包不附带本机无法编译的新 EXE／LIB。

## 依据

- [Microsoft：DWMWINDOWATTRIBUTE](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/ne-dwmapi-dwmwindowattribute)
- [Microsoft：为桌面应用支持 Snap 布局](https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/ui/apply-snap-layout-menu)
- [Button.cpp](../LumaUI/src/Button.cpp) · [Icon.cpp](../LumaUI/src/Icon.cpp) · [Window.cpp](../LumaUI/src/Window.cpp)
