# LumaSln v1.19.6 — TextBlock 布局与 Popover 确认模式

基线：v1.19.5。交付日期：2026-10-12。

## 一、TextBlock：由父布局分配宽度

TextBlock 页面已缩短说明文字，并把主要示例放在 720 DIP 宽的父容器内，不再把每个 TextBlock 拉到整个 Demo 窗口宽度。除刻意保留的窄宽度样例外，普通文本和 Alert 均不指定 Width。

未指定 Width 且保持默认 HorizontalAlignment=Stretch 时，TextBlock 的实际排列宽度来自父布局为它分配的区域。父布局先扣除自己的 Padding；子控件再扣除自己的 Margin。Border 还会扣除其实际边框占位。嵌套布局逐层扣除，不使用屏幕宽度或 Window 总宽度代替内容区。

这不是把所有文本的 DesiredSize 强行改成整窗宽度。横向 StackPanel 按项目需要的宽度分配槽位，Grid 按列分配槽位；TextBlock 填满的是自己的布局槽位。显式 Width、Left/Center/Right 对齐继续保留原有语义。

```xml
<Border Width="720" Padding="18" BorderThickness="1" CornerRadius="12">
    <StackPanel Padding="6" Spacing="12">
        <TextBlock
            Text="这段文本填满父布局的内容区。"
            TextWrapping="True" />

        <TextBlock
            Mode="Alert"
            AlertType="Info"
            Title="设置已更新"
            Description="下一次启动时生效。"
            ShowIcon="True" />
    </StackPanel>
</Border>
```

720 只用于限制演示父容器。业务界面需要跟随整个父布局伸缩时，删除父容器的 Width 即可；不需要给 TextBlock 重复计算或填写 Width。

### ScrollViewer 内的自动换行

本版增加：

```xml
<ScrollViewer HorizontalScrollEnabled="False">
    <StackPanel Padding="18" Spacing="12">
        <TextBlock Text="跟随可用宽度换行，不生成横向超长内容。" TextWrapping="True" />
    </StackPanel>
</ScrollViewer>
```

C++：`scroll.SetHorizontalScrollEnabled(false)`。

默认值仍是 true，保留既有二维滚动界面。设为 false 时，ScrollViewer 把有限的 viewport 宽度传给子布局，垂直方向继续允许滚动；窗口改变大小后重新按实际可用宽度测量，更新换行和高度。不要在需要显示超宽表格的 ScrollViewer 上随意关闭横向滚动。

### 底层修正

- UIElement::Measure 在调用 MeasureOverride 前，先扣除 Margin，并以显式 Width/Height 限制传给子控件的可用尺寸。
- StackPanel、Grid 增加自身 Padding；Measure 和 Arrange 使用同一内容区。
- Grid 在列宽确定后按实际跨列宽度复测子控件，再计算自动行高，避免文本已换行但自动行高度仍是旧值。
- 普通 TextBlock 的换行测量遵守实际有限可用宽度；Alert 继续保留标题、描述、操作区和关闭动画。

## 二、Popover 集成 Popconfirm

参考来源：Ant Design 官方 Popconfirm 页面，https://ant.design/components/popconfirm-cn 。

参考范围是靠近触发器的轻量确认、标题/描述、图标、确认/取消、条件触发、异步等待、十二方向及边界调整。这里是 LumaUI 原生 API 的实现，不引入 React、Promise、DOM 或独立的公开 Popconfirm 控件。

普通模式不变：

```xml
<Popover Title="帮助" Content="这里是普通补充说明。" Placement="Top">
    <Button Text="帮助" Width="100" Height="38" />
</Popover>
```

启用确认模式：

```xml
<Popover
    Name="deleteConfirm"
    Mode="Confirm"
    Title="删除这个项目？"
    Description="此操作无法撤销。"
    OkText="删除"
    CancelText="取消"
    OkDanger="True"
    ShowIcon="True"
    Placement="BottomLeft">
    <Button Text="删除" Danger="True" Width="120" Height="38" />
</Popover>
```

也兼容 `Mode="Popconfirm"`。默认是 Normal，不会让现有普通 Popover 自动出现确认按钮。

### 常用属性

