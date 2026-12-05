# Caption 图标、菜单和 Tooltip 修正（v1.20.26）

日期：2026-11-14（Asia/Shanghai）。本次完整源码交付基于已经交付的 `LumaSln_v12025_2026_11_14.zip`，基线 SHA-256 为 `4fd937f9385dfb44bfc3943fed28433d80991dec6a3d0d41949e283003eadd21`。本版落实标题栏的四个右侧动作、真正的可点击 Icon、LumaUI 菜单，以及 Icon 悬停 Tooltip 的兼容性修复。

## Demo 的最终行为

| 位置 | 控件 | 行为 |
|---|---|---|
| 左侧 | `Icon`，名为 `captionSystemMenu` | 点击在图标下方打开 LumaUI `PopupMenu`；悬停提示 `Window menu`。 |
| 右侧第 1 项 | `Button`，文字 `?` | 打开 About 对话框。 |
| 右侧第 2 项 | `Button`，最小化图标 | 最小化窗口。 |
| 右侧第 3 项 | `Button`，尺寸切换图标 | 普通状态执行最大化；最大化或最小化状态执行还原。图标及 Tooltip 同步显示 `Maximize` / `Restore`。 |
| 右侧第 4 项 | `Button`，关闭图标 | 关闭窗口；提示 `Close (Alt+F4)`。 |

左侧图标和四个按钮均为 `Focusable="False"`、`IsTabStop="False"`，不绘制焦点效果，也不占用 Tab 顺序；保留 normal、hover、pressed 反馈及正常点击。Demo 在代码绑定后再次设置这两个属性。最小化按钮的 Enabled 状态变化后也重新设置它们，因为现有 `Button::SetEnabled` 会同时调整 Focusable。

标题栏高度为 44 DIP，左右各预留 184 DIP，中间标题按整个窗口的几何中心居中。图标和按钮声明 `CaptionHitTest="Client"`，标题文字及空白区域保留拖动窗口、双击最大化／还原的交互。

`OnCaptionChanged` 根据实际窗口状态更新尺寸切换按钮。若提示文字改变，先 `SetToolTip`，再调用已有的 `Window::RefreshHoverToolTip`，让已经悬停的提示也得到更新。相同文字不会重复刷新。

## Icon 的点击支持

`Icon` 继续继承 `FrameworkElement`，保持原有 SVG 绘制、尺寸、旋转、描边、填充、颜色和 ARGB alpha 语义。新增接口：

```cpp
icon->SetClickHandler(&OnAppMenu, context);
icon->SetHoverColor(hoverColor);     // 可选
icon->SetPressedColor(pressedColor); // 可选
```

回调签名为 `void (*)(Icon&, RoutedEventArgs&, void*)`。设置回调不会自动启用焦点。绑定后使用 Hand 光标，并按现有主题显示 hover / pressed 颜色；可选的 `HoverColor`、`PressedColor` 同时支持 PropertyEngine、XAML 属性和设计器属性目录。

在内部按下左键后，于内部释放才触发一次点击；外部释放、失去捕获、清除回调会取消动作。内部 armed 状态独立于通用 `IsPressed`，兼容 Window 在分发 MouseUp 前清除按下状态的现有顺序。调用应用回调后不再读取 Icon 对象，允许应用回调移除自身。

未设置点击回调的普通 Icon 保持装饰用途：不接管点击捕获，也不显示点击态；仍参与 hover 命中和 Tooltip。没有为 Icon 新增背景、边框或焦点绘制。

## LumaUI 图标菜单

Demo 使用已有 `PopupMenu` 模型和当前窗口的弹出层，菜单项为 Restore、Minimize、Maximize、About、Close，按窗口实际状态设置可用性。窗口操作接入 `Restore()`、`Minimize()`、`Maximize()`、`Close()`；About 使用 LumaUI `FloatPanel` 对话框。菜单采用当前窗口主题，不创建 HMENU 或额外原生子窗口。

菜单显示位置使用 Icon 的 DIP Bounds。`PopupMenu::Show` 复制菜单模型，局部模型离开回调后仍可继续交互。Icon 作为 popup owner，Demo 结束时解除各回调并调用 `DetachPopupOwner` 清理所有者引用。

已有 `Window::ShowSystemMenu()` 与 Alt+Space 原生系统菜单入口保留；Demo 左键点击 Icon 的路径使用 LumaUI `PopupMenu`。完整应用示例见 [自定义 Caption](CUSTOM_CAPTION_V12024.md)。

## Tooltip 为什么可能没有显示

Demo 的 Icon 已有 Tooltip 文本，问题出在共用原生跟踪提示的注册兼容性：旧实现将最新 `sizeof(TOOLINFOW)` 交给 Tooltip 控件，且忽略 `TTM_ADDTOOLW` 是否注册成功。项目未声明 Common Controls v6 依赖，宿主可能使用不接受最新结构大小的版本，导致悬停调度已执行而 Tooltip 没有显示。

微软文档明确说明 Common Controls 的结构大小存在版本差异，不能识别的大小会导致消息失败；`TTM_ADDTOOL` 返回值表示 tool 是否成功注册。相关依据：

