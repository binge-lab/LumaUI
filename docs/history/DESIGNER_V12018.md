# LumaDesigner v1.20.18 — 可视化拖放与分类属性编辑

这是对根解决方案 **LumaDesigner 工程**的升级，不是独立 Demo、另一个设计器或静态示意图。
左侧为分类控件工具箱，中间嵌入真实 LumaUI Window 作为设计画布，右上为页面结构树，右下为分组属性列表。
源码编辑区位于画布下方，可以隐藏。拖放和属性修改会回写当前 XAML，保存后可重新打开。

## 运行

使用 VS2022/v143/Windows SDK 打开根 `LumaSln.sln`，重新生成，再把 **LumaDesigner** 设为启动项目。
输出：`LumaDesigner/.bin/<Platform>/<Configuration>/LumaDesigner.exe`。
`DesignerSample.xaml` 由 PostBuildEvent 自动复制到 EXE 目录。启动读取它，不依赖当前工作目录。
不必运行 LumaDemo 才能使用本功能。

本版源码已做便携测试和使用真实项目头文件的语法检查，但尚未运行 Windows SDK/MSBuild、真实窗口拖放及图形验收。原生验收入口见后文；不将便携测试称为 Windows 验收。

## 界面

- 顶部：新建、打开、保存、另存为、应用源码、运行预览、撤销、重做、删除、上移、下移、资源包、清除资源、源码区开关。
- 左侧：39 种控件模板，按布局容器、文本与按钮、输入与选择、数据展示、导航与复合、浮层六类展开。
- 中央：源 Window 的实际尺寸设计画布；大于可用区域时有画布滚动条。背景、主题、文本、布局由真正的 LumaUI 控件绘制。
- 右上：源码节点结构树，包含资源、属性元素和非 UI 数据节点，不把虚拟列表的数据行当成一百万个设计控件。
- 右下：按标识、窗口、尺寸与位置、布局、外观、内容、数据、按钮、交互、标签页、折叠、导航、浮层、其他已设属性分组。
- 下方：可编辑 XAML 与错误/操作状态。左右栏边界和画布/源码边界可拖动。

## 插入控件

从左侧拖一个控件到画布。绿框表示可接收的父容器；有顺序的布局额外显示插入位置。禁止符号表示无合法落点，释放不修改文档。
也可以先选中结构树中的容器，再双击工具箱控件：在该容器或其最近可接收祖先内添加。
新控件自动分配不重复的 Name，如 Button1、Button2。

落点遵守父布局，不把所有位置强行改成绝对坐标：

| 父布局 | 插入和移动规则 |
|---|---|
| Canvas | 写入 Canvas.Left/Canvas.Top，按4 DIP网格取整；直接拖动现有控件也只在 Canvas 中改变这两个属性 |
| Grid / SplitterPanel | 根据实际列宽、行高及 Padding 判断 Grid.Row/Grid.Column |
| StackPanel / WrapPanel 等顺序布局 | 按命中子项的前后位置插入，容器继续决定实际排列；不能像 Canvas 那样随意改绝对坐标 |
| TabControl | 仅接收 TabItem；普通控件应插到 TabItem 内 |
| Collapse | 仅接收 CollapseItem |
| Splitter | 仅接收 SplitterPanel |
| ScrollViewer / Window | 只保留一个普通可视内容元素 |
| RadioGroup | 只接收 RadioButton |
| FloatPanel 工具箱项 | 自动写入 Window.FloatPanels（没有则建立），不挤占 Window 的普通内容 |

从右侧结构树把节点拖到画布，可以移动现有控件到合法容器。自身及子孙不能成为自己的父容器。
“上移/下移”在同一父容器内调整源码顺序；在 Canvas 中通常也改变同级绘制顺序，不是改变 Canvas.Top。
不允许直接删除 Window 的根内容布局；需要替换根布局时编辑源码。

## 选择、尺寸和设计态隔离

