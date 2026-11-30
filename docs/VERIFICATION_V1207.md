# v1.20.7 验证记录

日期：2026-10-18。基线为用户会话中的 v1.20.6 完整源码 ZIP。

## 已复现的编译问题

使用 clang++ C++17、真实生产实现文件和测试 SDK，并显式启用 Windows SDK 等价的空 near/far 宏：

- 原 FloatPanel.cpp：`if (near)` 展开后无表达式，编译失败。
- 原 WindowFloatPanels.cpp：near 声明、赋值、参数和判断产生6项语法诊断，编译失败。
- 原 PopupMenuView.cpp：启用 `-Wshadow -Werror=shadow` 后，六个颜色局部变量均报告遮蔽，编译失败。

这是原代码的受控复现，不是用户电脑上的 MSVC 编译日志。两种编译器的报错编号和后续诊断数量可以不同。

## 本版实际运行结果

| 验证项目 | 结果 | 范围 |
|---|---|---|
| Windows 宏／局部遮蔽专项 | 10个检查全部通过 | 1个公共头文件宏探针、3个负对照、3个修复后的完整生产实现、3个应失败的原版实现 |
| FloatPanel + 自动收起 | 455项断言通过，其中163项为自动收起覆盖；ASan/UBSan通过 | 真实控件、浮层、部分宿主方法；操作系统和渲染为替身 |
| 菜单定位 | 28,833项断言通过；ASan/UBSan通过 | 覆盖位置枚举与边界组合，不等于28,833种独立功能；真实菜单、Window布局/输入/焦点相关方法，模拟系统 |
| Navigation | 729项模型/布局/弹出/键盘断言、151项XAML模型/解析/属性断言通过 | 模拟操作系统、渲染和XML拉取宿主 |
| Splitter/Tab/Cursor/导航交互 | 607项断言通过 | 模拟操作系统、部分布局及TreeView |
| ListView | 2,894项断言通过；ASan/UBSan通过 | 真实列表模型/几何/输入/滚动；操作系统和绘制为替身 |
| 独立语法检查 | 25个公开头文件、30个完整实现单元通过 | 共享测试SDK中的near/far等宏保持启用 |
| 源码/工程/XML/资源检查 | 1,029项检查通过 | 编译项、引用、Release配置、API、示例结构、内嵌加密ZIP解密与布局一致性 |

核心源码修复只涉及三处同名文件的near标识符一致改名，以及移除PopupMenuView里六个未使用的外层局部变量；自动收起的分支条件、调用顺序和数值保持不变。完整包另外更新了版本标识、示例布局资源、测试及文档。

解决方案、四个VCXPROJ及对应Filters、LumaDemo.rc均与基线字节一致，未修改库输出路径或构建选项。最终分发ZIP执行CRC完整性检查，并另附SHA-256。

## 复测命令

```text
python Tests/WindowsBuildRegression/run.py
python Tests/WindowsBuildRegression/run.py --baseline-zip path/to/LumaSln_v1206_2026_10_16.zip --build-dir path/to/results
python Tests/FloatPanelRegression/run.py --sanitize
python Tests/MenuPlacementRegression/run.py --sanitize
python Tests/NavigationRegression/run.py
python Tests/InteractionRegression/run.py
python Tests/ListViewRegression/run.py --sanitize
python Tests/ControlSplitRegression/run.py
python Tests/validate_v1207.py
```

可重复的专项和实际测试输出在 `Tests/WindowsBuildRegression/Results/` 中。日志只包括成功完成的本版验证以及预期失败的原版对照。

## 未验证范围

**没有执行 Microsoft cl.exe / MSBuild / Windows SDK 全解决方案编译链接，也没有运行 Windows GUI。** 本版没有捏造或附带预编译的 LumaUI.lib / LumaDemo.exe。宏兼容复现与便携检查不能替代Windows的资源编译、真实库链接、Direct2D呈现、DPI、剪贴板、输入法和鼠标消息实测。

在 Windows 上仍需执行 Clean Solution → Rebuild Solution → Release | x64。先确认 LumaUI 工程成功生成，再查看下游可执行程序的链接结果。
