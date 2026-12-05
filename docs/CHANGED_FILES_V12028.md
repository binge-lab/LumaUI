# v1.20.28 改动清单

日期：2026-12-02。相对于已交付的 `LumaSln_v12027_2026_12_01.zip` 逐文件比较；本包为完整解决方案。

基线包含 1,093 个文件；本版包含 1,150 个文件。修改 38 个，新增 57 个，无删除。

基线 ZIP SHA-256：`92ee87ac06f1381129df62c2fee7dc3687ba67c6613c6f293a95073d459b8162`。

## 实现范围

- Button 默认前景与实际主题／状态／自定义背景配对，覆盖 Split、Toggle 和 Radio 按钮呈现；显式 Foreground 保留。
- Glass 开启时由 Window 在同一模糊表面绘制和跟踪标准三键；Glass 关闭保留 Windows/DWM 原生绘制与跟踪。
- Demo 配色示例、两份 XAML、内嵌资源、版本与 API 索引同步。
- 主题矩阵、旧版本负向对照、焦点、Caption／Menu、Tooltip、完整单元语法与打包一致性记录。

## 修改的文件

- `Examples/LumaDemo/Main.cpp`
- `Examples/LumaDemo/MainWindow.xaml`
- `Examples/LumaDemo/Resources/MainPackageInput/MainWindow.xaml`
- `Examples/LumaDemo/Resources/MainWindowPackage.zip`
- `LumaDesigner/DesignerApp.cpp`
- `LumaUI/include/LumaUI/UI/Button.h`
- `LumaUI/include/LumaUI/UI/Control.h`
- `LumaUI/include/LumaUI/Version.h`
- `LumaUI/include/LumaUI/Window/Window.h`
- `LumaUI/src/Button.cpp`
- `LumaUI/src/Control.cpp`
- `LumaUI/src/RadioButton.cpp`
- `LumaUI/src/Window.cpp`
- `README.md`
- `Tests/CaptionDemoRegression/check_syntax.py`
- `Tests/CaptionRegression/README.md`
- `Tests/CaptionRegression/extra_sdk.h`
- `Tests/CaptionRegression/host.cpp`
- `Tests/CaptionRegression/run.py`
- `Tests/NativeCaptionRegression/README.md`
- `Tests/NativeCaptionRegression/host.h`
- `Tests/NativeCaptionRegression/run.py`
- `Tests/NativeCaptionRegression/tests.cpp`
- `Tests/NativeReleaseSmoke/Main.cpp`
- `Tests/NativeWindowSyntaxRegression/README.md`
- `Tests/NativeWindowSyntaxRegression/run.py`
- `Tests/NativeWindowSyntaxRegression/windows_declarations.h`
- `Tests/ToolTipRegression/README.md`
- `Tests/ToolTipRegression/run.py`
- `Tools/GenerateApiIndex.py`
- `docs/API_INDEX.md`
- `docs/CUSTOM_CAPTION_V12024.md`
- `docs/IMPLEMENTATION_REQUIREMENTS.md`
- `docs/KNOWN_LIMITATIONS.md`
- `docs/README.md`
- `docs/RELEASE_READINESS.md`
- `docs/api-index.json`
- `releases.txt`

## 新增的文件