单击画布控件显示蓝色边框；结构树和属性列表同步选中。使用右下角小方块调整 Width/Height，最小8 DIP。
拖动期间显示轮廓，松开后一次提交并重新构建设计画面；不是持续移动真正的业务控件。Esc 或捕获丢失取消本次手势。
Grid、StackPanel 内可以设置尺寸，但最终位置和裁剪仍由父布局决定。

设计画布拦截点击和文本键入，防止选中 Button 时顺便执行它的业务动作。要操作真实输入、菜单和内建交互，按 **F5** 打开独立运行预览。
从结构树选择未选 Tab 的子控件，会在设计预览中切换到对应页；选择 Collapse 正文会在预览中展开祖先。这些便于编辑的临时变化不写回 ActiveKeys/SelectedIndex。
编辑模式暂时禁用根窗口的自定义标题栏、FPS、毛玻璃，并关闭 Drawer/Popover/Dialog 等临时浮层，避免阻挡编辑器。
运行预览使用未插入设计信息的源 XAML，恢复源文件配置。

## 分类属性编辑

双击右下列表的**值**列或按 F2 编辑。布尔/枚举使用下拉框，文本/数值使用输入框。
Enter 或 Tab 提交，Esc 取消；离开单元格会请求提交。切换选中节点或滚动列表时会取消尚未提交的单元格编辑，建议先按 Enter。
右键“恢复默认”删除该显式 XAML 属性；不把默认值伪装成已经写入的属性。

当前提供71个常用属性描述。其他已存在的属性保留在“其他已设属性”中，可按原始属性值修改。
类型与实际 Bounds 是只读行。属性列表展示源码显式值或目录提示的默认值，**不是经过 Style/绑定求值后的全部运行时属性反射**。

- Width/Height/ItemWidth/ItemHeight 的 Auto 会删除属性，以回到布局自动测量。
- 颜色可输入 #RRGGBB / #AARRGGBB 或 StaticResource 引用；没有另造颜色选择器。
- Margin/Padding 检查1、2、4个数值；Grid行列索引、Span、Opacity等有基本检查。
- Window 的设计画布尺寸限1～8192整数DIP；普通数值编辑也有有限范围，防止误输入生成巨大窗口。
- 输入无效值或不支持属性：保留旧布局和旧源文，在提示/状态栏报告，不提交半个修改。
- 改写 Binding/StaticResource 表达式前询问；修改 Name 会更新常见 ElementName、TargetName、PlacementTarget、AnchorTarget 引用。
- 不把字符串中的任意同名字词当成引用替换。复杂自定义表达式需在源码中修改，严格加载会报告无法解析的引用。

## 源码、撤销和保存

XAML 是唯一保存依据。DesignerMarkup 记录元素和属性的原始文本区间，单个属性修改不序列化整棵 XML；资源、绑定、注释及未涉及的未知属性保留。
插入/移动的节点会产生新的局部缩进，但不会重写整个文档。预览用的临时 Name 不进入保存文件。

鼠标插入、属性修改、Canvas移动/尺寸提交、节点移动/删除、应用源码均形成一次历史事务。
最多64个已接受快照、合计32MiB源文本；超过容量从最早记录移除，不无限占用内存。
Ctrl+Z撤销，Ctrl+Y/Ctrl+Shift+Z重做；分支编辑会清空旧的redo分支。
**源码/属性输入框自身获得焦点时保留原生文字编辑快捷键。** 要撤销已提交的布局操作，点击工具栏撤销，或把焦点放到画布/树。

手工改源码后画布保持上一个有效布局并标记“源码待应用”，暂停拖放和属性写回。
Ctrl+Enter/“应用源码”执行整个 XML 预检、词法模型构建和真实 XAML 加载；成功才替换旧布局并进入历史，失败保留旧画面。
XML语法错误可定位行/列；运行时属性/资源错误保留详细文字，但未必都有准确列号。

