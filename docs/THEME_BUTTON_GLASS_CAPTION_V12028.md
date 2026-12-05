# v1.20.28：Button 主题配色与 Glass Caption

日期：2026-12-02。基线为完整交付的 v1.20.27，源码、Demo、资源包和本版验证记录一并交付。

## 1. Button 文字与背景成对解析

旧实现的 Solid Button 固定返回白色文字，却按另一路逻辑计算背景。`Default + Solid` 在深色主题中使用接近白色的 `Theme.Text` 填充，自定义白色 accent 或白色 Back 也可能形成白字白底。部分亮色主题的 Primary 白字组合对比不足。主题切换本身会重新解析 palette；这次没有发现 Demo 样式、资源包或颜色缓存导致的白色覆盖。

当前实现先确定有效背景，包括主题填充、显式 Back、状态 Back、透明叠加和 Split 命中区域，再选择默认文字及图标颜色。优先保留主题／语义色；对比不足时朝黑色或白色调整。普通纯色自动配色以约 4.5:1 为内部对比目标。禁用状态仍有独立背景及文字倾向，loading 图标与文字使用同一套配色。

| 情况 | 本版处理 |
|---|---|
| 深色主题的 Default Solid | 根据实际浅色填充选择可读前景。 |
| 亮色主题／白色／黄色 accent | 保留强调色背景，调整默认文字与图标。 |
| 显式 Back 或状态 Back | 按实际生效背景选默认前景；不再额外叠加旧的固定白／黑状态层。 |
| 显式 Foreground | 原值及 alpha 保留；不替用户强制改色。 |
| Split Button | 主区域和箭头区域分别解析 hover／pressed、背景和前景；focus／disabled 基础背景覆盖整按钮。 |
| ToggleButton、Radio 按钮呈现 | 选中状态也使用有效背景与可读前景配对。 |
| Window 显式 Back、父 Panel／Border 背景 | 纳入已知底色及透明叠加；Window 的清屏颜色按不透明 RGB 处理。 |

Radio 默认的透明背景不再通过显式 Back setter 标成用户覆盖。其 Classic 指示器绘制和焦点几何保持原样。普通 Button 的无 focus 描边规则、Tab／Shift+Tab、Enter／Space 以及 CheckBox／Classic Radio／ToggleSwitch 的指示器 focus 均保留。

Demo 的 Button 页增加 Default Solid、白色 Back、深色 Back、Split 状态色四个直接复现例。两份 MainWindow.xaml 和内嵌加密资源包保持一致。

### 自动配色的边界

对比度检查针对实际生产绘制逻辑输出的颜色，使用独立的 sRGB source-over 计算；它不是 Direct2D 截图，也不是整应用的无障碍认证。显式 Foreground 可以有低对比，这是应用自己的选择。

支持已知纯色背景和可解析的线性渐变；横跨极亮与极暗区域的渐变可能不存在一种处处合格的文字颜色。任意图片、复杂自定义 Brush、自绘父控件、整体 Opacity，以及 Glass 桌面位图的逐像素颜色不在自动采样范围内。需要特殊视觉效果时可以显式指定 Foreground。本版不会为计算文字颜色额外捕获桌面或刷新 Glass。

## 2. Caption 三键与 Glass 共用背景

v1.20.27 先绘制 LumaUI Glass，再将三键区域清成 alpha 0，以露出 DWM 绘制的系统按钮。DWM Caption 又设置为独立的 `Theme.Surface` 纯色，所以右侧无法与 LumaUI 自己的毛玻璃连续。

本版保留 `SystemCaptionButtons=True`，按 Glass 状态切换两种呈现：

| Glass 状态 | 绘制与鼠标跟踪 | 窗口操作 |
|---|---|---|
| 关闭 | 真正的 Windows/DWM 三键与原生跟踪，保留 v1.20.27 路径。 | Windows 原生操作。 |
| 开启 | Window 宿主在已有 Glass 表面上绘制标准最小化、最大化／还原、关闭符号，并使用独立的非客户区指针状态。 | 保留 HTMINBUTTON／HTMAXBUTTON／HTCLOSE，投递 WM_SYSCOMMAND。 |

