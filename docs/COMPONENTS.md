# LumaUI 控件使用指南

**简体中文** · [English](COMPONENTS_EN.md) · [项目首页](../readme.md)

下面的用法依据 v1.20.29 公开头文件和 LumaDemo 实际页面。代码均为片段：普通 XAML 控件放入 Window 内容，浮层与徽标放在各自的 Window 集合中；C++ 片段中的宿主变量与回调由应用提供。

<!-- LUMA:CAPTURE_STATUS:BEGIN -->
**Windows 运行截图待采集。** 本次文档整理在 Linux 完成，未执行 Windows SDK / MSVC 构建或原生截图。SVG 为项目视觉和说明图。[采集状态](../images/capture-result.json)。
<!-- LUMA:CAPTURE_STATUS:END -->

[API 索引](API_INDEX.md) · [事件签名](EVENT_SIGNATURES.md) · [XAML 文档](XAML.md) · [Designer 指南](DESIGNER_GUIDE.md)

## 控件索引

| 分类 | 示例 |
|---|---|
| 按钮与输入 | [按钮与分体按钮](#button) · [状态按钮](#toggle-button) · [复选框](#checkbox) · [单选项](#radio-button) · [单选组](#radio-group) · [开关](#toggle-switch) · [文本输入](#textbox) · [TextBox 代码模式](#textbox-code) · [独立代码编辑器](#code-editor) · [输入建议](#textbox-suggestions) · [掩码与格式输入](#textbox-mask) · [下拉选择](#combobox) · [颜色选择器](#color-picker) · [日期选择器](#date-picker) · [滑块](#slider) · [评分](#rate) |
| 文字与展示 | [文字、段落与提示](#textblock) · [SVG 图标](#icon) · [图像](#image) · [轮播](#carousel) · [时间轴](#timeline) |
| 数据与集合 | [列表与多种视图](#listview) · [树形列表](#treeview) · [数据表格](#datagrid) |
| 导航 | [导航菜单](#navigation) · [页内锚点](#anchor) · [面包屑路径](#breadcrumb) · [页签](#tabs) · [菜单栏](#menubar) · [弹出菜单](#popup-menu) |
| 布局与容器 | [通用容器基类](#panel) · [线性布局](#stack-panel) · [网格布局](#grid) · [坐标布局](#canvas) · [自动换行布局](#wrap-panel) · [滚动容器](#scroll-viewer) · [边框容器](#border) · [分组容器](#groupbox) · [可调整分割布局](#splitter) · [分割区域](#splitter-panel) · [停靠布局](#dock-manager) · [停靠面板](#dock-pane) · [折叠面板](#collapse) · [分隔线](#separator) |
| 反馈与浮层 | [进度条与环形进度](#progress) · [徽标与缎带](#badge) · [浮动面板](#float-panel) · [锚定弹出与确认](#popover) · [抽屉](#drawer) · [对话框](#dialog) · [轻量消息提示](#message) · [角落通知](#notification) |
| 图形 | [层级地图](#map) · [水印容器](#watermark) |
| 窗口与系统 | [悬停提示](#tooltip) · [系统托盘](#tray) · [窗口与自定义标题栏](#window-caption) |

## 组合关系与兼容入口

- TabItem、AnchorItem、CollapseItem、TimelineItem、NavigationItem 随所属控件使用，对应示例已经包含这些子项。
- Edit 是 TextBox 别名；AutoComplete 为兼容壳，新代码使用 TextBox.Suggestions。
- Message、Notification 是 Demo 中的 FloatPanel 组合；Popover、Drawer、Dialog 是 FloatPanel 模式，不是独立公开控件。
- 单列列表使用 ListView 的 View="List" 和 ListLayout="SingleColumn"；当前公开接口没有独立 ListBox 或 Transfer 类。
- Panel 与 ToggleButton 可通过 C++ 使用，但没有独立 XAML 工厂；截图专用示例单独演示，不改变普通画廊内容。

<a id="button"></a>

## 按钮与分体按钮 · `Button`

通过 Type、Variant、Icon 和 Split 组合动作按钮；主按钮与箭头分别处理点击。Tab、Enter、Space 保留键盘操作，普通按钮不画 focus 边框。

**Demo 位置：**Button

<!-- LUMA:CONTROL:button:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:button:END -->

```xml
<Button Name="splitActionDemo" Text="Save" Icon="Check" Split="True" SplitIcon="Down" SplitWidth="36" Type="Primary" Width="172" Height="40" />
```

**源码依据：**[Button.h](../LumaUI/include/LumaUI/UI/Button.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="toggle-button"></a>

## 状态按钮 · `ToggleButton`

C++ 中创建可保持选中状态的按钮，使用 SetCheckedChangedHandler 接收状态改变；该基础类没有独立 XAML 标签。

**Demo 位置：**Readme samples

<!-- LUMA:CONTROL:toggle-button:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:toggle-button:END -->

```cpp
auto* toggle = new LUI::ToggleButton();
toggle->SetText(L"Pinned");
toggle->SetChecked(true);
root->AddChild(toggle);
```

**源码依据：**[ToggleButton.h](../LumaUI/include/LumaUI/UI/ToggleButton.h) · [ToggleButton.cpp](../LumaUI/src/ToggleButton.cpp)

<a id="checkbox"></a>

## 复选框 · `CheckBox`

使用 IsChecked 设置初始值，IsThreeState 启用三态；焦点轮廓只包围指示器。

**Demo 位置：**CheckBox

<!-- LUMA:CONTROL:checkbox:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:checkbox:END -->

```xml
<CheckBox Text="Enable backups" IsChecked="True"/>
<CheckBox Text="Select group" IsThreeState="True" CheckState="Indeterminate"/>
```

**源码依据：**[CheckBox.h](../LumaUI/include/LumaUI/UI/CheckBox.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="radio-button"></a>

## 单选项 · `RadioButton`

独立单选项使用相同 GroupName 互斥；Classic 焦点绘制在圆形指示器上。

**Demo 位置：**Radio

<!-- LUMA:CONTROL:radio-button:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:radio-button:END -->

```xml
<RadioButton Text="Development" GroupName="environment" IsChecked="True"/>
<RadioButton Text="Production" GroupName="environment"/>
```

**源码依据：**[RadioButton.h](../LumaUI/include/LumaUI/UI/RadioButton.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="radio-group"></a>

## 单选组 · `RadioGroup`

RadioGroup 管理单选项，支持横向、纵向与 Block 分段呈现。

**Demo 位置：**Radio

<!-- LUMA:CONTROL:radio-group:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:radio-group:END -->

```xml
<RadioGroup Block="True" Orientation="Horizontal" Height="40">
  <RadioButton Text="Development" IsChecked="True"/>
  <RadioButton Text="Production"/>
</RadioGroup>
```

**源码依据：**[RadioGroup.h](../LumaUI/include/LumaUI/UI/RadioGroup.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="toggle-switch"></a>

## 开关 · `ToggleSwitch`

CheckedText／UncheckedText 显示状态文字，也可使用状态图标和旋转效果。

**Demo 位置：**Toggle

<!-- LUMA:CONTROL:toggle-switch:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:toggle-switch:END -->

```xml
<ToggleSwitch Text="Notifications" IsChecked="True"
              CheckedText="ON" UncheckedText="OFF"/>
```

**源码依据：**[ToggleSwitch.h](../LumaUI/include/LumaUI/UI/ToggleSwitch.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="textbox"></a>

## 文本输入 · `TextBox`

单行、多行、只读、密码、数字与格式输入共用 TextBox；编辑菜单、撤销和选择操作保持统一。

**Demo 位置：**Input → Editing

<!-- LUMA:CONTROL:textbox:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:textbox:END -->

```xml
<TextBox Name="editMultiline" Text="First line.&#10;Unicode text: 中文 / 日本語.&#10;Paste multiple lines here." AcceptsReturn="True" WordWrap="True" Height="108" />
```

**源码依据：**[TextBox.h](../LumaUI/include/LumaUI/UI/TextBox.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="textbox-code"></a>

## TextBox 代码模式 · `TextBox`

设置 CodeLanguage 即可使用 C、C++、JavaScript、HTML、CSS、Python 高亮、折叠与重缩进；当前行有虚线轮廓。

**Demo 位置：**Input → Code

<!-- LUMA:CONTROL:textbox-code:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:textbox-code:END -->

```xml
<TextBox Name="codeEdit" CodeLanguage="Cpp" CodeTabSize="4" ShowLineNumbers="True" CodeFolding="True" SyntaxHighlighting="True" FontSize="14" Height="350" Padding="4" />
```

格式化是保守的重缩进，不提供编译、执行、LSP 或完整 AST 格式化。

**源码依据：**[TextBox.h](../LumaUI/include/LumaUI/UI/TextBox.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="code-editor"></a>

## 独立代码编辑器 · `CodeEditor`

CodeEditor 可独立放入布局；TextBox 的代码模式复用该编辑引擎。

**Demo 位置：**Readme samples

<!-- LUMA:CONTROL:code-editor:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:code-editor:END -->

```xml
<CodeEditor Name="readmeCodeEditor" CodeLanguage="Cpp"
            ShowLineNumbers="True" CodeFolding="True"
            Text="int main() { return 0; }" Height="280"/>
```

**源码依据：**[CodeEditor.h](../LumaUI/include/LumaUI/UI/CodeEditor.h) · [Property.cpp](../LumaUI/src/Property.cpp) · [XamlReader.cpp](../LumaUI/src/XamlReader.cpp)

<a id="textbox-suggestions"></a>

## 输入建议 · `TextBox`

在 Suggestions 中提供候选项；用户输入后弹出建议列表，编辑和 IME 焦点留在 TextBox。

**Demo 位置：**Suggestions

<!-- LUMA:CONTROL:textbox-suggestions:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:textbox-suggestions:END -->

```xml
<TextBox Width="520" Height="44" Placeholder="Type a framework..."
         Suggestions="LumaUI|LumaKit|Direct2D|DirectWrite|Win32"
         SuggestionRows="6"/>
```

AutoComplete 仅为兼容壳，新代码使用 TextBox.Suggestions。

**源码依据：**[TextBox.h](../LumaUI/include/LumaUI/UI/TextBox.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="textbox-mask"></a>

## 掩码与格式输入 · `TextBox`

用 InputFormat 约束数据格式；Masked 页面演示持久槽位与灰色示例提示，Validation 页面演示提交校验。

**Demo 位置：**Input → Masked

<!-- LUMA:CONTROL:textbox-mask:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:textbox-mask:END -->

```xml
<TextBox InputFormat="IPv4" Text="192.168.1.10" Height="38"/>
```

**源码依据：**[TextBox.h](../LumaUI/include/LumaUI/UI/TextBox.h) · [MaskedInputDemo.cpp](../Examples/LumaDemo/MaskedInputDemo.cpp) · [InputFormatDemo.cpp](../Examples/LumaDemo/InputFormatDemo.cpp) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="combobox"></a>

## 下拉选择 · `ComboBox`

同一控件支持普通选择、可编辑输入、多选标签和自定义值；Items 使用竖线分隔。

**Demo 位置：**ComboBox

<!-- LUMA:CONTROL:combobox:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:combobox:END -->

```xml
<ComboBox Name="comboEditProfile" IsEditable="True" Text="Custom profile" Items="Development|Testing|Production|Staging" Width="380" Height="44" DropDownRows="4" />
```

**源码依据：**[ComboBox.h](../LumaUI/include/LumaUI/UI/ComboBox.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="color-picker"></a>

## 颜色选择器 · `ColorPicker`

点击色块后拖动饱和度、亮度、色相与 alpha；也可编辑 HEX／RGBA 数值。

**Demo 位置：**ColorPicker

<!-- LUMA:CONTROL:color-picker:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:color-picker:END -->

```xml
<ColorPicker Width="280" Height="44"/>
```

主图记录控件示例；展开色盘可另外录制交互截图。

**源码依据：**[ColorPicker.h](../LumaUI/include/LumaUI/UI/ColorPicker.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="date-picker"></a>

## 日期选择器 · `DatePicker`

Value 设置日期；弹出日历在宿主 Window 内显示，使用页头箭头切换月份。

**Demo 位置：**DatePicker

<!-- LUMA:CONTROL:date-picker:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:date-picker:END -->

```xml
<DatePicker Width="280" Height="44" Value="2026-12-03"/>
```

**源码依据：**[DatePicker.h](../LumaUI/include/LumaUI/UI/DatePicker.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="slider"></a>

## 滑块 · `Slider`

Minimum、Maximum、Value 定义范围和当前值；用户可拖动或用键盘调整。

**Demo 位置：**Slider

<!-- LUMA:CONTROL:slider:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:slider:END -->

```xml
<Slider Width="420" Height="36" Minimum="0" Maximum="100" Value="55"/>
```

**源码依据：**[Slider.h](../LumaUI/include/LumaUI/UI/Slider.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="rate"></a>

## 评分 · `Rate`

Count 指定评分标记数量，Value 设置当前评分。

**Demo 位置：**Rate

<!-- LUMA:CONTROL:rate:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:rate:END -->

```xml
<Rate Value="4" Count="5"/>
```

**源码依据：**[Rate.h](../LumaUI/include/LumaUI/UI/Rate.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="textblock"></a>

## 文字、段落与提示 · `TextBlock`

使用 TextWrapping、EllipsisRows、Expandable 和 Copyable 管理长段落；Mode 可切换 Divider 或 Alert。

**Demo 位置：**TextBlock

<!-- LUMA:CONTROL:textblock:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:textblock:END -->

```xml
<TextBlock Text="A longer paragraph wraps within the available width."
           TextWrapping="True" Ellipsis="True" EllipsisRows="3"
           Expandable="True" Copyable="True"/>
```

**源码依据：**[TextBlock.h](../LumaUI/include/LumaUI/UI/TextBlock.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="icon"></a>

## SVG 图标 · `Icon`

Icon 从共享 SVG 图标集合取图；可设置大小、旋转和提示文字，其他控件共用同一图标系统。

**Demo 位置：**Icons

<!-- LUMA:CONTROL:icon:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:icon:END -->

```xml
<Icon Icon="Settings" IconSize="24" Width="32" Height="32"
      ToolTip="Settings"/>
```

**源码依据：**[Icon.h](../LumaUI/include/LumaUI/UI/Icon.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="image"></a>

## 图像 · `ImageControl`

Source 可加载文件或资源包，Stretch 控制缩放方式；图像加载状态可通过公开查询检查。

**Demo 位置：**Image

<!-- LUMA:CONTROL:image:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:image:END -->

```xml
<ImageControl Source="Assets/ImageDemo.png" Stretch="Uniform"
              Width="300" Height="200" CornerRadius="10"/>
```

**源码依据：**[ImageControl.h](../LumaUI/include/LumaUI/UI/ImageControl.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="listview"></a>

## 列表与多种视图 · `ListView`

支持 Details、List、Icon、Tile、Content 等视图；大型数据通过回调提供，示例含分组吸顶、排序和延迟加载。

**Demo 位置：**ListView → Views and sorting

<!-- LUMA:CONTROL:listview:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:listview:END -->

```xml
<ListView View="List" ListLayout="SingleColumn"
          Items="Design|Development|Review"
          Width="420" Height="180" RowHeight="32"/>
```

大数据示例规模是演示数据量，不是所有机器上的性能承诺。

**源码依据：**[ListView.h](../LumaUI/include/LumaUI/UI/ListView.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="treeview"></a>

## 树形列表 · `TreeView`

TreeViewItem 声明层级，支持图标、展开、选中、复选与虚拟数据。

**Demo 位置：**TreeView

<!-- LUMA:CONTROL:treeview:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:treeview:END -->

```xml
<TreeView ShowIcon="True" ShowLine="True" Height="220">
  <TreeViewItem Header="Project" Icon="Folder" IsExpanded="True">
    <TreeViewItem Header="Main.cpp" Icon="File"/>
  </TreeViewItem>
</TreeView>
```

**源码依据：**[TreeView.h](../LumaUI/include/LumaUI/UI/TreeView.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="datagrid"></a>

## 数据表格 · `DataGrid`

Columns 定义列头与宽度；使用数据源回调提供单元格内容，支持列调整、选择、排序和虚拟行。

**Demo 位置：**DataGrid

<!-- LUMA:CONTROL:datagrid:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:datagrid:END -->

```xml
<DataGrid Name="records" Columns="ID:90|Name:220|Status:130"
          RowHeight="30" HeaderHeight="36" Height="360"
          ColumnResizable="True" AlternatingRows="True"/>
```

片段定义表格外观；实际数据绑定与回调示例见 Main.cpp 和 DataEventsDemo.cpp。

**源码依据：**[DataGrid.h](../LumaUI/include/LumaUI/UI/DataGrid.h) · [Main.cpp](../Examples/LumaDemo/Main.cpp) · [DataEventsDemo.cpp](../Examples/LumaDemo/DataEventsDemo.cpp) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="progress"></a>

## 进度条与环形进度 · `ProgressBar`

Type 选择 Line、Circle 或 Dashboard；Steps、ShowInfo 和 AnimationDuration 控制分段、文字与过渡。

**Demo 位置：**Progress

<!-- LUMA:CONTROL:progress:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:progress:END -->

```xml
<ProgressBar Type="Circle" Value="45" Width="180" Height="180"
             ShowInfo="True" StrokeWidth="10" AnimationDuration="500"/>
```

**源码依据：**[ProgressBar.h](../LumaUI/include/LumaUI/UI/ProgressBar.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="badge"></a>

## 徽标与缎带 · `Badge`

Badge 放在 Window.Badges 中，通过 TargetName 附着到目标；不会拦截目标的输入。

**Demo 位置：**Badge

<!-- LUMA:CONTROL:badge:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:badge:END -->

```xml
<Window.Badges>
  <Badge TargetName="inboxButton" Count="9" OverflowCount="99"/>
</Window.Badges>
```

在 Window 内容中另建 Name="inboxButton" 的按钮；截图使用 Demo 已有的 badgeInboxTarget。

**源码依据：**[Badge.h](../LumaUI/include/LumaUI/UI/Badge.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="carousel"></a>

## 轮播 · `Carousel`

将页面作为子元素加入；AutoPlay、Dots、Arrows、Effect 和 DotPosition 控制切换与导航。

**Demo 位置：**Carousel

<!-- LUMA:CONTROL:carousel:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:carousel:END -->

```xml
<Carousel Width="520" Height="290" AutoPlay="True" Dots="True"
          Arrows="True" Effect="Fade" DotPosition="Bottom">
  <TextBlock Text="Page 1" FontSize="26"/>
  <TextBlock Text="Page 2" FontSize="26"/>
</Carousel>
```

**源码依据：**[Carousel.h](../LumaUI/include/LumaUI/UI/Carousel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="timeline"></a>

## 时间轴 · `Timeline`

TimelineItem 提供标题、说明和图标；Mode=Alternate 交错排列。

**Demo 位置：**Timeline

<!-- LUMA:CONTROL:timeline:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:timeline:END -->

```xml
<Timeline Mode="Alternate" ItemSpacing="12" Height="280">
  <TimelineItem Title="Design" Text="Review complete" Icon="Check"/>
  <TimelineItem Title="Build" Text="In progress" Loading="True"/>
</Timeline>
```

**源码依据：**[Timeline.h](../LumaUI/include/LumaUI/UI/Timeline.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="navigation"></a>

## 导航菜单 · `Navigation`

支持 Horizontal、Vertical、Inline、折叠图标栏和子菜单；Key 将选择与业务路由对应。

**Demo 位置：**Navigation → Collapsed sidebar

<!-- LUMA:CONTROL:navigation:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:navigation:END -->

```xml
<Navigation Mode="Inline" Width="250" SelectedKey="home">
  <NavigationItem Key="home" Label="Home" Icon="Home"/>
  <NavigationSubMenu Key="library" Label="Library" Icon="Folder">
    <NavigationItem Key="docs" Label="Documents" Icon="File"/>
  </NavigationSubMenu>
</Navigation>
```

**源码依据：**[Navigation.h](../LumaUI/include/LumaUI/UI/Navigation.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="anchor"></a>

## 页内锚点 · `Anchor`

AnchorItem.TargetName 指向可滚动内容中的命名元素，点击后跳转并更新指示器。

**Demo 位置：**Anchor

<!-- LUMA:CONTROL:anchor:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:anchor:END -->

```xml
<Anchor Width="190" Direction="Vertical" TargetOffset="12">
  <AnchorItem Title="Overview" TargetName="overview"/>
  <AnchorItem Title="Usage" TargetName="usage"/>
</Anchor>
```

在同一 Window 的 ScrollViewer 内容中创建 Name="overview" 和 Name="usage" 的目标。

**源码依据：**[Anchor.h](../LumaUI/include/LumaUI/UI/Anchor.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="breadcrumb"></a>

## 面包屑路径 · `Breadcrumb`

Path 生成层级路径；Editable 允许切换为路径输入，使用回调处理导航。

**Demo 位置：**Breadcrumb

<!-- LUMA:CONTROL:breadcrumb:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:breadcrumb:END -->

```xml
<Breadcrumb Path="C:\Projects\LumaUI" Width="680" Height="38"
            RootIcon="Folder" SeparatorIcon="Right" Editable="True"/>
```

**源码依据：**[Breadcrumb.h](../LumaUI/include/LumaUI/UI/Breadcrumb.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="tabs"></a>

## 页签 · `TabControl`

TabItem 承载内容；Card 使用连续页签，选中页头与内容区连接，支持可关闭和可新增页签。

**Demo 位置：**Tabs

<!-- LUMA:CONTROL:tabs:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:tabs:END -->

```xml
<TabControl TabType="Card" Width="620" Height="220">
  <TabItem Header="General"><TextBlock Text="General settings"/></TabItem>
  <TabItem Header="Appearance"><TextBlock Text="Theme settings"/></TabItem>
</TabControl>
```

**源码依据：**[TabControl.h](../LumaUI/include/LumaUI/UI/TabControl.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="menubar"></a>

## 菜单栏 · `MenuBar`

Items 创建菜单栏标题，SetMenuClickHandler 中构造并弹出 PopupMenu。

**Demo 位置：**Menu

<!-- LUMA:CONTROL:menubar:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:menubar:END -->

```xml
<MenuBar Grid.Row="1" Name="mainMenu" Items="File|Edit|View|Tools|Help" Height="40" />
```

**源码依据：**[MenuBar.h](../LumaUI/include/LumaUI/UI/MenuBar.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="popup-menu"></a>

## 弹出菜单 · `PopupMenu`

菜单项与子菜单在同一 Window 弹出层中绘制；菜单坐标使用客户区 DIP。

**Demo 位置：**Menu

<!-- LUMA:CONTROL:popup-menu:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:popup-menu:END -->

```cpp
LUI::PopupMenu menu;
menu.AddItem(1, L"Open", L"Folder");
menu.AddSeparator();
menu.AddItem(2, L"Refresh", L"Refresh");
menu.Show(window, {24.0f, 80.0f}, &OnMenuCommand, context);
```

OnMenuCommand 签名为 void(unsigned int, void*)；Demo 中右键菜单页的编辑框可展示真实菜单。

**源码依据：**[PopupMenu.h](../LumaUI/include/LumaUI/UI/PopupMenu.h) · [Main.cpp](../Examples/LumaDemo/Main.cpp) · [MenuPlacementDemo.cpp](../Examples/LumaDemo/MenuPlacementDemo.cpp)

<a id="panel"></a>

## 通用容器基类 · `Panel`

Panel 管理子控件所有权与背景，通常以 StackPanel、Grid 等具体布局为入口；直接使用需自行安排子控件。

**Demo 位置：**Readme samples

<!-- LUMA:CONTROL:panel:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:panel:END -->

```cpp
auto* panel = new LUI::Panel();
panel->SetWidth(420.0f);
panel->SetHeight(160.0f);
panel->SetBackColor(LUI::Color::FromRgb(0x24, 0x34, 0x47));
root->AddChild(panel);
```

**源码依据：**[Panel.h](../LumaUI/include/LumaUI/UI/Panel.h) · [Panel.cpp](../LumaUI/src/Panel.cpp) · [Color.h](../LumaUI/include/LumaUI/Graphics/Color.h)

<a id="stack-panel"></a>

## 线性布局 · `StackPanel`

Orientation 决定排列方向，Spacing 设置间距，Padding 留出内部边距。

**Demo 位置：**Themes

<!-- LUMA:CONTROL:stack-panel:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:stack-panel:END -->

```xml
<StackPanel Orientation="Horizontal" Spacing="12" Padding="16">
  <Button Text="Save" Type="Primary"/>
  <Button Text="Cancel"/>
</StackPanel>
```

**源码依据：**[StackPanel.h](../LumaUI/include/LumaUI/UI/StackPanel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="grid"></a>

## 网格布局 · `Grid`

Rows／Columns 支持固定、Auto 和星号尺寸，Grid.Row／Column 与 Span 决定位置。

**Demo 位置：**Grid

<!-- LUMA:CONTROL:grid:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:grid:END -->

```xml
<Grid Rows="Auto,*" Columns="220,*">
  <TextBlock Grid.ColumnSpan="2" Text="Settings" Height="40"/>
  <TextBlock Grid.Row="1" Text="Navigation"/>
  <TextBox Grid.Row="1" Grid.Column="1" Text="Content" Height="40"/>
</Grid>
```

**源码依据：**[Grid.h](../LumaUI/include/LumaUI/UI/Grid.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="canvas"></a>

## 坐标布局 · `Canvas`

Canvas.Left／Top 设置子控件位置，适合固定坐标或设计画布；自适应界面优先采用 Grid／StackPanel。

**Demo 位置：**Readme samples

<!-- LUMA:CONTROL:canvas:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:canvas:END -->

```xml
<Canvas Name="readmeCanvas" Width="520" Height="180">
  <Button Text="First" Canvas.Left="24" Canvas.Top="24" Width="120"/>
  <Button Text="Second" Canvas.Left="180" Canvas.Top="90" Width="120"/>
</Canvas>
```

**源码依据：**[Canvas.h](../LumaUI/include/LumaUI/UI/Canvas.h) · [Canvas.cpp](../LumaUI/src/Canvas.cpp) · [XamlReader.cpp](../LumaUI/src/XamlReader.cpp)

<a id="wrap-panel"></a>

## 自动换行布局 · `WrapPanel`

可按等宽、等高或混合尺寸排列；宽度变化时重排，配合 ScrollViewer 形成可滚动列表。

**Demo 位置：**WrapPanel → 1. Masonry / equal width

<!-- LUMA:CONTROL:wrap-panel:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:wrap-panel:END -->

```xml
<WrapPanel ItemWidth="160" Padding="12"
           HorizontalSpacing="12" VerticalSpacing="12">
  <Button Text="One"/><Button Text="Two"/><Button Text="Three"/>
</WrapPanel>
```

**源码依据：**[WrapPanel.h](../LumaUI/include/LumaUI/UI/WrapPanel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="scroll-viewer"></a>

## 滚动容器 · `ScrollViewer`

承载一个内容根节点；HorizontalScrollEnabled=False 将换行内容限制在可视宽度内。

**Demo 位置：**Scroll

<!-- LUMA:CONTROL:scroll-viewer:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:scroll-viewer:END -->

```xml
<ScrollViewer Height="200" HorizontalScrollEnabled="False">
  <StackPanel Spacing="12">
    <TextBlock Text="Scrollable content" TextWrapping="True"/>
    <Border Height="360"><TextBlock Text="More content"/></Border>
  </StackPanel>
</ScrollViewer>
```

**源码依据：**[ScrollViewer.h](../LumaUI/include/LumaUI/UI/ScrollViewer.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="border"></a>

## 边框容器 · `Border`

设置 Padding、CornerRadius 和 BorderThickness；Back 的 ARGB alpha 只影响背景。

**Demo 位置：**Border

<!-- LUMA:CONTROL:border:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:border:END -->

```xml
<Border Padding="20" CornerRadius="12" BorderThickness="1" Back="#300077CC">
  <TextBlock Text="Content stays opaque"/>
</Border>
```

**源码依据：**[Border.h](../LumaUI/include/LumaUI/UI/Border.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="groupbox"></a>

## 分组容器 · `GroupBox`

Header 提供分组标题，内容由子布局组织；默认颜色跟随 Window Theme。

**Demo 位置：**GroupBox

<!-- LUMA:CONTROL:groupbox:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:groupbox:END -->

```xml
<GroupBox Header="Network settings" Width="620" Height="180">
  <StackPanel Spacing="12">
    <TextBox Placeholder="Host" Height="42"/>
    <TextBox Placeholder="Port" Height="42"/>
  </StackPanel>
</GroupBox>
```

**源码依据：**[GroupBox.h](../LumaUI/include/LumaUI/UI/GroupBox.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="splitter"></a>

## 可调整分割布局 · `Splitter`

SplitterPanel 定义各区域；拖动时显示虚线预览，释放左键才提交尺寸。

**Demo 位置：**Splitter

<!-- LUMA:CONTROL:splitter:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:splitter:END -->

```xml
<Splitter Orientation="Horizontal" Height="300" DividerSize="4">
  <SplitterPanel DefaultSize="360" Min="180"><TextBlock Text="Left"/></SplitterPanel>
  <SplitterPanel Min="200"><TextBlock Text="Right"/></SplitterPanel>
</Splitter>
```

**源码依据：**[Splitter.h](../LumaUI/include/LumaUI/UI/Splitter.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="splitter-panel"></a>

## 分割区域 · `SplitterPanel`

DefaultSize 与 Min 控制初始尺寸和最小尺寸；必须作为 Splitter 的区域使用。

**Demo 位置：**Splitter

<!-- LUMA:CONTROL:splitter-panel:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:splitter-panel:END -->

```xml
<SplitterPanel DefaultSize="360" Min="180">
  <TextBlock Text="Resizable pane"/>
</SplitterPanel>
```

**源码依据：**[SplitterPanel.h](../LumaUI/include/LumaUI/UI/SplitterPanel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="dock-manager"></a>

## 停靠布局 · `DockManager`

使用 DockPane 组织 Left、Right、Bottom 和 Center 区域，组合工具窗式界面。

**Demo 位置：**Dock

<!-- LUMA:CONTROL:dock-manager:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:dock-manager:END -->

```xml
<DockManager Height="420">
  <DockPane Title="Explorer" Dock="Left" PreferredSize="240">
    <TextBlock Text="Project tree"/>
  </DockPane>
  <DockPane Title="Editor" Dock="Center"><TextBox Text="Document"/></DockPane>
</DockManager>
```

**源码依据：**[Docking.h](../LumaUI/include/LumaUI/UI/Docking.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="dock-pane"></a>

## 停靠面板 · `DockPane`

Title 设置面板标题，Dock 与 PreferredSize 控制停靠方向和期望尺寸。

**Demo 位置：**Dock

<!-- LUMA:CONTROL:dock-pane:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:dock-pane:END -->

```xml
<DockPane Title="Properties" Dock="Right" PreferredSize="280">
  <ListView View="List" ListLayout="SingleColumn" Items="Width: 120|Height: 36"/>
</DockPane>
```

**源码依据：**[Docking.h](../LumaUI/include/LumaUI/UI/Docking.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="collapse"></a>

## 折叠面板 · `Collapse`

CollapseItem 使用 Key 标识，ActiveKeys 指定展开项；Accordion 限制为手风琴模式。

**Demo 位置：**Collapse

<!-- LUMA:CONTROL:collapse:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:collapse:END -->

```xml
<Collapse Accordion="True" ActiveKeys="network" ItemSpacing="6">
  <CollapseItem Key="network" Header="Network"><TextBox Placeholder="Host"/></CollapseItem>
  <CollapseItem Key="display" Header="Display"><CheckBox Text="Dark mode"/></CollapseItem>
</Collapse>
```

**源码依据：**[Collapse.h](../LumaUI/include/LumaUI/UI/Collapse.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="float-panel"></a>

## 浮动面板 · `FloatPanel`

FloatPanel 统一固定、自由拖动、边缘吸附、Popover、Drawer 和 Dialog；加入 Window.FloatPanels。

**Demo 位置：**FloatPanel → 工具栏 / 抽屉

<!-- LUMA:CONTROL:float-panel:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:float-panel:END -->

```xml
<Window.FloatPanels>
  <FloatPanel Name="tools" Mode="Free" Title="Tools"
              Width="320" Height="180" Padding="16" IsOpen="True">
    <Button Text="Apply" Type="Primary"/>
  </FloatPanel>
</Window.FloatPanels>
```

**源码依据：**[FloatPanel.h](../LumaUI/include/LumaUI/UI/FloatPanel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="popover"></a>

## 锚定弹出与确认 · `FloatPanel`

Mode=Popover 通过 AnchorTarget 关联触发控件；Confirmation=True 可组合确定、取消和异步确认。

**Demo 位置：**FloatPanel → Popover / 确认

<!-- LUMA:CONTROL:popover:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:popover:END -->

```xml
<FloatPanel Mode="Popover" AnchorTarget="moreButton" Trigger="Click"
            Placement="Bottom" Width="300" Padding="14"
            Title="Project actions" Description="Choose an action."/>
```

该元素放在 Window.FloatPanels；内容中另建 Name="moreButton" 的按钮。

**源码依据：**[FloatPanel.h](../LumaUI/include/LumaUI/UI/FloatPanel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="drawer"></a>

## 抽屉 · `FloatPanel`

Mode=Drawer 与 DrawerPlacement 控制抽屉方向；可使用遮罩、Esc 关闭和关联内容区域。

**Demo 位置：**FloatPanel → 工具栏 / 抽屉

<!-- LUMA:CONTROL:drawer:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:drawer:END -->

```xml
<FloatPanel Name="profileDrawer" Mode="Drawer" DrawerPlacement="Right"
            DrawerSize="380" DrawerMask="True" DrawerKeyboard="True"
            IsOpen="False" Title="Edit profile" Padding="16"/>
```

放在 Window.FloatPanels，并在事件回调中调用 Open()。

**源码依据：**[FloatPanel.h](../LumaUI/include/LumaUI/UI/FloatPanel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="dialog"></a>

## 对话框 · `FloatPanel`

Mode=Dialog 提供居中模态呈现，包含遮罩、焦点循环、Esc 和返回焦点。

**Demo 位置：**FloatPanel → Dialog

<!-- LUMA:CONTROL:dialog:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:dialog:END -->

```xml
<FloatPanel Name="settingsDialog" Mode="Dialog" IsOpen="False"
            Title="Settings" Width="460" Height="320"
            Padding="20" Mask="True" KeyboardDismiss="True">
  <TextBox Placeholder="Profile name" Height="40"/>
</FloatPanel>
```

放在 Window.FloatPanels；这是 FloatPanel 模式，不是单独的 ModalDialog 类。

**源码依据：**[FloatPanel.h](../LumaUI/include/LumaUI/UI/FloatPanel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="message"></a>

## 轻量消息提示 · `FloatPanel`

Demo 用 FloatPanel 组合短消息，支持信息、成功、警告、错误、加载和同 Key 更新。

**Demo 位置：**FloatPanel → Message

<!-- LUMA:CONTROL:message:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:message:END -->

```xml
<Window.FloatPanels>
  <FloatPanel Mode="Fixed" Anchor="Top" EdgeMargin="24"
              Width="360" Height="64" IsOpen="True" ShowDragHandle="False">
    <TextBlock Mode="Alert" AlertType="Success"
               Text="Saved successfully" ShowIcon="True"/>
  </FloatPanel>
</Window.FloatPanels>
```

这是 Demo 组合逻辑；没有名为 Message 的独立公开控件。

**源码依据：**[FloatPanel.h](../LumaUI/include/LumaUI/UI/FloatPanel.h) · [FloatingFeedbackDemo.cpp](../Examples/LumaDemo/FloatingFeedbackDemo.cpp) · [FloatingFeedbackDemo.h](../Examples/LumaDemo/FloatingFeedbackDemo.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="notification"></a>

## 角落通知 · `FloatPanel`

Demo 组合带标题、说明与操作按钮的角落通知，可固定显示或按 Key 更新。

**Demo 位置：**FloatPanel → Notification

<!-- LUMA:CONTROL:notification:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:notification:END -->

```xml
<Window.FloatPanels>
  <FloatPanel Mode="Fixed" Anchor="TopRight" EdgeMargin="24"
              Width="360" Height="150" IsOpen="True" ShowDragHandle="False">
    <StackPanel Spacing="10">
      <TextBlock Text="Task completed" FontSize="18"/>
      <TextBlock Text="Open details to review the result." TextWrapping="True"/>
      <Button Text="View details" Type="Link"/>
    </StackPanel>
  </FloatPanel>
</Window.FloatPanels>
```

这是 FloatPanel 组合，没有独立 Notification 类。

**源码依据：**[FloatPanel.h](../LumaUI/include/LumaUI/UI/FloatPanel.h) · [FloatingFeedbackDemo.cpp](../Examples/LumaDemo/FloatingFeedbackDemo.cpp) · [FloatingFeedbackDemo.h](../Examples/LumaDemo/FloatingFeedbackDemo.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="map"></a>

## 层级地图 · `Map`

用地图数据接口设置区域、标注和层级；支持缩放、拖动、面包屑与按阈值下钻。

**Demo 位置：**Map

<!-- LUMA:CONTROL:map:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:map:END -->

```xml
<Map Name="map" Width="1160" Height="630" MinimumZoom="1"
     MaximumZoom="4.5" DrillZoomThreshold="2.6"
     ShowLabels="True" ShowAnchors="True" ShowBreadcrumb="True"/>
```

片段需要地图数据；Demo 使用 LumaDemo::LoadMapDemoData(map)。

**源码依据：**[Map.h](../LumaUI/include/LumaUI/UI/Map.h) · [MapDemoData.cpp](../Examples/LumaDemo/MapDemoData.cpp) · [MapDemoData.h](../Examples/LumaDemo/MapDemoData.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="watermark"></a>

## 水印容器 · `Watermark`

Content、Rotate、GapX／GapY 控制重复水印；水印不阻断子控件交互。

**Demo 位置：**Watermark

<!-- LUMA:CONTROL:watermark:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:watermark:END -->

```xml
<Watermark Content="LumaUI CONFIDENTIAL" Rotate="-22"
           GapX="190" GapY="120" Height="300">
  <TextBox Text="Editable content" Height="42"/>
</Watermark>
```

**源码依据：**[Watermark.h](../LumaUI/include/LumaUI/UI/Watermark.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="separator"></a>

## 分隔线 · `Separator`

用 Orientation 与 LineThickness 设置轻量分隔线；需要可调整区域时使用 Splitter。

**Demo 位置：**Themes

<!-- LUMA:CONTROL:separator:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:separator:END -->

```xml
<Separator Orientation="Horizontal" Height="1" LineThickness="1"/>
```

**源码依据：**[Separator.h](../LumaUI/include/LumaUI/UI/Separator.h) · [Property.cpp](../LumaUI/src/Property.cpp) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="tooltip"></a>

## 悬停提示 · `ToolTip`

给控件设置 ToolTip 文本，悬停后由 Window 的提示调度显示；Caption Icon 也支持。

**Demo 位置：**Themes

<!-- LUMA:CONTROL:tooltip:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:tooltip:END -->

```xml
<Icon Icon="ControlWindow" Width="46" Height="43"
      ToolTip="Window menu" Focusable="False" IsTabStop="False"/>
```

需实际悬停并等待系统 Tooltip 展示后截图；静止窗口截图不能证明提示已显示。

**源码依据：**[ToolTip.h](../LumaUI/include/LumaUI/Platform/ToolTip.h) · [UIElement.h](../LumaUI/include/LumaUI/UI/UIElement.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="tray"></a>

## 系统托盘 · `TrayIcon`

托盘图标支持通知、菜单、恢复窗口和闪烁；实际显示受 Windows 通知区域策略影响。

**Demo 位置：**Tray

该示例需要完成对应的系统交互后再截图，普通页面截图不能替代展开后的界面。

<!-- LUMA:CONTROL:tray:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:tray:END -->

```cpp
LUI::TrayIcon tray;
tray.Create(icon, LKT::String(L"LumaUI"));
tray.AddMenuItem(1, L"Show window");
tray.AddMenuItem(2, L"Exit");
tray.SetMenuCommandHandler(&OnTrayCommand, context);
```

icon 为已有 HICON；OnTrayCommand 签名为 void(LUI::TrayIcon&, unsigned int, void*)。截图须包含真实托盘区域。

**源码依据：**[TrayIcon.h](../LumaUI/include/LumaUI/Platform/TrayIcon.h) · [Main.cpp](../Examples/LumaDemo/Main.cpp) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="window-caption"></a>

## 窗口与自定义标题栏 · `Window`

Window.Caption 中使用 Button.Icon 实现最小化、最大化／还原和关闭；图标及状态色跟随主题，正常背景透明，并保留编辑焦点。

**Demo 位置：**Themes

<!-- LUMA:CONTROL:window-caption:BEGIN -->
待补 Windows 实机截图。
<!-- LUMA:CONTROL:window-caption:END -->

```xml
<Window Title="LumaUI" Width="1100" Height="760" Theme="Dark"
        CustomCaption="True" SystemCaptionButtons="False" CaptionHeight="44">
  <Window.Caption>
    <Border Name="demoCaption" Padding="0" BorderThickness="0" CornerRadius="0" CaptionHitTest="Drag">
      <Grid Rows="*,1">
        <Grid Name="captionLayout" Columns="184,*,184">
          <Icon Name="captionSystemMenu" Icon="ControlWindow" IconSize="20" Width="46" Height="43" HorizontalAlignment="Left" CaptionHitTest="Client" Focusable="False" IsTabStop="False" ToolTip="Window menu"/>
          <TextBlock Name="captionTitle" Grid.Column="1" Text="LumaUI Control Gallery - v1.20.29" FontSize="14" HorizontalAlignment="Center" VerticalAlignment="Center" TextWrapping="False" CaptionHitTest="Drag"/>
          <StackPanel Grid.Column="2" Orientation="Horizontal" HorizontalAlignment="Right" Spacing="0">
            <Button Name="captionAbout" Text="?" Type="Text" FontSize="18" Width="46" Height="43" Padding="0" CornerRadius="0" BorderThickness="0" CaptionHitTest="Client" Focusable="False" IsTabStop="False" ToolTip="About LumaUI"/>
            <Button Name="captionMinimize" Text="" Icon="WindowMinimize" IconGap="0" Type="Text" Width="46" Height="43" Padding="0" CornerRadius="0" BorderThickness="0" CaptionHitTest="Client" Focusable="False" IsTabStop="False" ToolTip="Minimize"/>
            <Button Name="captionMaximize" Text="" Icon="WindowMaximize" IconGap="0" Type="Text" Width="46" Height="43" Padding="0" CornerRadius="0" BorderThickness="0" CaptionHitTest="Client" Focusable="False" IsTabStop="False" ToolTip="Maximize"/>
            <Button Name="captionClose" Text="" Icon="Close" IconGap="0" Type="Text" Width="46" Height="43" Padding="0" CornerRadius="0" BorderThickness="0" CaptionHitTest="Client" Focusable="False" IsTabStop="False" ToolTip="Close"/>
          </StackPanel>
        </Grid>
        <Separator Grid.Row="1" Orientation="Horizontal" LineThickness="1"/>
      </Grid>
    </Border>
  </Window.Caption>
  <TextBlock Text="Application content"/>
</Window>
```

窗口命令回调、最大化／还原图标同步和关闭状态色由 C++ 配置；完整接入及 Snap 菜单边界见 [标题栏图标按钮](CAPTION_THEME_BUTTONS_V12029.md)。

**源码依据：**[Window.h](../LumaUI/include/LumaUI/Window/Window.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml) · [Main.cpp](../Examples/LumaDemo/Main.cpp)

## 主题与 Glass 截图清单

| 主题 | 设置 |
|---|---|
| 深色 · Dark | `window.SetTheme(LUI::ThemeKind::Dark);` |
| 浅色 · Light | `window.SetTheme(LUI::ThemeKind::Light);` |
| 海洋蓝 · Ocean Blue | `window.SetTheme(LUI::ThemeKind::OceanBlue);` |
| 霓虹紫 · Neon Violet | `window.SetTheme(LUI::ThemeKind::NeonViolet);` |
| 绯红余烬 · Crimson Ember | `window.SetTheme(LUI::ThemeKind::CrimsonEmber);` |
| 薄荷青 · Mint Teal | `window.SetTheme(LUI::ThemeKind::MintTeal);` |
| 落日海浪 · Sunset Surf | `window.SetTheme(LUI::ThemeKind::SunsetSurf);` |
| 兰花薄雾 · Orchid Haze | `window.SetTheme(LUI::ThemeKind::OrchidHaze);` |
| 暖阳花开 · Solar Bloom | `window.SetTheme(LUI::ThemeKind::SolarBloom);` |
| 珍珠丝绸 · Pearl Silk | `window.SetTheme(LUI::ThemeKind::PearlSilk);` |

Glass 使用 `window.SetFrostedGlassEnabled(true)` 启用；截图必须显示实际捕获的模糊背景。现有 Glass 刷新约束保持不变。
