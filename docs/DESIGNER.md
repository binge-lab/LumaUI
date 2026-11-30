# LumaDesigner v1.20.21 — 使用 LumaUI 实现设计器界面

当前基于 v1.20.20，修改的是现有 `LumaDesigner` 工程，不是另一个 Demo。

## FloatPanel 依附编辑（本版新增）

选中 FloatPanel，在属性区“浮层”分类双击 PlacementTarget，通过下拉列表选择实际控件；可选择未命名控件并自动写入唯一 Name。页面树中把 FloatPanel 拖到目标行中部也是设置依附，不是把它变成普通子节点。清空目标恢复全窗口范围。

所有权仍在 Window.FloatPanels；选中浮层时显示目标 Tab/Collapse 并用绿色虚线标记范围。完整操作、新建路径、保存与撤销说明见 [DESIGNER_PLACEMENT_V12021.md](DESIGNER_PLACEMENT_V12021.md)。

## 一、界面组成

| 区域 | 实际使用的 LumaUI 控件 |
|---|---|
| 顶部 | MenuBar + PopupMenu，七个菜单，不再创建原生 BUTTON 工具条 |
| 左侧控件工具箱 | DesignerTreeView : TreeView，六类、39个模板及 SVG 图标 |
| 中间设计画布 | DesignerSurface : Control，共用主 Window 的 Direct2D 绘制目标 |
| 中间下部 XAML | DesignerCodeEditor : Control，语法高亮、折叠、层级虚线和格式化 |
| 右上页面结构 | DesignerTreeView : TreeView，按实际 XAML 标签选图标 |
| 右下属性 | ListView 详情模式 + 分类吸顶标题 + TextBox/ComboBox 单元格编辑器 |
| 资源密码设置 | FloatPanel Dialog + TextBox + Button |
| 布局分隔 | 三个实际 Splitter、四条分隔线；不再用 MoveWindow 手算五区布局 |

原生打开/保存文件选择器、错误/未保存确认对话框保留系统实现。主 Window 本身仍通过 LumaUI 的 Win32 宿主创建；这不等于不使用 Win32。

## 二、菜单与快捷键

- 文件：新建、打开、保存、另存为、退出。
- 编辑：文本或文档对应的撤销/重做、剪切/复制/粘贴/全选、删除节点。
- 视图：显示/隐藏 XAML（F8）、恢复默认分区大小、全部折叠/展开源码。
- 布局：应用 XAML（Ctrl+Enter）、格式化（Ctrl+Shift+F）、节点上移/下移。
- 运行：独立运行预览（F5）、关闭预览。
- 资源：选择 ZIP、设置密码、清除资源包。
- 帮助：关于。

Alt/F10 进入菜单，Alt+F/E/V/L/R/A/H 对应顶层菜单。菜单项目显示图标和快捷键。文本框/源码编辑器的局部编辑命令优先；主菜单触发的复制/剪切等使用打开菜单前的编辑目标，不误操作菜单本身。

资源 ZIP 密码存放在本次 Designer 实例中，不写入 XAML；打开资源菜单中的密码对话框后点击“应用资源并预览”。无密码 ZIP 留空。主窗口之外的 F5 预览有独立输入路由，不拦截其键盘为 Designer 快捷键。

## 三、五区分割与源码显隐

外层横向 Splitter 分成 `工具箱 | 中央 | 检查区`；中央纵向 Splitter 是 `画布 / XAML`；检查区纵向 Splitter 是 `结构树 / 属性`。一共四条可拖动分隔线，复用框架的调整尺寸光标、最小尺寸及拖动逻辑。

可通过“视图 → XAML 编辑区”、F8 或 XAML 标题栏关闭图标隐藏源码区。隐藏后将源码 pane 从 Splitter 的可见子树中移出，中间画布填满剩余高度；不会销毁源码编辑器，因此文本、折叠、光标/选区、滚动和本地编辑历史保留。隐藏区域不接收命中和 Tab 焦点，计时注册同步解除。再次显示会恢复之前的高度。窗口变窄/变矮时仍按最小尺寸限制。

“视图 → 恢复默认分区大小”重置工具箱238、检查区330、XAML280、结构树275 DIP，其余区域自动填充。布局尺寸仅本次运行保留，没有新增磁盘工作区配置。

## 四、两棵树的图标和拖放

分类用分类图标；工具箱叶子和页面结构节点统一使用 `DesignerIcons` 映射到已有 `ControlButton / ControlTextBox / ControlGrid / ControlTabControl / ControlTabItem ...` SVG。资源集合、浮层集合等有专门映射；未知标签使用页面图标。没有添加外部图片或图标字体。

