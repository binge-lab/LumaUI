# v1.20.27 改动清单

日期：2026-12-01。相对于已交付的 `LumaSln_v12026_2026_11_14.zip` 逐文件比较；本包为完整解决方案。

基线包含 1,024 个文件；本版包含 1,093 个文件。修改 46 个，新增 69 个，无删除。

基线 ZIP SHA-256：`ace80b8be91b330ea96de736f5f2221cd7de371c23ff05583bf10eae8b7cfb10`。

## 实现范围

- Window 原生三键与 DWM frame、Caption 布局和输入消息；独立 LumaUI 系统菜单实现。
- Button 家族取消 focus 边框，保留 CheckBox／Classic Radio／ToggleSwitch 指示器 focus。
- Demo、XAML、Designer 与内嵌资源同步；公开 API 索引和版本升级。
- 本版定向回归、语法检查、负向对照与真实验证边界。

## 修改的文件

- `Examples/LumaDemo/Main.cpp`
- `Examples/LumaDemo/MainWindow.xaml`
- `Examples/LumaDemo/Resources/MainPackageInput/MainWindow.xaml`
- `Examples/LumaDemo/Resources/MainWindowPackage.zip`
- `LumaDesigner/DesignerApp.cpp`
- `LumaDesigner/DesignerCatalog.cpp`
- `LumaDesigner/DesignerSurface.cpp`
- `LumaUI/LumaUI.vcxproj`
- `LumaUI/LumaUI.vcxproj.filters`
- `LumaUI/include/LumaUI/UI/Button.h`
- `LumaUI/include/LumaUI/UI/CheckBox.h`
- `LumaUI/include/LumaUI/UI/Control.h`
- `LumaUI/include/LumaUI/UI/RadioButton.h`
- `LumaUI/include/LumaUI/UI/ToggleSwitch.h`
- `LumaUI/include/LumaUI/Version.h`
- `LumaUI/include/LumaUI/Window/Window.h`
- `LumaUI/src/Button.cpp`
- `LumaUI/src/Control.cpp`
- `LumaUI/src/RadioButton.cpp`
- `LumaUI/src/Window.cpp`
- `LumaUI/src/XamlReader.cpp`
- `README.md`
- `Tests/CaptionRegression/README.md`
- `Tests/CaptionRegression/check_windowsx_macros.py`
- `Tests/CaptionRegression/extra_sdk.h`
- `Tests/CaptionRegression/host.cpp`
- `Tests/CaptionRegression/host.h`
- `Tests/CaptionRegression/run.py`
- `Tests/CaptionRegression/tests.cpp`
- `Tests/FocusIndicatorRegression/README.md`
- `Tests/FocusIndicatorRegression/run.py`
- `Tests/FocusIndicatorRegression/tests.cpp`
- `Tests/NativeReleaseSmoke/Main.cpp`
- `Tests/NativeReleaseSmoke/README.md`
- `Tests/ProgressPolishRegression/README.md`
- `Tests/ProgressPolishRegression/tests.cpp`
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