**Glass 模式的三键像素和捕获跟踪由 Window 宿主实现，不能称为 DWM 原生按钮像素或原生内置跟踪循环。** 没有创建三个普通 LumaUI Button，也没有引入 Windows App SDK／WinUI 依赖。

Glass 开启时关闭 DWM 非客户区绘制、清零 frame margin，并跳过右侧 alpha 清除。透明的自定义 Caption 与三键正常区域直接使用同一张 `DrawWindowBack` 图像；hover／pressed 只覆盖半透明状态色，Close 使用红色状态层。内置 Caption 的 tint 则在整个标题栏绘制一次。关闭 Glass 后恢复 DWM frame 和原有 alpha 区域，不销毁重建现有 HWND render target。

没有添加系统 blur、Acrylic、Mica、新 HWND、线程或定时器。现有自研 Glass 捕获、缓存、模糊和 Master Timer 调度保持；自动刷新触发仍为几何变化、激活和启用。Splitter 释放左键后才提交尺寸的实现不变。

### 系统按钮交互

Glass 三键的正常、hover、pressed、失活和禁用状态分别处理。按下后拖出、移到另一枚按钮再释放不会触发其他命令。Escape、取消模式、捕获丢失、失活、禁用、模态窗口、窗口样式／DPI／尺寸变化和 Glass 模式切换均清理专用状态。

关闭 popup、pointer-leave 或释放 capture 的回调可能改变窗口；代码在后续捕获或命令投递前重新核对 HWND、模式、模态状态和按钮可用性。同一 HWND 被新的 UIElement 捕获接管时，不释放新的控件 capture。整个过程不写入普通 UIElement 焦点或捕获对象，也不画 focus 边框。

Minimize／Maximize 依据窗口样式判断；Close 保留原生系统菜单的禁用策略。最大化／还原菜单快照不会错误地禁用状态切换后的相反按钮动作。Icon、Alt+Space、标题栏右键继续使用 LumaUI PopupMenu。

新增只读查询：

```cpp
bool Window::SystemCaptionButtonsComposited() const noexcept;
```

它在 `SystemCaptionButtons` 与 Glass 同时启用时返回 true。应用无需自行切换三键；继续调用 `SetFrostedGlassEnabled(true/false)`。Caption 布局使用 `SystemCaptionButtonsWidth()`，Demo 已维持整窗居中的补偿。接入示例见 [自定义 Caption](CUSTOM_CAPTION_V12024.md)。

## 3. 实际验证

| 项目 | 本版结果 | 记录 |
|---|---|---|
| Button 主题矩阵 | 10 个主题、19,453 次生产绘制路径、252,540 项断言；普通与 ASan／UBSan 两次均通过；最低自动对比记录 4.499999。 | `Tests/ButtonThemeRegression/results/v12028/`、`v12028_sanitized/` |
| v1.20.27 负向对照 | 同一套主题测试编译通过，旧代码在实际绘制对比 1.232781 处按预期失败，执行退出码 2。 | `Tests/ButtonThemeRegression/results/v12027_negative/` |
| Button 无 focus 边框及键盘处理 | 2,494 项断言通过，普通 GCC 执行。 | `Tests/ButtonFocusRegression/results/v12028/` |
| 指示器 focus | 3,083 项断言通过，普通 GCC 执行。 | `Tests/FocusIndicatorRegression/results/v12028/` |
| Caption／Menu／窗口键盘路由 | 12 场景、216 检查、0 失败，ASan／UBSan。 | `Tests/CaptionRegression/results/v12028/` |
| Tooltip | 5 场景、86 检查、0 失败，ASan／UBSan。 | `Tests/ToolTipRegression/results/v12028/` |
| DWM／Glass Caption 布局、绘制记录与消息 | 24 场景、151 执行检查、9 项源码约束通过，ASan／UBSan。 | `Tests/NativeCaptionRegression/results/v12028/` |
| windowsx 宏包含顺序 | 头文件前／后两种顺序均通过。 | `Tests/CaptionRegression/results/v12028/macros/` |
| 完整 Window.cpp／WindowSystemMenu.cpp | GCC C++17 严格语法 2／2 通过；保留 4 条已说明的 FARPROC 转换 warning。 | `Tests/NativeWindowSyntaxRegression/results/v12028/` |
| 完整 Demo Main.cpp 和两份 XAML | 语法与结构一致性通过。 | `Tests/CaptionDemoRegression/results/v12028/` |
| 完整 XAML／Property／Designer 六个单元 | 6／6 语法通过。 | `Tests/Reports/v12028/markup_syntax/` |

