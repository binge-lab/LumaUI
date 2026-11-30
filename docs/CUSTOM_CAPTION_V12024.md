# v1.20.24：用户自定义 Caption

v1.20.25 更新：窗口状态查询改为 `IsWindowMinimized()` / `IsWindowMaximized()`，避免与 `windowsx.h` 的 `IsMinimized(hwnd)` / `IsMaximized(hwnd)` 宏冲突。本文示例已使用新接口，功能和所有权约定不变。

LumaUI 现在允许应用使用普通布局和控件组成标题栏。`Window.Caption` 是独立于正文的视觉内容槽，窗口宿主继续处理窗口拖动、尺寸调整、最大化、还原和系统菜单。未指定自定义内容时继续绘制原有内建标题栏。

本功能借鉴可配置标题拖动区域的思路，没有引入 Duilib 依赖，也没有新增原生子窗口、计时器或后台线程。

## Demo 的布局与操作

LumaDemo 使用 44 DIP 高的标题栏：

- 左侧为应用图标按钮，点击在图标下方弹出窗口系统菜单。
- 中间标题按整个窗口的几何中心居中。左右各保留 184 DIP，右侧按钮较多也不会把标题挤向左侧。
- 右侧依次是 `?` 关于、最小化、还原、最大化四个独立按钮。
- `?` 与菜单 `Help > About LumaDemo` 都打开同一个 LumaUI `FloatPanel` 对话框；可以通过 Close、对话框关闭按钮、Esc 或点击遮罩关闭。
- 普通状态禁用还原按钮；最大化状态禁用最大化按钮。状态变化来自标题栏、系统菜单或其他窗口操作时，按钮状态都会重新同步。
- 拖动标题文字或空白背景移动窗口；双击拖动区域最大化／还原。按钮区域保留点击、hover、键盘焦点和按下后移出取消的正常行为。

关闭窗口可以使用系统菜单或既有快捷键。Demo 没有在用户要求的四个右侧按钮外再添加一个关闭按钮。

## XAML 内容槽

```xml
<Window Title="My application" CustomCaption="True" CaptionHeight="44">
  <Window.Caption>
    <Border Padding="0" BorderThickness="0" CornerRadius="0"
            CaptionHitTest="Drag">
      <Grid Columns="184,*,184">
        <Button Name="appMenu" Icon="ControlWindow" Type="Text"
                Width="46" HorizontalAlignment="Left"
                CaptionHitTest="Client" ToolTip="System menu"/>
        <TextBlock Name="appTitle" Grid.Column="1" Text="My application"
                   HorizontalAlignment="Center" VerticalAlignment="Center"
                   TextWrapping="False" CaptionHitTest="Drag"/>
        <StackPanel Grid.Column="2" Orientation="Horizontal" Spacing="0"
                    HorizontalAlignment="Right">
          <Button Name="about" Text="?" Type="Text" Width="46"
                  CaptionHitTest="Client"/>
          <Button Name="minimize" Icon="WindowMinimize" Type="Text" Width="46"
                  CaptionHitTest="Client"/>
          <Button Name="restore" Icon="WindowRestore" Type="Text" Width="46"
                  CaptionHitTest="Client"/>
          <Button Name="maximize" Icon="WindowMaximize" Type="Text" Width="46"
                  CaptionHitTest="Client"/>
        </StackPanel>
      </Grid>
    </Border>
  </Window.Caption>
  <Grid>
    <!-- 正文，布局起点自动位于 CaptionHeight 下方。 -->
  </Grid>
</Window>
```

`Window.Caption` 最多声明一次，且必须有且仅有一个视觉根。多个控件应包在 `Grid`、`StackPanel` 或其他容器内。正文仍有自己独立的一个根；不需要给正文再叠加标题栏高度的 Margin。

此槽用于 LumaUI 自绘标题栏。`CustomCaption="False"` 选择系统标题栏，不能再同时声明 `Window.Caption`。设计器遇到带 Caption 的文档时保留自绘标题栏供预览和编辑。

Demo 标题使用不换行的 TextBlock，自然文本宽度配合 HorizontalAlignment=Center 居中；窄窗口中由文本边界裁剪。当前 TextBlock 的 Ellipsis 会参与段落换行测量，不应在这个居中布局中直接开启。

普通的 `Name`、主题、样式、控件属性、ElementName 绑定和查找规则同样适用于 Caption 子树。可以通过 `window.FindName(...)` 获取其中的控件。Caption 子树参与布局、绘制、键盘焦点和自动化树；弹出层和模态对话框继续使用原有输入优先级。

## CaptionHitTest：声明拖动与交互区域

`CaptionHitTest` 是 UIElement 的通用属性，也可通过 PropertyEngine 和样式设置：

| 值 | 用途 |
|---|---|
| `Auto` | 默认值；由命中控件及其祖先的交互能力判断，普通按钮等保留客户端交互。 |
| `Drag` | 明确标记标题文字或背景为窗口拖动区域。 |
| `Client` | 明确保留普通客户端输入；适用于按钮、搜索框和自行实现的交互控件。 |

窗口结合命中元素的祖先链判断区域。Demo 在背景上设置 `Drag`，在每个按钮上明确设置 `Client`，因此禁用按钮也不会变成拖动窗口的区域。自行实现的非聚焦交互控件建议明确设置 `Client`，不依赖自动推断。

C++ 使用对应枚举：

