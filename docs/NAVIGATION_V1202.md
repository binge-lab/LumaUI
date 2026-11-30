# LumaSln v1.20.2 — Navigation 导航控件

基线：v1.20.1。参考资料：Ant Design Menu 官方中文文档，https://ant.design/components/menu-cn/ （2026-10-14 查阅）。

本版新增 `Navigation`，不替换已有 `MenuBar`、`PopupMenu`、`TreeView`、`TabControl`。Ant Design 文档提供顶部、内嵌、垂直、折叠、分组及选中/展开的参考模型；本版用 LumaUI 原生 C++/Direct2D 和现有 PopupMenu 实现相应交互，不依赖浏览器或 React。接口并非 Ant API 的逐项复刻。

## 一、三种布局与折叠

| Mode | 表现 |
|---|---|
| Horizontal | 顶部单行导航；子菜单向下弹出，受边界约束时翻转；选中项/包含选中后代的标题显示下方指示线。 |
| Vertical | 纵向导航；子菜单在标题旁边弹出，右侧不够时向左；不把子项展开在导航内部。 |
| Inline | 纵向导航；子菜单缩进展开，内容超高时使用内部 OverlayScrollBars。 |

`Mode` 默认 `Vertical`。`InlineCollapsed=True` 只影响 Inline：宽度暂时使用 `CollapsedWidth`，显示图标或标题首字，子菜单改为侧边弹出，叶子可显示 Tooltip。展开后恢复之前的显式 Width（包括自动宽度值）和之前的内嵌展开分支。

`Accordion=True` 保持每个同父层级最多一个展开分支。关闭某分支同时关闭它的后代展开状态。分组不是可选项，也不是折叠按钮。

容器遵守父布局可用空间、自身 Padding 和 Margin。折叠侧栏建议放在 `Grid Columns="Auto,*"` 的 Auto 列中；放进固定宽度列时，列宽不会因为子控件缩小而自动缩小。

## 二、XAML

```xml
<Grid Columns="Auto,*" Padding="16">
    <Navigation
        Name="mainNavigation"
        Mode="Inline"
        Width="248"
        CollapsedWidth="64"
        Accordion="True"
        SelectedKey="overview"
        OpenKeys="workspace"
        Margin="0,0,16,0">

        <NavigationItem Key="overview" Label="概览" Icon="Home" />

        <NavigationSubMenu Key="workspace" Label="工作区" Icon="Folder">
            <NavigationItem Key="documents" Label="文档" Icon="File" Extra="12" />
            <NavigationItem Key="members" Label="成员" Icon="User" />
            <NavigationSubMenu Key="settings" Label="设置" Icon="Settings">
                <NavigationItem Key="appearance" Label="外观" Icon="Palette" />
                <NavigationItem Key="network" Label="网络" Icon="Link" />
            </NavigationSubMenu>
        </NavigationSubMenu>

        <NavigationGroup Key="other" Label="其他">
            <NavigationItem Key="help" Label="帮助" Icon="Question" />
            <NavigationItem Key="locked" Label="暂不可用" Disabled="True" />
        </NavigationGroup>

        <NavigationDivider Dashed="True" />
        <NavigationItem Key="exit" Label="退出" Icon="Close" Danger="True" />
    </Navigation>

    <TabControl Name="contentTabs" Grid.Column="1">
        <TabItem Header="概览"><TextBlock Text="概览内容" /></TabItem>
        <TabItem Header="文档"><TextBlock Text="文档内容" /></TabItem>
    </TabControl>
</Grid>
```

Navigation 接收数据模型标签，不接收任意 UIElement 子控件。支持 `NavigationItem`、`NavigationSubMenu`、`NavigationGroup`、`NavigationDivider`；也可用 `NavigationItem Type="SubMenu/Group/Divider"`。除 Divider 外均需非空且唯一的 Key；Key 是稳定标识，不按标题或显示下标查找。Divider 使用自动内部键。深度最多16层，重复 Key、非法父子类型或过深树会加载失败。

`Label`（兼容 `Text`）、`Icon`、`Extra`、`Title`、`Key` 可解析字符串 StaticResource。Label 支持 `&` 助记键，在 XML 中写作 `&amp;Home`；显示字面量 `&` 使用 `&amp;&amp;`。模式、主题等枚举不区分大小写；Key 区分大小写。

根 `SelectedKey`、`SelectedKeys`、`OpenKeys` 在子项读取完成后设置，因此不依赖 XML 属性顺序。多键用 `|` 分隔；使用此字符串属性时不要在 Key 中包含 `|` 或首尾空白。

## 三、选中状态不等于焦点和鼠标悬停

- `SelectedKey/SelectedKeys`：已选择的业务页面或功能。
- `FocusedKey()`：键盘当前操作项；方向键移动不自动执行业务。
- `HoveredKey()`：鼠标当前位于的行；不改变已选项。
- `OpenKeys()`：展开分支。Inline 展开时返回内嵌展开键；其他模式返回当前实际弹出路径。