主题矩阵覆盖五种 Button Type、七种 Variant、三种语义色、normal／hover／pressed／focus／disabled／loading 及组合状态、自定义 accent、Window Back、Ghost、Split 两部分、各形状与尺寸、Style／BasedOn／StaticResource、显式前景 alpha、状态 Back、渐变、嵌套透明 Panel、Toggle 和 RadioGroup。

两份既有 focus `tests.cpp` 与 v1.20.27 逐字节相同。断言数量从 2,526／3,107 变为 2,494／3,083，是移除了没有像素效果的 Radio 默认透明填充后，原有按绘制记录循环自然少计；没有删减测试条件。打包记录会核对这一点。

专用 Caption 回归实际执行提取的 `SetFrostedGlassEnabled`、新 helper 和 WndProc 入口／选定分支。Frame 切换、一次既有刷新请求、render target／focus 保留及按下期间切换均有检查。Win32／DWM／D2D 服务和 GPU 由记录型替身代替；完整 Create／Paint／设备生命周期仅有源码约束，没有在原生窗口中执行。

LeakSanitizer 在宿主 ptrace 环境下不可运行，初次环境失败记录已另存；最终 ASan／UBSan 使用 `detect_leaks=0`。不能声称 LSan 通过。旧版回归及旧 `ProgressPolishRegression` 共享夹具链接失败记录均只保留历史含义，没有计入本版通过项。

## 4. 编译与原生验收边界

本次没有执行 Windows SDK／MSVC 构建、原生链接或 Windows GUI。`Tests/NativeReleaseSmoke` 已增加 Glass 模式查询、切换与保留区断言，但尚未在 Windows 上运行。

完整解压到新目录，使用 VS2022／v143 与 Windows 10/11 SDK 打开 `LumaSln.sln`，先 Clean，再 Rebuild。公共头文件与静态库需要一起更新。

```powershell
powershell -ExecutionPolicy Bypass -File .\Tools\TestRelease.ps1 -AllConfigurations
```

Windows 上重点检查 10 套主题及强调色切换、Demo 新增的配色例、Glass 开关与三键 hover／拖出／释放、最大化／还原、Icon 菜单和 Tooltip。Glass 模式关闭 DWM 非客户区绘制，因此阴影与边框装饰不能保证与原生窗口完全一致。真实合成、ClearType、多屏 DPI、Snap、原生指针跟踪和 UI Automation 仍需实机验收。HTMAXBUTTON 已保留，但便携测试不能证明 Snap 菜单已经显示。

变化清单见 [CHANGED_FILES_V12028.md](CHANGED_FILES_V12028.md)，打包一致性记录在 `Tests/Reports/v12028/package_checks.json`。

## 原生接口依据

- [Microsoft：Custom Window Frame Using DWM](https://learn.microsoft.com/en-us/windows/win32/dwm/customframe)
- [Microsoft：DWMWINDOWATTRIBUTE](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/ne-dwmapi-dwmwindowattribute)
- [Microsoft：Support snap layouts for desktop apps](https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/ui/apply-snap-layout-menu)
