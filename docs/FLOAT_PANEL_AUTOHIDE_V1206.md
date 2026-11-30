# FloatPanel 三边吸附自动收起 — v1.20.6

基于 v1.20.5 增加可选的边缘自动隐藏。原 Fixed、SnapEdges、Free 模式、子控件、菜单和拖动语义保留。没有恢复 FloatButton，也没有创建额外的窗口、鼠标 Hook 或计时器。

## 1. 行为与默认值

`AutoHide="True"` 只在 `Mode="SnapEdges"` 且已吸附到允许边时生效。控件默认关闭此功能，保证旧布局不会突然自动消失；本版 Demo 的 Snap Navigation 显式开启。

| 属性 | 默认值 | 含义 |
|---|---:|---|
| AutoHide | False | 是否启用边缘自动收起 |
| AutoHideDelay | 800 | 离开后的等待时间，毫秒；范围 0～60000 |
| AutoHideRevealDelay | 80 | 在细线附近连续停留的等待时间，毫秒；范围 0～5000 |
| AutoHideDuration | 160 | 完整收起／恢复过渡时长，毫秒；范围 0～2000，0 表示立即变化 |
| AutoHideLineThickness | 3 | 细线厚度，DIP；范围 1～12 |
| AutoHideRevealDistance | 12 | 细线外扩的感应距离，DIP；范围 0～128 |
| AutoHideLineColor | Theme.Focus | 默认跟随当前 Window 主题；可指定 ARGB |

左／右边收起为竖线，下边收起为横线。保留原先可配置的 Top，使用 Top 时会收起为顶部横线。细线长度对应面板的展开高度或宽度，不绘制成一整条全窗口边框。

边缘指 Window 内容客户区边缘，扣除自定义标题栏，不是桌面／显示器边缘。展开状态保留 `EdgeMargin` 间距；收起后的线贴在真实内容区边缘。恢复后的鼠标可以经过两者之间的空隙，不会因穿过间隙立即再次收起。

## 2. XAML

将下面的 FloatPanel 放到 `Window.FloatPanels` 中。下方 Button 仍是普通 Button，也可替换为 Navigation、TextBox、Grid 等组合。

```xml
<Window.FloatPanels>
    <FloatPanel
        Name="edgeTools"
        Mode="SnapEdges"
        SnapEdges="Left|Right|Bottom"
        Anchor="Right"
        Width="240"
        Height="180"
        Title="拖动此处"
        Padding="12"
        EdgeMargin="12"
        AutoHide="True"
        AutoHideDelay="800"
        AutoHideRevealDelay="80"
        AutoHideDuration="160"
        AutoHideLineThickness="3"
        AutoHideRevealDistance="12">

        <Button Text="操作一" Height="36" />
        <Button Text="操作二" Height="36" />
    </FloatPanel>
</Window.FloatPanels>
```

可选的颜色覆盖：

```xml
AutoHideLineColor="#CC4EBBFF"
```

细线颜色的 Alpha 还会乘以 FloatPanel 的整体 `Opacity`。颜色不会永久固定为某个主题色；未指定时每次绘制都解析 Theme.Focus。

## 3. C++ 接口

```cpp
panel.SetMode(LUI::FloatPanelMode::SnapEdges);
panel.SetSnapEdges(
    LUI::FloatPanelEdge::Left |
    LUI::FloatPanelEdge::Right |
    LUI::FloatPanelEdge::Bottom);

panel.SetAutoHide(true);
panel.SetAutoHideDelay(800);
panel.SetAutoHideRevealDelay(80);
panel.SetAutoHideDuration(160);
panel.SetAutoHideLineThickness(3.0f);
panel.SetAutoHideRevealDistance(12.0f);

// 取消自动收起并立即恢复完整面板；吸附和拖动仍然保留。
panel.SetAutoHide(false);

// 手动恢复一个已经收起、但仍然 IsOpen 的面板；不抢走键盘焦点。
panel.Reveal();

// 原来已经关闭时也重新打开；如果仅自动收起，则恢复完整显示。
panel.Open();

// 真正隐藏：不留下细线，也不能再通过靠近边缘唤醒。
panel.Close();
```

相应 Getter 与 Setter 同名去除 Set 前缀。颜色恢复主题默认值使用 `ClearAutoHideLineColor()`。

```cpp
LUI::FloatPanelAutoHideState state = panel.AutoHideState();
bool hidden = panel.IsAutoHidden();
```

四个状态为 `Expanded / Collapsing / Hidden / Revealing`。`IsAutoHidden()` 只在完全收起的 Hidden 状态为 true。过渡中不向新露出的子控件派发点击或开始拖动，以免“鼠标按下时还没展开，松开时却点中按钮”。无需单击线条，Hover 就可以恢复。

XAML／绑定可读取 `AutoHide`、`AutoHideState`、`IsAutoHidden`，例如：

```xml
<TextBlock Text="{Binding ElementName=edgeTools, Path=AutoHideState}" />
```

自动收起与显式打开状态独立，不触发 `OpenChangedHandler`。现有打开事件仍仅用于 Open／Close 的变化。

## 4. 输入保护

以下情况不会因鼠标离开就收起：