- `LumaUI/src/WindowSystemMenu.cpp`
- `Tests/ButtonFocusRegression/README.md`
- `Tests/ButtonFocusRegression/results/v12026_negative/compile.log`
- `Tests/ButtonFocusRegression/results/v12026_negative/result.json`
- `Tests/ButtonFocusRegression/results/v12026_negative/run.log`
- `Tests/ButtonFocusRegression/results/v12027/compile.log`
- `Tests/ButtonFocusRegression/results/v12027/result.json`
- `Tests/ButtonFocusRegression/results/v12027/run.log`
- `Tests/ButtonFocusRegression/run.py`
- `Tests/ButtonFocusRegression/tests.cpp`
- `Tests/CaptionDemoRegression/README.md`
- `Tests/CaptionDemoRegression/check_syntax.py`
- `Tests/CaptionDemoRegression/extra_sdk.h`
- `Tests/CaptionDemoRegression/results/v12027/compile.log`
- `Tests/CaptionDemoRegression/results/v12027/result.json`
- `Tests/CaptionDemoRegression/stubs/UIAutomation.h`
- `Tests/CaptionDemoRegression/stubs/objbase.h`
- `Tests/CaptionRegression/results/v12027/compile.log`
- `Tests/CaptionRegression/results/v12027/macros/current_after_header.log`
- `Tests/CaptionRegression/results/v12027/macros/current_after_header_preprocessed.txt`
- `Tests/CaptionRegression/results/v12027/macros/current_before_header.log`
- `Tests/CaptionRegression/results/v12027/macros/current_before_header_preprocessed.txt`
- `Tests/CaptionRegression/results/v12027/macros/result.json`
- `Tests/CaptionRegression/results/v12027/result.json`
- `Tests/CaptionRegression/results/v12027/run.log`
- `Tests/FocusIndicatorRegression/results/v12027/compile.log`
- `Tests/FocusIndicatorRegression/results/v12027/result.json`
- `Tests/FocusIndicatorRegression/results/v12027/run.log`
- `Tests/NativeCaptionRegression/README.md`
- `Tests/NativeCaptionRegression/host.h`
- `Tests/NativeCaptionRegression/results/native/compile.log`
- `Tests/NativeCaptionRegression/results/native/result.json`
- `Tests/NativeCaptionRegression/results/native/run.log`
- `Tests/NativeCaptionRegression/run.py`
- `Tests/NativeCaptionRegression/tests.cpp`
- `Tests/NativeWindowSyntaxRegression/README.md`
- `Tests/NativeWindowSyntaxRegression/d2d_declarations.h`
- `Tests/NativeWindowSyntaxRegression/results/fixture_setup_initial.log`
- `Tests/NativeWindowSyntaxRegression/results/v12027/Window.log`
- `Tests/NativeWindowSyntaxRegression/results/v12027/WindowSystemMenu.log`
- `Tests/NativeWindowSyntaxRegression/results/v12027/result.json`
- `Tests/NativeWindowSyntaxRegression/run.py`
- `Tests/NativeWindowSyntaxRegression/stubs/Psapi.h`
- `Tests/NativeWindowSyntaxRegression/stubs/UIAutomation.h`
- `Tests/NativeWindowSyntaxRegression/stubs/d2d1_1.h`
- `Tests/NativeWindowSyntaxRegression/stubs/d3d11.h`
- `Tests/NativeWindowSyntaxRegression/stubs/dwmapi.h`
- `Tests/NativeWindowSyntaxRegression/stubs/dxgi1_2.h`
- `Tests/NativeWindowSyntaxRegression/stubs/objbase.h`
- `Tests/NativeWindowSyntaxRegression/stubs/windowsx.h`
- `Tests/NativeWindowSyntaxRegression/windows_declarations.h`
- `Tests/ProgressPolishRegression/results/v12027/compile.log`
- `Tests/ProgressPolishRegression/results/v12027/initial_compile.log`
- `Tests/ProgressPolishRegression/results/v12027/result.json`
- `Tests/ProgressPolishRegression/results/v12027/run_gcc_adapter.py`
- `Tests/ProgressPolishRegression/results/v12027/sdk_forward.h`
- `Tests/Reports/v12027/markup_syntax/result.json`
- `Tests/Reports/v12027/markup_syntax/unit_00.log`
- `Tests/Reports/v12027/markup_syntax/unit_01.log`
- `Tests/Reports/v12027/markup_syntax/unit_02.log`
- `Tests/Reports/v12027/markup_syntax/unit_03.log`
- `Tests/Reports/v12027/markup_syntax/unit_04.log`
- `Tests/Reports/v12027/markup_syntax/unit_05.log`
- `Tests/Reports/v12027/package_checks.json`
- `Tests/ToolTipRegression/results/v12027/compile.log`
- `Tests/ToolTipRegression/results/v12027/result.json`
- `Tests/ToolTipRegression/results/v12027/run.log`
- `docs/CHANGED_FILES_V12027.md`
- `docs/NATIVE_CAPTION_MENU_V12027.md`

## 保留与验证边界

Glass 调度核心方法、MasterTimer、FrostedGlassBackdrop、Splitter、Icon、ToolTip、CodeEditor、TextBox 和 TabControl 的实现与基线一致。Window 中另有原生 frame 恢复集成，不能将整个 Window.cpp 描述为未改动。

本版测试报告的源码 hash 已核对。旧版报告只保留历史含义；ProgressPolish 共享夹具链接失败的结果没有计为通过。Windows SDK/MSVC 构建、实际 DWM 合成和 GUI 验收未执行。

详见 [本版说明](NATIVE_CAPTION_MENU_V12027.md) 和 `Tests/Reports/v12027/package_checks.json`。