```cpp
navigation.SetSelectedKey(L"documents");
navigation.SetItemOpen(L"workspace", true);
navigation.EnsureItemVisible(L"documents");
navigation.SetInlineCollapsed(true);
navigation.SetInlineCollapsed(false);
```

`SetSelectedKey` 只设置状态，不会自动切换 Tab，也不会自动展开祖先。需要显示位置时调用 `EnsureItemVisible`；应用页面切换由回调完成。

`SetSelectedKeys` 原子检查键是否合法，非法/不可选键导致整个请求失败。单选模式不允许多个不同键。程序可选中禁用项以恢复业务路由，但用户不能激活禁用项。`Selectable=False` 关闭用户选择改变，仍会触发叶子的点击回调；`Multiple=True` 下点击已选叶子取消选择。

`SetOpenKeys` / `SetItemOpen` 设置的是保留的内嵌展开状态；Vertical、Horizontal 或折叠侧栏需要主动弹出时调用 `OpenSubMenu(rootKey, keyboard)`。该 API 从当前已绘制的根级菜单开始，后续层级由共享 PopupMenu 导航。隐藏在水平 More 内的根菜单先打开 More。`CloseSubMenus()` 关闭浮出菜单，不清除已保存的内嵌展开分支。这是本地实现与 Ant 完整受控 popup openKeys 的区别。

## 四、C++ 建模和事件

```cpp
#include <LumaUI/UI/Navigation.h>
#include <LumaUI/UI/TabControl.h>

static void OnNavigate(
    LUI::Navigation&,
    const LKT::String& key,
    void* context)
{
    LUI::TabControl* pages = static_cast<LUI::TabControl*>(context);
    if (!pages) return;
    if (key == L"overview") pages->SetSelectedIndex(0);
    else if (key == L"documents") pages->SetSelectedIndex(1);
}

static void ConfigureNavigation(
    LUI::Navigation& navigation,
    LUI::TabControl& pages)
{
    navigation.BeginUpdate();
    navigation.SetMode(LUI::NavigationMode::Inline);
    navigation.SetWidth(248.0f);
    navigation.SetAccordion(true);
    navigation.AddItem(L"overview", L"Overview", L"Home");
    navigation.AddSubMenu(L"workspace", L"Workspace", L"Folder");
    navigation.AddItem(L"documents", L"Documents", L"File", L"workspace");
    navigation.SetItemOpen(L"workspace", true, false);
    navigation.SetSelectedKey(L"overview", false);
    navigation.EndUpdate();
    navigation.SetItemClickHandler(&OnNavigate, &pages);
}
```

Add 返回的指针由 Navigation 独占管理；调用方不能 delete。`FindItem()` 返回借用指针，RemoveItem/ClearItems/Navigation 析构后不能使用。可用 `SetLabel/SetIcon/SetExtra/SetTitle/SetEnabled/SetDanger/SetSelectable/SetTheme` 修改项。

Add/Remove 和样式修改会关闭所属的旧浮出菜单，避免其快照继续调用过期命令。批量添加建议使用 BeginUpdate/EndUpdate。模型不是百万节点数据源：保存每个导航项和展开后的行索引，只有实际 viewport 内的行进入绘制。

| 回调 | 签名与用途 |
|---|---|
| `SetItemClickHandler` | `void(Navigation&, const LKT::String& key, void*)`，叶子激活；点击已选叶子仍可执行。 |
| `SetSelectionChangedHandler` | `void(Navigation&, const LKT::StringArray& keys, void*)`，整体选择变化；合并选择与取消选择通知。 |
| `SetOpenChangedHandler` | 同 KeysChanged 签名，展开/收起状态通知。 |
| `SetSubMenuTitleClickHandler` | `void(Navigation&, const LKT::String& key, void*)`，直接激活 Navigation 表面子菜单标题后通知；浮出菜单内部更深层由 OpenChanged 表达。 |

`GetKeyPath(key, array)` 返回当前项到祖先的键，包括分组。回调参数的引用只在本次调用期间有效。回调可修改项/选择，但销毁 Navigation 或其父页面必须通过 Dispatcher 延后，不要在回调中同步 delete sender；普通对象生命周期仍由应用管理。

若业务还允许从其他入口切换页面，应在页面变化时调用 SetSelectedKey 恢复一致。本版 Demo 的三页局部预览展示 Navigation→Tab 单向回调，不是框架自动双向路由；既有主展示 TreeView↔Tab 双向导航保持原样。

## 五、输入、弹出菜单与边界

Tab/Shift+Tab 进入/离开控件（单个 Tab stop）。方向键在有效项中移动，Home/End 到首尾，PageUp/PageDown 按 viewport 行数移动；Inline 右键展开/进入，左键折叠/返回父级；Enter/Space 激活，Esc 关闭浮出菜单。按下后移出或丢失 capture 会取消激活。可点击项使用现有 Hand Cursor，禁用项和分组用 Arrow。

