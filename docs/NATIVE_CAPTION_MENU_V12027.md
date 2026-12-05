# v1.20.27：Windows Caption 三键、LumaUI 系统菜单与按钮 focus

日期：2026-12-01。完整源码基于已交付的 v1.20.26 修改，保留之前的代码编辑器、指示器 focus、Tab 页头 hover、Glass 事件刷新和 Splitter 释放提交。

## 本版结果

Demo 的标题栏从左到右为：LumaUI Icon、居中的标题、`?` 关于，以及 Windows 的最小化、最大化／还原、关闭三个系统按钮。

| 区域 | 当前实现 |
|---|---|
| Icon | 真实 `Icon` 控件，保留 normal／hover／pressed 和 Tooltip；点击打开 LumaUI 菜单。 |
| 标题 | `TextBlock`，按整窗中心对齐；左列根据系统按钮保留宽度补偿。 |
| `?` | 非 focusable 的 LumaUI `Button`，打开 About 对话框。 |
| 后三键 | Windows/DWM 绘制及处理的非客户区系统按钮；Demo 不再创建对应的三个 LumaUI Button。 |

图标和 `?` 不进入 Tab 顺序，不显示 focus 边框。系统三键不经过 LumaUI 的 Button 或焦点描边路径，其外观、悬停、按下和跟踪由 Windows 处理。

## 系统菜单使用 LumaUI

新增 `LumaUI/src/WindowSystemMenu.cpp` 并登记到项目与 filters。以下入口共用 LumaUI `PopupMenu`／`PopupMenuView`：

- Demo Icon 点击。
- 自定义 Caption 窗口的 Alt+Space、标题栏右键和系统菜单消息。
- 公开的 `Window::ShowSystemMenu()`、`ShowSystemMenu(Point)`、`ShowSystemMenu(Point, UIElement* owner)`。

`GetSystemMenu` 仅提供菜单元数据。显示不调用 `TrackPopupMenu` 或 `TrackPopupMenuEx`；选中项后投递原有 `WM_SYSCOMMAND`。可表示的系统本地化文字、访问键、快捷键、分隔符、禁用状态、勾选状态、自定义命令 ID 和文字子菜单保留。系统菜单初始化通知仍会发给窗口，应用可继续更新数据；执行命令前再次检查窗口状态、样式、模态状态与菜单的可用性。

没有文本的原生 owner-draw／纯位图菜单项无法在当前文字模型中表达，因而跳过；子菜单深度最多为 16。此限制只涉及应用额外定制的原生菜单项，标准系统菜单不依赖它们。普通系统 Caption 模式与托盘菜单的原有行为不在此次统一范围内。

菜单使用现有窗口内弹出层，没有新增 HWND、消息循环、线程或计时器。已打开 popup、捕获和 Tooltip 会在打开菜单前清理；初始化回调替换或删除 Icon 时不再访问失效 owner。键盘入口使用有效的原焦点，取消后恢复；非 focusable Icon 保留既有的鼠标焦点语义。

## 所有普通按钮取消 focus 边框

普通 `Button`、`ToggleButton`、Split Button 和 Radio 的按钮呈现均不绘制 focus 边框。`Button::GetFocusVisual()` 返回 false，Button 自己的 focus stroke 与 Split Button 分区 focus 框也已移除。它们仍可接收键盘焦点，Tab／Shift+Tab、Enter／Space、正常边框、hover 与 pressed 保留。

`Control::UsesFocusBorder()` 将样式层的 focus 边框与其他状态分开，避免按钮虽然去掉附加 focus 框，仍被 `FocusBorder` 样式重新描边；有焦点时也继续解析 hover 状态。此前指定的指示器规则保持：CheckBox 在方框、Classic Radio 在圆点区域、ToggleSwitch 在轨道上表现 focus。输入控件自己的 focus 规则不变。

Demo 的按钮 Gallery 已同步更新，不再展示普通 Button focus 描边的旧示例。两个 MainWindow.xaml 与内嵌加密资源包同步。

## 自定义 Caption 的启用和布局

```xml
<Window CustomCaption="True" SystemCaptionButtons="True" CaptionHeight="44">
  <!-- Window.Caption contains the Icon, title and About button. -->
</Window>
```

`WindowOptions::systemCaptionButtons` 默认 false，Demo 显式启用。此模式要求带 `WS_CAPTION | WS_SYSMENU` 的顶层窗口；XAML 对 `CustomCaption=False` 与 `SystemCaptionButtons=True` 的组合报告错误。C++ 侧只有满足窗口样式条件才启用。

新增 `SystemCaptionButtons()`、`SystemCaptionButtonsBounds()`、`SystemCaptionButtonsWidth()` 查询。按钮区域从 DWM 的窗口像素坐标转换为客户区 DIP；Caption 布局和绘制避开保留区。初次隐藏布局采用保守估计，随后用有效实测区域替换；隐藏、最小化和临时 Outline 状态不使用无效 DWM 数据。Demo 将三列布局的左列设为 `46 + SystemCaptionButtonsWidth()`，使标题继续落在整个客户区中心。

此模式保留真实 `WS_CAPTION`，使用公开 DWM frame API 处理非客户区三键。D2D HWND target 在此模式保留 premultiplied alpha，先画不透明应用内容，最后只清出右上系统按钮条带。DWM 命中只在按钮区域接管 `HTMINBUTTON`、`HTMAXBUTTON`、`HTCLOSE`，其余区域继续由 LumaUI CaptionHitTest 处理。非客户区离开消息同样转给 DWM，以结束系统 hover。

