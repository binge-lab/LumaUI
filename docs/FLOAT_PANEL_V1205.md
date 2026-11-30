# LumaSln v1.20.5 — FloatPanel 通用悬浮容器

基线：v1.20.4 Readable（2026-10-15）。本版移除独立 FloatButton，将原先飞出内容的用途改为公开、通用的 FloatPanel。它继承 Panel，不继承 Button，不自动生成业务按钮，也不持有硬编码的菜单项集合。

## 1. 结构与定位

```text
UIElement → FrameworkElement → Panel → FloatPanel
```

FloatPanel 是 Window 内的无 HWND 悬浮内容根。Window 为它维护独立的持久悬浮层：普通内容 → FloatPanels → Caption → ModalDialog → 临时 Popup → FPS 信息。Modal 打开时输入仍受 Modal 限制，浮层不能穿透操作模态内容。

FloatPanel 不占用现有的单个 Popup 内容槽。因此可以先显示带 Navigation 的悬浮面板，再让 Navigation 弹出子菜单；面板内 TextBox 的默认右键菜单、ComboBox 下拉和 Popover 也仍使用原来的临时 Popup 槽。不能由此推导出框架支持无限多个同时打开的通用 Popup，旧 Popup 层本身仍是单槽。

多个 FloatPanel 可并存；点击其中一个及其子控件会把该面板提升到悬浮层前端。命中只在实际面板矩形/裁剪范围内进行，面板之外仍能操作原页面。内容树和悬浮树的 FindName、Tab 焦点遍历、FPS 树统计和 UIA 根枚举均已接入。

所有位置、Padding、Spacing、尺寸及回调坐标使用 DIP。定位范围是宿主 Window 的客户区内容区域，扣除自定义 Caption，不是整个桌面，不能跨 HWND 拖出。

## 2. 三种位置模式

| Mode | 说明 |
|---|---|
| Fixed | 固定锚点/坐标，不响应拖动；Window 大小变化后按锚点重新定位。 |
| SnapEdges | 拖动过程中自由移动；松开后吸附到距离最近的允许边，保持沿该边的位置。 |
| Free | 可拖到 Window 内容区域任意位置；松开后保持当前位置，不自动吸边。 |

默认 `Mode="Fixed"`。`SnapEdges` 默认允许左、右、下三边，本版并未把三边写死；也可以指定 Top 或 All。

```xml
<FloatPanel Mode="SnapEdges" SnapEdges="Left|Right|Bottom" />
<FloatPanel Mode="SnapEdges" SnapEdges="Left|Right|Top" />
<FloatPanel Mode="SnapEdges" SnapEdges="All" />
```

`SnapEdges="None"` 不选边；在 SnapEdges 模式下表现为不吸附。当前没有“仅在靠近边缘 N 像素内才吸附”的阈值：SnapEdges 模式每次松开都会选择最近的允许边，Free 才是完全不吸附模式。

支持九种 Anchor：`TopLeft / Top / TopRight / Left / Center / Right / BottomLeft / Bottom / BottomRight`，默认 BottomRight。

`OffsetX/OffsetY` 在右/下锚点表示向内偏移，在居中轴表示相对中心的偏移。TopLeft 的偏移是相对内容区左上角的坐标；最终位置始终限制在 EdgeMargin 之后的可用范围。默认 `EdgeMargin=12`，设置为 0 可贴住客户区内容边缘。

Window 缩放时：固定模式重新解算锚点；自由模式保留已提交的 DIP 坐标并约束边界；吸边模式保留已选边和沿边位置比例。窗口小于面板时限制面板尺寸，可能裁剪子内容；内容需要完整可访问时在面板内部放 ScrollViewer。

## 3. 正确的 XAML 宿主方式

使用根 Window 的专用集合 `Window.FloatPanels`，不要为了悬浮而把一个覆盖全窗的普通 Panel 塞进根 Grid。

```xml
<Window Title="FloatPanel sample" Width="1100" Height="720" Theme="Dark">
    <Grid>
        <TextBlock Text="Normal page content" Margin="24" />
    </Grid>

    <Window.FloatPanels>
        <FloatPanel Name="tools"
                    Mode="Free" Anchor="Center"
                    Title="Drag here"
                    Width="380" Height="176"
                    Padding="12" Spacing="10"
                    EdgeMargin="8">
            <StackPanel Orientation="Horizontal" Spacing="8" Height="36">
                <Button Name="saveButton" Text="Save" Icon="Check" Width="108" />
                <Button Name="searchButton" Text="Search" Icon="Search" Width="108" />
                <Button Name="closeTools" Text="Close" Icon="Close" Width="108" />
            </StackPanel>
            <TextBox Name="query" Placeholder="Search text" Height="38" AllowClear="True" />
            <TextBlock Text="Buttons and input keep their normal behavior." FontSize="12" Height="22" />
        </FloatPanel>
    </Window.FloatPanels>
</Window>
```

