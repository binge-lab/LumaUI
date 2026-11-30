# LumaSln v1.20.11 — 折叠面板与 FloatPanel 抽屉

基线：用户已提供的 LumaSln v1.20.10，2026-10-19。
本版新增原生 Collapse / CollapseItem；抽屉作为 FloatPanel 的新 Mode，不创建独立 Drawer 控件。

## 1. 参考设计与实现边界

参考用户指定的 Ant Design 官方组件页面：
- Collapse：https://ant.design/components/collapse-cn/
- Drawer：https://ant.design/components/drawer-cn/

采用其中的多项折叠、手风琴、嵌套、标题操作区、四边抽屉和遮罩交互。
本版是 LumaUI 的 C++/XAML/Direct2D 实现，不包含 React/DOM/CSS API。
XP 风格示例展示可展开的任务分组，不是对 Windows XP 原生主题皮肤的像素复刻。

## 2. Collapse 是真实的内容布局容器

```text
UIElement → FrameworkElement → Panel → Collapse
UIElement → FrameworkElement → Panel → CollapseItem
```

Collapse 管理多个 CollapseItem，垂直排布。CollapseItem 包含一个标题栏、可选静态图标、
可选标题 Extra 元素，以及任意多个内容控件。内容默认垂直排列；需要 Spacing、行列或复杂布局，
在 item 里放 StackPanel 或 Grid。没有每项 HWND，也不为面板复制另一套 Button/TextBox 等实现。

```xml
<Collapse Name="settingsPanels"
          ActiveKeys="general"
          Accordion="False"
          HeaderHeight="44"
          ContentPadding="16"
          ItemSpacing="6"
          AnimationEnabled="True"
          AnimationDuration="200">
    <CollapseItem Key="general" Header="基本设置" Icon="Settings">
        <StackPanel Spacing="12">
            <TextBox Name="projectName" Placeholder="项目名称" Height="38" />
            <CheckBox Text="自动保存" Height="32" />
        </StackPanel>
    </CollapseItem>
    <CollapseItem Key="advanced" Header="高级设置" Icon="Folder">
        <TextBlock Text="高级设置内容" TextWrapping="True" />
    </CollapseItem>
</Collapse>
```

不设置 Collapse/CollapseItem 的 Height，让展开高度参与父布局重排。未设置 Width 时沿用父布局
分配的宽度；父 Padding/子 Margin 由原有布局入口处理，ContentPadding 是折叠正文内部留白。
超高内容把整个 Collapse 放进 ScrollViewer；关闭 HorizontalScrollEnabled 可按视口宽度换行。

### 属性与状态

| 属性 | 默认值/作用 |
|---|---|
| Accordion | False；True 时最多展开一项，也允许全部关闭 |
| ActiveKeys | 用 `|` 分隔的 Key；空字符串关闭全部；ActiveKey 是 XAML 别名 |
| HeaderHeight | 44 DIP，范围 24～160 |
| ContentPadding | 16 DIP；支持 1/2/4 项 Thickness 写法 |
| ItemSpacing | 1 DIP |
| Bordered | True |
| Ghost | False；True 时透明、无边框 |
| Collapsible | Header / Icon / Disabled；group 可设置，item 可覆盖 |
| ExpandIconPlacement | Start / End，默认 Start |
| AnimationEnabled / AnimationDuration | True / 200 ms；时长 0 立即完成 |

CollapseItem 使用 Key、Header（Label 别名）、Icon、IsExpanded、ShowArrow、Collapsible。
Key 在同一组内必须非空、唯一，不能包含 `|`；不同嵌套组可各自管理 Key。
SetActiveKeys 会先验证全部输入；重复、未知 Key 或手风琴中一次设置多项均返回 false，不部分应用。
空分隔段被忽略。输出 ActiveKeys 以当前子控件顺序排列，不以调用参数顺序排序。
默认所有项收起；手风琴不会自行打开第一项，使用 ActiveKeys 明确指定。

Collapsible=Disabled 只禁止用户折叠操作，不自动禁用正文中的控件；程序仍可 SetExpanded。
Icon 模式只允许箭头操作；同时 ShowArrow=False 时没有可点击的折叠触发区。
标题静态 Icon 不另外创建命令。正文中的 Button/TextBox/Navigation 独立操作，不会触发折叠。

### 标题操作区

```xml
<CollapseItem Key="tools" Header="文件任务" Icon="Folder">
    <CollapseItem.Extra>
        <Button Name="refreshTasks" Text="刷新" Height="30" />
    </CollapseItem.Extra>
    <StackPanel Spacing="8">
        <Button Text="创建文件夹" Height="34" />
        <Button Text="打开文件夹" Height="34" />
    </StackPanel>
</CollapseItem>
```