DWM 仅用于窗口框架，未引入系统 blur、Acrylic、Mica 或 backdrop。Glass 自研捕获／模糊及其事件刷新策略保持；Outline 拖动结束时恢复原生 frame。Designer 离屏预览保留按钮占位，但实际系统按钮只在运行窗口中呈现。

完整接入例子、所有权与回调说明见 [CUSTOM_CAPTION_V12024.md](CUSTOM_CAPTION_V12024.md)。

## 实际执行的验证

所有本版结果记录都随源码提供。打包检查会将其中的源码 SHA-256 与最终交付文件逐项比较；旧版结果保持为历史记录，不视为本版重跑。

| 验证 | 结果 | 证据位置 |
|---|---|---|
| 普通按钮绘制及键盘处理 | 2,526 项断言通过，ASan／UBSan | `Tests/ButtonFocusRegression/results/v12027/` |
| CheckBox／Radio／ToggleSwitch 指示器 | 3,107 项断言通过，ASan／UBSan | `Tests/FocusIndicatorRegression/results/v12027/` |
| Caption、实际 LumaUI Menu 与窗口键盘路由 | 12 个场景、216 项检查、0 失败，ASan／UBSan | `Tests/CaptionRegression/results/v12027/` |
| Tooltip 注册、调度、Icon 交互 | 5 个场景、86 项检查、0 失败，ASan／UBSan | `Tests/ToolTipRegression/results/v12027/` |
| 原生 Caption 几何／消息行为 | 13 个场景、69 项检查、0 失败；另有 6 项创建／绘制源码约束通过，ASan／UBSan | `Tests/NativeCaptionRegression/results/native/` |
| windowsx 状态宏前／后两种包含顺序 | 两种均通过；保留 IsWindowMinimized／IsWindowMaximized 接口 | `Tests/CaptionRegression/results/v12027/macros/` |
| 完整 Demo Main.cpp 与两份 XAML 结构 | 语法通过，XAML 一致 | `Tests/CaptionDemoRegression/results/v12027/` |
| 完整 Window.cpp、WindowSystemMenu.cpp | 两个编译单元语法通过 | `Tests/NativeWindowSyntaxRegression/results/v12027/` |
| 完整 XamlReader、Property 和四个 Designer 单元 | 六个编译单元语法通过 | `Tests/Reports/v12027/markup_syntax/` |
| v1.20.26 Button 负向对照 | 编译通过；执行在原边框数量断言上按预期失败，退出码 2 | `Tests/ButtonFocusRegression/results/v12026_negative/` |

以上是 Linux/GCC 的便携回归。记录型 Win32／DWM／D2D 服务不等价于实际 Windows。ASan／UBSan 已运行；LeakSanitizer 因宿主 tracer 限制关闭。Window 的完整编译单元检查使用 C++17、`-Wall -Wextra -Wshadow -Werror -pedantic-errors`，忽略 MSVC pragma，并保留四条 GetProcAddress 函数指针转换 warning；没有把这四条 warning 隐藏成零警告。

另一次既有 `ProgressPolishRegression` 共享夹具尝试已如实保留：51 个编译单元编译通过，但其链接缺少 CodeEditor／RTTI 和 Window Caption 方法，**没有执行断言，不计为通过**。普通 Button 的本版独立回归已通过；没有为扩展这套旧夹具修改无关生产代码。

`Tests/NativeReleaseSmoke` 已补充系统 Caption 的 XAML、样式、保留区和 Button focus 断言，但本次没有 Windows SDK／MSVC，因而**未构建或运行该原生测试**。

## Windows 上的交付验收

解压完整源码，使用 VS2022／v143 与 Windows 10/11 SDK 打开 `LumaSln.sln`，先 Clean，再 Rebuild。WindowOptions、Window 和控件虚函数声明有变化，头文件、静态库及对象文件须来自同一版。不要复用上一版 LumaUI.lib。

```powershell
powershell -ExecutionPolicy Bypass -File .\Tools\TestRelease.ps1 -AllConfigurations
```

本次未执行上述 Windows 构建，也未执行以下 GUI 验收；不能把便携测试结果当作这些项目已通过：

- Windows 10/11 上真实系统按钮像素、颜色、D2D/DWM 透明合成和 ClearType。
- 三键 hover／pressed、最小化、最大化／还原、关闭和系统原生跟踪；Windows 11 Snap 菜单。
- 多屏 DPI、缩放、激活／失活、主题变化以及 Outline 拖动后按钮恢复。
- Icon 点击、Alt+Space、标题栏右键显示 LumaUI Menu；Icon 悬停显示 Tooltip；`?` 打开 About。
- 普通 Button 无 focus 边框且 Tab／Enter／Space 仍可用；指示器 focus 仍在原位置。

源码变化清单见 [CHANGED_FILES_V12027.md](CHANGED_FILES_V12027.md)，最终静态一致性记录在 `Tests/Reports/v12027/package_checks.json`。

## 原生接口依据

- [Microsoft：Custom Window Frame Using DWM](https://learn.microsoft.com/en-us/windows/win32/dwm/customframe)
- [Microsoft：DwmDefWindowProc](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/nf-dwmapi-dwmdefwindowproc)
- [Microsoft：Direct2D Supported Pixel Formats and Alpha Modes](https://learn.microsoft.com/en-us/windows/win32/direct2d/supported-pixel-formats-and-alpha-modes)
- [Microsoft：ID2D1RenderTarget::Clear](https://learn.microsoft.com/en-us/windows/win32/direct2d/id2d1rendertarget-clear)