一个 Window 至多声明一次 Window.FloatPanels，但集合中可放多个 FloatPanel。集合内不接受普通 Button、Navigation 等裸元素；先放入某个 FloatPanel 内。普通内容根仍然只有一个。

XAML 类型解析也能构造普通树中的 FloatPanel，但三种 Window 定位模式针对 Window.FloatPanels / AddFloatPanel 托管的面板；嵌套到普通布局中不自动重挂到悬浮层。

### 单按钮复用为原悬浮按钮

```xml
<Window.FloatPanels>
    <FloatPanel Name="floatingAction"
                Mode="Fixed" Anchor="BottomRight" EdgeMargin="24"
                Width="52" Height="52" Padding="0"
                Back="#00000000" BorderThickness="0" CornerRadius="0"
                ShowDragHandle="False">
        <Button Name="action" Icon="Plus" Shape="Circle" Type="Primary"
                Width="52" Height="52" />
    </FloatPanel>
</Window.FloatPanels>
```

这只是 FloatPanel + 普通 Button，不存在隐藏的 FloatButton 兼容对象。按钮事件可调用另一个面板的 Toggle()，也可执行任意业务动作。

### 漂浮 Navigation

```xml
<Window.FloatPanels>
    <FloatPanel Name="floatingNavigation"
                Mode="SnapEdges" SnapEdges="Left|Right|Bottom" Anchor="Right"
                Title="Navigation" Width="108" Height="240"
                Padding="10" EdgeMargin="12">
        <Navigation Name="navigation" Mode="Inline"
                    Collapsed="True" CollapsedWidth="86" Height="190">
            <NavigationItem Key="home" Label="Home" Icon="Home" />
            <NavigationSubMenu Key="files" Label="Files" Icon="Folder">
                <NavigationItem Key="documents" Label="Documents" Icon="File" />
                <NavigationItem Key="images" Label="Images" Icon="Eye" />
            </NavigationSubMenu>
        </Navigation>
    </FloatPanel>
</Window.FloatPanels>
```

收起 Navigation 仍只显示一级图标，Hover 弹出下级；靠右时子菜单向左翻转。该行为来自原 Navigation/PopupMenu，不再复制一套到 FloatPanel。业务页面跳转通过原 Navigation 的 ItemClickHandler 接上；Demo 已实际接到 galleryTabs。

## 4. 容器布局与交互

- 默认纵向顺序布局；多个直接子控件可设置 `Orientation="Horizontal"` 和 `Spacing`。
- 只有一个子控件时，分配整个内层内容矩形；复杂内容可嵌套 Grid、StackPanel、Border、Navigation 等。
- 可用内容区扣除边框、Padding 和拖动栏高度。父容器不会忽略 Padding 把输入框铺到边框外。
- 默认 ShowDragHandle=True、DragHandleHeight=24。只有顶部拖动栏启动移动；子按钮、文本选择、开关和导航交互不启动拖动。
- Fixed 模式不拖动；SnapEdges/Free 模式的拖动栏使用统一 `CursorKind::SizeAll`，capture 期间保持。子控件仍按原规则使用 Hand、IBeam 等。
- Esc 或鼠标捕获丢失取消拖动并恢复拖动前的布局状态；在当前 viewport 中重新约束，避免取消后掉出已经缩小的窗口。
- `PositionChangedHandler` 在一次拖动完成后触发，而不是每次 MouseMove/Resize 都回调。
- `Close()` 只隐藏，不删除面板或子控件；`Open()` 恢复内容/输入/Navigation 状态，并使用当前 Window 尺寸重新定位。
- 不点击空白处自动关闭 FloatPanel；它是持久工具面板，不是一次性菜单。需要关闭时调用 Close() 或 Toggle()。
- `ShowDragHandle=False` 将隐藏并取消拖动区；即使 Mode=Free 也不会从子控件劫持拖动。

Back/BackBrush（包括渐变）、边框、主题、圆角裁剪沿用既有体系。Back 的 ARGB Alpha 只影响背景层，Opacity 仍影响整个视觉子树。半透明背景不会因 Panel 基类绘制重复叠加。本版未新增模糊或阴影效果。

隐藏面板不渲染/命中/参与 Tab 停靠；被后序完全不透明矩形面板覆盖时保守跳过渲染。半透明、圆角、Path 等不能保证完整覆盖的面板不作为不透明遮挡层；本版没有把根页面与每个浮层之间的所有遮挡进一步推导为全树裁剪。

## 5. C++ 管理与事件