- 正在拖动面板或者鼠标处于捕获状态；鼠标键按住时也不自动弹开其他面板。
- 键盘焦点位于面板或其子控件中，包括 TextBox 编辑、Navigation 键盘操作。
- 面板或其后代是当前 PopupMenu／Popover 的 owner。鼠标从 Navigation 图标移入二级／三级菜单时，面板保持展开。
- 宿主处于模态层、移动／缩放、OutlineFrame、隐藏、最小化状态，或无法取得光标位置。

焦点保护不是仅检查鼠标悬停。若点击了面板内的编辑框、按钮或导航，先把键盘焦点移回主页面才能继续自动收起。本版额外处理了对主页面空白、不可获取焦点区域的单击：结束自动隐藏面板中的编辑焦点。单纯移走鼠标不会抢走编辑焦点。点击关联菜单仍保留 owner 的编辑焦点。

鼠标必须真正位于当前 HWND 的可见区域，才会唤醒细线；被其他系统窗口覆盖的区域不触发恢复。多个面板／细线重叠时按悬浮层 Z 序命中，只恢复最上层的候选面板。已经打开的其他通用 Popup 或模态内容不会被靠近细线的动作替换。

隐藏／恢复不会修改 Navigation 选中项、内嵌展开分支、TextBox 值、选区、控件对象或业务数据。

## 5. 布局、绘制与性能

过渡采用朝吸附边收缩／展开的裁剪范围，不是改变子控件的 Width／Height，也不缩放文字。没有每帧执行 Measure／Arrange，没有重复捕获毛玻璃背景。

面板保留展开时的 `Bounds()`、`Position()`、锚点、吸附边和沿边比例。`PresentationBounds()` 返回当前显示范围；`AutoHideStripRect()` 返回线条的几何位置（展开时也可查询几何，但不表示线条此时一定被绘制）。

完全收起后仅绘制一个矩形细线，不进入子视觉树绘制；原来的展开区域不参与命中或不透明遮挡判断。只保留细线附近的窄感应带，底下的主页面仍可操作。隐藏／过渡中的后代不进入 Tab 焦点、快捷访问及 Window 的 UIA 根遍历，直接请求把焦点移入隐藏面板也会被拒绝。

Window 在已有 10 ms Master Timer 中集中取一次光标信息，再对各 FloatPanel 检查状态。不新增 SetTimer、全局鼠标监听或独立 HWND。稳定隐藏状态下，自动隐藏检查本身不重复 Invalidate。原来显式开启的 FPS 连续刷新仍按其自身配置工作。

窗口变大／变小或 DPI 变化时重新计算细线位置并限制在内容客户区；不会把旧的隐藏位置写成新的展开坐标。切换为 Fixed／Free、关闭 AutoHide 或删除允许的吸附边时立即恢复正常状态。`AutoHide` 配置可保留，之后切回 SnapEdges 重新生效。

## 6. Demo

打开 **Layout & containers → FloatPanel**，第 2 组为“三边吸附＋自动收起”。启动时仍只显示右下角 Plus，避免面板遮住其他页面。

1. 点击 `Show / hide floating navigation` 或 `Snap right` 打开 Navigation。
2. 鼠标离开，等待约 800 ms，面板收成右边细线。
3. 靠近细线约 12 DIP，停留约 80 ms，恢复完整 Navigation。
4. Hover 图标打开子菜单，检查菜单内操作不会让面板收起。
5. `Snap left / Snap right / Snap bottom` 可直接检查三个方向，也可继续从顶部拖动栏拖到对应边。
6. `Pin open` 关闭自动隐藏；`Auto-hide on` 恢复。面板内部也提供 Pin open／Auto-hide 切换按钮。
7. `Restore navigation` 手动恢复；状态文字显示 Expanded／Collapsing／Hidden／Revealing。
8. 将 mixed toolbar 切换到 SnapEdges 可检查 TextBox 焦点保护；切回 Fixed／Free 不自动隐藏。

磁盘 XAML、资源打包输入、MainWindowPackage.zip 的加密布局三者一致。资源布局默认嵌入到 RCDATA；更新工程后需要重新生成，以免运行旧 EXE 资源。

## 7. 构建与边界

使用完整工程执行 `Clean Solution → Rebuild Solution → Release | x64`。保留 /MT、/GS-、/sdl-、可执行程序 /NXCOMPAT:NO；无 std/STL、自定义模板或第三方运行时依赖。

本版仍是宿主 Window 内的悬浮层，不会变成桌面级自动隐藏工具栏，也不会跨出主窗口。

便携测试覆盖实际控件、Window 调度／输入／浮层路径和 FloatPanel 属性分支；Win32、绘制目标、剪贴板、文字测量等使用测试替身。未执行 Windows SDK/MSBuild 编译链接或 Windows 实机 GUI 验证，不能将这些测试视为系统光标、真实 DPI、IME 和最终 Direct2D 渲染的实测结果。

## Win32 实现参考

- GetCursorPos：取得屏幕坐标，随后使用现有 ScreenPixelToClientDip 统一转换。
  https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getcursorpos
- WindowFromPoint：检查当前位置实际属于哪个 HWND。
  https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-windowfrompoint
- GetCapture：仅返回当前线程的捕获 HWND，不能将空值当成系统无捕获。
  https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getcapture
- GetAsyncKeyState：另外检查鼠标按钮的高位按下状态，避免他处拖动时唤醒边缘面板。
  https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getasynckeystate
