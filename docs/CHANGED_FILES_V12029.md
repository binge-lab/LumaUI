# v1.20.29 改动清单

日期：2026-12-05。本包为完整解决方案，相对于已交付的 `LumaSln_v12028_GitHubDocs_2026_12_03.zip` 逐文件比较。

基线 1,193 个文件；本版 1,213 个文件。修改 35 个，新增 20 个，无删除。

基线 ZIP SHA-256：`35ab9ed42aef7ed88ed9428039cf5736ec3f16f3a342c2a8a951cf96f9ac7e72`。

## 实现范围

- Demo 使用 Button.Icon 实现最小化、最大化／还原与关闭；关于按钮共享同一交互路径。正常背景透明，颜色由当前主题解析，关闭状态色来自主题 Danger。
- Window 对实际非聚焦 Caption 元素保留当前编辑焦点；主题与强调色通知 Caption；自定义标题栏继续保护模态窗口动作。
- 右侧动作区域优先保留，极窄窗口中等分压缩四个按钮，关闭按钮保持在右边缘。
- 两份 XAML、加密资源包、版本、中文／英文文档和项目统计同步。

## 修改的文件

- `Examples/LumaDemo/Main.cpp`
- `Examples/LumaDemo/MainWindow.xaml`
- `Examples/LumaDemo/README.md`
- `Examples/LumaDemo/Resources/MainPackageInput/MainWindow.xaml`
- `Examples/LumaDemo/Resources/MainWindowPackage.zip`
- `LumaUI/include/LumaUI/Version.h`
- `LumaUI/include/LumaUI/Window/Window.h`
- `LumaUI/src/Window.cpp`
- `MANIFEST_SHA256.txt`
- `Tests/ButtonThemeRegression/README.md`
- `Tests/ButtonThemeRegression/run.py`
- `Tests/ButtonThemeRegression/tests.cpp`
- `Tests/CaptionDemoRegression/README.md`
- `Tests/CaptionDemoRegression/check_syntax.py`
- `Tests/CaptionRegression/README.md`
- `Tests/CaptionRegression/host.cpp`
- `Tests/CaptionRegression/host.h`
- `Tests/CaptionRegression/run.py`
- `Tests/CaptionRegression/tests.cpp`
- `Tools/ReadmeCapture/README.md`
- `Tools/ReadmeCapture/verification/tooling_status.json`
- `docs/COMPONENTS.md`
- `docs/COMPONENTS_EN.md`
- `docs/DESIGNER_GUIDE.md`
- `docs/DESIGNER_GUIDE_EN.md`
- `docs/GITHUB_README_DELIVERY.md`
- `docs/PROJECT_STATS.md`
- `docs/PROJECT_STATS_EN.md`
- `docs/README.md`
- `docs/project-stats.json`
- `images/capture-catalog.json`
- `images/capture-result.json`
- `readme.md`
- `readme_en.md`
- `releases.txt`

## 新增的文件

- `Tests/ButtonThemeRegression/caption_tests.h`
- `Tests/Reports/v12029/caption_behavior/compile.log`
- `Tests/Reports/v12029/caption_behavior/result.json`
- `Tests/Reports/v12029/caption_behavior/run.log`
- `Tests/Reports/v12029/caption_theme/compile.log`
- `Tests/Reports/v12029/caption_theme/result.json`
- `Tests/Reports/v12029/caption_theme/run.log`
- `Tests/Reports/v12029/capture_driver/driver_compile.log`
- `Tests/Reports/v12029/capture_driver/result.json`
- `Tests/Reports/v12029/demo_syntax/compile.log`
- `Tests/Reports/v12029/demo_syntax/result.json`
- `Tests/Reports/v12029/package_checks.json`
- `Tests/Reports/v12029/targeted_verification.json`
- `Tests/Reports/v12029/window_syntax/Window.log`
- `Tests/Reports/v12029/window_syntax/WindowSystemMenu.log`
- `Tests/Reports/v12029/window_syntax/result.json`
- `Tools/ReadmeCapture/verification/v12028_tooling_status.json`
- `docs/CAPTION_THEME_BUTTONS_V12029.md`
- `docs/CHANGED_FILES_V12029.md`
- `docs/VERIFICATION_V12029.md`

## 保留与验证边界

本版没有修改 LumaKit 或 Designer 代码。Glass 调度与 MasterTimer 的七个核心方法逐段保持不变；Splitter、CodeEditor、TextBox、TabControl、Icon、ToolTip、Button、Theme 与 WindowSystemMenu 的实现保持基线内容。

Caption 行为通过 14 个场景／249 项检查；Demo 主题与实际布局通过 2,255 项断言／242 次记录式渲染。记录式渲染不是截图。Main.cpp、ReadmeCapture.cpp、Window.cpp、WindowSystemMenu.cpp 完整编译单元通过便携语法检查。

未执行 Windows SDK／MSVC 原生构建、链接、GUI、DWM／GPU 像素或真实 Glass 验收；本轮未运行 sanitizer。Demo 客户端最大化按钮尚未接入 Windows 11 悬停 Snap 菜单。旧报告仅保留其历史验证含义。

详见 [标题栏说明](CAPTION_THEME_BUTTONS_V12029.md)、[验证记录](VERIFICATION_V12029.md) 和 [打包检查](../Tests/Reports/v12029/package_checks.json)。