```cpp
captionRoot->SetCaptionHitTest(LUI::CaptionHitTest::Drag);
customAction->SetCaptionHitTest(LUI::CaptionHitTest::Client);
LUI::CaptionHitTest mode = customAction->CaptionHitTestValue();
```

属性用于 Caption 内的窗口命中判断，不会把正文中的某个控件移动到标题栏，也不改变控件布局尺寸。

## C++ 内容所有权与命令

```cpp
LUI::WindowOptions options{};
options.title = L"My application";
options.customCaption = true;
options.captionHeight = 44.0f;

LUI::Window window;
if (!window.Create(options))
    return;

LUI::Grid* caption = new LUI::Grid();
// 配置 caption 并添加普通子控件。
if (!window.SetCaptionContent(caption))
    delete caption; // 失败不接管；调用方仍拥有对象。

LUI::UIElement* currentCaption = window.CaptionContent(); // 借用指针。
window.SetCaptionContent(nullptr); // 删除自定义内容，恢复 LumaUI 内建标题栏。
```

成功后 Caption 根由 Window 拥有，不应再由调用方删除，也不能同时作为其他容器的子控件。替换标题栏会使指向旧子树的应用指针失效；应用应同时解除旧按钮回调并更新自己的控件引用。

系统按钮直接使用普通 `Button::SetClickHandler`，不要求预定义控件名称。下列示例可用于任何自定义 Caption：

```cpp
void OnSystemMenu(LUI::Button& sender, LUI::RoutedEventArgs&, void*)
{
    if (LUI::Window* window = sender.OwningWindow())
    {
        const LUI::Rect bounds = sender.Bounds();
        window->ShowSystemMenu({bounds.x, bounds.y + bounds.height});
    }
}

void OnMinimize(LUI::Button& sender, LUI::RoutedEventArgs&, void*)
{
    if (LUI::Window* window = sender.OwningWindow())
        window->Minimize();
}

void OnRestore(LUI::Button& sender, LUI::RoutedEventArgs&, void*)
{
    if (LUI::Window* window = sender.OwningWindow())
        window->Restore();
}

void OnMaximize(LUI::Button& sender, LUI::RoutedEventArgs&, void*)
{
    if (LUI::Window* window = sender.OwningWindow())
        window->Maximize();
}
```

`ShowSystemMenu(Point)` 接收窗口客户区的 DIP 坐标，由 Window 转换为屏幕像素；调用方无需再次转换 DPI。无参数 `ShowSystemMenu()` 使用窗口标题区域的默认锚点。显示的是该 HWND 的系统菜单，选中的命令按系统窗口命令处理。Alt+Space 的系统菜单入口保留。

`Minimize()`、`Restore()`、`Maximize()` 操作当前窗口，并遵守相应的窗口样式和状态。应用自己的关闭按钮可以调用已有的 `Window::Close()`。关于按钮应调用应用自己的回调；它不是 Win32 的上下文帮助光标命令。

## 标题和按钮状态同步

标题栏的 TextBlock 是用户控件，`Window.Title` 不会自动变成它的数据绑定源。使用 CaptionChanged 回调集中同步标题及窗口按钮：

```cpp
struct MyCaption
{
    LUI::TextBlock* title = nullptr;
    LUI::Button* restore = nullptr;
    LUI::Button* maximize = nullptr;
};

void UpdateCaption(LUI::Window& window, void* context)
{
    MyCaption* caption = static_cast<MyCaption*>(context);
    if (!caption)
        return;
    if (caption->title && caption->title->Text() != window.Title())
        caption->title->SetText(window.Title());
    if (caption->restore)
        caption->restore->SetEnabled(window.IsWindowMaximized() || window.IsWindowMinimized());
    if (caption->maximize)
        caption->maximize->SetEnabled(!window.IsWindowMaximized());
}

// 加载上面的 XAML 后，应用持有对应的借用指针。
MyCaption captionState{};
captionState.title = dynamic_cast<LUI::TextBlock*>(window.FindName(L"appTitle"));
captionState.restore = dynamic_cast<LUI::Button*>(window.FindName(L"restore"));
captionState.maximize = dynamic_cast<LUI::Button*>(window.FindName(L"maximize"));
window.SetCaptionChangedHandler(&UpdateCaption, &captionState);
UpdateCaption(window, &captionState); // 绑定后立即同步初始状态。
```

回调签名为 `void (*)(Window&, void*)`。窗口标题或尺寸／状态通知后调用，应用在回调中读取实际窗口状态。这样系统菜单、双击和其他窗口操作也使用同一条同步路径。CaptionChanged 是单个应用回调槽；上下文对象销毁前调用 `SetCaptionChangedHandler(nullptr)` 解除回调。

## 主题与验证边界

Demo 的背景、文字、图标、hover、禁用与焦点样式使用现有主题和普通控件渲染。Caption 不通过整树 Opacity 制作背景透明度；背景 ARGB alpha 仍只作用于背景层。

这一功能不改变 Glass 的事件刷新策略，也不改变 Splitter 的“虚线预览，仅释放左键提交”行为。Caption 布局和命中使用窗口现有 DIP / DPI 转换，不新增尺寸轮询或动画计时器。

源码中的便携回归和语法检查不等同于真实 Windows 验收。Windows 上应完整 Clean + Rebuild 后检查标题拖动、双击、四个按钮、系统菜单、Alt+Space、Tab / Enter / Space、菜单取消、模态 About、最大化工作区和跨屏 DPI。未声称已经验证 Windows Snap 布局弹出面板或其他系统版本专有的标题栏体验。