```cpp
#include <LumaUI/UI/FloatPanel.h>
#include <LumaUI/UI/Button.h>
#include <LumaUI/Window/Window.h>

LUI::FloatPanel* panel = new LUI::FloatPanel();
panel->SetName(L"tools");
panel->SetMode(LUI::FloatPanelMode::SnapEdges);
panel->SetSnapEdges(LUI::FloatPanelEdge::Left |
                    LUI::FloatPanelEdge::Right |
                    LUI::FloatPanelEdge::Bottom);
panel->SetWidth(200.0f);
panel->SetHeight(90.0f);
panel->SetTitle(L"Tools");

LUI::Button* action = new LUI::Button();
action->SetText(L"Action");
panel->AddChild(action);

// Window takes ownership only on success. Children belong to panel.
if (!window.AddFloatPanel(panel))
{
    delete panel;
    panel = nullptr;
}
```

正常使用建议在 Window.Create/LoadWindow 后调用 AddFloatPanel，且在添加前把子控件配置好。已挂到别的父节点或 Window 的面板会被拒绝；不得把同一个指针交给两个所有者。

```cpp
panel->SetMode(LUI::FloatPanelMode::Fixed);
panel->SetAnchor(LUI::FloatPanelAnchor::BottomRight);
panel->SetOffset({24.0f, 24.0f});

panel->SetMode(LUI::FloatPanelMode::Free);
panel->SetPosition({160.0f, 100.0f}); // TopLeft anchor; same Free mode.

panel->Open();
panel->Close();
panel->Toggle();
panel->BringToFront();
```

```cpp
typedef void (*OpenChangedHandler)(
    FloatPanel& sender, bool open, void* context);

typedef void (*PositionChangedHandler)(
    FloatPanel& sender, Point position, FloatPanelEdge edge, void* context);
```

设置：`SetOpenChangedHandler()`、`SetPositionChangedHandler()`。回调可隐藏/切换面板，但不要同步 delete sender、子按钮或 Window；Windows 窗口关闭请求也应使用框架的 posted Close() 路径。所有视觉树/面板修改限定 UI 线程；工作线程通过 Dispatcher 切回。

Window 在销毁时统一删除悬浮面板。没有为本版添加运行期强制 Remove/Delete API；重复打开关闭不反复分配控件。它也不会自动序列化位置到磁盘，需要持久化时由 PositionChanged 回调记录 Position/SnappedEdge，再在下次启动设置。

## 6. LumaDemo

左树 **Layout & containers → FloatPanel**：

1. 全局右下 Plus：普通圆形 Button 放在透明 Fixed FloatPanel，切换按钮工具栏。
2. Fixed actions：Dark、Light、Open Navigation、Close 四个普通 Button。
3. Snap Navigation：收起图标导航，可沿左/右/下三边拖动吸附；子菜单 Hover 打开，叶子直接切换实际 gallery Tab；Expand/Collapse 演示栏宽变化。
4. Free mixed toolbar：上一页/下一页/搜索/关闭 Button，TextBox 和 ToggleSwitch；输入框编辑及右键菜单保留。
5. 页面提供 Show/Hide、Show all、Hide all、Reset 和混合工具栏三种 Mode 切换。

这些面板是 Window 级对象，不因切换原 Tab 页面而消失。默认仅全局 Plus 可见，其他三个工具面板通过示例按钮显示，避免一启动遮住内容。`Reset` 恢复锚点和模式，不清除输入/导航业务状态。

MainWindow.xaml、Resources/MainPackageInput/MainWindow.xaml 及加密 MainWindowPackage.zip 内容一致。RC 201/202/203 和四种根布局加载路径保留。旧全局 FloatButton 和 FloatButton 页面、源码、公开头文件、项目项、XAML 构造/属性分支已经删除，没有 typedef/兼容壳。

## 7. 编译与已知范围

新增 FloatPanel.h/.cpp、WindowFloatPanels.cpp、FloatPanelDemo.h/.cpp，工程/Filters/公开头文件均更新。请解压到新目录，打开根 LumaSln.sln，执行 Clean + Rebuild，Release | x64，不混用旧 FloatButton.obj/.lib/.res。

仍然无项目 STL/模板、无新增 Win32 Timer。Release /MT、/GS-、/sdl-、可执行程序 /NXCOMPAT:NO 保持。历史文档中的 FloatButton 仅作为旧版本记录，不是当前功能。

测试范围见 VERIFICATION_V1205.md。便携测试使用模拟 Win32、绘制和部分宿主，不等于已完成 Windows SDK/MSBuild 编译、资源编译或实机 GUI 测试。本版无弹出淡入/方向分支生成器，无独立桌面悬浮窗口，无自动改变控件朝向的停靠工具条；布局方向由 Orientation 或内部布局显式配置。