Extra 必须只有一个根控件；多个按钮可用一个 StackPanel 包裹。占用标题右侧空间，过宽时约束在标题
可用宽度的一部分，不覆盖箭头。通过普通 Button::SetClickHandler 绑定，不会同时折叠正文。

### C++ 与回调

```cpp
panels.SetAccordion(true);
panels.SetActiveKeys(L"general");
panels.SetItemExpanded(L"general", false);

static void OnPanelsChanged(LUI::Collapse&,
                            const LKT::String& keys,
                            void* context)
{
    // keys contains the requested active states, not an animation completion event.
}

panels.SetChangeHandler(&OnPanelsChanged, context);
```

CollapseItem 另有 SetExpandedChangedHandler，签名为 `(CollapseItem&, bool, void*)`。
SetExpanded/ActiveKeys 表示立即提交的逻辑状态，ExpansionProgress 是动画显示进度。
AddItem 成功后归容器所有，失败调用者负责释放。动态操作推荐 AddItem 而不是继承的 Panel::AddChild。
回调允许调整状态，但不要同步 delete 发送者或其上级；需要销毁时通过 Dispatcher 延后执行。

### 输入、动画、保留状态

标题支持 Hover/Pressed、手形光标、Enter/Space、左右展开/收起、上下/Home/End 跳转兄弟标题。
Tab 跳过已收起正文。焦点正在正文时收起，返回该项标题；正文关联的 Popup 通过原有代号消息延后关闭。
高度和箭头旋转使用现有 Master Timer。再次反向操作从当前进度接续，不先跳到端点。
不可见时不逐帧请求整个窗口布局，完成时提交最终高度；稳定收起后不绘制正文。
正文对象、输入值和选择状态始终保留，不支持 destroy-on-hidden 或懒创建内容工厂。
无障碍子树按展开状态过滤，但没有新增专用 UIA ExpandCollapse provider。

## 3. FloatPanel 抽屉模式

```xml
<Window.FloatPanels>
    <FloatPanel Name="editorDrawer"
                Mode="Drawer"
                IsOpen="False"
                DrawerPlacement="Right"
                DrawerSize="400"
                DrawerDuration="240"
                DrawerMask="True"
                DrawerMaskClosable="True"
                DrawerKeyboard="True"
                DrawerClosable="True"
                Title="编辑项目"
                Padding="16"
                CornerRadius="0">
        <Grid Rows="*,Auto">
            <ScrollViewer Grid.Row="0" HorizontalScrollEnabled="False">
                <StackPanel Spacing="12">
                    <TextBlock Text="项目名称" />
                    <TextBox Name="drawerName" Height="38" />
                    <TextBox Name="drawerNotes" AcceptsReturn="True" Height="140" />
                </StackPanel>
            </ScrollViewer>
            <StackPanel Grid.Row="1" Orientation="Horizontal" Spacing="8" Height="44">
                <Button Name="drawerCancel" Text="取消" />
                <Button Name="drawerSave" Text="保存" Type="Primary" />
            </StackPanel>
        </Grid>
    </FloatPanel>
</Window.FloatPanels>
```

实际使用时将上述集合置于 Window 根下，与普通内容并列；其中按钮由应用代码绑定回调。
Header 内置关闭图标。正文扣除 48 DIP 标题栏、Padding 和边框空间。普通按钮自动测量宽度，
固定 footer 和 ScrollViewer 由已有 Grid 实现，不另维护一套表单布局。

### 位置与动画

`FloatPanelMode` 保留 Fixed、SnapEdges、Free，并追加 Drawer。
`FloatPanelDrawerPlacement` 的 Left / Right / Top / Bottom 为四个入口。

```cpp
panel.SetMode(LUI::FloatPanelMode::Drawer);
panel.SetDrawerPlacement(LUI::FloatPanelDrawerPlacement::Right);
panel.SetDrawerSize(400.0f);
panel.SetDrawerDuration(240);
panel.Open();
panel.Close();
```

**不要再同时指定 Width/Height，用 DrawerSize 控制滑入方向的深度**：
Left/Right 的 DrawerSize 是宽度，高度占满范围；Top/Bottom 是高度，宽度占满范围。
DrawerSize 默认 360 DIP；大于可用范围时截到可用尺寸。DrawerDuration 默认 220 ms，上限 5000；0 无动画。
Drawer 不使用 Anchor、Offset、SnapEdges 和 AutoHide，也不显示可拖动栏；Fixed/Free/Snap 的原功能保留。
不支持拉边调整抽屉深度；可在 C++ 中修改 DrawerSize。

