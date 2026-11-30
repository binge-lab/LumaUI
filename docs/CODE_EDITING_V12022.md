# v1.20.22：Edit 代码编辑与指示器焦点

本版基于 v1.20.21 完整工程。新增功能集成到现有 LumaUI、LumaDemo 和 Designer 属性系统，项目运行时代码保持 C++17、无 std/STL、无项目模板，不引入外部编辑器、解释器或进程。

## 1. 使用现有 TextBox / Edit

`LUI::Edit` 是 `LUI::TextBox` 的 C++ 别名；XAML 的 `<Edit>` 也创建 TextBox。默认语言为 PlainText，原有普通输入行为保持。设置 CodeLanguage 后进入代码模式：

```xml
<Edit Name="sourceEditor"
      Height="320"
      CodeLanguage="Cpp"
      CodeTabSize="4"
      ShowLineNumbers="True"
      CodeFolding="True"
      SyntaxHighlighting="True"
      Text="int main() {&#10;return 0;&#10;}"/>
```

同样可以将标签写成 `<TextBox>`。属性不区分大小写；C++ 可写 `Cpp`、`C++` 或 `Cxx`，JavaScript 可写 `JS`，Python 可写 `Py`。还支持 C、HTML、CSS、XML / XAML 和 PlainText。

```cpp
#include <LumaUI/LumaUI.h>

bool PrepareCode(LUI::TextBox& edit)
{
    if (!edit.SetCodeLanguage(LUI::CodeLanguage::Cpp))
        return false;
    edit.SetCodeTabSize(4);
    edit.SetShowLineNumbers(true);
    edit.SetCodeFolding(true);
    return edit.TrySetText(L"int main() {\nreturn 0;\n}");
}

bool FormatSource(LUI::TextBox& edit, LKT::String& error)
{
    return edit.FormatCode(error);
}
```

XAML 在输入模式、CodeLanguage 和 MaxLength 等规则之后应用初始 Text，避免属性顺序改变结果。初始文本被配置规则拒绝时会返回加载错误，而不会把空编辑器当作加载成功。

代码模式强制多行且不软换行，较长行可水平滚动；退出代码模式恢复进入前的多行和换行显示配置。代码模式不能与密码、数字、掩码或输入格式校验模式同时开启；直接开启冲突的普通输入模式会先退出代码模式，XAML 中同时指定冲突模式会报错。

## 2. 独立 CodeEditor

也可以直接使用面向代码的控件：

```xml
<CodeEditor Name="pythonEditor"
            Language="Python"
            FontFamily="Consolas"
            FontSize="14"
            TabSize="4"
            ShowLineNumbers="True"
            FoldingEnabled="True"
            SyntaxHighlighting="True"
            Height="320"
            Text="if True:&#10;  print('LumaUI')"/>
```

TextBox 代码模式与独立 CodeEditor 共用 CodeDocument 文档模型和 CodeEditor 自绘视图。TextBox 保留既有属性、文本通知和可扩展右键菜单；独立 CodeEditor 提供自己的 ChangedHandler。独立 CodeEditor 的程序化 SetText 开始一个新文档且不触发 ChangedHandler；实际编辑会触发通知。TextBox 的程序化赋值沿用其原有文本通知约定。

## 3. 六种语言

| 语言 | 高亮与折叠的主要范围 | 格式化中的保护范围 |
|---|---|---|
| C | 关键字、类型、数值、字符串、注释、预处理；多行结构 | 字符串、注释、宏和反斜杠续行 |
| C++ | C 范围及 C++ 关键字、原始字符串；括号结构 | 原始字符串正文、预处理与续行 |
| JavaScript | 关键字、数值、字符串、模板字符串、正则；结构块 | 字面量、模板插值和原有语句换行，保留 ASI 相关行结构 |
| HTML | 标签、属性、实体、注释、内嵌 script / style；元素结构 | 混合正文、raw text、pre / textarea / title、xml:space、含 white-space 的内联样式子树 |
| CSS | 选择器、属性、颜色数值、字符串、注释；规则块 | 字符串、注释和 URL 原始内容 |
| Python | 关键字、数值、普通 / 三引号 / f 字符串、注释；缩进块 | 字符串正文、续行和逻辑块嵌套 |

此外保留 XML / XAML 词法支持。高亮和折叠依据词法结构；它们不是编译器或完整语义诊断。JavaScript 模板插值在本版整体视为受保护的字符串区域，没有为每个内嵌表达式分别着色。

## 4. 操作

| 操作 | 入口 |
|---|---|
| 格式化 | Ctrl+Shift+F、右键菜单、Demo 的 Format 按钮、FormatCode / Format |
| 单块折叠 | 点击行号旁的折叠标记，或 ToggleCodeFold / ToggleFold |
| 全部折叠 / 展开 | 右键菜单、Demo 按钮、FoldAllCode / FoldAll |
| 缩进 / 反缩进 | Tab / Shift+Tab |
| 自动缩进换行 | Enter |
| 撤销 / 重做 | Ctrl+Z / Ctrl+Y，或 Ctrl+Shift+Z |
| 复制 / 剪切 / 粘贴 / 全选 | 标准 Ctrl+C / X / V / A |
| 在控件之间移动焦点 | Ctrl+Tab / Ctrl+Shift+Tab；只读编辑器也接受 Tab 导航 |

折叠只改变可见行映射，原始文本、复制内容和保存内容仍为完整源码；折叠操作不增加撤销记录。程序化选区或编辑会展开需要显示的位置。光标位于折叠区域之后的下一可见行行首时，折叠不会将其误移到上一块。

