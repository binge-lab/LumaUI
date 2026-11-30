# LumaSln v1.20.14 — FloatPanel 统一消息、通知、气泡与对话框

基线：LumaSln v1.20.13（WrapPanel 瀑布流版）。本版合并弹层实现，而不是长期维护同义控件。

## 1. 控件结构与兼容边界

公开的浮层容器只有 FloatPanel，继承关系保持 UIElement → FrameworkElement → Panel → FloatPanel。

| 模式 | 用途 |
|---|---|
| Fixed | 固定锚点面板；Demo 的 Message/Notification 在此基础上组合 |
| Free | 自由拖动 |
| SnapEdges | 吸附及已有的自动收入细线 |
| Drawer | 原有四向抽屉 |
| Popover | 本版新增的锚点气泡／气泡确认 |
| Dialog | 本版新增的居中对话框／确认对话框 |

已删除 Popover.h/.cpp、私有 PopoverPopup.h/.cpp、ModalDialog.h/.cpp，以及原来的 PopoverDemo.h/.cpp。工程编译项、Filters、聚合头文件、XAML 标签工厂和属性分支同步移除。没有类型别名或独立兼容类；历史版本文档保留原名称用于说明历史。

Window::ShowModal/CloseModal/ActiveModal 已移除。使用 Window::AddFloatPanel、FloatPanel::Open/Close 和 Window::ActiveModalPanel。Window::HasModal 表示当前是否有屏蔽整个宿主的 Drawer/Dialog，不表示任意普通浮层。

Message 和 Notification 是 Demo 中由 FloatPanel 组合的用例，不是新增两个公开控件，也没有新增全局单例消息服务。需要自己的队列、业务 Key 和数量限制时，可以复用 Examples/LumaDemo/FloatingFeedbackDemo 的实现思路。控件库本身提供通用的计时、标准内容和事件能力。

## 2. Demo 位置

左侧分类树 → Layout & containers → FloatPanel。该页包含：

- 工具栏 / 抽屉：保留 Fixed/Free/SnapEdges、自动收入、多行编辑框右下角工具栏、局部依附和原有四向抽屉。
- Message：默认选中；顶部居中，Info/Success/Warning/Error/Loading，固定显示、同 Key 更新、关闭全部。
- Notification：四角、标题/描述/关闭按钮/操作按钮，自动关闭进度、Hover 暂停、更新和清空。
- Popover / 确认：迁移原普通 Click/Hover/Focus、条件打开、禁用、图标、本地化、验证保留、异步结果、十二方位和窄窗口示例。
- Dialog：带输入框的表单、第一层打开第二层、异步确认，以及 Dialog 内的 Popover 和 TextBox 右键菜单。

主展示页面由43个变为41个；独立 Popover 和 Modal 页已删除，控件树和 Tab 保持双向同步。示例中的保存、加载和确认均为本地逻辑，不发送网络请求。

## 3. Message / Notification 的通用能力

原设计参考：Ant Design Message 与 Notification（文档链接见文末）。本实现是原生 LumaUI 的窗口内反馈，不是网页 DOM、系统 Toast 或 Windows 通知中心。

| 示例策略 | 实际实现 |
|---|---|
| Message | 位于内容区顶部居中，默认3000ms；0表示不自动关闭；Loading 等待后原位改为 Success |
| Notification | 左上/右上/左下/右下，默认4500ms；含关闭和可选操作按钮 |
| Key | 同位置分组内的相同 Key 复用已有面板，不重复增加窗口；重新设置计时 |
| 排列 | 按实际面板高度排列，间距10 DIP；同一位置最多3条，超过后替换最旧条目 |
| 短窗口 | 当同组高度超过可用区域时关闭最旧条目，保留能放入的新条目 |
| 悬停 | PauseOnHover=True 暂停剩余时间；离开后继续，而不是每次恢复完整倒计时 |
| 宿主不可见 | 隐藏、最小化或移动缩放暂停计时；恢复后继续 |
| 点击操作 | Notification 的“查看详情”打开本地表单 Dialog |
| 焦点 | 打开被动提示不抢编辑焦点；有实际操作按钮的通知仍可点击 |

Demo 使用15个惰性创建的槽位：3条 Message + 每角3条 Notification。关闭后保留槽位供复用，不无限累积 FloatPanel。Key/数量/位置排列属于 Demo 策略，不是 FloatPanel 内置的全局消息队列。

可以不依赖 Demo，直接创建一个提示：

```cpp
LUI::FloatPanel* message = new LUI::FloatPanel();
message->SetOpen(false);
message->SetMode(LUI::FloatPanelMode::Fixed);
message->SetAnchor(LUI::FloatPanelAnchor::Top);
message->SetDragHandleVisible(false);
message->SetWidth(340.0f);
message->SetPadding(LUI::Thickness(12.0f));
message->SetEdgeMargin(16.0f);
message->SetDescription(L"保存成功");
message->SetTone(LUI::FloatPanelTone::Success);
message->SetShowIcon(true);
message->SetClosable(false);
message->SetPauseOnHover(true);
message->SetAutoCloseDelay(3000); // 毫秒；不是 Ant Design API 的秒
if (!window.AddFloatPanel(message))
{
    delete message;
    return;
}
message->Open(); // 成功添加后由 Window 拥有
```