滑入滑出过程中子控件随真实坐标重新排列，IME/命中/绘制使用同一坐标系，不缩放字体。
只重新 Arrange 抽屉子树，不逐帧重排主 Window；过渡内禁用正文交互，遮罩仍拦截背景。
打开中关闭、关闭中打开，都从当前动画位置接续。

### 遮罩、焦点和关闭

DrawerMask 默认为 True，颜色默认 #70000000，可设置 DrawerMaskColor。
DrawerMaskClosable 控制点击遮罩关闭；DrawerClosable 控制标题关闭图标；DrawerKeyboard 控制 Esc。
按下和松开必须是同一区域，跨区域释放取消。Popup 打开时 Esc 先交给 Popup，不同时关闭抽屉。

未依附目标的有遮罩抽屉限制键盘焦点在当前顶层抽屉内，打开后优先聚焦正文；关闭完成后尝试返回
原控件。原控件删除/不可见时不会使用悬空指针。关闭动画期间不把焦点提前交给遮罩后的页面。
普通浮层槽继续用于菜单/Popover；不创建新 HWND、线程或 Timer。
业务 Window 加速键仍由应用的原路由管理，不自动撤销全局快捷键注册。

```cpp
static void OnDrawerFinished(LUI::FloatPanel&, bool open, void* context)
{
    // Runs after opening/closing animation has reached its endpoint.
}
panel.SetAfterOpenChangedHandler(&OnDrawerFinished, context);
```

SetOpenChangedHandler 是逻辑开关通知；AfterOpenChangedHandler 是动画完成通知。
IsOpen 在调用 Close 时立即为 false，IsPresented 在关闭动画结束前仍为 true。
Close 不删除面板/内容；复开保留值。中断尚未完成的动画不会伪造被取消端点的完成回调。
Callbacks 中不应立即删除面板；Window 拥有 AddFloatPanel 成功后的对象。

### 依附与多层

设置 `PlacementTarget="targetPanel"`（或 SetPlacementTarget）后，抽屉和遮罩均限制在目标及其祖先
可视交集内，不阻拦目标外的页面操作，也不实施全 Window 焦点圈定。目标不可见时隐藏，不能回退到全窗口。
保持原附件约束：不依附另一 FloatPanel 内的元素，以避免循环定位。
未依附时范围是客户区内容（扣除自定义 Caption），不是整个屏幕。
多个 Drawer 是多个既有 FloatPanel，顶层盖住底层；第二层关闭后回到第一层。
本版多层是 overlay **不推移底层内容**，没有另加 Ant Design push 模式。

## 4. Demo 验收位置

- 左侧分类树 `Layout & containers → Collapse`，带 ControlCollapse 图标，主 Tab 双向同步。
- Collapse 页面：多项展开、文本框保留值、Extra 刷新按钮、展开全部/关闭全部/动画开关、手风琴、
  嵌套、禁止折叠、仅箭头触发、隐藏箭头、Ghost，以及 XP 任务组式按钮内容。
- `FloatPanel` 页面顶部 Drawer 区：Left/Right/Top/Bottom 打开同一个 mainDrawer；名字、邮箱、备注，
  ScrollViewer 正文和固定 Cancel/Save。Save 只进行本地邮箱校验并关闭，不联网提交。
- 抽屉 Advanced 里打开第二层 detailDrawer，检查遮罩和返回焦点；页面的 targetPanel 中开启 localDrawer，
  检查目标外仍可操作、目标内遮罩/边界。
- 原 Snap 三边自动收起、自由工具栏、多行输入右下角按钮都保留，可回归。
- 根展示页由 41 增到 42；已有页头/分类图标和树-Tab 同步不改。

## 5. 构建与资源

新核心文件：Collapse.h/.cpp、CollapseItem.h/.cpp、FloatPanelDrawer.cpp。
新 Demo 文件：CollapseDrawerDemo.h/.cpp。工程、filters、公共总头文件、XAML/属性解析均已登记。
磁盘 XAML、MainPackageInput/MainWindow.xaml 与密码 LumaDemo#2026 的 STORE ZipCrypto 包逐字节核对。
LumaDemo.rc 继续将资源 201/202/203 编进 EXE；启动默认资源布局，修改磁盘布局后必须重新打包和编译资源。

解压到新目录，使用根 LumaSln.sln：Clean Solution → Rebuild Solution → Release | x64。
静态 CRT /MT、/GS-、/sdl-、EXE /NXCOMPAT:NO 保留；无 STL、自定义模板、额外 HWND 或 Timer。

本次只进行了可携 C++ 测试、测试 SDK 宏/语法检查以及工程/资源检查。
未进行真正的 Windows SDK/MSBuild 编译链接、DirectWrite/Direct2D 像素验证、真实输入法与 UIA 读屏验收。
具体命令、数量、限制见 docs/VERIFICATION_V12011.md。
