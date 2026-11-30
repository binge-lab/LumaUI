# v1.20.24 实际验证记录

日期：2026-11-14。基线为已交付的 v1.20.23 修订版完整源码包
`LumaSln_v12023_2026_11_13.zip`，SHA-256：
`b8932c4954c378aea534cf5052d3932c090daaf3aa4b096234f861bda665c2d1`。
该基线的 Splitter 已改为仅释放左键提交尺寸；本版没有恢复停顿提交。

本版新增用户自定义 `Window.Caption`，包括公共 C++ 接口、XAML、属性系统、Designer 和 LumaDemo。功能和接入示例见 [CUSTOM_CAPTION_V12024](CUSTOM_CAPTION_V12024.md)。

## 本次实际执行

| 检查 | 结果 | 实际覆盖范围 |
|---|---:|---|
| CaptionRegression | 10 组场景、146 条检查通过 | 真实 Window 方法及选定 WndProc 原分支，完整 Button / Control / Panel / Grid / Cursor / TextBlock 源文件，记录式 OS 和渲染宿主 |
| DesignerPlacementRegression | 523 条断言通过 | 真实 Designer 源码模型、目录、树和历史；Caption 内容槽、属性选择、浮层目标排除 |
| InteractionRegression | 639 条断言通过 | 真实 Splitter / Tab / Cursor / Window 输入派发及 42 页 GalleryNavigation；与当前公共头文件和最终 Window 源码一起运行 |
| GlassRefreshRegression | 51 条断言通过 | 真实 Window 头文件，原样提取的 Glass 调度、主计时与激活 / 几何消息分支 |
| SplitterDragRegression | 839 条断言通过 | 真实 Splitter / SplitterPanel / Panel / Grid 和 UIElement 布局、绘制管线 |
| 严格 C++17 语法检查 | 7 个完整编译单元通过 | XamlReader、Property、DesignerCatalog、DesignerSurface、DesignerIcons、DesignerPlacementTargets、LumaDemo Main |

运行回归采用 GCC C++17、AddressSanitizer 和 UndefinedBehaviorSanitizer。当前 tracing / ptrace 宿主不支持 LeakSanitizer，因此明确关闭泄漏扫描；Glass 夹具另外排除了未实例化虚拟渲染器的 vptr 检查。语法检查使用 `-Wall -Wextra -Wshadow -Werror`，配合测试专用 SDK / OS / XmlLite 声明。这些替身不进入生产工程。

断言计数包含参数组合和重复结构检查，不等同于同等数量的独立人工 GUI 场景。旧版本其他测试的历史记录继续保留，未将未重跑项目计入本版结果。

## Caption 关键行为

- Caption 与正文分别拥有、布局、查找和枚举自动化根。Caption-only 窗口也能进入键盘焦点；Tab / Shift+Tab、TabIndex 及 popup 焦点范围使用原有规则。
- 真实 Grid / TextBlock 以 `184,*,184` 列宽在 1200、800、440 DIP 下保持标题 Bounds 中心等于窗口中心；右侧四个按钮各占 46 DIP。正常宽度下标题按自然宽度测量，窄窗口不换行。
- `Auto / Drag / Client` 使用命中元素的最近祖先规则。普通、禁用和取消 Focusable 的 Button 均保留客户端命中；自定义标题按钮上沿仍让出窗口尺寸调整边缘。
- 96 / 144 / 192 DPI 与负屏幕坐标使用生产转换逻辑。已有正文 capture 时，指针经过 Caption 不会变成窗口拖动。最大化或无尺寸调整样式时不返回 resize 命中。
- 普通 Button 的整条 hover 链、Hand cursor、按下 / 释放、移出释放、失去捕获和 WM_CANCELMODE 经过真实输入代码。
- 图标按钮点击进入系统菜单前解除 capture。菜单位置、窗口命令可用状态、选择和取消、Caption 右键入口均有检查。菜单和窗口状态 API 的 Win32 调用由宿主记录，不代表实际显示了原生菜单。
- Alt+Space 的原 `WM_SYSKEYDOWN` / `WM_SYSCHAR` 分支直接转交 native fallback，不触发焦点 Button 或 AccessKey；随后 `SC_KEYMENU` 分支只调用一次系统菜单。Alt+A mnemonic 和普通 `WM_KEYDOWN` Space 点击作为正向对照。宿主不模拟完整原生消息队列。
- 标题变化和 `WM_SIZE` 在布局后通知 CaptionChanged；相同标题去重、递归通知保护和解除回调均有覆盖。
- Caption 替换执行 detach / 一次删除 / binding 和 animation 移除；失败保留调用方所有权，重复传同一根幂等，nullptr 恢复内建标题栏。创建前设置 Caption 会先初始化 binding / animation owner。
- 更换正文时，仍保留的 Caption 按钮不会遗留 pressed / hover / pointer-within / capture。测试使用 Focusable=false 的按下按钮，更换正文后确认可再次点击。