代码编辑支持 Unicode 选区、显式 UTF-16 代理对边界、IME 预编辑/提交和滚动。只读与禁用状态拦截用户修改；程序化文本赋值仍可用于初始化或展示。代码模式不提供普通 TextBox 的建议下拉。

## 5. 格式化范围

本版的内置格式化是**保留行结构的词法重缩进**：按结构调整可安全处理的行首空白，默认每层四空格，保留所有现有换行及非前导空白内容。它不会拆分或合并语句、统一运算符空格、重排 import、补分号或实现 clang-format / Prettier / Black 的完整风格规则。

格式化是一次可撤销修改。内容已经符合规则或属于保护区时，成功但不修改文本，也不增加撤销记录。发现未闭合结构、字符串、注释或无法安全判断的 Python 缩进时会失败，返回错误并保留原文与历史。可读取 TextBox::CodeFormatError 或 CodeEditor::LastFormatError；Demo 状态行也显示快捷键及菜单触发的错误。

HTML 会保护已识别的正文和预格式化区域，script / style 的正文虽可高亮，但格式化时保留原样。格式化器不加载外部样式表，不能推断 CSS class 或外部继承的 white-space 语义；依赖这些空白行为的 HTML 应保持原文，不应将本功能视为任意 HTML 的浏览器渲染等价变换。

Python 源码的 Tab 以八列规则分析；输出缩进宽度由 TabSize 决定，并保持逻辑块嵌套。

## 6. C++ / 属性接口

| 功能 | TextBox / Edit | 独立 CodeEditor |
|---|---|---|
| 语言 | SetCodeLanguage / Language；CodeLanguage 属性 | SetLanguage / Language；Language 或 CodeLanguage 属性 |
| 缩进 | SetCodeTabSize / CodeTabSize | SetTabSize / TabSize；TabSize 或 CodeTabSize 属性 |
| 行号 | SetShowLineNumbers / ShowLineNumbers | 同名 |
| 折叠开关 | SetCodeFolding / CodeFolding | SetFoldingEnabled / FoldingEnabled；也接受 CodeFolding 属性 |
| 高亮开关 | SetSyntaxHighlighting / SyntaxHighlighting | 同名 |
| 格式化 | FormatCode(error) / CodeFormatError | Format(error) / LastFormatError |
| 折叠操作 | FoldAllCode(bool)、ToggleCodeFold(int line) | FoldAll(bool)、ToggleFold(int line) |
| 文档只读查询 | CodeModel()，普通模式为 null | Model() |
| 文本 | Text、SetText、TrySetText | Text、SetText，返回成功状态 |
| 编辑与历史 | 沿用 Select / InsertText / Copy / Cut / Paste / Undo / Redo | Select(first,last)、InsertText、Copy(cut)、Paste、Undo / Redo |

CodeEditor::Select 的两个参数是文档起止偏移，第二个参数不是选区长度；负的结束偏移表示文档末尾。CodeDocument 的行号和折叠 API 使用从零开始的物理行索引。Windows 中偏移和长度以 UTF-16 代码单元计。

代码模式与普通模式之间切换会清空双方撤销历史，避免再次进入代码模式时恢复过期文本；切换不同代码语言则保留文本与历史。格式化、折叠等命令不会执行源码。

TabSize 范围为 1–16，默认 4。文档硬上限为 4,194,304 个字符单位；MaxLength 正值可进一步降低限制。降低 MaxLength 不会静默截断已载入的源码，后续编辑仍可缩短超限内容。历史最多保留 64 个快照（含当前状态，即最多 63 步撤销），总快照预算为 16,777,216 个字符单位。

每次编辑后模型会重建词法结构；大小上限不代表超大文件的实时性能保证。普通文本模式继续使用原有 TextBox 实现。

## 7. CheckBox / ToggleSwitch 焦点

CheckBox 的焦点边框绘制在 20×20 的复选指示器上；ToggleSwitch 绘制在开关轨道上，普通轨道为 44×24，含内部文字或图标的轨道为 58×24。焦点范围不随控件右侧标签长度扩大。

主题焦点色、显式边框样式和粗细继续生效。FocusBackColor 只填充对应指示器 / 轨道；Back 的 ARGB alpha 不影响文字、图标或边框。失焦、禁用和 Loading 状态不残留焦点边框。普通 ToggleButton 仍遵循按钮形态的整按钮焦点。

此次修复针对 Button 自定义焦点绘制路径；没有增加第二套焦点框，也没有把普通标签算入指示器区域。

## 8. Demo 与工程

打开根目录 LumaSln.sln，完整 Clean + Rebuild，设置 LumaDemo 为启动项目，进入 **Input → Code**。

语言选择保留当前源码；点击 **Load sample** 才会替换为该语言示例。页面包含格式化、全部折叠/展开、撤销/重做、物理/可见行数与错误状态，并有长标签 CheckBox / ToggleSwitch 供键盘焦点检查。磁盘 XAML 与加密 MainWindowPackage.zip 已同步。

LumaUI.vcxproj 与 filters 已包含 CodeDocument、CodeEditor、Edit.h；LumaDemo 工程已包含 CodeEditingDemo。Designer 工具箱新增 CodeEditor，并暴露 TextBox / Edit / CodeEditor 的代码属性。原有 Designer 专用 XAML 编辑器继续保留。

视图沿用 Direct2D / DirectWrite 和现有 Window 输入路由，不创建系统 Edit HWND。光标和滚动动画使用既有 Application Master Timer，不增加计时器。

实际执行的回归、源码编译检查和未执行的 Windows 项目见 [VERIFICATION_V12022](VERIFICATION_V12022.md)。本包不附未经原生构建验证的 EXE / LIB。