工具箱双击可插入选中容器，也可拖到画布。页面结构树支持行中部放为子项，上/下边缘放为相邻同级；悬停600ms展开折叠节点，靠近上下边缘滚动。候选 XML 和真实布局加载成功才提交。树内不会先重排再写源码，避免验证失败留下树/源码不一致。拖动过程中合法/非法落点使用选择框/插入线和可动态改变的捕获光标。

例如将按钮拖到第一个 `TabItem` 行中部，会移入该页并同步树、源文本、画布和历史。Canvas 继续允许坐标移动，Grid/StackPanel 等保持自身布局规则。普通拖动/尺寸编辑一次提交对应一次撤销。

## 五、属性与 XAML 编辑

双击属性值或 F2 开始编辑；布尔/枚举使用真实 ComboBox，其他使用 TextBox。Enter提交，Esc取消；选择枚举后提交。右键可编辑或恢复默认。常用属性目录、默认值提示、只读 Bounds、未列入目录的已有属性继续保留。异步投递的编辑命令带节点代次，切换节点后旧命令不修改新节点。

XAML 区保留原词法/折叠/格式化模型：元素、属性、值、注释及绑定不同颜色；源行号；六色嵌套虚线；按元素/注释/CDATA折叠；Ctrl+Shift+F格式化；复制/剪切/粘贴、撤销和 IME 路由。其右键菜单也使用 PopupMenu，不再是原生 HMENU。源码尚未应用时，画布保留旧有效布局并禁用可视编辑；Ctrl+Enter应用成功后再继续。

设计画布的临时名称、强制关闭的标题栏/FPS/毛玻璃等预览插桩不写回保存的源码。结构树选择折叠正文时，在设计副本中立即展开，不等待隐藏 Window 的动画重绘。F5仍从原始源码独立运行，用于真实交互/动画测试。

## 六、避免菜单被画布挡住

画布与 XAML 区都不再创建可见子 HWND。画布使用一个始终隐藏的 LumaUI Window 管理独立文档、主题和资源，再通过新 `Window::RenderPreview` 把其视觉树绘到 Designer 同一个目标内，菜单仍按主 Window 最后浮层绘制。没有借助截图或静态模拟图代替控件。

`RenderPreview` 仅接受隐藏窗口、有效目标和有效 clip，调用者负责 BeginDraw/EndDraw 和变换；它不 Clear 主目标、不显示隐藏 HWND，使用独立的绘制代次和局部裁剪范围。它不是任意 HWND 嵌入器。UIElement 新增可选的 `QueryCapturedCursor()`：默认 Auto 保留原有按下光标，只有 Designer 拖放工具显式返回动态的允许/禁止光标。

## 七、源码和构建

新增 `DesignerShell.h/.cpp`、`DesignerTreeView.h/.cpp`、`DesignerIcons.h/.cpp`；重构 App、Surface、CodeEditor、PropertyList、Main。旧手算 `DesignerWorkspace` 移入 `Tests/DesignerWorkspaceRegression/legacy` 仅供历史模型回归，已移出生产工程。

LumaUI 的最小配套变化：TreeView可派生及行命中/位置/滚动接口；UIElement捕获光标查询；Window隐藏视觉树绘制；RenderContext局部裁剪初始值。LumaKit、LumaDemo及其内嵌加密布局内容不变；Demo仍保留原来的版本标题。不能只替换 LumaDesigner.exe/源文件混用旧 LumaUI.lib。

解压至新目录，VS2022打开根 `LumaSln.sln`，Clean、Rebuild（Release|x64），设置 **LumaDesigner** 为启动项目。所有新增源文件均在项目及filters中。Release的 /MT、/GS-、/sdl-、/NXCOMPAT:NO 保持既有策略。

`Tests\DesignerRegression\run_windows.cmd` 使用真实SDK检查完整Designer实现；`Tools\TestRelease.ps1 -AllConfigurations` 构建和运行原生冒烟。生成脚本不等于这些Windows检查已运行。

## 八、验收及边界

建议实际Windows验证：四条分隔线反复拖动/窗口缩放；隐藏并恢复未保存的源码；菜单覆盖画布、编辑区、属性下拉；多屏DPI；中文输入法；工具箱拖入、结构树重挂接和撤销；属性写回与失败保持；保存重开；资源ZIP；F5独立预览。

本次Linux环境完成便携模型/布局/交互测试和完整实现单元的声明级检查，**未执行 Windows SDK/MSBuild编译链接或 Windows GUI验收**。设计器仍是单选编辑，不提供多选对齐、LSP/智能补全、业务回调代码生成。Dialog/Popover/Drawer等临时浮层在设计副本中隐藏，完整交互使用F5。内容动画在设计态不承诺实时播放。