保存/另存为支持UTF-8；原有同目录临时文件完整写入后替换流程保留。未保存改动以标题星号提示。
保存可以保存尚未应用的源码，状态栏会明确提示，不会声称它已通过运行时验证。
关闭/新建/打开时询问是否保存，取消或保存失败不会继续丢弃修改。不提供崩溃自动恢复。

## 快捷键

| 操作 | 键 |
|---|---|
| 新建/打开/保存/另存为 | Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+Shift+S |
| 应用源码 | Ctrl+Enter |
| 独立交互预览 | F5 |
| 布局撤销/重做 | Ctrl+Z / Ctrl+Y、Ctrl+Shift+Z（文字编辑框内保留编辑框语义） |
| 删除设计节点 | Delete（焦点在非文本编辑区域） |
| 同父顺序调整 | Alt+Up / Alt+Down |
| 属性编辑/提交/取消 | F2或双击值 / Enter / Esc |
| 取消拖动 | Esc |

## 资源和业务数据

保留资源ZIP选择及密码字段。指定后“应用源码”或F5；清除资源不会把密码写入保存的XAML。
相对图片按当前XAML文件所在目录解析。资源ZIP自身仍使用基线的 STORE/ZipCrypto 能力；不是任意压缩格式转换器。
LumaDemo.exe 中的 RCDATA ID 不自动存在于 LumaDesigner.exe；预览它的布局需要选取匹配资源包，不能跨EXE猜ID。

设计器不执行业务 C++ 回调、不生成事件代码、不注入真实业务数据源。DataGrid 工具箱模板只有列，运行时行由应用连接数据源。
TreeViewItem、NavigationItem 等数据节点保留在源码树，支持已有属性编辑，但不是各自独立的可拖动 UIElement。
FloatPanel Fixed/Free/Snap可显示；Drawer/Popover/Dialog 在独立运行预览检查。没有浮层专用页面、缩放倍率、多选对齐、控件复制粘贴或响应式断点编辑。

## 代码组织

| 文件 | 职责 |
|---|---|
| Main.cpp | 既有工程入口、消息循环和局部快捷键 |
| DesignerApp.h/.cpp | 工具箱、源码树、命令、文件/预览流程、提交事务 |
| DesignerSurface.h/.cpp | 嵌入真实LumaUI画布、选择、拖放命中、Canvas/尺寸手势 |
| DesignerPropertyList.h/.cpp | 原生ListView分类、单元格编辑和基础校验 |
| DesignerCatalog.h/.cpp | 39个模板、71项属性描述、父容器规则 |
| DesignerMarkup.h/.cpp | 保留原始源码的XML区间模型和修改 |
| DesignerHistory.h/.cpp | 有界撤销重做 |
| DesignerDocument.h/.cpp | 原有原子UTF-8文件读写，未重写 |

工具箱/属性/源码窗口继续使用原工程已有的 Win32/Comctl32 壳，设计内容由 LumaUI/Direct2D 实际绘制。
所有UI在同一线程；不新增计时器、不引入std/STL/自定义模板。Release构建选项不变。

## 验收

已执行的便携结果见 VERIFICATION_V12018.md，不能用它替代 Windows 验收。

真实SDK语法检查（VS2022 Native Tools）：

```bat
Tests\DesignerRegression\run_windows.cmd
```

四配置构建+原生冒烟：

```powershell
powershell -ExecutionPolicy Bypass -File .\Tools\TestRelease.ps1 -AllConfigurations
```

NativeReleaseSmoke 新增39种模板的真实严格 XAML 加载、真实 child Window、匿名节点映射和失败保留旧画布检查；本环境没有运行。
人工至少验证：工具箱拖入Canvas/Grid/StackPanel；结构树重新归属；右下属性修改和非法值回滚；撤销重做；另存为重新打开；中英文输入与剪贴板；100/150/200% DPI；窗口大小改变与滚动；资源缺失时旧画面保留；F5预览内快捷键不被设计器截获。