| 属性 | 含义与默认值 |
|---|---|
| Mode | Normal / Confirm，默认 Normal |
| Title | 标题；建议明确填写与业务操作对应的内容 |
| Description / Content | 共用描述文本；不需要描述时指定空字符串 |
| OkText / CancelText | 默认 OK / Cancel；可本地化 |
| ShowCancel | 是否显示取消按钮，默认 true |
| ShowIcon / Icon | 确认模式显示状态图标，默认 true / AlertWarning |
| IconColor | 未指定时使用 Window 主题 Warning 色 |
| OkType | 确认按钮类型，默认 Primary |
| OkDanger | 确认按钮危险操作样式，默认 false |
| OkDisabled / CancelDisabled | 独立禁用相应按钮 |
| Disabled / IsEnabled | 是否禁用触发器；Disabled=true 或 IsEnabled=false 禁止打开 |
| Trigger | Click / Hover / Focus，默认 Click；确认操作推荐 Click |
| Placement | 十二种相对位置，默认 Top |
| AutoAdjustOverflow | 默认 true；必要时尝试相反方向 |
| Arrow | 是否显示箭头，默认 true |
| PopupWidth | 默认 300 DIP；设值下限 140 DIP，但仍受 Window 实际可用区域限制 |
| PopupHeight | 默认自动测量；非正数恢复自动高度；普通模式自动高度至少 128 DIP |

Title、Description、按钮文字等通过统一 PropertyEngine 设置，可沿用已有样式与 StaticResource 解析。

### 回调和确认结果

```cpp
static LUI::PopoverConfirmResult OnConfirm(
    LUI::Popover& sender, void* context)
{
    // Validate and execute the application action here.
    // Return KeepOpen when validation fails and the user should retry.
    return LUI::PopoverConfirmResult::Close;
}

static void OnCancel(LUI::Popover& sender, void* context)
{
    // The user explicitly activated Cancel.
}

static bool OnOpening(LUI::Popover& sender, void* context)
{
    // Return false to skip opening. The application owns any bypass action.
    return true;
}

static void OnOpenChanged(
    LUI::Popover& sender, bool open, void* context)
{
    // open=false is raised after the popup is actually removed.
}

// Call after successfully loading the Window layout.
LUI::Popover* confirm = dynamic_cast<LUI::Popover*>(
    window.FindName(L"deleteConfirm"));
if (confirm)
{
    confirm->SetOpeningHandler(&OnOpening, nullptr);
    confirm->SetConfirmHandler(&OnConfirm, nullptr);
    confirm->SetCancelHandler(&OnCancel, nullptr);
    confirm->SetOpenChangedHandler(&OnOpenChanged, nullptr);
}
```

三个返回值：

- Close：操作已完成，请求关闭。
- KeepOpen：保持弹出层和可操作按钮，例如验证未通过。
- Pending：进入等待，确认按钮显示 Loading，确认/取消按钮暂时禁用，阻止重复提交。

内层 Button 只是触发器的视觉内容，不在显示确认框前调用该 Button 的业务 Click。实际业务动作应放在 Popover 的 ConfirmHandler 中，而不是绑在触发器 Button 上。

### 异步完成

在 ConfirmHandler 中读取 `sender.ConfirmationId()`，保存为本次操作的 token，再返回 Pending。

业务任务完成后，必须回到拥有该 Window 的 UI 线程调用：

```cpp
// token was captured inside the corresponding ConfirmHandler.
// The application must keep sender alive until this UI-thread completion.
const bool accepted = sender.CompleteConfirm(token, true);
```

第二个参数为 false 时，保留弹窗并恢复按钮可操作状态，可更新 Description 提示错误。true 请求关闭。弹窗已经关闭、被其他弹窗替换、正在关闭或 token 已过期时，返回 false，不修改后来的弹窗。

Pending 时允许用户通过 Escape 或点击外部关闭弹窗；这不会取消业务层自己的任务，但使后续旧 token 的结果失效。不要用 token 代替 C++ 对象生命周期管理：业务代码仍须保证回调上下文、Window 和 Popover 在使用期间有效，并在销毁前撤销未完成任务或断开投递。

不要在同步控件回调中直接 delete 事件发送者/Window；需要更换页面或销毁对象时，使用现有 Dispatcher/Post 延后执行。

### 输入、焦点和关闭语义

