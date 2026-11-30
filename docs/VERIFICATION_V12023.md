# v1.20.23 实际验证记录

日期：2026-11-13。基线：完整 LumaSln_v12022_2026_11_12.zip，SHA-256：
`1df18baadffe8b1d381181a6f0cc4a79813c21dcdc7546e45b40ed79110ddce7`。

本版交付 Radio 指示器焦点、代码当前行虚框、Tab 图标整体交互、Glass 本窗事件刷新，以及 Splitter 虚线预览 / 释放左键提交。背景呼吸灯仅讨论设计，没有在本版新增该效果或对应 API。

2026-11-13 修订：按最新要求移除 Splitter 的 100 ms 停顿提交、专用 tick override 及动画客户登记。Lazy 拖动无论停顿多久都保持面板尺寸，只有左键释放才提交。这次重新执行 Splitter 专项和输入交互组合回归；其余结果来自本版初次交付的检查，相关生产实现未再次修改，未将它们记为本轮重跑。

## 实际执行

| 回归 | 结果 | 实际执行的生产范围 |
|---|---:|---|
| FocusIndicatorRegression | 2,708 条断言通过 | 真实 Radio / CheckBox / ToggleSwitch / Button / Control 绘制，实际 RadioGroup 布局和 UIElement 绘制管线，记录渲染器 |
| CodeCurrentLineRegression | 196 条断言通过 | 完整 TextBox / CodeEditor / CodeDocument，实际 OnRender，固定字宽 DirectWrite 替身与记录式 D2D |
| TabHeaderRegression | 680 条断言通过 | 完整 TabItem / TabControl，真实命中、hover、选择和按钮路由 |
| ControlIconRegression | 6,094 条断言通过 | 真实 Icon / ControlIconCatalog / Tab 生产文件，各方向图标和主题颜色 / alpha |
| InteractionRegression | 639 条断言通过（本次修订重跑） | 实际 Window 输入派发片段、Tab / Splitter / GalleryNavigation，42 个 Demo 页签与宿主替身组合 |
| GlassRefreshRegression | 51 条断言通过 | 真实 Window 头文件，原样提取的 Glass 调度方法、完整 OnMasterTimer 与相关消息分支 |
| SplitterDragRegression | 839 条断言通过（本次修订重跑） | 真实 Splitter / SplitterPanel / Panel / Grid / UIElement 布局与绘制管线 |
| CodeEditingIntegration | 380 条断言通过 | 完整 TextBox / CodeEditor / CodeDocument 和输入依赖；以本版最终公共头文件重新编译运行 |
| 便携语法检查 | 6 个完整源文件通过 | CodeDocument、CodeEditor、TextBox、Property、DesignerCatalog、CodeEditingDemo；Wall / Wextra / Wshadow / Werror |

以上运行回归采用 GCC C++17、AddressSanitizer 和 UBSan。当前宿主使用 ptrace / tracing，LeakSanitizer 无法执行，因此明确关闭了泄漏扫描。Glass 调度夹具还排除了未实例化的虚拟渲染器 vptr 检查；其 JSON 记录此限制。测试专用 SDK / OS / 渲染替身和 GCC 整数拼写映射均不进入生产工程。

断言数量包含参数组合和重复结构检查，不代表同等数量的独立人工 GUI 场景。没有将测试替身的结果当作真实 Windows 像素、消息或性能结果。

## 关键行为

Radio 检查三种圆圈尺寸、浅色 / 深色、选中 / 未选中、焦点颜色 / 粗细 / 线型、FocusBack alpha、按压、失焦、禁用、Loading 和横纵分组。Block 保持分段按钮边界。既有 CheckBox / ToggleSwitch 的焦点断言继续通过。

代码当前行检查 TextBox 焦点代理、插入光标闪烁独立性、选区 / IME 绘制顺序、空文档、只读 / 禁用、滚动、折叠映射、部分可见行及 gutter / 滚动条裁剪。

Tab 检查图标 / 标题 / 留白属于同一 Header、连续 hover、图标点击选择、统一前景色，以及菜单 / 关闭按钮移出释放时取消。四种放置方向、Line / Card、禁用和溢出命中仍有覆盖。

Glass 检查启用、激活、重复消息、实际 / 未变几何、拖动中激活请求保留、关闭 / 重新启用、旧 posted 消息、失败后不空闲重试。1,000 次空闲 tick 没有新增捕获请求，原有动画、tooltip 和 FPS 调度继续执行；此循环不膨胀断言总数。

