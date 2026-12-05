# v1.20.26 源码改动清单

基线：完整 `LumaSln_v12025_2026_11_14.zip`。
基线 SHA-256：`4fd937f9385dfb44bfc3943fed28433d80991dec6a3d0d41949e283003eadd21`。

按文件内容比较：修改 24 个文件，新增 39 个文件，未删除基线文件。
生产代码调整集中在 Icon 点击/状态、Tooltip 注册兼容性、属性目录和 Demo 标题栏；其余生产文件为版本标识与嵌入资源同步。
Window 状态查询宏修复、Glass 与 Splitter 实现保持字节一致。Visual Studio 工程及解决方案文件未变。

| 状态 | 文件 |
|---|---|
| 修改 | `Examples/LumaDemo/Main.cpp` |
| 修改 | `Examples/LumaDemo/MainWindow.xaml` |
| 修改 | `Examples/LumaDemo/Resources/MainPackageInput/MainWindow.xaml` |
| 修改 | `Examples/LumaDemo/Resources/MainWindowPackage.zip` |
| 修改 | `LumaDesigner/DesignerApp.cpp` |
| 修改 | `LumaDesigner/DesignerCatalog.cpp` |
| 修改 | `LumaUI/include/LumaUI/UI/Icon.h` |
| 修改 | `LumaUI/include/LumaUI/Version.h` |
| 修改 | `LumaUI/src/Icon.cpp` |
| 修改 | `LumaUI/src/Property.cpp` |
| 修改 | `LumaUI/src/ToolTip.cpp` |
| 修改 | `README.md` |
| 修改 | `Tests/CaptionRegression/README.md` |
| 修改 | `Tests/CaptionRegression/tests.cpp` |
| 修改 | `Tools/GenerateApiIndex.py` |
| 修改 | `docs/API_INDEX.md` |
| 修改 | `docs/CUSTOM_CAPTION_V12024.md` |
| 修改 | `docs/EVENT_SIGNATURES.md` |
| 修改 | `docs/IMPLEMENTATION_REQUIREMENTS.md` |
| 修改 | `docs/KNOWN_LIMITATIONS.md` |
| 修改 | `docs/README.md` |
| 修改 | `docs/RELEASE_READINESS.md` |
| 修改 | `docs/api-index.json` |
| 修改 | `releases.txt` |
| 新增 | `Tests/CaptionRegression/results/v12026/compile.log` |
| 新增 | `Tests/CaptionRegression/results/v12026/result.json` |
| 新增 | `Tests/CaptionRegression/results/v12026/run.log` |
| 新增 | `Tests/IconInteractionRegression/README.md` |
| 新增 | `Tests/IconInteractionRegression/results/compile.log` |
| 新增 | `Tests/IconInteractionRegression/results/existing_icons_compile.log` |
| 新增 | `Tests/IconInteractionRegression/results/existing_icons_result.json` |
| 新增 | `Tests/IconInteractionRegression/results/existing_icons_run.log` |
| 新增 | `Tests/IconInteractionRegression/results/result.json` |
| 新增 | `Tests/IconInteractionRegression/results/run.log` |
| 新增 | `Tests/IconInteractionRegression/results/syntax_result.json` |
| 新增 | `Tests/IconInteractionRegression/results/syntax_unit_00.log` |
| 新增 | `Tests/IconInteractionRegression/results/syntax_unit_01.log` |
| 新增 | `Tests/IconInteractionRegression/results/syntax_unit_02.log` |
| 新增 | `Tests/IconInteractionRegression/results/syntax_unit_03.log` |
| 新增 | `Tests/IconInteractionRegression/results/syntax_unit_04.log` |
| 新增 | `Tests/IconInteractionRegression/results/syntax_unit_05.log` |
| 新增 | `Tests/IconInteractionRegression/results/verification.json` |
| 新增 | `Tests/IconInteractionRegression/run.py` |
| 新增 | `Tests/IconInteractionRegression/tests.cpp` |
| 新增 | `Tests/Reports/v12026/demo_command.json` |
| 新增 | `Tests/Reports/v12026/demo_compile.log` |
| 新增 | `Tests/Reports/v12026/demo_result.json` |
| 新增 | `Tests/Reports/v12026/demo_xaml_result.json` |
| 新增 | `Tests/Reports/v12026/package_checks.json` |
| 新增 | `Tests/ToolTipRegression/README.md` |
| 新增 | `Tests/ToolTipRegression/host.cpp` |
| 新增 | `Tests/ToolTipRegression/host.h` |
| 新增 | `Tests/ToolTipRegression/results/baseline_compile.log` |
| 新增 | `Tests/ToolTipRegression/results/baseline_result.json` |
| 新增 | `Tests/ToolTipRegression/results/baseline_run.log` |
| 新增 | `Tests/ToolTipRegression/results/compile.log` |
| 新增 | `Tests/ToolTipRegression/results/result.json` |
| 新增 | `Tests/ToolTipRegression/results/run.log` |
| 新增 | `Tests/ToolTipRegression/run.py` |
| 新增 | `Tests/ToolTipRegression/stubs/CommCtrl.h` |
| 新增 | `Tests/ToolTipRegression/tests.cpp` |
| 新增 | `docs/CAPTION_MENU_TOOLTIP_V12026.md` |
| 新增 | `docs/CHANGED_FILES_V12026.md` |

行为、原因与验证：[CAPTION_MENU_TOOLTIP_V12026](CAPTION_MENU_TOOLTIP_V12026.md)。
