# v1.20.29 验证记录

日期：2026-12-05。范围：Demo 主题图标按钮、Caption 焦点与窗口动作、窄窗口布局。实现说明见 [标题栏修改](CAPTION_THEME_BUTTONS_V12029.md)。

## 实际执行结果

| 检查 | 结果 | 实际覆盖 |
|---|---|---|
| Caption 行为 | 14 个场景、249 项检查通过 | 原样提取的生产 Window 输入／命令函数，真实控件行为及 Win32 宿主替身 |
| Demo 图标按钮主题与布局 | 2,255 项断言、242 次记录式渲染通过 | 实际 Demo helper、XAML 属性、PropertyEngine、Button、Theme、Grid 与 StackPanel |
| Demo 完整编译单元 | 通过 | 当前 Main.cpp 与公开头文件，严格 GCC C++17 便携语法检查 |
| 截图驱动完整编译单元 | 通过 | 当前 ReadmeCapture.cpp 与公开头文件，便携语法检查 |
| Window 完整编译单元 | 2 个通过 | Window.cpp、WindowSystemMenu.cpp；保留 4 条既有 GetProcAddress 函数指针转换警告 |

结果入口：[定向验证汇总](../Tests/Reports/v12029/targeted_verification.json)。其中每项链接对应编译命令、退出码、输出和源文件 SHA-256。

## 重点场景

- 十套真实主题、Glass 启用标志开／关、四个标题栏动作、normal／hover／pressed，共 240 次记录式渲染，另加最大化／还原两次。
- 正常背景透明，状态切换有反馈，自动前景不被固定颜色覆盖；关闭 hover／pressed 使用主题 Danger，透明度为 0.90／1.00。
- 主题、Accent 设置及清除后的 CaptionChanged 回调；最大化／还原图标和 Tooltip；重复同步时避免多余失效。
- 非聚焦 Caption 操作保留编辑焦点，并跳过 FloatPanel 焦点释放；正文非聚焦目标、可聚焦 Caption 控件以及覆盖标题栏坐标的独立浮层仍保留既有行为。
- 自定义标题栏关闭原生三键后，继续验证模态状态下的系统命令及 WM_CLOSE 保护。
- 实际 Grid／StackPanel 在 1500、368、320、240、184、120 DIP 下的布局；四个动作等宽、连续、位于视口内，关闭按钮位于右边缘。
- 首次宽度为 0 的初始值，以及从 120 DIP 恢复到 1500 DIP；空间足够时标题区域保持居中。

记录式颜色计算的最低对比度为 4.499999，处于原有 4.5 检查的浮点容差范围。该值针对夹具中已知的主题和背景，不代表任意实际桌面画面的测量结果。

## 验证边界

本机为 Linux，未提供 Windows SDK、MSVC、MSBuild、Wine、PowerShell 或 Windows 交互桌面。因此 **Windows 原生编译、链接、GUI、DWM／GPU 像素、真实 Glass 截图均未执行**。本轮未运行 sanitizer。

242 次记录式渲染记录的是实际绘制调用、图标名、颜色和尺寸；Glass 覆盖的是启用状态，不是实际桌面捕获。完整编译单元语法检查使用便携 SDK 声明，不能替代真实 SDK 类型／ABI 或 Windows 链接。

原有 Windows 截图计划仍为 0 / 74。`SystemCaptionButtons=True` 的历史实现仍保留；本版 Demo 的客户端图标按钮尚未接入 Windows 11 最大化悬停 Snap 菜单。

## 资源与交付

外部 Demo XAML、资源输入副本和加密 RCDATA ZIP 同步更新。打包记录另核对当前源文件与验证哈希、文档链接、版本、项目引用、统计数据、收款码原图以及最终 ZIP 的 CRC 和逐文件内容。

最终打包结果见 [package_checks.json](../Tests/Reports/v12029/package_checks.json)。早期版本的报告按其原始源码、日期和执行范围保留历史含义。
