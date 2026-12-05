# 自定义 Caption（v1.20.28）

`Window.Caption` 允许应用使用普通布局和控件组成标题栏。`SystemCaptionButtons` 为最小化、最大化／还原和关闭保留窗口级按钮区域。v1.20.28 在 Glass 关闭时保留原生 DWM 三键；Glass 开启时由 Window 宿主在同一张 LumaUI 毛玻璃上绘制标准三键符号，继续执行 Windows 系统命令。Demo 已启用。

## Demo 的组成

| 区域 | 实现与交互 |
|---|---|
| 左侧图标 | 真正的 `Icon`；点击打开 LumaUI `PopupMenu` 呈现的系统菜单；Tooltip 为 `Window menu`。 |
| 中间标题 | `TextBlock`；根据原生按钮占位宽度补偿，按整个窗口居中。 |
| `?` | LumaUI `Button`；打开 About `FloatPanel` 对话框，不接受键盘焦点。 |
| 后面三个按钮 | Glass 关闭：原生 DWM 三键。Glass 开启：Window 宿主绘制及跟踪，normal 背景透明，hover／pressed 叠加状态色，仍使用非客户区命中和 Windows 命令。两种模式均不创建普通 Button 控件。 |

图标和 `?` 使用 `Focusable=False`、`IsTabStop=False`，不进入 Tab 顺序。普通 Button 家族在 v1.20.27 取消 focus 描边，仍保留 normal／hover／pressed、原有 Border 和键盘触发。CheckBox、Classic Radio 和 ToggleSwitch 的指示器 focus 继续保留。

## XAML

```xml
<Window Title="My application" CustomCaption="True"
        SystemCaptionButtons="True" CaptionHeight="44">
  <Window.Caption>
    <Border Padding="0" BorderThickness="0" CornerRadius="0"
            CaptionHitTest="Drag">
      <Grid Name="captionLayout" Columns="184,*,46">
        <Icon Name="appMenu" Icon="ControlWindow" IconSize="20"
              Width="46" Height="43" HorizontalAlignment="Left"
              CaptionHitTest="Client" Focusable="False" IsTabStop="False"
              ToolTip="Window menu"/>
        <TextBlock Name="appTitle" Grid.Column="1" Text="My application"
                   HorizontalAlignment="Center" VerticalAlignment="Center"
                   TextWrapping="False" CaptionHitTest="Drag"/>
        <Button Name="about" Grid.Column="2" Text="?" Type="Text"
                Width="46" Height="43" HorizontalAlignment="Right"
                BorderThickness="0" CornerRadius="0"
                CaptionHitTest="Client" Focusable="False" IsTabStop="False"
                ToolTip="About"/>
      </Grid>
    </Border>
  </Window.Caption>
  <Grid>
    <!-- The body starts below the effective caption height. -->
  </Grid>
</Window>
```

后三个系统按钮不需要、也不应在这棵 Caption 树中再放三个 Button。`SystemCaptionButtons` 默认 `False`，便于现有全自绘窗口继续使用原布局；Demo 显式设为 `True`。此选项需要 `CustomCaption=True`，以及带系统 Caption 和系统菜单样式的顶层窗口，不向 popup/tool window 强行添加按钮。

非 Glass 模式将 DWM 按钮区域的物理像素转换为客户区 DIP；Glass 模式使用宿主的系统风格按钮区域。`Window.Caption` 仅在保留区左侧获得布局与绘制空间，正文起点仍由 Caption 高度决定。应用应读取保留宽度，不在自己的 Caption 树内硬编码整段宽度。

`Window.Caption` 最多出现一次，且必须有且仅有一个视觉根。正文有独立根；不要为 Caption 额外增加正文 Margin。自定义 Caption 根的 Name、主题、样式、ElementName 绑定、查找和自动化规则与普通控件一致。

## 让标题保持整窗居中

上面 XAML 的 `184,*,46` 是初始值。Demo 在 `CaptionChanged` 回调中，将左列设为 `46 + SystemCaptionButtonsWidth()`。由于 Window 已从可用宽度中扣除原生按钮区，这个补偿使标题的中心仍落在整个客户区的中心。

```cpp
struct MyCaption
{
    LUI::Grid* layout = nullptr;
    LUI::TextBlock* title = nullptr;
};

void UpdateCaption(LUI::Window& window, void* context)
{
    MyCaption* caption = static_cast<MyCaption*>(context);
    if (!caption)
        return;
    if (caption->title && caption->title->Text() != window.Title())
        caption->title->SetText(window.Title());
    if (!caption->layout)
        return;
    const float left = 46.0f + window.SystemCaptionButtonsWidth();
    if (caption->layout->Columns().Count() == 3 &&
        caption->layout->ColumnLength(0).value == left)
        return;
    LUI::GridLengthArray columns;
    if (columns.Add({left, LUI::GridUnitType::Pixel}) &&
        columns.Add({1.0f, LUI::GridUnitType::Star}) &&
        columns.Add({46.0f, LUI::GridUnitType::Pixel}))
    {
        caption->layout->SetColumns(columns);
        window.RequestLayout();
    }
}
```

加载 XAML 后获取这两个元素，绑定 `window.SetCaptionChangedHandler(&UpdateCaption, &state)`，并立即调用一次 `UpdateCaption`。上下文对象须活到回调解除以后；销毁前调用 `SetCaptionChangedHandler(nullptr)`。只在列宽变化时重新布局，避免回调循环。

查询接口：

