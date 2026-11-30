# v1.20.24 源码改动清单

基线：已交付的 `LumaSln_v12023_2026_11_13.zip` 修订版（Splitter 仅释放左键提交）。
基线 SHA-256：`b8932c4954c378aea534cf5052d3932c090daaf3aa4b096234f861bda665c2d1`。

本清单按文件内容比较生成：修改 33 个文件，新增 39 个文件；未删除基线文件。
新增文件均为说明、验证源码或验证记录；没有新增生产编译单元，无需额外补录 Visual Studio 工程。

| 状态 | 文件 |
|---|---|
| 修改 | `Examples/LumaDemo/Main.cpp` |
| 修改 | `Examples/LumaDemo/MainWindow.xaml` |
| 修改 | `Examples/LumaDemo/Resources/MainPackageInput/MainWindow.xaml` |
| 修改 | `Examples/LumaDemo/Resources/MainWindowPackage.zip` |
| 修改 | `LumaDesigner/DesignerApp.cpp` |
| 修改 | `LumaDesigner/DesignerCatalog.cpp` |
| 修改 | `LumaDesigner/DesignerIcons.cpp` |
| 修改 | `LumaDesigner/DesignerPlacementTargets.cpp` |
| 修改 | `LumaDesigner/DesignerSurface.cpp` |
| 修改 | `LumaUI/include/LumaUI/UI/UIElement.h` |
| 修改 | `LumaUI/include/LumaUI/Version.h` |
| 修改 | `LumaUI/include/LumaUI/Window/Window.h` |
| 修改 | `LumaUI/src/Cursor.cpp` |
| 修改 | `LumaUI/src/Property.cpp` |
| 修改 | `LumaUI/src/Window.cpp` |
| 修改 | `LumaUI/src/WindowFloatPanels.cpp` |
| 修改 | `LumaUI/src/XamlReader.cpp` |
| 修改 | `README.md` |
| 修改 | `Tests/DesignerPlacementRegression/README.md` |
| 修改 | `Tests/DesignerPlacementRegression/model_tests.cpp` |
| 修改 | `Tests/DesignerPlacementRegression/run.py` |
| 修改 | `Tests/GlassRefreshRegression/host.cpp` |
| 修改 | `Tests/InteractionRegression/host_mocks.cpp` |
| 修改 | `Tests/NativeReleaseSmoke/Main.cpp` |
| 修改 | `Tools/GenerateApiIndex.py` |
| 修改 | `docs/API_INDEX.md` |
| 修改 | `docs/EVENT_SIGNATURES.md` |
| 修改 | `docs/IMPLEMENTATION_REQUIREMENTS.md` |
| 修改 | `docs/KNOWN_LIMITATIONS.md` |
| 修改 | `docs/README.md` |
| 修改 | `docs/RELEASE_READINESS.md` |
| 修改 | `docs/api-index.json` |
| 修改 | `releases.txt` |
| 新增 | `Tests/CaptionRegression/README.md` |
| 新增 | `Tests/CaptionRegression/extra_sdk.h` |
| 新增 | `Tests/CaptionRegression/host.cpp` |
| 新增 | `Tests/CaptionRegression/host.h` |
| 新增 | `Tests/CaptionRegression/results/compile.log` |
| 新增 | `Tests/CaptionRegression/results/result.json` |
| 新增 | `Tests/CaptionRegression/results/run.log` |
| 新增 | `Tests/CaptionRegression/run.py` |
| 新增 | `Tests/CaptionRegression/tests.cpp` |
| 新增 | `Tests/DesignerPlacementRegression/caption_stubs/Shlwapi.h` |
| 新增 | `Tests/DesignerPlacementRegression/caption_stubs/XmlLite.h` |
| 新增 | `Tests/DesignerPlacementRegression/caption_stubs/objidl.h` |
| 新增 | `Tests/DesignerPlacementRegression/check_caption_syntax.py` |
| 新增 | `Tests/DesignerPlacementRegression/results/caption/model_compile.log` |
| 新增 | `Tests/DesignerPlacementRegression/results/caption/model_result.json` |
| 新增 | `Tests/DesignerPlacementRegression/results/caption/model_run.log` |
| 新增 | `Tests/DesignerPlacementRegression/results/caption/syntax_result.json` |
| 新增 | `Tests/DesignerPlacementRegression/results/caption/syntax_unit_00.log` |
| 新增 | `Tests/DesignerPlacementRegression/results/caption/syntax_unit_01.log` |
| 新增 | `Tests/DesignerPlacementRegression/results/caption/syntax_unit_02.log` |
| 新增 | `Tests/DesignerPlacementRegression/results/caption/syntax_unit_03.log` |
| 新增 | `Tests/DesignerPlacementRegression/results/caption/syntax_unit_04.log` |
| 新增 | `Tests/DesignerPlacementRegression/results/caption/syntax_unit_05.log` |
| 新增 | `Tests/DesignerPlacementRegression/results/caption/verification.json` |
| 新增 | `Tests/Reports/v12024/demo_syntax_compile.log` |
| 新增 | `Tests/Reports/v12024/demo_syntax_result.json` |
| 新增 | `Tests/Reports/v12024/glass_compile.log` |
| 新增 | `Tests/Reports/v12024/glass_result.json` |
| 新增 | `Tests/Reports/v12024/glass_run.log` |
| 新增 | `Tests/Reports/v12024/interaction_compile.log` |
| 新增 | `Tests/Reports/v12024/interaction_result.json` |
| 新增 | `Tests/Reports/v12024/interaction_run.log` |
| 新增 | `Tests/Reports/v12024/package_checks.json` |
| 新增 | `Tests/Reports/v12024/splitter_compile.log` |
| 新增 | `Tests/Reports/v12024/splitter_result.json` |
| 新增 | `Tests/Reports/v12024/splitter_run.log` |
| 新增 | `docs/CHANGED_FILES_V12024.md` |
| 新增 | `docs/CUSTOM_CAPTION_V12024.md` |
| 新增 | `docs/VERIFICATION_V12024.md` |

使用说明：[CUSTOM_CAPTION_V12024](CUSTOM_CAPTION_V12024.md)。
实际验证与边界：[VERIFICATION_V12024](VERIFICATION_V12024.md)。
