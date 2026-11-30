# LumaSln v1.20.3 — Navigation 收起态

## 本次行为

基于 v1.20.2 补齐侧栏的图标收起态，不创建另一套导航控件。

- 展开：图标、名称、附加文字；Inline 模式按原有 OpenKeys 展开分支。
- 收起：只绘制一级操作项/一级子菜单的图标，不显示名称、Extra、展开箭头、分组标题、分隔线和内嵌二级行。
- 分组是组织标签，不增加一个可点击的导航层级。分组中的一级操作项仍出现在图标栏中；二级子项只在其子菜单弹出层中出现。
- 没有指定 Icon 的一级项使用共享 File 图标，一级子菜单使用 Menu 图标，不再用名称首字母冒充图标。
- 有子菜单：Hover 后侧向弹出，移动到另一个一级图标可以切换；进入弹出菜单后保持打开，第三层继续 Hover 打开。
- 无子菜单：Hover 显示 Title 或 Label 提示，单击执行原来的 ItemClick。有效子菜单不用系统 Tooltip，以免挡住弹出菜单。
- 收起态强制使用 Hover，不受展开态 TriggerSubMenuAction="Click" 限制；展开后恢复配置，未覆盖该属性值。
- 已通过 Hover 打开的根菜单，再点击同一个根图标不会意外关闭。禁用项不打开或激活。
- 当前选中项保留；收起后以其一级祖先的图标状态指示当前分支。仅 Hover 不触发页面导航。
- 模式切换、项目删除/禁用会取消待打开菜单。布局重算不能让静止鼠标抢走键盘操作；关闭后真实移动可重新激活 Hover。

## XAML

推荐用 Auto 列承载 Navigation，让父布局也随收起宽度改变。固定 250 的父列不会因为子控件变成64宽就自动缩小。

```xml
<Grid Columns="Auto,*" Padding="12">
    <Navigation
        Name="mainNavigation"
        Mode="Inline"
        Width="240"
        Collapsed="True"
        CollapsedWidth="64"
        SelectedKey="documents"
        OpenKeys="work"
        TriggerSubMenuAction="Click"
        Margin="0,0,12,0">

        <NavigationItem Key="home" Label="首页" Icon="Home" />

        <NavigationSubMenu Key="work" Label="工作区" Icon="Folder">
            <NavigationItem Key="documents" Label="文档" Icon="File" />
            <NavigationItem Key="images" Label="图片" Icon="Eye" />
            <NavigationSubMenu Key="tools" Label="工具" Icon="Settings">
                <NavigationItem Key="import" Label="导入" Icon="Download" />
                <NavigationItem Key="export" Label="导出" Icon="Upload" />
            </NavigationSubMenu>
        </NavigationSubMenu>

        <NavigationItem Key="help" Label="帮助" Icon="Question" />
    </Navigation>

    <TextBlock Grid.Column="1" Text="业务页面内容区" />
</Grid>
```

即使以上配置写了 Click，收起时 Folder 及其弹出的 Tools 子菜单也通过 Hover 打开。

`Collapsed` 在 Inline、Vertical 两种侧边模式都生效。Horizontal 不显示图标收起栏；该偏好暂存，回到侧边模式后生效。

`InlineCollapsed` / `SetInlineCollapsed` 保留为同一状态的兼容入口，不保留两套收起实现；此版本中 Vertical 也接受它。不要同时绑定两个名称。若 XAML 同时明确写出两者，以 Collapsed 为准。初始收起值延迟到其他属性和子项读取后应用，Width/Mode/Collapsed 在 XAML 中的书写顺序不影响初始布局。

## C++

```cpp
navigation.SetMode(LUI::NavigationMode::Inline);
navigation.SetWidth(240.0f);
navigation.SetCollapsedWidth(64.0f);
navigation.SetCollapsed(true);   // 只显示一级图标
navigation.SetCollapsed(false);  // 恢复宽度、名称与原有内嵌分支

// 现有代码仍然有效：
navigation.SetInlineCollapsed(true);

// 查询配置与实际呈现：
const bool requested = navigation.Collapsed();
const bool railVisible = navigation.IsCollapsedRail();
```