- `SystemCaptionButtons()`：当前窗口是否启用系统按钮模式。
- `SystemCaptionButtonsComposited()`：当前是否由宿主将三键绘制到 Glass 背景上。
- `SystemCaptionButtonsBounds()`：系统按钮的客户区 DIP 矩形；首次显示前使用系统尺寸得到的保守占位。
- `SystemCaptionButtonsWidth()`：从按钮区左边到客户区右边的预留宽度，包含右侧 frame inset。
- `CaptionHeight()`：正文实际避让的 Caption 高度。

隐藏和最小化窗口的原生按钮矩形可能无效，宿主保留最后有效占位，显示及 DPI／状态变化后再更新。Glass 模式不查询已禁用的 DWM 三键区域，开关 Glass 会切换绘制方式并重新布局。

## Icon 打开 LumaUI 系统菜单

```cpp
void OnWindowMenu(LUI::Icon& sender, LUI::RoutedEventArgs&, void*)
{
    if (LUI::Window* window = sender.OwningWindow())
    {
        const LUI::Rect bounds = sender.Bounds();
        window->ShowSystemMenu({bounds.x, bounds.y + bounds.height + 1.0f}, &sender);
    }
}

// Bind after the XAML tree has been attached to the Window.
LUI::Icon* icon = dynamic_cast<LUI::Icon*>(window.FindName(L"appMenu"));
if (icon)
{
    icon->SetClickHandler(&OnWindowMenu);
    icon->SetFocusable(false);
    icon->SetIsTabStop(false);
}
```

`Window::ShowSystemMenu()`、`ShowSystemMenu(Point)` 和 `ShowSystemMenu(Point, UIElement* owner)` 都用 LumaUI `PopupMenu` 显示。位置采用客户区 DIP；Icon 传入自身作为 owner。Alt+Space 和标题栏右键也走这个统一入口。

菜单从窗口系统菜单读取本地化文字、访问键、快捷键、分隔符、可用／选中状态及文字子菜单，通过 LumaUI 的窗口内弹出层显示。Restore、Move、Size、Minimize、Maximize、Close 等命令继续交给 Windows 的 `WM_SYSCOMMAND` 执行。`SC_CLOSE` 的禁用策略和可表示的应用追加文字项保留；原生 owner-draw 或纯位图且无文本的自定义项不在当前 LumaUI 文字菜单的表示范围内。

菜单使用异步弹出层，显示方法不会阻塞等待选择。使用方向键、Enter、访问键、Esc 或外部点击操作菜单，取消后恢复有效的原焦点。应用移除 Icon 前，应解除其点击回调并调用 `window.DetachPopupOwner(icon)`。菜单模型由 presenter 复制，内部回调上下文使用 Window，不能借用即将离开作用域的局部变量。

About 保留独立的 `?` 和 Demo 的 `Help > About LumaDemo` 入口。

## CaptionHitTest 和内容所有权

| CaptionHitTest | 用途 |
|---|---|
| `Auto` | 根据命中元素及祖先的交互能力判断。 |
| `Drag` | 标记标题文字或背景为窗口拖动区域。 |
| `Client` | 保留普通客户端输入；Icon、`?` 及其他自定义交互控件使用此值。 |

三键保留 HTMINBUTTON／HTMAXBUTTON／HTCLOSE 非客户区命中。Glass 开启时，Window 使用独立的捕获状态跟踪按下、拖出和释放；不会进入普通 UIElement 的焦点或 Button 点击逻辑。其余区域继续使用 CaptionHitTest，自绘区域拖动／双击执行正常的窗口移动／最大化，Icon 和 `?` 不变成拖动区域。

```cpp
LUI::WindowOptions options{};
options.title = L"My application";
options.customCaption = true;
options.systemCaptionButtons = true;
options.captionHeight = 44.0f;

LUI::Window window;
if (!window.Create(options))
    return;
LUI::Grid* caption = new LUI::Grid();
if (!window.SetCaptionContent(caption))
    delete caption;
```

`SetCaptionContent` 成功后由 Window 拥有该根；失败时仍由调用方负责。Caption 与正文是独立拥有的根，不能把一个节点同时交给二者。替换内容前解除依赖旧子树的应用回调和 popup owner 引用。`SetCaptionContent(nullptr)` 回到内建标题内容，已启用的原生按钮模式继续生效。

窗口命令 `Minimize()`、`Maximize()`、`Restore()`、`Close()` 仍可直接调用。状态查询继续使用 `IsWindowMinimized()` / `IsWindowMaximized()`，避免与 `windowsx.h` 宏冲突。异步系统命令提交后，应在状态通知中查询实际窗口状态。

## 渲染与验证边界

非 Glass 模式采用公开 DWM 自定义 frame 路径，并为系统绘制保留 Direct2D alpha 区域。Glass 模式取消该区域的 alpha 清除，在已有毛玻璃内容上绘制宿主三键，避免露出 DWM 的纯色 Caption。这里不调用系统模糊、Acrylic 或 Mica，不改变 LumaUI Glass 的自研捕获／模糊策略，也不增加线程或 timer。

Designer 离屏画布预览关闭 Glass，原生三键仅保留占位；运行窗口按实际 Glass 状态呈现对应按钮。Glass 模式返回 HTMAXBUTTON，为 Windows 11 Snap 保留系统识别语义；Snap 菜单仍需在 Windows 11 上验证，便携命中回归不能证明 Snap UI 已显示。

本版代码和便携回归的详细范围见 [THEME_BUTTON_GLASS_CAPTION_V12028](THEME_BUTTON_GLASS_CAPTION_V12028.md)。当前环境未执行 Windows SDK/MSBuild 构建或 Windows GUI 验收；完整源码更新后应清理并重建。