- 触发器在同一区域按下并松开才执行；移出松开、丢失捕获不会误开确认框。
- 使用统一 Hand 光标，支持键盘 Enter/Space 和 Button 文字中的 `&` mnemonic。
- 确认/取消是真实 Button，沿用 Hover/Pressed/Focus、Tab/Shift+Tab、Enter/Space。
- 打开时优先把焦点给 Cancel；取消按钮隐藏或禁用时，选择可用的 OK。
- CancelHandler 仅对应显式取消按钮/Cancel()；Escape、点击外部或程序 Close() 只关闭，不执行确认，也不伪造 Cancel 按钮事件。
- OpenChanged(false) 在 Window 实际移除弹窗后触发一次，而不是一请求关闭就提前通知。
- Window 的延后关闭消息带有弹窗代号，旧消息不会误关新弹窗。

### 布局与原生边界

十二种 Placement：Top、TopLeft、TopRight、Bottom、BottomLeft、BottomRight、Left、LeftTop、LeftBottom、Right、RightTop、RightBottom。

自动高度按标题、描述、图标、按钮和 Padding 计算。两个按钮放不下时分为两行；窗口太矮时保留操作区、描述区滚动。箭头根据实际方向绘制。Window 大小或触发器位置变化后重新计算弹出位置。

与浏览器版本的边界规则有一个明确区别：LumaUI 使用当前 HWND 内的 windowless popup，不创建超出宿主窗口的新浮窗。AutoAdjustOverflow=true 时先尝试相反方向；最终所有方向都被限制在宿主客户区内，即使关闭自动翻转也保留这一安全限制。不是实现 Ant DOM 的全部溢出策略。

原有 ContentFactory 继续用于 Normal 模式的自定义内容；Confirm 模式使用内置的统一标题/描述/图标/操作区，不调用 ContentFactory。

## 三、LumaDemo

- 左侧树的 TextBlock 页面：短文本、720 DIP 父容器、嵌套 Padding、auto-width 普通文本与原有 10 个 Alert 示例。
- 既有 Popover 页面：保留 3 个普通 Popover，增加 21 个确认示例，覆盖基础确认、本地化、仅确认、条件跳过、禁用、自定义图标、验证不关闭、模拟异步、十二方向和窄宽度。
- 异步示例仅使用既有 Master Timer 模拟 1 秒等待，不执行网络访问或真实删除；支持成功、失败保留、外部关闭后忽略旧结果。
- 示例代码为 PopoverDemo.h/.cpp；私有弹出内容为 LumaUI/src/PopoverPopup.h/.cpp，各自独立文件。
- 磁盘 XAML、打包输入、RCDATA 加密 ZIP 三份布局相同。

## 四、验证与构建

实际执行的便携回归：

| 测试 | 结果 |
|---|---:|
| TextBlockRegression，ASan/UBSan | 1,092 项断言通过 |
| PopoverLayoutRegression，ASan/UBSan | 1,116 项断言通过 |
| ListViewRegression，ASan/UBSan | 2,894 项断言通过 |
| TabHeaderRegression | 260 项断言通过 |
| InteractionRegression | 378 项断言通过 |
| 合计 | 5,740 项断言通过 |

另有 975 项源码/工程/XAML/资源一致性检查、20 个公开头文件与 24 个控件相关实现单元的独立语法检查。测试直接编译相关真实源码；Win32、图形设备和部分文字/宿主功能使用测试替身。未执行 Windows SDK/MSBuild 编译链接，也未做 Windows 实机 GUI 测试；这些结果不是 Windows 构建成功声明。

本版更改布局与弹出层接口、新增编译单元，应解压完整包至新目录，打开根 LumaSln.sln，执行 Clean Solution → Rebuild Solution → Release | x64。不要混用旧 .obj/.lib。LumaDemo.rc 及加密资源包已保留在工程内。Release 的 /MT、/GS-、/sdl-、可执行程序 /NXCOMPAT:NO 保持既有配置。

相关测试命令：

```text
python Tests/TextBlockRegression/run.py --sanitize
python Tests/PopoverLayoutRegression/run.py --sanitize
python Tests/ListViewRegression/run.py --sanitize
python Tests/TabHeaderRegression/run.py
python Tests/InteractionRegression/run.py
python Tests/ControlSplitRegression/run.py
python Tests/validate_v1196.py
```

便携测试需要 Python 3 和支持 C++17 的 clang++ 或 g++；--sanitize 还需要对应编译器的 AddressSanitizer/UndefinedBehaviorSanitizer 运行库。