示例切换按钮：

```cpp
static void ToggleNavigation(
    LUI::Button&, LUI::RoutedEventArgs&, void* context)
{
    LUI::Navigation* navigation = static_cast<LUI::Navigation*>(context);
    if (navigation)
        navigation->SetCollapsed(!navigation->Collapsed());
}
```

`SetCollapsed` / `SetInlineCollapsed` 共用实现；变化时通知 `Collapsed` 和 `InlineCollapsed` 属性。原 SelectionChanged、OpenChanged、ItemClick 回调保持。

收起时通过 Navigation 静态类型调用 SetWidth 或通过 PropertyEngine 设置 Width，会更新展开时恢复的宽度；改变当前图标栏宽度请使用 SetCollapsedWidth。UIElement 基类的 SetWidth 是非虚函数，直接用 UIElement 指针改 Width 不是展开宽度设置入口。

## 状态、滚动、输入

默认图标栏宽64 DIP，开菜单延时100ms、关闭延时150ms，均由现有10ms Master Timer调度。SubMenuOpenDelay/CloseDelay 可修改；设置0仍通过下一次 Master Timer 处理，不创建额外计时器。

展开的分支状态保存于模型，不会因 Hover 打开临时子菜单而被改写。当前深层选中项不变；收起时可将其一级图标滚到可见范围，展开时恢复之前的纵向偏移（内容变动时按有效范围限制）。通过 SetOpenKeys 主动修改分支状态仍然有效。

Tab 进入/离开控件，上下键切换一级图标，右键（方向键）/Enter打开子菜单，Esc或左方向键按现有菜单规则退出。键盘只移动焦点，不因为移动到另一个图标而自动切换业务页面。鼠标可操作项使用 Hand，禁用项使用 Arrow。

弹出菜单继续复用 PopupMenu，空间足够时从图标行右侧、顶部对齐打开；靠右时向左翻转，底部不足时限制在客户区，超高时滚动。菜单仍是 Window 内浮层，不能越出宿主 HWND。

## Demo 的位置

在左侧分类树的 Navigation 分类中点击 Navigation 展示页。

第一子页现在是 **Collapsed sidebar**，默认就能看到5个一级图标，不需要先寻找折叠按钮。Folder和Settings含子菜单，Archive提供第三级菜单，Help没有子菜单，最后一个图标禁用。

点 **Expand navigation** 展开，再点 **Collapse to icons** 收起。状态文字同时说明当前模式；Inline/Vertical切换不会强制取消收起。保留原来的 Layouts 与 Overflow and selection 子页。

选中 Library → Documents、Images、Archive 中的叶子会切换右侧 Documents 预览；Administration → Settings 切换 Settings 预览；Overview/Help切回Overview。Hover根图标本身不会切换预览。

磁盘 MainWindow.xaml、Resources/MainPackageInput/MainWindow.xaml、RCDATA 中的加密 MainWindowPackage.zip 已同步。仍为 STORE + ZipCrypto，密码沿用 LumaDemo#2026。

## 构建与范围

使用完整包，打开根 LumaSln.sln，Clean Solution → Rebuild Solution → Release | x64。必须重新编译资源文件，否则 EXE 仍可能显示旧布局。

本版未替换 Gallery 分类树、未改动普通 Menu/Popover 的 Click 语义，也没有新增公开控件或 Win32 Timer。具体测试记录见 VERIFICATION_V1203.md；便携测试不等价于 Windows SDK 编译或真实 GUI 验收。

参考：Ant Design Menu 的缩起内嵌菜单、tooltip、inlineCollapsed、triggerSubMenuAction：
https://ant.design/components/menu-cn/
这是 LumaUI 的原生实现；Collapsed 对 Vertical 的支持以及收起时强制 Hover 是本项目约定，不是宣称 Ant Design API 原样支持这些扩展。
