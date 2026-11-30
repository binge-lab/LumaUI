# v1.20.21 验证记录

## 实际执行（Linux / Clang）

| 检查 | 结果与范围 |
|---|---|
| DesignerPlacementRegression/run.py --sanitize | 495 项真实源码模型/依附/树拖放/历史断言通过；ASan、UBSan 通过 |
| FloatPanelRegression/run.py --designer-shell --sanitize | 7,057 项综合断言通过；其中 Designer shell 共497项，新增实际属性下拉53项、序列化目标到真实 FloatPanel 边界31项；这些数字有包含关系，不重复相加。ASan、UBSan 通过 |
| DesignerWorkspaceRegression/run.py --sanitize | 60,845 项已有工作区/结构树/源码模型断言通过；ASan、UBSan 通过 |
| DesignerRegression/run.py --sanitize | 1,765 项已有源码/属性目录/历史断言通过；ASan、UBSan 通过 |
| DesignerWorkspaceRegression/check_syntax.py | 14个完整 Designer 生产实现单元、真实 Window::RenderPreview 片段及 NativeReleaseSmoke/DesignerCases.cpp 的声明级语法检查通过，使用便携 SDK 声明，不是 Windows SDK |
| DesignerPlacementRegression/validate.py | 1,072项源码/工程/资源检查通过，其中254个框架/Kit/Demo文件与v1.20.20逐字节一致；详见 Tests/DesignerPlacementRegression/results/validation.json |

源码模型测试没有替换 DesignerMarkup 或 LKT::String。集成测试运行真实 DesignerPropertyList、
ComboBox、Grid、FloatPanel 及其属性分支，但 OS、渲染、字体度量、部分窗口宿主使用替身。
495项中包含80轮重复依附后的多项检查，并非495个人工GUI场景。

目标选择回归包含：不存在的旧引用保持；排除自身/其他浮层/浮层子控件/资源；未命名控件命名；
解除依附；切换节点后旧异步属性命令无效；父子所有权不变；引用重命名；清理TargetName别名；
新建和重新依附后的XAML持久化；四个极端坐标不越界；固定右下锚点；宿主缩小后继续受限。

## 没有执行

- Windows SDK/MSBuild 四配置编译链接。
- Windows 界面、真实 ComboBox 菜单/拖放、IME、多屏 DPI、GPU 像素验收。
- NativeReleaseSmoke 新增的实际 XmlLite加载、FloatPanel/其子控件选择后显示目标Tab页检查。

为 Windows 补齐了原生工程依赖和脚本，提供脚本不代表本次已经运行。

## 复现

从解决方案根执行：

```sh
python Tests/DesignerPlacementRegression/run.py --sanitize --build-dir /tmp/luma-placement
python Tests/FloatPanelRegression/run.py --designer-shell --sanitize --build-dir /tmp/luma-placement-ui
python Tests/DesignerWorkspaceRegression/run.py --sanitize --build-dir /tmp/luma-workspace
python Tests/DesignerRegression/run.py --sanitize --build-dir /tmp/luma-designer-model
python Tests/DesignerWorkspaceRegression/check_syntax.py --build-dir /tmp/luma-syntax
python Tests/DesignerPlacementRegression/validate.py --baseline path/to/LumaSln_v12020_2026_11_03.zip
```

Windows：VS2022 Native Tools 命令行运行 `Tests\DesignerPlacementRegression\run_windows.cmd`；
完整构建用 `Tools\TestRelease.ps1 -AllConfigurations`。LumaDesigner 设置为启动项目。
