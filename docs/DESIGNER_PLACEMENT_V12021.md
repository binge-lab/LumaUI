# LumaDesigner v1.20.21 — FloatPanel 依附父控件

基线：v1.20.20。只修订 Designer 的依附编辑能力与配套测试，不修改 LumaUI/LumaKit/示例应用运行时实现。

## 这次补齐的缺口

FloatPanel 运行时已有 PlacementTarget 属性；上一版 Designer 属性目录虽然列出了它，
但只提供自由文本输入，没有实际目标选择、未命名控件的稳定 Name 分配、创建/树拖放时的依附路径。
选中浮层时也不会自动显示目标所在的非当前 Tab 页。

FloatPanel 仍由 `Window.FloatPanels` 持有。这里的“父控件”是依附范围，不是视觉树 Parent。
`PlacementTarget` 限制活动范围；`AnchorTarget` 是 Popover 的弹出锚点，二者不要混淆。

## 方式一：在属性列表选择

1. 在页面结构树选择 `Window.FloatPanels` 下的 FloatPanel。
2. 在右下“浮层”分组双击 `PlacementTarget` 的值，或选中后按 F2。
3. 从 LumaUI ComboBox 下拉列表选择依附控件，条目显示 Name、类型和可用的 Header。
4. 未命名的可用控件也在列表中。选中后为其写入不重复的真实 Name，并把该 Name 写入 PlacementTarget。
   这两个变更在同一个候选文档事务中完成，一次撤销同时恢复。
5. 选择“（不依附，使用整个 Window）”解除依附；右键恢复默认也会清除该引用。

打开下拉框不自动修改引用。已有缺失名称/表达式会显示“保留原引用”，不会擅自改成第一项。
若更换一个已有表达式引用，会先确认。编辑器的延后命令仍带代次，切换选中节点后旧选择不修改新节点。
`依附状态` 是源文档中目标能否解析的状态，不是目标当前是否在屏幕可见的性能状态。

## 方式二：结构树拖放

将一个 FloatPanel 节点拖到主页面目标控件行的**中部**并松开，操作含义为“依附到该控件”，
不是把 FloatPanel XML 插入目标标签内部。树中浮层旁会显示 `→ 目标Name`，它仍位于 Window.FloatPanels。
拖到 Window 根行中部可解除依附。在浮层集合内拖到另一个 FloatPanel 行的上/下沿，仍是同级顺序调整。
普通 Button 等控件的树内拖动继续是真正的父子重挂接。

从现有 FloatPanel 树节点拖到画布中的可用主页面控件，也可以更改依附。

## 新建时指定目标

先在结构树选中目标控件，再双击工具箱中的 FloatPanel，新面板自动依附选中目标。
或者从工具箱把 FloatPanel 拖到画布上的主页面控件，使用实际命中的控件作为依附范围。
在 Window 根选中状态创建，或落在没有命中控件的画布空白处，则创建全窗口浮层。
不可用目标不进行错误重挂接，已有文档不变。

## 有效范围和预览

可选择主页面中实际的 UIElement，包括 TextBox、Border、Grid、TabItem、普通按钮等。
Window 本身不作为可命名 UIElement；“整个 Window”通过清空引用实现。
资源、模板、动画声明、Badge、FloatPanel 自身、其他 FloatPanel 以及浮层中的子控件均不能作为目标。
这与现有 `Window::PlacementTargetViewport` 的限制一致，并避免浮层之间形成循环依附。

选中 FloatPanel 或它的子控件时，设计副本会显示目标所在 TabItem，并展开其 Collapse 祖先，
不会把这些临时展开状态写回保存文档。选中 FloatPanel 时用绿色虚线标识实际依附范围。
任意 ScrollViewer 的滚动位置不在本次变更中自动修改。

依附后已有运行时规则保持：
- Fixed：按依附区域的 Anchor、EdgeMargin、Offset 定位，不允许交互拖动。
- Free：仅在依附区域内自由拖动，越界被限制。
- SnapEdges：吸附边和自动收入边缘以依附区域为准。
- 还会受到祖先可视区域的裁剪。目标隐藏、离开当前页或销毁时不退回整个 Window。

属性列表现在同时列出 EdgeMargin、OffsetX、OffsetY、ShowDragHandle、SnapEdges、AutoHide，便于配置。
设计画布仍用于选中/拖放编辑，不把真实子控件输入传给设计文档。
**F5 运行预览**才是测试 Free/SnapEdges 拖动及自动收入的入口；本次没有改变既有画布拖动语义。

## XAML 示例

```xml
<Window Title="Scoped tools" Width="900" Height="560">
  <Grid Padding="24">
    <TextBox Name="editor" AcceptsReturn="True" Padding="12,12,12,72" />
  </Grid>
  <Window.FloatPanels>
    <FloatPanel Name="tools" PlacementTarget="editor"
                Mode="Free" Anchor="BottomRight"
                EdgeMargin="8" Width="250" Height="80" Padding="6"
                Title="仅在输入框内拖动">
      <Button Text="操作" Height="32" />
    </FloatPanel>
  </Window.FloatPanels>
</Window>
```

## DesignerSample.xaml

现有样例保留原来的布局/树拖放演示，新增第三个页签“浮层依附”，默认显示该页：
- `editorTools` 通过 PlacementTarget 依附 `floatEditor`，固定在多行输入框右下角；
- `dragTools` 通过 PlacementTarget 依附 `dragRegion`，Free 模式，在 F5 中拖动标题栏验证边界；
- 示例按钮只展示布局和控件交互，没有生成保存、发送等业务处理函数。

可将 `dragTools` 在树中拖到 `editorRegion` 或 `floatEditor`，观察引用、虚线和画布位置变化，
再撤销、保存、重新打开文件验证。把目标重命名时，已有 Rename 逻辑同步更新 PlacementTarget；
删除目标则保留未解析名称，不静默把浮层变为全窗口，之后可重新选取。

## 构建与边界

新增 DesignerPlacementTargets.h/.cpp 已加入 LumaDesigner.vcxproj/filters 和原生冒烟工程。
完整包是基于 v1.20.20 的小范围修订；框架和 LumaDemo 的生产代码、布局及内嵌资源不改。
VS2022 打开根 LumaSln.sln，Clean + Rebuild，设置 LumaDesigner 为启动项目。
保持 Release /MT /GS- /sdl- /NXCOMPAT:NO 策略。

便携测试不等于 Windows 验收。本次未执行 Windows SDK/MSBuild 编译链接、真实图形界面、多屏 DPI 或真实鼠标拖放。
验证范围见 VERIFICATION_V12021.md。