- `Tests/ButtonFocusRegression/results/v12028/compile.log`
- `Tests/ButtonFocusRegression/results/v12028/result.json`
- `Tests/ButtonFocusRegression/results/v12028/run.log`
- `Tests/ButtonThemeRegression/README.md`
- `Tests/ButtonThemeRegression/results/v12027_negative/compile.log`
- `Tests/ButtonThemeRegression/results/v12027_negative/result.json`
- `Tests/ButtonThemeRegression/results/v12027_negative/run.log`
- `Tests/ButtonThemeRegression/results/v12028/compile.log`
- `Tests/ButtonThemeRegression/results/v12028/result.json`
- `Tests/ButtonThemeRegression/results/v12028/run.log`
- `Tests/ButtonThemeRegression/results/v12028_lsan_unavailable/compile.log`
- `Tests/ButtonThemeRegression/results/v12028_lsan_unavailable/result.json`
- `Tests/ButtonThemeRegression/results/v12028_lsan_unavailable/run.log`
- `Tests/ButtonThemeRegression/results/v12028_sanitized/compile.log`
- `Tests/ButtonThemeRegression/results/v12028_sanitized/result.json`
- `Tests/ButtonThemeRegression/results/v12028_sanitized/run.log`
- `Tests/ButtonThemeRegression/run.py`
- `Tests/ButtonThemeRegression/tests.cpp`
- `Tests/CaptionDemoRegression/results/v12028/compile.log`
- `Tests/CaptionDemoRegression/results/v12028/result.json`
- `Tests/CaptionRegression/results/v12028/compile.log`
- `Tests/CaptionRegression/results/v12028/leak_probe/compile.log`
- `Tests/CaptionRegression/results/v12028/leak_probe/result.json`
- `Tests/CaptionRegression/results/v12028/leak_probe/run.log`
- `Tests/CaptionRegression/results/v12028/macros/current_after_header.log`
- `Tests/CaptionRegression/results/v12028/macros/current_after_header_preprocessed.txt`
- `Tests/CaptionRegression/results/v12028/macros/current_before_header.log`
- `Tests/CaptionRegression/results/v12028/macros/current_before_header_preprocessed.txt`
- `Tests/CaptionRegression/results/v12028/macros/result.json`
- `Tests/CaptionRegression/results/v12028/result.json`
- `Tests/CaptionRegression/results/v12028/run.log`
- `Tests/FocusIndicatorRegression/results/v12028/compile.log`
- `Tests/FocusIndicatorRegression/results/v12028/result.json`
- `Tests/FocusIndicatorRegression/results/v12028/run.log`
- `Tests/NativeCaptionRegression/results/v12028/compile.log`
- `Tests/NativeCaptionRegression/results/v12028/result.json`
- `Tests/NativeCaptionRegression/results/v12028/run.log`
- `Tests/NativeWindowSyntaxRegression/results/v12028/Window.log`
- `Tests/NativeWindowSyntaxRegression/results/v12028/WindowSystemMenu.log`
- `Tests/NativeWindowSyntaxRegression/results/v12028/integration_source_stability.json`
- `Tests/NativeWindowSyntaxRegression/results/v12028/result.json`
- `Tests/Reports/v12028/markup_syntax/result.json`
- `Tests/Reports/v12028/markup_syntax/unit_00.log`
- `Tests/Reports/v12028/markup_syntax/unit_01.log`
- `Tests/Reports/v12028/markup_syntax/unit_02.log`
- `Tests/Reports/v12028/markup_syntax/unit_03.log`
- `Tests/Reports/v12028/markup_syntax/unit_04.log`
- `Tests/Reports/v12028/markup_syntax/unit_05.log`
- `Tests/Reports/v12028/package_checks.json`
- `Tests/ToolTipRegression/results/v12028/compile.log`
- `Tests/ToolTipRegression/results/v12028/leak_probe/compile.log`
- `Tests/ToolTipRegression/results/v12028/leak_probe/result.json`
- `Tests/ToolTipRegression/results/v12028/leak_probe/run.log`
- `Tests/ToolTipRegression/results/v12028/result.json`
- `Tests/ToolTipRegression/results/v12028/run.log`
- `docs/CHANGED_FILES_V12028.md`
- `docs/THEME_BUTTON_GLASS_CAPTION_V12028.md`

## 保留与验证边界

Glass 调度核心方法、MasterTimer、FrostedGlassBackdrop、Splitter、Icon、ToolTip、CodeEditor、TextBox、TabControl 和 WindowSystemMenu 的实现与基线一致。Window 中模式切换、三键绘制和输入跟踪已更改，不能将整个 Window.cpp 描述为未改动。

两份既有 focus tests.cpp 与基线逐字节一致。普通 Button 无 focus 描边，以及 CheckBox／Classic Radio／ToggleSwitch 指示器 focus 保留。主题矩阵有普通与 ASan／UBSan 两次通过记录，focus 两项本版为普通 GCC 执行。

本版成功报告源码 hash 已核对；旧版负向对照按 v1.20.27 生产源码与当前测试夹具核对。初次 LeakSanitizer 环境失败记录单独保留，没有计为通过，亦未伪造为当前源码测试。旧 ProgressPolish 夹具链接失败记录只有历史含义。

Windows SDK/MSVC 构建、原生链接、DWM/Direct2D 像素、Snap 和 GUI 验收未执行。NativeReleaseSmoke 新断言已写入，未在 Windows 上运行。

详见 [本版说明](THEME_BUTTON_GLASS_CAPTION_V12028.md) 和 `Tests/Reports/v12028/package_checks.json`。