Splitter 检查连续移动与长时间停顿期间零区域布局 / 零 Resize、最后 MouseUp 位置一次提交、双轴、Min / Max、相同目标去重、失去捕获不提交、外部尺寸 / 约束更改、第二条分割线和无拖动计时登记。显式 Lazy=false 的实时行为保留。双击继续复位相邻面板，折叠由原有按钮完成。

## 负向对照

针对同一组新断言，以下 v1.20.22 原版均先成功编译，再在预期行为处失败：

| 原版实现 | 失败所证明的问题 |
|---|---|
| RadioButton | 焦点矩形仍使用整项 Bounds |
| CodeEditor | 仅有当前行底色，没有虚线轮廓 |
| TabControl（页头与图标两套回归） | 图标未归入 Header，鼠标光标仍为不可操作状态 |
| Window Glass 调度 | 启用时仍注册全局背景环境监听 |

Splitter 修订使用初次交付的 v1.20.23 作为负向对照（原 ZIP SHA-256：`e044c24ef6dd86d49df744bcb9db8a2a6112aebed245c9f62865b95991cc99cd`）：先成功编译，再在停顿 100 ms 后必须保持零布局的断言处失败，证实旧实现会在左键尚未释放时提前提交。旧的“必须停顿提交”断言已按最新要求替换。

负向对照是行为断言失败，不是用编译错误充当证据。对应原版的编译、退出码和失败日志在各 results 目录。

## 复现与记录

从源码根目录执行：

```sh
ASAN_OPTIONS=detect_leaks=0 python3 Tests/FocusIndicatorRegression/run.py --sanitize
ASAN_OPTIONS=detect_leaks=0 python3 Tests/CodeCurrentLineRegression/run.py --sanitize --build-dir <current-line-build>
ASAN_OPTIONS=detect_leaks=0 python3 Tests/TabHeaderRegression/run.py --sanitize --build-dir <tab-build>
ASAN_OPTIONS=detect_leaks=0 python3 Tests/ControlIconRegression/run.py --sanitize --build-dir <icon-build>
ASAN_OPTIONS=detect_leaks=0 python3 Tests/InteractionRegression/run.py --sanitize --build-dir <interaction-build>
python3 Tests/GlassRefreshRegression/run.py --sanitize --disable-leak-detection --build-dir <glass-build>
ASAN_OPTIONS=detect_leaks=0 python3 Tests/SplitterDragRegression/run.py --sanitize --build-dir <splitter-build>
ASAN_OPTIONS=detect_leaks=0 python3 -S Tests/CodeEditingIntegration/run.py --sanitize --build-dir <integration-build>
python3 Tests/CodeEditingIntegration/check_syntax.py --build-dir <syntax-build>
```

支持 LeakSanitizer 的普通宿主可去掉禁用选项。各测试目录的 README 说明实际来源与替身范围。results / result.json 或 radio_v12023.json 记录结果及被验证生产文件的 SHA-256；Tests/Reports/v12023 保留本次组合证据和源码包一致性检查。

API 索引按最终公开头文件重新生成。Demo 的磁盘 XAML、资源源码和加密 ZIP 字节一致性另行检查。完整改动清单见 [CHANGED_FILES_V12023](CHANGED_FILES_V12023.md)。

## 未执行的原生验证

**未执行 VS2022 / MSBuild / Windows SDK 构建和链接，未运行 NativeReleaseSmoke，未进行原生 Windows GUI 验收。**

记录渲染器不能验证 Direct2D 最终像素、真实字体、DPI、输入法服务或 OS 鼠标捕获。Glass 回归不验证真实 DXGI 捕获、worker 线程竞态或模糊像素，且不是对完整 Window.cpp 的 Windows 编译。Splitter 验证减少了同步布局，不代表已测得实际 Windows 帧率或鼠标延迟。

Windows 上应完整 Clean + Rebuild，然后在 LumaDemo 检查 Theme / Glass、Radio、Input → Code、Tabs 和 Splitter 页面。功能说明分别见 [焦点与页头](FOCUS_CURRENT_LINE_V12023.md)、[Glass](GLASS_EVENT_REFRESH_V12023.md)、[Splitter](SPLITTER_PREVIEW_V12023.md)。旧版验证记录保留为对应版本历史，不冒充本轮重跑结果。
