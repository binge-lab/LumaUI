# v1.20.18 文件变更

基线：LumaSln_v12017_2026_10_31.zip。

## 修改（24）

- `Examples/LumaDemo/Main.cpp`
- `Examples/LumaDemo/MainWindow.xaml`
- `Examples/LumaDemo/README.md`
- `Examples/LumaDemo/Resources/MainPackageInput/MainWindow.xaml`
- `Examples/LumaDemo/Resources/MainWindowPackage.zip`
- `LumaDesigner/DesignerApp.cpp`
- `LumaDesigner/DesignerApp.h`
- `LumaDesigner/DesignerSample.xaml`
- `LumaDesigner/LumaDesigner.vcxproj`
- `LumaDesigner/LumaDesigner.vcxproj.filters`
- `LumaDesigner/Main.cpp`
- `LumaDesigner/README.md`
- `LumaUI/include/LumaUI/Version.h`
- `LumaUI/include/LumaUI/Window/Window.h`
- `README.md`
- `Tests/NativeReleaseSmoke/Main.cpp`
- `Tests/NativeReleaseSmoke/NativeReleaseSmoke.vcxproj`
- `Tests/NativeReleaseSmoke/README.md`
- `Tools/TestRelease.ps1`
- `docs/DESIGNER.md`
- `docs/KNOWN_LIMITATIONS.md`
- `docs/README.md`
- `docs/RELEASE_READINESS.md`
- `releases.txt`

## 新增（30）

- `LumaDesigner/DesignerCatalog.cpp`
- `LumaDesigner/DesignerCatalog.h`
- `LumaDesigner/DesignerHistory.cpp`
- `LumaDesigner/DesignerHistory.h`
- `LumaDesigner/DesignerMarkup.cpp`
- `LumaDesigner/DesignerMarkup.h`
- `LumaDesigner/DesignerPropertyList.cpp`
- `LumaDesigner/DesignerPropertyList.h`
- `LumaDesigner/DesignerSurface.cpp`
- `LumaDesigner/DesignerSurface.h`
- `Tests/DesignerRegression/ModelTest.cpp`
- `Tests/DesignerRegression/README.md`
- `Tests/DesignerRegression/check_syntax.py`
- `Tests/DesignerRegression/results/compile.log`
- `Tests/DesignerRegression/results/delivery.json`
- `Tests/DesignerRegression/results/result.json`
- `Tests/DesignerRegression/results/run.log`
- `Tests/DesignerRegression/results/syntax.json`
- `Tests/DesignerRegression/results/syntax.log`
- `Tests/DesignerRegression/run.py`
- `Tests/DesignerRegression/run_windows.cmd`
- `Tests/DesignerRegression/sdk.h`
- `Tests/DesignerRegression/stubs/CommCtrl.h`
- `Tests/DesignerRegression/stubs/commdlg.h`
- `Tests/DesignerRegression/stubs/windowsx.h`
- `Tests/DesignerRegression/validate_delivery.py`
- `Tests/NativeReleaseSmoke/DesignerCases.cpp`
- `Tests/NativeReleaseSmoke/DesignerCases.h`
- `docs/CHANGED_FILES_V12018.md`
- `docs/VERIFICATION_V12018.md`

无基线文件删除。LumaUI/src 与 LumaKit 生产实现逐字节不变，库侧仅更新版本头与窗口类版本标识。