## 兼容回归

Glass 继续只因初次启用、本窗实际位置 / 尺寸变化及激活安排自动捕获；空闲 tick 不新增背景监控或捕获。Splitter 在连续移动和长时间停顿中都只绘制虚线预览，释放左键才一次提交；失去捕获取消，显式 Lazy=false 的实时行为保留。

相对于修订版 v1.20.23，Splitter / SplitterPanel、Radio / CheckBox / ToggleSwitch、CodeEditor / CodeDocument / TextBox、Tab 的对应生产实现保留。Caption 输入和 Cursor 变更通过本版输入组合回归检查。没有新增运行时计时器、线程或原生子 HWND。

## XAML、资源与完整包

XAML 静态检查确认一个 Caption 视觉根、唯一 Name、五个 Caption Button（左图标加右四项）、不换行居中标题，以及实际 About FloatPanel 对话框。磁盘 XAML 与资源输入 XAML 字节相同。

`Examples/LumaDemo/Resources/MainWindowPackage.zip` 使用既有打包工具重新生成；三个加密资源解密后的字节逐项与资源输入目录核对。完整交付包按文件内容与修订版 v1.20.23 比较，不删除基线文件；工程引用、文档链接和 ZIP CRC 另行检查。检查结果见 `Tests/Reports/v12024/package_checks.json`，增量文件列表见 [CHANGED_FILES_V12024](CHANGED_FILES_V12024.md)。

## 复现与保留证据

从源码根目录执行，构建输出目录使用源码树外的路径：

```sh
python3 Tests/CaptionRegression/run.py --sanitize --disable-leak-detection --build-dir /tmp/luma-caption
ASAN_OPTIONS=detect_leaks=0 python3 Tests/DesignerPlacementRegression/run.py --sanitize --build-dir /tmp/luma-caption-model
python3 Tests/DesignerPlacementRegression/check_caption_syntax.py --build-dir /tmp/luma-caption-syntax
ASAN_OPTIONS=detect_leaks=0 python3 Tests/InteractionRegression/run.py --sanitize --build-dir /tmp/luma-interaction
python3 Tests/GlassRefreshRegression/run.py --sanitize --disable-leak-detection --build-dir /tmp/luma-glass
ASAN_OPTIONS=detect_leaks=0 python3 Tests/SplitterDragRegression/run.py --sanitize --build-dir /tmp/luma-splitter
```

支持 LeakSanitizer 的宿主可去掉禁用选项。Caption 日志和最终源码哈希在 `Tests/CaptionRegression/results/`；Designer 模型及六个完整编译单元的记录在 `Tests/DesignerPlacementRegression/results/caption/`。当前输入、Glass、Splitter 和 Demo Main 检查记录保存在 `Tests/Reports/v12024/`，避免覆盖各套件原有的历史结果。

## 尚未执行的原生验证

**未执行 VS2022 / MSBuild / Windows SDK 构建和链接，未运行 NativeReleaseSmoke，也未执行真实 Windows GUI 验收。**

`Tests/NativeReleaseSmoke/Main.cpp` 新增了真实 XmlLite 的 Caption 正常加载、重复 / 空 / 多根内容槽、CustomCaption=False 冲突、非法命中枚举、重名、跨 Caption / 正文前向绑定等用例；本环境只交付这些源码，没有将它们报告为通过。

便携测试不能证明原生消息队列、系统菜单画面、鼠标捕获、Direct2D / DirectWrite 最终像素、跨屏 DPI、Windows 工作区或运行帧率。Caption 夹具替换了绑定 / 动画存储和无关浮层服务，不声称验证完整绑定表达式或 modal / popover 生命周期。没有实现或宣称支持 Windows 11 最大化按钮悬停的 Snap 布局面板。

Windows 验收请完整 Clean + Rebuild，运行 `Tools/TestRelease.ps1 -AllConfigurations`，然后在 LumaDemo 检查图标系统菜单、Alt+Space、标题拖动 / 双击、四个独立按钮、About 模态交互、Tab / Enter / Space、缩放边缘和不同 DPI。既有 Glass 与 Splitter 页面应一起检查。
