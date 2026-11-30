# v1.20.22 实际验证记录

日期：2026-11-12。基线：完整 LumaSln_v12021_2026_11_03.zip；基线 SHA-256：
`0adec9a25f3c95ee26489b7dee2547ebe2eb52028f63edf122e4bb0626e531c3`。

本包交付 Edit / TextBox 代码模式、独立 CodeEditor、CodeDocument、六语言 Demo、XAML / 属性 / Designer 接入，以及 CheckBox / ToggleSwitch 指示器焦点修复。所有检查以当前源码和实际运行结果为依据。

## 已执行

| 检查 | 实际结果 | 证据范围 |
|---|---|---|
| CodeDocument 核心回归 | 649,727 条断言通过；GCC C++17 + ASan / UBSan | 真实生产词法器、编辑、格式化、折叠、历史；包括 2,100 轮确定性编辑的不变量检查及六份真实 Demo 源码样例 |
| TextBox / CodeEditor 接入回归 | 380 条断言通过；GCC C++17 + ASan / UBSan | 完整生产 TextBox.cpp、CodeEditor.cpp、CodeDocument.cpp 及真实输入/控件依赖；编辑逻辑未替换 |
| CheckBox / ToggleSwitch 焦点回归 | 1,250 条断言通过；GCC C++17 + ASan / UBSan | 真实控件和 UIElement Measure / Arrange / Render 路径，记录渲染器检查焦点框、填充、alpha、主题、状态 |
| 焦点负向对照 | 原版控件在同一断言中失败 | 原版整体 Bounds 焦点框触发几何断言；修复版通过 |
| 完整翻译单元语法检查 | 6 个文件通过，开启 Wall / Wextra / Wshadow / Werror | CodeDocument.cpp、CodeEditor.cpp、TextBox.cpp、Property.cpp、DesignerCatalog.cpp、CodeEditingDemo.cpp；使用便携 SDK 声明 |
| 工程与资源一致性 | 通过 | 新源文件/头文件均加入 vcxproj 与 filters，引用存在；Demo 磁盘 XAML 与资源源码一致，3 个加密 ZIP 条目解密后与源字节一致 |
| API 索引 | 已重新生成 | 当前公开头文件共 128 个顶层 class / struct；它是导航索引，不是所有方法都可绑定的承诺 |

三套运行回归的 ASan / UBSan 均启用。宿主在 ptrace / tracing 环境运行，LeakSanitizer 的进程扫描不能工作，因此明确设置了 `detect_leaks=0`；**未进行泄漏扫描**。一次未设置该环境变量的整合复跑因 LeakSanitizer 宿主限制退出，随后按记录命令关闭泄漏扫描，完整重新编译运行通过。没有将此宿主错误记成产品逻辑通过。

## 回归覆盖

核心回归检查 token 有界且有序、物理行切片、作用域范围、折叠可见映射、CR / LF / CRLF、显式 UTF-16 代理对、最大长度、语言切换、重缩进幂等及单步撤销重做。断言总数包含每轮编辑后的多个不变量，不代表数十万个独立人工 GUI 场景。

接入回归检查六种语言、文本与光标在通知前同步、每次编辑一次回调、普通字符、选区、IME 预编辑/提交、剪贴板、只读/禁用保护、程序赋值、模式冲突、普通/代码往返配置恢复及历史清空。折叠不改原文，不增加历史；格式化至多形成一次历史事务。

焦点回归覆盖浅色/深色主题、CheckBox 三态、ToggleSwitch 开关态、普通/带内部文字/图标的轨道、显式边框、焦点色/样式/粗细、FocusBackColor alpha、按压、禁用、Loading 与失焦。普通 ToggleButton 保持整按钮焦点。

独立源码复核还找到并修复了折叠区域结束后的下一可见行行首被误判为隐藏位置、HTML 内联 white-space 区域空白被重缩进的问题；二者已纳入核心回归。定向 Python 反例的格式化前后 AST 一致。CSS URL 中带括号字符的原始内容也有保护回归。

XAML 的 Edit 别名、属性映射、输入规则优先顺序已经源码复核；TextBox 和 CodeEditor 均在长度规则后应用初始 Text，失败会记录加载错误。该真实 XmlLite 加载路径尚未执行，相关正向/拒绝用例已经加入 NativeReleaseSmoke。

## 复现入口

从源码根目录执行：

```sh
python3 Tests/CodeDocumentRegression/run.py --sanitize --disable-leak-detection --build-dir <core-build-dir>
ASAN_OPTIONS=detect_leaks=0 python3 -S Tests/CodeEditingIntegration/run.py --sanitize --build-dir <integration-build-dir>
ASAN_OPTIONS=detect_leaks=0 python3 -S Tests/FocusIndicatorRegression/run.py --sanitize
python3 Tests/CodeEditingIntegration/check_syntax.py --build-dir <syntax-build-dir>
```

在支持 LeakSanitizer 的普通宿主上，可去掉禁用泄漏检测的选项。便携夹具仅为测试提供系统声明/宿主替身；这些定义不进入生产工程。GCC 需要的 MSVC 整数拼写映射也只存在于测试命令中。

包内记录：

- Tests/CodeDocumentRegression/results/result.json、run.log、compile.log；JSON 包含对应生产核心、测试和 Demo 文件 SHA-256。
- Tests/CodeEditingIntegration/results/run.log、compile.log、syntax_results.json、package_checks.json。
- Tests/FocusIndicatorRegression/results/run.log。
- Tests/NativeReleaseSmoke/Main.cpp 中新增的代码编辑 XAML、格式化、历史与长度拒绝用例。

## 尚未执行

**未执行 VS2022 / MSBuild / Windows SDK 编译和链接，未运行 NativeReleaseSmoke，未进行真实 Windows GUI 验收。**

便携宿主的 DirectWrite factory / D2D target 为空或由记录渲染器替代，Windows 剪贴板和焦点注入使用替身。因此这些结果不验证真实字体测量、文字/折叠标记鼠标命中、Direct2D 最终像素、原生 IME 消息流、键盘焦点路由、多 DPI 或屏幕阅读器行为。Linux 的原生 wchar_t 宽度不同，测试显式构造 UTF-16 代理值，但不替代 Windows 原生环境。

在 Windows 上解压到新目录，打开 LumaSln.sln，Clean + Rebuild；运行 Tools/TestRelease.ps1 的既有构建矩阵和原生冒烟入口，再进入 LumaDemo 的 Input → Code 检查六份样例、中文输入/选区、滚动/折叠命中、格式化撤销、浅色/深色及 CheckBox / ToggleSwitch 焦点位置。新回归不替代这些尚未完成的验收。

格式化范围及语言限制见 [CODE_EDITING_V12022](CODE_EDITING_V12022.md)。本次没有声称具备编译执行、LSP、完整 AST 格式化或超大文件性能认证。