通用属性：Description、Tone、ShowIcon、Icon、IconColor、ActionText、Closable、AutoCloseDelay、PauseOnHover、ShowAutoCloseProgress。C++ 有对应的 Set... 方法。SetAutoCloseDelay / RestartAutoClose 会重置计时；Close 保留对象，Open 恢复。ActionText 通过 SetActionHandler 接收点击。

Description / Confirmation 等属性启用可选的内部标准内容。已经明确添加子布局时，以该布局为准，不叠加第二套正文或自动生成确认按钮。复杂通知可直接放 Grid、StackPanel、TextBlock、Button。

## 4. FloatPanel Popover

触发器与面板分离；面板声明在 Window.FloatPanels，而不是包住触发器：

```xml
<Window Title="FloatPanel example" Width="1000" Height="700">
    <StackPanel Padding="24" Spacing="12">
        <Button Name="helpButton" Text="帮助" Height="38"
                HorizontalAlignment="Left" />
    </StackPanel>

    <Window.FloatPanels>
        <FloatPanel Name="helpPanel"
                    Mode="Popover"
                    IsOpen="False"
                    AnchorTarget="helpButton"
                    Trigger="Click"
                    Placement="BottomLeft"
                    Width="300"
                    Padding="14"
                    ShowDragHandle="False"
                    Closable="False"
                    Arrow="True"
                    Title="操作说明"
                    Description="点击外部或按 Esc 关闭。" />
    </Window.FloatPanels>
</Window>
```

重要区别：

- **AnchorTarget** 是定位气泡的触发器，气泡可以显示在其外侧。
- **PlacementTarget** 仍是限制面板活动的容器边界；不等同于触发器。
- 设置 AnchorTarget 后，触发器隐藏、离开当前页或被销毁时，Popover 会关闭；不会继续显示在旧坐标。
- 十二方向：Top/TopLeft/TopRight、Bottom/BottomLeft/BottomRight、Left/LeftTop/LeftBottom、Right/RightTop/RightBottom。
- AutoAdjustOverflow 先检查反向是否更合适，然后始终限制在宿主可用区域内。即使关闭自动翻转，也仍做边界约束，不创建跨出 HWND 的新系统窗口。
- Trigger=Manual/Click/Hover/Focus。Hover 默认打开延时100ms、关闭延时180ms；C++ SetTriggerDelays 可修改。经过触发器和面板之间的窄间隙不会立刻关闭。
- Click 由 Window 统一路由：打开时不先执行触发器本身的业务 Click；Enter/Space 可以触发。真正业务动作应放在确认或面板内按钮回调中。
- CloseOnOutsideClick、KeyboardDismiss、Disabled 控制关闭和禁用；Esc 后不会因同一静止 Hover/Focus 立即再打开。

正文可放任意子布局。未显式设 Height 时，标准内容自动测量；可用高度不足时正文滚动，底部操作区域优先保留。短宽度下按钮纵向排列。

### 确认、校验与异步

同一个 FloatPanel 增加：

```xml
Confirmation="True"
ShowIcon="True"
Tone="Warning"
OkText="确定"
CancelText="取消"
```

回调类型：

```cpp
static LUI::FloatPanelConfirmResult OnConfirm(
    LUI::FloatPanel& panel, void* context)
{
    // 校验未通过可返回 KeepOpen。
    // 需要异步时在这里保存 panel.ConfirmationId()，然后返回 Pending。
    return LUI::FloatPanelConfirmResult::Close;
}

panel.SetConfirmHandler(&OnConfirm, context);
```

返回值：Close 关闭、KeepOpen 保留、Pending 显示 Loading 并禁止重复确认/取消。

异步完成后回到 UI 线程调用 `CompleteConfirm(savedToken, true)`；false 表示恢复按钮并保留面板。关闭、重新打开、重试、模式改变会使旧 token 失效；旧完成通知不会关闭新会话。token 不是对象生命周期管理，应用仍须保证面板对象及回调上下文存活。所有 UI 操作保持 UI 线程亲和性。

SetOpeningHandler 的 bool 回调可阻止打开；SetCancelHandler、SetOpenChangedHandler 提供取消与状态通知。关闭图标、Esc 和外部点击是关闭操作，不会冒充用户点击确认或取消按钮。

## 5. FloatPanel Dialog

```xml
<Window.FloatPanels>
    <FloatPanel Name="editorDialog"
                Mode="Dialog" IsOpen="False"
                Title="编辑项目" Width="540" Height="350"
                Padding="16" Mask="True" MaskClosable="True"
                KeyboardDismiss="True" Closable="True"
                TransitionDuration="180">
        <StackPanel Spacing="12">
            <TextBox Name="dialogInput" Placeholder="项目名称" Height="38" />
            <TextBox Name="dialogNotes" AcceptsReturn="True" Height="120" />
            <Button Name="dialogSave" Text="保存" Height="38" />
        </StackPanel>
    </FloatPanel>
</Window.FloatPanels>
```

