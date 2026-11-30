# v1.20.22 源码改动清单

基线：LumaSln_v12021_2026_11_03.zip。以下为按文件内容与基线比较得到的新增/修改项；本清单自身亦为新增文件。未删除基线文件。

| 状态 | 文件 |
|---|---|
| 新增 | `Examples/LumaDemo/CodeEditingDemo.cpp` |
| 新增 | `Examples/LumaDemo/CodeEditingDemo.h` |
| 修改 | `Examples/LumaDemo/LumaDemo.vcxproj` |
| 修改 | `Examples/LumaDemo/LumaDemo.vcxproj.filters` |
| 修改 | `Examples/LumaDemo/Main.cpp` |
| 修改 | `Examples/LumaDemo/MainWindow.xaml` |
| 修改 | `Examples/LumaDemo/Resources/MainPackageInput/MainWindow.xaml` |
| 修改 | `Examples/LumaDemo/Resources/MainWindowPackage.zip` |
| 修改 | `LumaDesigner/DesignerApp.cpp` |
| 修改 | `LumaDesigner/DesignerCatalog.cpp` |
| 修改 | `LumaUI/LumaUI.vcxproj` |
| 修改 | `LumaUI/LumaUI.vcxproj.filters` |
| 新增 | `LumaUI/include/LumaUI/Core/CodeDocument.h` |
| 修改 | `LumaUI/include/LumaUI/LumaUI.h` |
| 修改 | `LumaUI/include/LumaUI/UI/CheckBox.h` |
| 新增 | `LumaUI/include/LumaUI/UI/CodeEditor.h` |
| 新增 | `LumaUI/include/LumaUI/UI/Edit.h` |
| 修改 | `LumaUI/include/LumaUI/UI/TextBox.h` |
| 修改 | `LumaUI/include/LumaUI/UI/ToggleSwitch.h` |
| 修改 | `LumaUI/include/LumaUI/Version.h` |
| 修改 | `LumaUI/src/CheckBox.cpp` |
| 新增 | `LumaUI/src/CodeDocument.cpp` |
| 新增 | `LumaUI/src/CodeEditor.cpp` |
| 修改 | `LumaUI/src/Property.cpp` |
| 修改 | `LumaUI/src/TextBox.cpp` |
| 修改 | `LumaUI/src/ToggleSwitch.cpp` |
| 修改 | `LumaUI/src/XamlReader.cpp` |
| 修改 | `README.md` |
| 新增 | `Tests/CodeDocumentRegression/README.md` |
| 新增 | `Tests/CodeDocumentRegression/results/compile.log` |
| 新增 | `Tests/CodeDocumentRegression/results/result.json` |
| 新增 | `Tests/CodeDocumentRegression/results/run.log` |
| 新增 | `Tests/CodeDocumentRegression/run.py` |
| 新增 | `Tests/CodeDocumentRegression/tests.cpp` |
| 新增 | `Tests/CodeEditingIntegration/README.md` |
| 新增 | `Tests/CodeEditingIntegration/check_syntax.py` |
| 新增 | `Tests/CodeEditingIntegration/results/compile.log` |
| 新增 | `Tests/CodeEditingIntegration/results/package_checks.json` |
| 新增 | `Tests/CodeEditingIntegration/results/run.log` |
| 新增 | `Tests/CodeEditingIntegration/results/syntax_results.json` |
| 新增 | `Tests/CodeEditingIntegration/run.py` |
| 新增 | `Tests/CodeEditingIntegration/sdk_host.cpp` |
| 新增 | `Tests/CodeEditingIntegration/stubs/LumaUI/Core/Application.h` |
| 新增 | `Tests/CodeEditingIntegration/tests.cpp` |
| 新增 | `Tests/FocusIndicatorRegression/README.md` |
| 新增 | `Tests/FocusIndicatorRegression/results/run.log` |
| 新增 | `Tests/FocusIndicatorRegression/run.py` |
| 新增 | `Tests/FocusIndicatorRegression/tests.cpp` |
| 修改 | `Tests/NativeReleaseSmoke/Main.cpp` |
| 修改 | `Tools/GenerateApiIndex.py` |
| 修改 | `docs/API_INDEX.md` |
| 新增 | `docs/CODE_EDITING_V12022.md` |
| 修改 | `docs/EVENT_SIGNATURES.md` |
| 修改 | `docs/KNOWN_LIMITATIONS.md` |
| 修改 | `docs/README.md` |
| 修改 | `docs/RELEASE_READINESS.md` |
| 新增 | `docs/VERIFICATION_V12022.md` |
| 修改 | `docs/api-index.json` |
| 修改 | `releases.txt` |

完整功能与接口见 [CODE_EDITING_V12022](CODE_EDITING_V12022.md)；实际运行结果及边界见 [VERIFICATION_V12022](VERIFICATION_V12022.md)。