- [Common Control Versions](https://learn.microsoft.com/en-us/windows/win32/controls/common-control-versions)
- [Why is the size of my TOOLINFO structure being rejected?](https://devblogs.microsoft.com/oldnewthing/20070412-00/?p=27263)
- [TTM_ADDTOOL](https://learn.microsoft.com/en-us/windows/win32/controls/ttm-addtool)

本次在 `LumaUI/src/ToolTip.cpp` 中修正：

1. 注册、删除及 tracking activation 使用相同的 `TTTOOLINFOW_V2_SIZE`。
2. 检查 `TTM_ADDTOOLW` 返回值，成功后才定位并激活。
3. 替换文本前先停用、删除旧 tool，避免旧注册项持有已被修改的文本缓冲区。
4. 空提示文字隐藏先前提示。

继续复用原来的 Tooltip HWND 和 Window 的 Application MasterTimer 调度，未增加 timer、线程、轮询或子窗口。此次确认的是源码兼容性缺陷及其修复；当前环境没有观察用户机器加载的实际 Common Controls DLL，也没有执行原生 GUI 显示检查。

## 已执行的验证

| 验证 | 本次结果 | 覆盖与边界 |
|---|---|---|
| IconInteractionRegression | 76 项通过 | 完整生产 Icon、绘制调用记录和准确提取的 Icon 属性分支；可点击与装饰用途、颜色、取消、回调移除自身。 |
| ControlIconRegression | 6,094 项通过 | 原有图标目录、Icon、Tab 图标的回归；SVG 和窗口服务使用便携宿主。 |
| CaptionRegression | 11 个场景、173 项通过 | 真实 Button/Control 与提取的 Window 方法；新增四按钮无焦点、跳过 Tab、normal/hover/pressed/click 检查。 |
| ToolTipRegression | 5 个场景、86 项通过 | 完整 ToolTip/Icon/Button 与实际 Window 悬停、输入、布局、Tooltip 调度和完整 OnMasterTimer 方法；严格模拟 Common Controls 注册协议。 |
| Tooltip 旧版对照 | 编译成功，22 项预期行为失败 | 同一套测试仅换回 v25 的 ToolTip.cpp；不是编译或链接失败造成的对照结果。 |
| 完整生产翻译单元语法检查 | 7 个通过 | XamlReader、Property、DesignerCatalog、DesignerSurface、DesignerIcons、DesignerPlacementTargets、Demo Main.cpp；C++17、Wall/Wextra/Wshadow/Werror。 |
| Demo XAML 与资源 | 通过 | 两份 XAML 字节一致；真实 Icon、准确四按钮、五入口禁焦点；加密资源逐项解密比对。 |

上述运行测试启用 ASan/UBSan；当前 tracing/ptrace 环境关闭 LSan，并在结果中显式记录。Tooltip 测试覆盖 96/144/192 DPI，leave、click、popup、内容替换时取消，以及文字刷新和注册失败的行为。当前证据的源文件 SHA-256 在打包时与实际交付文件逐项核对。

这些结果不等于 Windows SDK/MSVC/MSBuild 编译或真实 Windows GUI 通过。便携测试使用实际生产源码或准确提取的方法，并以宿主模拟底层 OS、SVG、布局基础服务等；具体边界见各测试 README 和 result.json。未执行原生 HWND 消息循环、Direct2D 像素、原生 Common Controls DLL 或完整 Demo GUI 验收。

### 记录位置

- `Tests/IconInteractionRegression/results/`：Icon 交互、现有图标及六个完整翻译单元结果。
- `Tests/CaptionRegression/results/v12026/`：本版 Caption 运行结果。
- `Tests/ToolTipRegression/results/`：当前结果与旧版 Tooltip 对照结果。
- `Tests/Reports/v12026/`：完整 Demo 语法检查、XAML 及交付完整性报告。

运行命令从解决方案根目录执行，生成目录应放在源码目录之外：

```sh
python3 Tests/IconInteractionRegression/run.py --sanitize --disable-leak-detection --build-dir /tmp/luma-icon-interaction
ASAN_OPTIONS=detect_leaks=0 python3 Tests/ControlIconRegression/run.py --sanitize --build-dir /tmp/luma-control-icons
python3 Tests/CaptionRegression/run.py --sanitize --disable-leak-detection --build-dir /tmp/luma-caption
python3 Tests/ToolTipRegression/run.py --sanitize --disable-leak-detection --build-dir /tmp/luma-tooltip
python3 Tests/DesignerPlacementRegression/check_caption_syntax.py --build-dir /tmp/luma-caption-syntax
```

旧版对照在 Tooltip 命令中另加 `--baseline-root /path/to/LumaSln_v12025_2026_11_14`，预期以非零状态返回。完整 Demo 检查的本次编译参数保存在 `Tests/Reports/v12026/demo_command.json`。

## 更新和重建

使用此完整包的头文件和源码重新生成解决方案。本次 `Icon.h` 新增成员，不能混用旧版头文件、对象文件或 `LumaUI.lib`。在 Visual Studio 中选择所需的同一平台／配置，清理并重新生成解决方案，先确保 LumaUI 编译成功，再检查 Demo 与 Designer。

v25 修复的 `IsWindowMinimized()` / `IsWindowMaximized()` 保持不变；完整 Demo 检查在 `windowsx.h` 同义宏有效的情况下通过。`Window.h`、`Window.cpp` 及 Glass、Splitter 实现与基线字节一致，继续保留 Glass 的事件触发刷新策略和 Splitter 的“虚线预览，仅释放左键提交尺寸”。没有增添框架依赖或修改 Visual Studio 工程列表。

完整文件差异见 [本版源码改动清单](CHANGED_FILES_V12026.md)。
