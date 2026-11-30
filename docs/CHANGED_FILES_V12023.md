# v1.20.23 源码改动清单

基线：LumaSln_v12022_2026_11_12.zip。本清单按文件内容比较生成，本清单自身亦为新增文件。未删除基线文件。

2026-11-13 修订包含 Splitter 仅释放左键提交、对应 Demo / 文档及重新执行的专项和交互回归。

| 状态 | 文件 |
|---|---|
| 修改 | `Examples/LumaDemo/Main.cpp` |
| 修改 | `Examples/LumaDemo/MainWindow.xaml` |
| 修改 | `Examples/LumaDemo/Resources/MainPackageInput/MainWindow.xaml` |
| 修改 | `Examples/LumaDemo/Resources/MainWindowPackage.zip` |
| 修改 | `LumaDesigner/DesignerApp.cpp` |
| 修改 | `LumaUI/include/LumaUI/UI/RadioButton.h` |
| 修改 | `LumaUI/include/LumaUI/UI/Splitter.h` |
| 修改 | `LumaUI/include/LumaUI/UI/TabTypes.h` |
| 修改 | `LumaUI/include/LumaUI/Version.h` |
| 修改 | `LumaUI/include/LumaUI/Window/Window.h` |
| 修改 | `LumaUI/src/CodeEditor.cpp` |
| 修改 | `LumaUI/src/RadioButton.cpp` |
| 修改 | `LumaUI/src/Splitter.cpp` |
| 修改 | `LumaUI/src/TabControl.cpp` |
| 修改 | `LumaUI/src/Window.cpp` |
| 修改 | `README.md` |
| 新增 | `Tests/CodeCurrentLineRegression/README.md` |
| 新增 | `Tests/CodeCurrentLineRegression/recording.h` |
| 新增 | `Tests/CodeCurrentLineRegression/recording_sdk.cpp` |
| 新增 | `Tests/CodeCurrentLineRegression/results/baseline_compile.log` |
| 新增 | `Tests/CodeCurrentLineRegression/results/baseline_result.json` |
| 新增 | `Tests/CodeCurrentLineRegression/results/baseline_run.log` |
| 新增 | `Tests/CodeCurrentLineRegression/results/compile.log` |
| 新增 | `Tests/CodeCurrentLineRegression/results/result.json` |
| 新增 | `Tests/CodeCurrentLineRegression/results/run.log` |
| 新增 | `Tests/CodeCurrentLineRegression/run.py` |
| 新增 | `Tests/CodeCurrentLineRegression/stubs/LumaUI/Core/Application.h` |
| 新增 | `Tests/CodeCurrentLineRegression/tests.cpp` |
| 修改 | `Tests/CodeEditingIntegration/sdk_host.cpp` |
| 修改 | `Tests/ControlIconRegression/README.md` |
| 新增 | `Tests/ControlIconRegression/results/baseline_compile.log` |
| 新增 | `Tests/ControlIconRegression/results/baseline_result.json` |
| 新增 | `Tests/ControlIconRegression/results/baseline_run.log` |
| 新增 | `Tests/ControlIconRegression/results/compile.log` |
| 新增 | `Tests/ControlIconRegression/results/result.json` |
| 新增 | `Tests/ControlIconRegression/results/run.log` |
| 修改 | `Tests/ControlIconRegression/run.py` |
| 修改 | `Tests/ControlIconRegression/tests.cpp` |
| 修改 | `Tests/FocusIndicatorRegression/README.md` |
| 新增 | `Tests/FocusIndicatorRegression/results/radio_v12023.json` |
| 修改 | `Tests/FocusIndicatorRegression/results/run.log` |
| 修改 | `Tests/FocusIndicatorRegression/run.py` |
| 修改 | `Tests/FocusIndicatorRegression/tests.cpp` |
| 新增 | `Tests/GlassRefreshRegression/README.md` |
| 新增 | `Tests/GlassRefreshRegression/host.cpp` |
| 新增 | `Tests/GlassRefreshRegression/host.h` |
| 新增 | `Tests/GlassRefreshRegression/results/baseline_compile.log` |
| 新增 | `Tests/GlassRefreshRegression/results/baseline_result.json` |
| 新增 | `Tests/GlassRefreshRegression/results/baseline_run.log` |
| 新增 | `Tests/GlassRefreshRegression/results/compile.log` |
| 新增 | `Tests/GlassRefreshRegression/results/result.json` |
| 新增 | `Tests/GlassRefreshRegression/results/run.log` |
| 新增 | `Tests/GlassRefreshRegression/run.py` |
| 新增 | `Tests/GlassRefreshRegression/tests.cpp` |
| 修改 | `Tests/InteractionRegression/README.md` |
| 新增 | `Tests/InteractionRegression/results/compile.log` |
| 新增 | `Tests/InteractionRegression/results/result.json` |
| 新增 | `Tests/InteractionRegression/results/run.log` |
| 修改 | `Tests/InteractionRegression/run.py` |
| 修改 | `Tests/InteractionRegression/tests.cpp` |
| 新增 | `Tests/Reports/v12023/code_integration_compile.log` |
| 新增 | `Tests/Reports/v12023/code_integration_run.log` |
| 新增 | `Tests/Reports/v12023/code_syntax.json` |
| 新增 | `Tests/Reports/v12023/package_checks.json` |
| 新增 | `Tests/Reports/v12023/splitter_release_revision.json` |
| 新增 | `Tests/SplitterDragRegression/README.md` |
| 新增 | `Tests/SplitterDragRegression/results/baseline_compile.log` |
| 新增 | `Tests/SplitterDragRegression/results/baseline_result.json` |
| 新增 | `Tests/SplitterDragRegression/results/baseline_run.log` |
| 新增 | `Tests/SplitterDragRegression/results/compile.log` |
| 新增 | `Tests/SplitterDragRegression/results/result.json` |
| 新增 | `Tests/SplitterDragRegression/results/run.log` |
| 新增 | `Tests/SplitterDragRegression/run.py` |
| 新增 | `Tests/SplitterDragRegression/tests.cpp` |
| 修改 | `Tests/TabHeaderRegression/README.md` |
| 新增 | `Tests/TabHeaderRegression/results/baseline_compile.log` |
| 新增 | `Tests/TabHeaderRegression/results/baseline_result.json` |
| 新增 | `Tests/TabHeaderRegression/results/baseline_run.log` |
| 新增 | `Tests/TabHeaderRegression/results/compile.log` |
| 新增 | `Tests/TabHeaderRegression/results/result.json` |
| 新增 | `Tests/TabHeaderRegression/results/run.log` |
| 修改 | `Tests/TabHeaderRegression/run.py` |
| 修改 | `Tests/TabHeaderRegression/tests.cpp` |
| 修改 | `Tools/GenerateApiIndex.py` |
| 修改 | `docs/API_INDEX.md` |
| 新增 | `docs/FOCUS_CURRENT_LINE_V12023.md` |
| 新增 | `docs/GLASS_EVENT_REFRESH_V12023.md` |
| 修改 | `docs/IMPLEMENTATION_REQUIREMENTS.md` |
| 修改 | `docs/KNOWN_LIMITATIONS.md` |
| 修改 | `docs/README.md` |
| 修改 | `docs/RELEASE_READINESS.md` |
| 新增 | `docs/SPLITTER_PREVIEW_V12023.md` |
| 新增 | `docs/VERIFICATION_V12023.md` |
| 修改 | `docs/api-index.json` |
| 修改 | `releases.txt` |

使用文档：[焦点、代码当前行与Tab](FOCUS_CURRENT_LINE_V12023.md)、[Glass](GLASS_EVENT_REFRESH_V12023.md)、[Splitter](SPLITTER_PREVIEW_V12023.md)。
验证：[VERIFICATION_V12023](VERIFICATION_V12023.md)。