通过 FindName 获取 FloatPanel，调用 Open/Close。自定义保存按钮继续使用正常 Button::SetClickHandler；调用 Close 只隐藏，内容不会被销毁。默认标准 Dialog 也可以只给 Title、Description、Confirmation，让框架生成确认区。

行为：

- Dialog 居中，支持淡入淡出；TransitionDuration 也可设置为0，立即完成。Drawer 原有滑动仍保留。
- 默认遮罩会拦截底层鼠标；有遮罩且未指定 PlacementTarget 的 Dialog/Drawer 是整个 Window 的模态作用域，Tab/Shift+Tab 在其内循环。
- 关闭后在可行时返回原控件焦点，嵌套 Dialog 返回前一层；异步关闭或关联菜单仍在关闭时延后恢复焦点，避免错误销毁回调对象。
- Dialog 中可以打开锚点 Popover 和 TextBox 默认右键菜单；Esc 优先关闭临时菜单，再处理顶层 FloatPanel。
- PlacementTarget 保持局部语义：局部 Dialog/Drawer 的遮罩只限制目标区域，目标外仍可操作，不做全 Window 焦点锁定。
- 不启动阻塞式 DoModal 或嵌套消息循环。业务通过 Open/Close、确认/取消和 AfterOpenChanged 回调取得结果。
- 底层仍保留一个 PopupMenu 临时槽；FloatPanel 不占用该槽，本版不是改成任意层通用 Popup 宿主。

Mask、MaskClosable、KeyboardDismiss、MaskColor、TransitionDuration 复用 Drawer 已有实现；原 Drawer* C++方法和XAML配置继续兼容。

## 6. 迁移对照

| 旧接口 | 本版 |
|---|---|
| `<Popover><Button .../></Popover>` | 页面上普通 Button + Window.FloatPanels 中 Mode=Popover、AnchorTarget |
| Popover Mode=Confirm | FloatPanel Mode=Popover、Confirmation=True |
| PopoverPlacement / PopoverTrigger | FloatPanelPlacement / FloatPanelTrigger |
| PopoverConfirmResult | FloatPanelConfirmResult |
| PopupWidth / PopupHeight | FloatPanel Width / Height |
| Popover ContentFactory | 在打开前 AddChild，或 Opening 回调中按需构造一次实际子布局 |
| Window::ShowModal(content, ...) | 创建 Mode=Dialog 的 FloatPanel，添加内容，交给 Window::AddFloatPanel 后 Open |
| Window::CloseModal() | 保存的 FloatPanel 指针/FindName 结果调用 Close |
| Window::ActiveModal() | Window::ActiveModalPanel() |

需要重新编译所有依赖；不支持链接旧版静态库。原 Popover/Modal 专用页移至 FloatPanel 子页，原有24个气泡/确认锚点已迁移，普通工具栏与抽屉例子保留。

## 7. 工程、资源和约束

新增 FloatPanelContent（私有标准内容）、FloatPanelPresentation、FloatPanelPresentationProperties、WindowFloatPresentations；Demo 新增 FloatingFeedbackDemo、FloatConfirmationDemo。每个可读代码单元已加入 vcxproj / filters，不增加 Windows HWND、Win32 Timer、STL、项目模板或第三方运行库。

仅使用既有 Application Master Timer。无可见计时提示/动画时，不因关闭的提示持续申请重绘。Hover 触发器仍需在现有时钟中检测鼠标；无关 Fixed/Free 面板跳过计时提示处理。

MainWindow.xaml、Resources/MainPackageInput/MainWindow.xaml 和 RCDATA 的 MainWindowPackage.zip 已一致更新。包采用原来的 STORE ZIP + ZipCrypto，示例密码 LumaDemo#2026；它用于资源兼容与混淆，不提供现代强加密。

Release 保持 /MT、/GS-、/sdl-，可执行目标保持 /NXCOMPAT:NO。请新目录解压，根 LumaSln.sln → Clean → Rebuild → Release|x64。不要保留已删除的 Popover.obj / ModalDialog.obj，不能混用旧 .lib / .res。

## 8. 参考与验证边界

参考文档（交互设计，不是引入 React API）：
- https://ant.design/components/message-cn/
- https://ant.design/components/notification-cn/

本版没有声称实现 Ant Design 的 React Context、Promise API、Semantic DOM、CSS placement、全部浏览器动画、系统通知中心或独立屏幕级浮窗。实际支持内容以上述原生接口和 Demo 为准。

便携测试范围详见 VERIFICATION_V12014.md。尚未进行 Windows SDK/MSBuild 全工程编译链接、真实 Win32 消息/字体/剪贴板/可访问性或 GPU 像素级验收。
