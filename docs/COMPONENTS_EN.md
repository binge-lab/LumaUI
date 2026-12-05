# LumaUI component guide

[简体中文](COMPONENTS.md) · **English** · [Home](../readme_en.md)

The examples below follow the v1.20.29 public headers and actual LumaDemo pages. Code blocks are fragments: place ordinary XAML controls in Window content; declare floating panels and badges in their dedicated Window collections. C++ fragments assume the shown host variables and callbacks already exist.

<!-- LUMA:CAPTURE_STATUS:BEGIN -->
**Windows runtime screenshots are pending.** This documentation was prepared on Linux; no Windows SDK / MSVC build or native screenshot capture was performed here. SVG assets are branding and explanatory diagrams. [Capture status](../images/capture-result.json).
<!-- LUMA:CAPTURE_STATUS:END -->

[API index](API_INDEX.md) · [Event signatures](EVENT_SIGNATURES.md) · [XAML reference](XAML.md) · [Designer guide](DESIGNER_GUIDE_EN.md)

## Component index

| Category | Examples |
|---|---|
| Buttons and input | [Button and split button](#button) · [ToggleButton](#toggle-button) · [CheckBox](#checkbox) · [RadioButton](#radio-button) · [RadioGroup](#radio-group) · [ToggleSwitch](#toggle-switch) · [TextBox](#textbox) · [TextBox code mode](#textbox-code) · [Standalone CodeEditor](#code-editor) · [TextBox suggestions](#textbox-suggestions) · [Masked and formatted input](#textbox-mask) · [ComboBox](#combobox) · [ColorPicker](#color-picker) · [DatePicker](#date-picker) · [Slider](#slider) · [Rate](#rate) |
| Text and presentation | [TextBlock, paragraphs and alerts](#textblock) · [SVG Icon](#icon) · [ImageControl](#image) · [Carousel](#carousel) · [Timeline](#timeline) |
| Data and collections | [ListView](#listview) · [TreeView](#treeview) · [DataGrid](#datagrid) |
| Navigation | [Navigation](#navigation) · [Anchor](#anchor) · [Breadcrumb](#breadcrumb) · [TabControl](#tabs) · [MenuBar](#menubar) · [PopupMenu](#popup-menu) |
| Layout and containers | [Panel](#panel) · [StackPanel](#stack-panel) · [Grid](#grid) · [Canvas](#canvas) · [WrapPanel](#wrap-panel) · [ScrollViewer](#scroll-viewer) · [Border](#border) · [GroupBox](#groupbox) · [Splitter](#splitter) · [SplitterPanel](#splitter-panel) · [DockManager](#dock-manager) · [DockPane](#dock-pane) · [Collapse](#collapse) · [Separator](#separator) |
| Feedback and overlays | [ProgressBar](#progress) · [Badge and ribbon](#badge) · [FloatPanel](#float-panel) · [Popover and confirmation](#popover) · [Drawer](#drawer) · [Dialog](#dialog) · [Message feedback](#message) · [Notification feedback](#notification) |
| Graphics | [Map](#map) · [Watermark](#watermark) |
| Window and platform | [ToolTip](#tooltip) · [TrayIcon](#tray) · [Window and custom caption](#window-caption) |

## Composition and compatibility

- TabItem, AnchorItem, CollapseItem, TimelineItem and NavigationItem belong to their owner controls; they are covered by those examples.
- Edit aliases TextBox. AutoComplete is a compatibility wrapper; new code uses TextBox.Suggestions.
- Messages and notifications are FloatPanel compositions in the demo. Popover, Drawer and Dialog are FloatPanel modes, not separate public controls.
- Use ListView with View="List" and ListLayout="SingleColumn" for a single-column list. The current public surface has no separate ListBox or Transfer class.
- Panel and ToggleButton are usable C++ base classes and have no standalone XAML factories. The capture-only samples demonstrate them without changing the normal gallery.

<a id="button"></a>

## Button and split button · `Button`

Combine Type, Variant, Icon and Split for actions. Main and trailing regions have separate callbacks. Tab, Enter and Space remain available without a focus border.

**Demo:** Button

<!-- LUMA:CONTROL:button:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:button:END -->

```xml
<Button Name="splitActionDemo" Text="Save" Icon="Check" Split="True" SplitIcon="Down" SplitWidth="36" Type="Primary" Width="172" Height="40" />
```

**Source:** [Button.h](../LumaUI/include/LumaUI/UI/Button.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="toggle-button"></a>

## ToggleButton · `ToggleButton`

Create a persistent checked button in C++, and handle changes with SetCheckedChangedHandler. This base class has no standalone XAML tag.

**Demo:** Readme samples

<!-- LUMA:CONTROL:toggle-button:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:toggle-button:END -->

```cpp
auto* toggle = new LUI::ToggleButton();
toggle->SetText(L"Pinned");
toggle->SetChecked(true);
root->AddChild(toggle);
```

**Source:** [ToggleButton.h](../LumaUI/include/LumaUI/UI/ToggleButton.h) · [ToggleButton.cpp](../LumaUI/src/ToggleButton.cpp)

<a id="checkbox"></a>

## CheckBox · `CheckBox`

Set the initial value with IsChecked; enable three states with IsThreeState. The focus outline stays on the indicator.

**Demo:** CheckBox

<!-- LUMA:CONTROL:checkbox:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:checkbox:END -->

```xml
<CheckBox Text="Enable backups" IsChecked="True"/>
<CheckBox Text="Select group" IsThreeState="True" CheckState="Indeterminate"/>
```

**Source:** [CheckBox.h](../LumaUI/include/LumaUI/UI/CheckBox.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="radio-button"></a>

## RadioButton · `RadioButton`

Use one GroupName for mutually exclusive standalone options. Classic focus is drawn around the round indicator.

**Demo:** Radio

<!-- LUMA:CONTROL:radio-button:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:radio-button:END -->

```xml
<RadioButton Text="Development" GroupName="environment" IsChecked="True"/>
<RadioButton Text="Production" GroupName="environment"/>
```

**Source:** [RadioButton.h](../LumaUI/include/LumaUI/UI/RadioButton.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="radio-group"></a>

## RadioGroup · `RadioGroup`

RadioGroup manages selection and supports horizontal, vertical and Block segmented layouts.

**Demo:** Radio

<!-- LUMA:CONTROL:radio-group:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:radio-group:END -->

```xml
<RadioGroup Block="True" Orientation="Horizontal" Height="40">
  <RadioButton Text="Development" IsChecked="True"/>
  <RadioButton Text="Production"/>
</RadioGroup>
```

**Source:** [RadioGroup.h](../LumaUI/include/LumaUI/UI/RadioGroup.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="toggle-switch"></a>

## ToggleSwitch · `ToggleSwitch`

Use CheckedText/UncheckedText for state labels, or supply state icons and optional rotation.

**Demo:** Toggle

<!-- LUMA:CONTROL:toggle-switch:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:toggle-switch:END -->

```xml
<ToggleSwitch Text="Notifications" IsChecked="True"
              CheckedText="ON" UncheckedText="OFF"/>
```

**Source:** [ToggleSwitch.h](../LumaUI/include/LumaUI/UI/ToggleSwitch.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="textbox"></a>

## TextBox · `TextBox`

TextBox covers single-line, multiline, read-only, password, numeric and formatted input, with shared editing commands and undo.

**Demo:** Input → Editing

<!-- LUMA:CONTROL:textbox:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:textbox:END -->

```xml
<TextBox Name="editMultiline" Text="First line.&#10;Unicode text: 中文 / 日本語.&#10;Paste multiple lines here." AcceptsReturn="True" WordWrap="True" Height="108" />
```

**Source:** [TextBox.h](../LumaUI/include/LumaUI/UI/TextBox.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="textbox-code"></a>

## TextBox code mode · `TextBox`

Set CodeLanguage for C, C++, JavaScript, HTML, CSS or Python highlighting, folding and reindentation. The current line has a dashed outline.

**Demo:** Input → Code

<!-- LUMA:CONTROL:textbox-code:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:textbox-code:END -->

```xml
<TextBox Name="codeEdit" CodeLanguage="Cpp" CodeTabSize="4" ShowLineNumbers="True" CodeFolding="True" SyntaxHighlighting="True" FontSize="14" Height="350" Padding="4" />
```

Formatting is conservative reindentation, not compilation, execution, LSP support or a complete AST formatter.

**Source:** [TextBox.h](../LumaUI/include/LumaUI/UI/TextBox.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="code-editor"></a>

## Standalone CodeEditor · `CodeEditor`

CodeEditor can be hosted directly; TextBox code mode uses the same editor engine.

**Demo:** Readme samples

<!-- LUMA:CONTROL:code-editor:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:code-editor:END -->

```xml
<CodeEditor Name="readmeCodeEditor" CodeLanguage="Cpp"
            ShowLineNumbers="True" CodeFolding="True"
            Text="int main() { return 0; }" Height="280"/>
```

**Source:** [CodeEditor.h](../LumaUI/include/LumaUI/UI/CodeEditor.h) · [Property.cpp](../LumaUI/src/Property.cpp) · [XamlReader.cpp](../LumaUI/src/XamlReader.cpp)

<a id="textbox-suggestions"></a>

## TextBox suggestions · `TextBox`

Provide candidates with Suggestions. Typing opens the list while edit and IME focus stay in TextBox.

**Demo:** Suggestions

<!-- LUMA:CONTROL:textbox-suggestions:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:textbox-suggestions:END -->

```xml
<TextBox Width="520" Height="44" Placeholder="Type a framework..."
         Suggestions="LumaUI|LumaKit|Direct2D|DirectWrite|Win32"
         SuggestionRows="6"/>
```

AutoComplete is a compatibility wrapper; use TextBox.Suggestions in new code.

**Source:** [TextBox.h](../LumaUI/include/LumaUI/UI/TextBox.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="textbox-mask"></a>

## Masked and formatted input · `TextBox`

Use InputFormat for structured values. Masked demonstrates persistent slots and ghost hints; Validation demonstrates commit validation.

**Demo:** Input → Masked

<!-- LUMA:CONTROL:textbox-mask:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:textbox-mask:END -->

```xml
<TextBox InputFormat="IPv4" Text="192.168.1.10" Height="38"/>
```

**Source:** [TextBox.h](../LumaUI/include/LumaUI/UI/TextBox.h) · [MaskedInputDemo.cpp](../Examples/LumaDemo/MaskedInputDemo.cpp) · [InputFormatDemo.cpp](../Examples/LumaDemo/InputFormatDemo.cpp) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="combobox"></a>

## ComboBox · `ComboBox`

One control supports selection, editable input, multiple tags and custom values. Separate Items with vertical bars.

**Demo:** ComboBox

<!-- LUMA:CONTROL:combobox:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:combobox:END -->

```xml
<ComboBox Name="comboEditProfile" IsEditable="True" Text="Custom profile" Items="Development|Testing|Production|Staging" Width="380" Height="44" DropDownRows="4" />
```

**Source:** [ComboBox.h](../LumaUI/include/LumaUI/UI/ComboBox.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="color-picker"></a>

## ColorPicker · `ColorPicker`

Open the swatch, adjust saturation/value, hue and alpha, or edit HEX/RGBA values.

**Demo:** ColorPicker

<!-- LUMA:CONTROL:color-picker:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:color-picker:END -->

```xml
<ColorPicker Width="280" Height="44"/>
```

The main capture shows the example; an expanded picker can be captured separately.

**Source:** [ColorPicker.h](../LumaUI/include/LumaUI/UI/ColorPicker.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="date-picker"></a>

## DatePicker · `DatePicker`

Set a date with Value. The calendar appears within the host Window; header arrows navigate months.

**Demo:** DatePicker

<!-- LUMA:CONTROL:date-picker:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:date-picker:END -->

```xml
<DatePicker Width="280" Height="44" Value="2026-12-03"/>
```

**Source:** [DatePicker.h](../LumaUI/include/LumaUI/UI/DatePicker.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="slider"></a>

## Slider · `Slider`

Minimum, Maximum and Value define the range and position; change it by dragging or keyboard.

**Demo:** Slider

<!-- LUMA:CONTROL:slider:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:slider:END -->

```xml
<Slider Width="420" Height="36" Minimum="0" Maximum="100" Value="55"/>
```

**Source:** [Slider.h](../LumaUI/include/LumaUI/UI/Slider.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="rate"></a>

## Rate · `Rate`

Count sets the number of rating marks; Value sets the current rating.

**Demo:** Rate

<!-- LUMA:CONTROL:rate:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:rate:END -->

```xml
<Rate Value="4" Count="5"/>
```

**Source:** [Rate.h](../LumaUI/include/LumaUI/UI/Rate.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="textblock"></a>

## TextBlock, paragraphs and alerts · `TextBlock`

Use TextWrapping, EllipsisRows, Expandable and Copyable for paragraphs; Mode also supports Divider and Alert.

**Demo:** TextBlock

<!-- LUMA:CONTROL:textblock:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:textblock:END -->

```xml
<TextBlock Text="A longer paragraph wraps within the available width."
           TextWrapping="True" Ellipsis="True" EllipsisRows="3"
           Expandable="True" Copyable="True"/>
```

**Source:** [TextBlock.h](../LumaUI/include/LumaUI/UI/TextBlock.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="icon"></a>

## SVG Icon · `Icon`

Icon uses the shared SVG collection, with size, rotation and tooltip support; other controls reuse the same icon system.

**Demo:** Icons

<!-- LUMA:CONTROL:icon:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:icon:END -->

```xml
<Icon Icon="Settings" IconSize="24" Width="32" Height="32"
      ToolTip="Settings"/>
```

**Source:** [Icon.h](../LumaUI/include/LumaUI/UI/Icon.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="image"></a>

## ImageControl · `ImageControl`

Source loads a file or packaged resource; Stretch controls scaling. Public queries expose load status.

**Demo:** Image

<!-- LUMA:CONTROL:image:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:image:END -->

```xml
<ImageControl Source="Assets/ImageDemo.png" Stretch="Uniform"
              Width="300" Height="200" CornerRadius="10"/>
```

**Source:** [ImageControl.h](../LumaUI/include/LumaUI/UI/ImageControl.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="listview"></a>

## ListView · `ListView`

Choose Details, List, Icon, Tile or Content views. Callback data supports large collections; examples include sticky groups, sorting and deferred loading.

**Demo:** ListView → Views and sorting

<!-- LUMA:CONTROL:listview:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:listview:END -->

```xml
<ListView View="List" ListLayout="SingleColumn"
          Items="Design|Development|Review"
          Width="420" Height="180" RowHeight="32"/>
```

Large sample counts describe demo data, not guaranteed performance on every system.

**Source:** [ListView.h](../LumaUI/include/LumaUI/UI/ListView.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="treeview"></a>

## TreeView · `TreeView`

TreeViewItem declares hierarchy; the control supports icons, expansion, selection, checks and virtual data.

**Demo:** TreeView

<!-- LUMA:CONTROL:treeview:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:treeview:END -->

```xml
<TreeView ShowIcon="True" ShowLine="True" Height="220">
  <TreeViewItem Header="Project" Icon="Folder" IsExpanded="True">
    <TreeViewItem Header="Main.cpp" Icon="File"/>
  </TreeViewItem>
</TreeView>
```

**Source:** [TreeView.h](../LumaUI/include/LumaUI/UI/TreeView.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="datagrid"></a>

## DataGrid · `DataGrid`

Columns defines headers and widths. Data callbacks supply cells, with resizing, selection, sorting and virtual rows.

**Demo:** DataGrid

<!-- LUMA:CONTROL:datagrid:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:datagrid:END -->

```xml
<DataGrid Name="records" Columns="ID:90|Name:220|Status:130"
          RowHeight="30" HeaderHeight="36" Height="360"
          ColumnResizable="True" AlternatingRows="True"/>
```

The fragment defines presentation; see Main.cpp and DataEventsDemo.cpp for data callbacks.

**Source:** [DataGrid.h](../LumaUI/include/LumaUI/UI/DataGrid.h) · [Main.cpp](../Examples/LumaDemo/Main.cpp) · [DataEventsDemo.cpp](../Examples/LumaDemo/DataEventsDemo.cpp) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="progress"></a>

## ProgressBar · `ProgressBar`

Choose Line, Circle or Dashboard with Type. Steps, ShowInfo and AnimationDuration control segments, labels and transitions.

**Demo:** Progress

<!-- LUMA:CONTROL:progress:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:progress:END -->

```xml
<ProgressBar Type="Circle" Value="45" Width="180" Height="180"
             ShowInfo="True" StrokeWidth="10" AnimationDuration="500"/>
```

**Source:** [ProgressBar.h](../LumaUI/include/LumaUI/UI/ProgressBar.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="badge"></a>

## Badge and ribbon · `Badge`

Declare Badge in Window.Badges and attach it with TargetName. Badges do not consume target input.

**Demo:** Badge

<!-- LUMA:CONTROL:badge:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:badge:END -->

```xml
<Window.Badges>
  <Badge TargetName="inboxButton" Count="9" OverflowCount="99"/>
</Window.Badges>
```

Create a button named inboxButton in the Window content; the demo capture uses badgeInboxTarget.

**Source:** [Badge.h](../LumaUI/include/LumaUI/UI/Badge.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="carousel"></a>

## Carousel · `Carousel`

Add child pages and configure AutoPlay, Dots, Arrows, Effect and DotPosition.

**Demo:** Carousel

<!-- LUMA:CONTROL:carousel:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:carousel:END -->

```xml
<Carousel Width="520" Height="290" AutoPlay="True" Dots="True"
          Arrows="True" Effect="Fade" DotPosition="Bottom">
  <TextBlock Text="Page 1" FontSize="26"/>
  <TextBlock Text="Page 2" FontSize="26"/>
</Carousel>
```

**Source:** [Carousel.h](../LumaUI/include/LumaUI/UI/Carousel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="timeline"></a>

## Timeline · `Timeline`

TimelineItem supplies titles, descriptions and icons; Mode=Alternate alternates entries.

**Demo:** Timeline

<!-- LUMA:CONTROL:timeline:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:timeline:END -->

```xml
<Timeline Mode="Alternate" ItemSpacing="12" Height="280">
  <TimelineItem Title="Design" Text="Review complete" Icon="Check"/>
  <TimelineItem Title="Build" Text="In progress" Loading="True"/>
</Timeline>
```

**Source:** [Timeline.h](../LumaUI/include/LumaUI/UI/Timeline.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="navigation"></a>

## Navigation · `Navigation`

Use Horizontal, Vertical or Inline mode, a collapsed icon rail and submenus. Stable keys map selection to application routes.

**Demo:** Navigation → Collapsed sidebar

<!-- LUMA:CONTROL:navigation:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:navigation:END -->

```xml
<Navigation Mode="Inline" Width="250" SelectedKey="home">
  <NavigationItem Key="home" Label="Home" Icon="Home"/>
  <NavigationSubMenu Key="library" Label="Library" Icon="Folder">
    <NavigationItem Key="docs" Label="Documents" Icon="File"/>
  </NavigationSubMenu>
</Navigation>
```

**Source:** [Navigation.h](../LumaUI/include/LumaUI/UI/Navigation.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="anchor"></a>

## Anchor · `Anchor`

AnchorItem.TargetName identifies a named element in scrollable content; activation scrolls to it and updates the indicator.

**Demo:** Anchor

<!-- LUMA:CONTROL:anchor:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:anchor:END -->

```xml
<Anchor Width="190" Direction="Vertical" TargetOffset="12">
  <AnchorItem Title="Overview" TargetName="overview"/>
  <AnchorItem Title="Usage" TargetName="usage"/>
</Anchor>
```

Create overview and usage targets inside scrollable content in the same Window.

**Source:** [Anchor.h](../LumaUI/include/LumaUI/UI/Anchor.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="breadcrumb"></a>

## Breadcrumb · `Breadcrumb`

Path creates hierarchical segments; Editable allows path editing. Handle navigation through callbacks.

**Demo:** Breadcrumb

<!-- LUMA:CONTROL:breadcrumb:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:breadcrumb:END -->

```xml
<Breadcrumb Path="C:\Projects\LumaUI" Width="680" Height="38"
            RootIcon="Folder" SeparatorIcon="Right" Editable="True"/>
```

**Source:** [Breadcrumb.h](../LumaUI/include/LumaUI/UI/Breadcrumb.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="tabs"></a>

## TabControl · `TabControl`

TabItem hosts page content. Card mode connects the selected header to its body and supports close/add actions.

**Demo:** Tabs

<!-- LUMA:CONTROL:tabs:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:tabs:END -->

```xml
<TabControl TabType="Card" Width="620" Height="220">
  <TabItem Header="General"><TextBlock Text="General settings"/></TabItem>
  <TabItem Header="Appearance"><TextBlock Text="Theme settings"/></TabItem>
</TabControl>
```

**Source:** [TabControl.h](../LumaUI/include/LumaUI/UI/TabControl.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="menubar"></a>

## MenuBar · `MenuBar`

Items creates menu headers; construct and show PopupMenu in SetMenuClickHandler.

**Demo:** Menu

<!-- LUMA:CONTROL:menubar:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:menubar:END -->

```xml
<MenuBar Grid.Row="1" Name="mainMenu" Items="File|Edit|View|Tools|Help" Height="40" />
```

**Source:** [MenuBar.h](../LumaUI/include/LumaUI/UI/MenuBar.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="popup-menu"></a>

## PopupMenu · `PopupMenu`

Items and submenus are drawn in the same Window popup layer; positions use client-area DIPs.

**Demo:** Menu

<!-- LUMA:CONTROL:popup-menu:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:popup-menu:END -->

```cpp
LUI::PopupMenu menu;
menu.AddItem(1, L"Open", L"Folder");
menu.AddSeparator();
menu.AddItem(2, L"Refresh", L"Refresh");
menu.Show(window, {24.0f, 80.0f}, &OnMenuCommand, context);
```

OnMenuCommand has signature void(unsigned int, void*). Right-click an editor on the demo Menu page for a real popup.

**Source:** [PopupMenu.h](../LumaUI/include/LumaUI/UI/PopupMenu.h) · [Main.cpp](../Examples/LumaDemo/Main.cpp) · [MenuPlacementDemo.cpp](../Examples/LumaDemo/MenuPlacementDemo.cpp)

<a id="panel"></a>

## Panel · `Panel`

Panel manages child ownership and backgrounds. Prefer StackPanel or Grid for layout; direct use requires arranging children.

**Demo:** Readme samples

<!-- LUMA:CONTROL:panel:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:panel:END -->

```cpp
auto* panel = new LUI::Panel();
panel->SetWidth(420.0f);
panel->SetHeight(160.0f);
panel->SetBackColor(LUI::Color::FromRgb(0x24, 0x34, 0x47));
root->AddChild(panel);
```

**Source:** [Panel.h](../LumaUI/include/LumaUI/UI/Panel.h) · [Panel.cpp](../LumaUI/src/Panel.cpp) · [Color.h](../LumaUI/include/LumaUI/Graphics/Color.h)

<a id="stack-panel"></a>

## StackPanel · `StackPanel`

Orientation chooses the axis; Spacing separates children and Padding reserves internal space.

**Demo:** Themes

<!-- LUMA:CONTROL:stack-panel:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:stack-panel:END -->

```xml
<StackPanel Orientation="Horizontal" Spacing="12" Padding="16">
  <Button Text="Save" Type="Primary"/>
  <Button Text="Cancel"/>
</StackPanel>
```

**Source:** [StackPanel.h](../LumaUI/include/LumaUI/UI/StackPanel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="grid"></a>

## Grid · `Grid`

Rows and Columns support fixed, Auto and star sizes; attached Row/Column/Span values place children.

**Demo:** Grid

<!-- LUMA:CONTROL:grid:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:grid:END -->

```xml
<Grid Rows="Auto,*" Columns="220,*">
  <TextBlock Grid.ColumnSpan="2" Text="Settings" Height="40"/>
  <TextBlock Grid.Row="1" Text="Navigation"/>
  <TextBox Grid.Row="1" Grid.Column="1" Text="Content" Height="40"/>
</Grid>
```

**Source:** [Grid.h](../LumaUI/include/LumaUI/UI/Grid.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="canvas"></a>

## Canvas · `Canvas`

Canvas.Left and Canvas.Top place children at explicit coordinates; prefer Grid/StackPanel for responsive layouts.

**Demo:** Readme samples

<!-- LUMA:CONTROL:canvas:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:canvas:END -->

```xml
<Canvas Name="readmeCanvas" Width="520" Height="180">
  <Button Text="First" Canvas.Left="24" Canvas.Top="24" Width="120"/>
  <Button Text="Second" Canvas.Left="180" Canvas.Top="90" Width="120"/>
</Canvas>
```

**Source:** [Canvas.h](../LumaUI/include/LumaUI/UI/Canvas.h) · [Canvas.cpp](../LumaUI/src/Canvas.cpp) · [XamlReader.cpp](../LumaUI/src/XamlReader.cpp)

<a id="wrap-panel"></a>

## WrapPanel · `WrapPanel`

Arrange equal-width, equal-height or mixed-size content, reflowing when width changes; combine with ScrollViewer.

**Demo:** WrapPanel → 1. Masonry / equal width

<!-- LUMA:CONTROL:wrap-panel:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:wrap-panel:END -->

```xml
<WrapPanel ItemWidth="160" Padding="12"
           HorizontalSpacing="12" VerticalSpacing="12">
  <Button Text="One"/><Button Text="Two"/><Button Text="Three"/>
</WrapPanel>
```

**Source:** [WrapPanel.h](../LumaUI/include/LumaUI/UI/WrapPanel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="scroll-viewer"></a>

## ScrollViewer · `ScrollViewer`

Host one content root. HorizontalScrollEnabled=False constrains wrapping content to the viewport width.

**Demo:** Scroll

<!-- LUMA:CONTROL:scroll-viewer:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:scroll-viewer:END -->

```xml
<ScrollViewer Height="200" HorizontalScrollEnabled="False">
  <StackPanel Spacing="12">
    <TextBlock Text="Scrollable content" TextWrapping="True"/>
    <Border Height="360"><TextBlock Text="More content"/></Border>
  </StackPanel>
</ScrollViewer>
```

**Source:** [ScrollViewer.h](../LumaUI/include/LumaUI/UI/ScrollViewer.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="border"></a>

## Border · `Border`

Set Padding, CornerRadius and BorderThickness. The ARGB alpha in Back affects only the background.

**Demo:** Border

<!-- LUMA:CONTROL:border:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:border:END -->

```xml
<Border Padding="20" CornerRadius="12" BorderThickness="1" Back="#300077CC">
  <TextBlock Text="Content stays opaque"/>
</Border>
```

**Source:** [Border.h](../LumaUI/include/LumaUI/UI/Border.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="groupbox"></a>

## GroupBox · `GroupBox`

Header labels a group and a child layout organizes content; default colors follow the Window theme.

**Demo:** GroupBox

<!-- LUMA:CONTROL:groupbox:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:groupbox:END -->

```xml
<GroupBox Header="Network settings" Width="620" Height="180">
  <StackPanel Spacing="12">
    <TextBox Placeholder="Host" Height="42"/>
    <TextBox Placeholder="Port" Height="42"/>
  </StackPanel>
</GroupBox>
```

**Source:** [GroupBox.h](../LumaUI/include/LumaUI/UI/GroupBox.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="splitter"></a>

## Splitter · `Splitter`

SplitterPanel defines panes. Dragging shows a dashed preview; releasing the left button commits sizes.

**Demo:** Splitter

<!-- LUMA:CONTROL:splitter:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:splitter:END -->

```xml
<Splitter Orientation="Horizontal" Height="300" DividerSize="4">
  <SplitterPanel DefaultSize="360" Min="180"><TextBlock Text="Left"/></SplitterPanel>
  <SplitterPanel Min="200"><TextBlock Text="Right"/></SplitterPanel>
</Splitter>
```

**Source:** [Splitter.h](../LumaUI/include/LumaUI/UI/Splitter.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="splitter-panel"></a>

## SplitterPanel · `SplitterPanel`

DefaultSize and Min control initial and minimum pane sizes; use inside Splitter.

**Demo:** Splitter

<!-- LUMA:CONTROL:splitter-panel:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:splitter-panel:END -->

```xml
<SplitterPanel DefaultSize="360" Min="180">
  <TextBlock Text="Resizable pane"/>
</SplitterPanel>
```

**Source:** [SplitterPanel.h](../LumaUI/include/LumaUI/UI/SplitterPanel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="dock-manager"></a>

## DockManager · `DockManager`

Use DockPane with Left, Right, Bottom and Center positions to compose tool-oriented layouts.

**Demo:** Dock

<!-- LUMA:CONTROL:dock-manager:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:dock-manager:END -->

```xml
<DockManager Height="420">
  <DockPane Title="Explorer" Dock="Left" PreferredSize="240">
    <TextBlock Text="Project tree"/>
  </DockPane>
  <DockPane Title="Editor" Dock="Center"><TextBox Text="Document"/></DockPane>
</DockManager>
```

**Source:** [Docking.h](../LumaUI/include/LumaUI/UI/Docking.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="dock-pane"></a>

## DockPane · `DockPane`

Title labels the pane; Dock and PreferredSize control placement and preferred extent.

**Demo:** Dock

<!-- LUMA:CONTROL:dock-pane:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:dock-pane:END -->

```xml
<DockPane Title="Properties" Dock="Right" PreferredSize="280">
  <ListView View="List" ListLayout="SingleColumn" Items="Width: 120|Height: 36"/>
</DockPane>
```

**Source:** [Docking.h](../LumaUI/include/LumaUI/UI/Docking.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="collapse"></a>

## Collapse · `Collapse`

Key identifies each CollapseItem; ActiveKeys selects open items and Accordion enables accordion behavior.

**Demo:** Collapse

<!-- LUMA:CONTROL:collapse:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:collapse:END -->

```xml
<Collapse Accordion="True" ActiveKeys="network" ItemSpacing="6">
  <CollapseItem Key="network" Header="Network"><TextBox Placeholder="Host"/></CollapseItem>
  <CollapseItem Key="display" Header="Display"><CheckBox Text="Dark mode"/></CollapseItem>
</Collapse>
```

**Source:** [Collapse.h](../LumaUI/include/LumaUI/UI/Collapse.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="float-panel"></a>

## FloatPanel · `FloatPanel`

FloatPanel unifies fixed, free-drag, edge-snapped, Popover, Drawer and Dialog presentations; add it to Window.FloatPanels.

**Demo:** FloatPanel → 工具栏 / 抽屉

<!-- LUMA:CONTROL:float-panel:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:float-panel:END -->

```xml
<Window.FloatPanels>
  <FloatPanel Name="tools" Mode="Free" Title="Tools"
              Width="320" Height="180" Padding="16" IsOpen="True">
    <Button Text="Apply" Type="Primary"/>
  </FloatPanel>
</Window.FloatPanels>
```

**Source:** [FloatPanel.h](../LumaUI/include/LumaUI/UI/FloatPanel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="popover"></a>

## Popover and confirmation · `FloatPanel`

Mode=Popover anchors to AnchorTarget. Confirmation=True adds confirm/cancel actions and asynchronous confirmation.

**Demo:** FloatPanel → Popover / 确认

<!-- LUMA:CONTROL:popover:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:popover:END -->

```xml
<FloatPanel Mode="Popover" AnchorTarget="moreButton" Trigger="Click"
            Placement="Bottom" Width="300" Padding="14"
            Title="Project actions" Description="Choose an action."/>
```

Place this element in Window.FloatPanels and create a button named moreButton in the content.

**Source:** [FloatPanel.h](../LumaUI/include/LumaUI/UI/FloatPanel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="drawer"></a>

## Drawer · `FloatPanel`

Mode=Drawer and DrawerPlacement select a sliding drawer; masks, Escape dismissal and attached content areas are supported.

**Demo:** FloatPanel → 工具栏 / 抽屉

<!-- LUMA:CONTROL:drawer:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:drawer:END -->

```xml
<FloatPanel Name="profileDrawer" Mode="Drawer" DrawerPlacement="Right"
            DrawerSize="380" DrawerMask="True" DrawerKeyboard="True"
            IsOpen="False" Title="Edit profile" Padding="16"/>
```

Declare it in Window.FloatPanels and call Open() from an event handler.

**Source:** [FloatPanel.h](../LumaUI/include/LumaUI/UI/FloatPanel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="dialog"></a>

## Dialog · `FloatPanel`

Mode=Dialog provides a centered modal presentation with mask, focus cycling, Escape and focus restoration.

**Demo:** FloatPanel → Dialog

<!-- LUMA:CONTROL:dialog:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:dialog:END -->

```xml
<FloatPanel Name="settingsDialog" Mode="Dialog" IsOpen="False"
            Title="Settings" Width="460" Height="320"
            Padding="20" Mask="True" KeyboardDismiss="True">
  <TextBox Placeholder="Profile name" Height="40"/>
</FloatPanel>
```

Declare in Window.FloatPanels; this is a FloatPanel mode, not a separate ModalDialog class.

**Source:** [FloatPanel.h](../LumaUI/include/LumaUI/UI/FloatPanel.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="message"></a>

## Message feedback · `FloatPanel`

The demo composes short FloatPanel messages with info, success, warning, error, loading and keyed updates.

**Demo:** FloatPanel → Message

<!-- LUMA:CONTROL:message:BEGIN -->
Pending a Windows runtime screenshot.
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

This is a demo composition, not a separate public Message control.

**Source:** [FloatPanel.h](../LumaUI/include/LumaUI/UI/FloatPanel.h) · [FloatingFeedbackDemo.cpp](../Examples/LumaDemo/FloatingFeedbackDemo.cpp) · [FloatingFeedbackDemo.h](../Examples/LumaDemo/FloatingFeedbackDemo.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="notification"></a>

## Notification feedback · `FloatPanel`

The demo composes corner notifications with titles, descriptions and actions; notifications can be persistent or updated by key.

**Demo:** FloatPanel → Notification

<!-- LUMA:CONTROL:notification:BEGIN -->
Pending a Windows runtime screenshot.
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

This is a FloatPanel composition, not a separate Notification class.

**Source:** [FloatPanel.h](../LumaUI/include/LumaUI/UI/FloatPanel.h) · [FloatingFeedbackDemo.cpp](../Examples/LumaDemo/FloatingFeedbackDemo.cpp) · [FloatingFeedbackDemo.h](../Examples/LumaDemo/FloatingFeedbackDemo.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="map"></a>

## Map · `Map`

Supply regions, labels and hierarchy through the map data API; zoom, pan, breadcrumbs and threshold drill-down are supported.

**Demo:** Map

<!-- LUMA:CONTROL:map:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:map:END -->

```xml
<Map Name="map" Width="1160" Height="630" MinimumZoom="1"
     MaximumZoom="4.5" DrillZoomThreshold="2.6"
     ShowLabels="True" ShowAnchors="True" ShowBreadcrumb="True"/>
```

The fragment requires map data; the demo calls LumaDemo::LoadMapDemoData(map).

**Source:** [Map.h](../LumaUI/include/LumaUI/UI/Map.h) · [MapDemoData.cpp](../Examples/LumaDemo/MapDemoData.cpp) · [MapDemoData.h](../Examples/LumaDemo/MapDemoData.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="watermark"></a>

## Watermark · `Watermark`

Content, Rotate and GapX/GapY control the repeated watermark without blocking child input.

**Demo:** Watermark

<!-- LUMA:CONTROL:watermark:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:watermark:END -->

```xml
<Watermark Content="LumaUI CONFIDENTIAL" Rotate="-22"
           GapX="190" GapY="120" Height="300">
  <TextBox Text="Editable content" Height="42"/>
</Watermark>
```

**Source:** [Watermark.h](../LumaUI/include/LumaUI/UI/Watermark.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="separator"></a>

## Separator · `Separator`

Use Orientation and LineThickness for lightweight dividers; use Splitter for resizable panes.

**Demo:** Themes

<!-- LUMA:CONTROL:separator:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:separator:END -->

```xml
<Separator Orientation="Horizontal" Height="1" LineThickness="1"/>
```

**Source:** [Separator.h](../LumaUI/include/LumaUI/UI/Separator.h) · [Property.cpp](../LumaUI/src/Property.cpp) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="tooltip"></a>

## ToolTip · `ToolTip`

Set ToolTip text on a control; the Window schedules it on hover, including the caption Icon.

**Demo:** Themes

<!-- LUMA:CONTROL:tooltip:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:tooltip:END -->

```xml
<Icon Icon="ControlWindow" Width="46" Height="43"
      ToolTip="Window menu" Focusable="False" IsTabStop="False"/>
```

Hover and wait for the actual system tooltip before capturing; a stationary window alone does not demonstrate it.

**Source:** [ToolTip.h](../LumaUI/include/LumaUI/Platform/ToolTip.h) · [UIElement.h](../LumaUI/include/LumaUI/UI/UIElement.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="tray"></a>

## TrayIcon · `TrayIcon`

The tray supports notifications, menus, restoring the window and flashing; Windows notification-area policy controls visibility.

**Demo:** Tray

Capture this example after the described native interaction; a plain page capture is not enough.

<!-- LUMA:CONTROL:tray:BEGIN -->
Pending a Windows runtime screenshot.
<!-- LUMA:CONTROL:tray:END -->

```cpp
LUI::TrayIcon tray;
tray.Create(icon, LKT::String(L"LumaUI"));
tray.AddMenuItem(1, L"Show window");
tray.AddMenuItem(2, L"Exit");
tray.SetMenuCommandHandler(&OnTrayCommand, context);
```

icon is an existing HICON; OnTrayCommand has signature void(LUI::TrayIcon&, unsigned int, void*). Capture the actual notification area.

**Source:** [TrayIcon.h](../LumaUI/include/LumaUI/Platform/TrayIcon.h) · [Main.cpp](../Examples/LumaDemo/Main.cpp) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml)

<a id="window-caption"></a>

## Window and custom caption · `Window`

Window.Caption uses Button.Icon for Minimize, Maximize/Restore and Close; theme-aware icons and states share a transparent normal background and preserve editor focus.

**Demo:** Themes

<!-- LUMA:CONTROL:window-caption:BEGIN -->
Pending a Windows runtime screenshot.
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

Register window-command callbacks, Maximize/Restore synchronization and Close state colors in C++; see [Caption icon buttons](CAPTION_THEME_BUTTONS_V12029.md) for the full integration and Snap-menu boundary.

**Source:** [Window.h](../LumaUI/include/LumaUI/Window/Window.h) · [MainWindow.xaml](../Examples/LumaDemo/MainWindow.xaml) · [Main.cpp](../Examples/LumaDemo/Main.cpp)

## Theme and Glass capture checklist

| Theme | Setting |
|---|---|
| Dark | `window.SetTheme(LUI::ThemeKind::Dark);` |
| Light | `window.SetTheme(LUI::ThemeKind::Light);` |
| Ocean Blue | `window.SetTheme(LUI::ThemeKind::OceanBlue);` |
| Neon Violet | `window.SetTheme(LUI::ThemeKind::NeonViolet);` |
| Crimson Ember | `window.SetTheme(LUI::ThemeKind::CrimsonEmber);` |
| Mint Teal | `window.SetTheme(LUI::ThemeKind::MintTeal);` |
| Sunset Surf | `window.SetTheme(LUI::ThemeKind::SunsetSurf);` |
| Orchid Haze | `window.SetTheme(LUI::ThemeKind::OrchidHaze);` |
| Solar Bloom | `window.SetTheme(LUI::ThemeKind::SolarBloom);` |
| Pearl Silk | `window.SetTheme(LUI::ThemeKind::PearlSilk);` |

Enable Glass with `window.SetFrostedGlassEnabled(true)`. Its image must show the actual captured backdrop. Existing Glass refresh limits remain unchanged.
