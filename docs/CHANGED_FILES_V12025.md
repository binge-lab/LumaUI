# v1.20.25 源码改动清单

基线：完整 `LumaSln_v12024_2026_11_14.zip`。
基线 SHA-256：`722bbd7a21694615b8caaf2173b12c2016f7b525c584a6b548368da0c9432463`。

按文件内容比较：修改 21 个文件，新增 22 个文件，未删除基线文件。
运行时修复仅涉及状态查询的标识符更名；其他生产调整为版本标识和 Demo 资源同步。Visual Studio 工程文件未变。

| 状态 | 文件 |
|---|---|
| 修改 | `Examples/LumaDemo/Main.cpp` |
| 修改 | `Examples/LumaDemo/MainWindow.xaml` |
| 修改 | `Examples/LumaDemo/Resources/MainPackageInput/MainWindow.xaml` |
| 修改 | `Examples/LumaDemo/Resources/MainWindowPackage.zip` |
| 修改 | `LumaDesigner/DesignerApp.cpp` |
| 修改 | `LumaUI/include/LumaUI/Version.h` |
| 修改 | `LumaUI/include/LumaUI/Window/Window.h` |
| 修改 | `LumaUI/src/Window.cpp` |
| 修改 | `README.md` |
| 修改 | `Tests/CaptionRegression/README.md` |
| 修改 | `Tests/CaptionRegression/run.py` |
| 修改 | `Tests/CaptionRegression/tests.cpp` |
| 修改 | `Tests/NativeReleaseSmoke/Main.cpp` |
| 修改 | `Tools/GenerateApiIndex.py` |
| 修改 | `docs/API_INDEX.md` |
| 修改 | `docs/CUSTOM_CAPTION_V12024.md` |
| 修改 | `docs/KNOWN_LIMITATIONS.md` |
| 修改 | `docs/README.md` |
| 修改 | `docs/RELEASE_READINESS.md` |
| 修改 | `docs/api-index.json` |
| 修改 | `releases.txt` |
| 新增 | `Tests/CaptionRegression/check_windowsx_macros.py` |
| 新增 | `Tests/CaptionRegression/results/v12025/compile.log` |
| 新增 | `Tests/CaptionRegression/results/v12025/macros/baseline_after_header.log` |
| 新增 | `Tests/CaptionRegression/results/v12025/macros/baseline_after_header_preprocessed.txt` |
| 新增 | `Tests/CaptionRegression/results/v12025/macros/baseline_before_header.log` |
| 新增 | `Tests/CaptionRegression/results/v12025/macros/baseline_before_header_preprocessed.txt` |
| 新增 | `Tests/CaptionRegression/results/v12025/macros/baseline_no_macros.log` |
| 新增 | `Tests/CaptionRegression/results/v12025/macros/baseline_no_macros_preprocessed.txt` |
| 新增 | `Tests/CaptionRegression/results/v12025/macros/current_after_header.log` |
| 新增 | `Tests/CaptionRegression/results/v12025/macros/current_after_header_preprocessed.txt` |
| 新增 | `Tests/CaptionRegression/results/v12025/macros/current_before_header.log` |
| 新增 | `Tests/CaptionRegression/results/v12025/macros/current_before_header_preprocessed.txt` |
| 新增 | `Tests/CaptionRegression/results/v12025/macros/result.json` |
| 新增 | `Tests/CaptionRegression/results/v12025/result.json` |
| 新增 | `Tests/CaptionRegression/results/v12025/run.log` |
| 新增 | `Tests/CaptionRegression/windowsx_state_macros.h` |
| 新增 | `Tests/Reports/v12025/demo_syntax_command.json` |
| 新增 | `Tests/Reports/v12025/demo_syntax_compile.log` |
| 新增 | `Tests/Reports/v12025/demo_syntax_result.json` |
| 新增 | `Tests/Reports/v12025/package_checks.json` |
| 新增 | `docs/CHANGED_FILES_V12025.md` |
| 新增 | `docs/WINDOWS_MACRO_FIX_V12025.md` |

原因、迁移与验证：[WINDOWS_MACRO_FIX_V12025](WINDOWS_MACRO_FIX_V12025.md)。