水平导航溢出时留出 More 图标，其他项进入真实 PopupMenu，不仅仅裁掉文字。More 中可以继续打开多级子菜单。`OverflowIcon`、`ExpandIcon` 使用共享 SVG 名称。

浮出菜单复用 v1.20.1 的鼠标/控件锚点定位、左右/上下翻转和超高滚动。Navigation 顶部弹出菜单与标题左侧对齐，侧边菜单与标题顶部对齐。根导航布局或锚点位置变化时关闭旧菜单，下一次按新位置打开。弹窗受宿主 HWND 客户区限制，不另建可跨出父窗口的菜单 HWND。

`TriggerSubMenuAction="Hover/Click"` 控制浮出子菜单。延时是毫秒，复用现有 Master Timer；默认100ms打开、150ms离开关闭，最大5000ms。Inline 内嵌展开通过点击/键盘，不使用 Hover 自动展开。键盘操作后静止的鼠标不会抢走选中状态。

应用的单通用 Popup slot 内部若嵌套 Navigation，不能再替换自身 Popup 打开新浮层；Inline 模式仍可使用。没有实现通用多 Popup 栈。

## 六、外观和属性

| 属性 | 默认/语义 |
|---|---|
| Theme | `Inherit`，默认跟随 Window；也可指定 `Light` 或 `Dark`。不同于 Ant 文档默认 light。 |
| NavigationSubMenu.Theme | 浮出分支的 `Inherit/Light/Dark`；深层沿该分支继承。内嵌行仍使用所在 Navigation 的调色板。 |
| InlineCollapsed / CollapsedWidth | False / 64 DIP；不影响 Vertical/Horizontal。 |
| Accordion / Multiple / Selectable | False / False / True。 |
| ItemHeight / ItemMargin | 40 / 4 DIP；纵向行总高度含上下 margin。 |
| InlineIndent / FontSize / IconSize | 24 / 14 / 18 DIP。 |
| ItemCornerRadius | 6 DIP。 |
| CollapsedToolTips | True；Title 优先于 Label，使用 Window 原有 Tooltip 调度。 |
| SelectedBackColor / SelectedTextColor | 显式选中颜色，未设置跟随主题。 |
| HoverBackColor / HoverTextColor / HoverBorderColor | 悬停反馈；公共 Back/Border 属性保留。 |
| PressedBackColor / PressedTextColor / PressedBorderColor | 按下反馈。 |

显式 `Back="#00000000"` 时行状态底色不会变为不透明；`UIElement.Opacity` 仍作用于整个控件。浮出菜单是独立的 Window 浮层，使用主题 surface，并不继承 Navigation 的 Back alpha/整体 Opacity。它在打开时取得本地调色板快照；窗口主题切换后重新打开会使用新主题。

未照搬 React 的 DOM/classNames/styles/HOC、任意 JSX label/extra、popupRender、浏览器路由、所有 design tokens；Label/Extra 是字符串。展开/折叠布局立即提交，没有新增专用展开动画。只增加 Navigation 容器的 Menu UIA 类型，尚无逐项 UIA provider。

## 七、Demo 与文件组织

主分类树 `Navigation → Navigation`，原有树导航不移除。新增 Layouts、Collapse and pages、Overflow and selection 三个子页，六个 Navigation 实例：顶部、Inline、Vertical明暗分支、折叠与三页预览、水平 More、多选分组及滚动。

```text
LumaUI/include/LumaUI/UI/Navigation.h
LumaUI/include/LumaUI/UI/NavigationItem.h
LumaUI/src/Navigation.cpp
LumaUI/src/NavigationItem.cpp
Examples/LumaDemo/NavigationDemo.h
Examples/LumaDemo/NavigationDemo.cpp
```

共享 PopupMenu 增加可选调色板、选中/危险/分组展示、延时和根级键盘/路径通知；默认设置保持既有菜单路径。Property/XamlReader/Automation、总头文件、工程和 filters 同步接入。

MainWindow.xaml、Resources/MainPackageInput/MainWindow.xaml 和嵌入 EXE 的 MainWindowPackage.zip 内容一致。四种布局资源来源的既有加载方式保留。ZIP 仍是 STORE + 兼容 ZipCrypto，不是现代强加密。

解压至新目录，在 VS2022 打开根 LumaSln.sln，Clean Solution → Rebuild Solution，Release | x64。保留 /MT、/GS-、/sdl-、可执行程序 /NXCOMPAT:NO。需要完整替换工程，不能只复制 Navigation.cpp。

验证范围见 `VERIFICATION_V1202.md`。尚未执行 Windows SDK/MSBuild 编译链接、Windows GUI/DPI/真实键盘鼠标和辅助技术实测。
