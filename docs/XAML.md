# LumaUI XAML Subset - v1.10.0

LumaUI uses XmlLite and intentionally implements a compact native XAML subset.

## Resources and styles
```xml
<Window.Resources>
  <ResourceDictionary>
    <LinearGradientBrush x:Key="Accent" StartColor="#8B5CF6" EndColor="#06B6D4" />
    <Style x:Key="Primary" TargetType="Button">
      <Setter Property="Background" Value="{StaticResource Accent}" />
      <Setter Property="CornerRadius" Value="12" />
    </Style>
    <ControlTemplate x:Key="SoftButton" TargetType="Button">
      <Setter Property="Padding" Value="16,8,16,8" />
    </ControlTemplate>
  </ResourceDictionary>
</Window.Resources>
```

## Binding
```xml
<TextBox Name="source" />
<TextBox Text="{Binding ElementName=source, Path=Text, Mode=TwoWay}" />
<TextBlock Text="{Binding ElementName=source, Path=Text, Mode=OneWay}" />
```

## Animation
```xml
<Window.Animations>
  <DoubleAnimation TargetName="title" Property="Opacity" From="0" To="1"
                   Duration="600" Easing="EaseOut" AutoReverse="False" />
</Window.Animations>
```

## Hierarchical TreeView
```xml
<TreeView>
  <TreeViewItem Header="Root" IsExpanded="True">
    <TreeViewItem Header="Child A" />
    <TreeViewItem Header="Child B">
      <TreeViewItem Header="Grandchild" />
    </TreeViewItem>
  </TreeViewItem>
</TreeView>
```

## Input / TextBox
`TextBox` is the general-purpose native input control. v1.9.6 adds common input properties while retaining selection, clipboard shortcuts, IME composition and multiline overlay scrolling.

```xml
<TextBox Placeholder="Search..." AllowClear="True" SearchButton="True" />
<TextBox IsPassword="True" PasswordRevealButton="True" />
<TextBox Prefix="https://" Suffix=".com" />
<TextBox InputSize="Large" Variant="Filled" Status="Warning" />
<TextBox MaxLength="64" ShowCount="True" />
<TextBox AcceptsReturn="True" WordWrap="True" AutoSize="True"
         AutoSizeMinRows="2" AutoSizeMaxRows="6" />
```

Supported v1.9.6 properties include `Prefix`, `Suffix`, `AllowClear`, `InputSize`/`Size`, `Variant`, `Status`, `IsEnabled`, `IsReadOnly`, `IsPassword`, `PasswordRevealButton`, `PasswordVisible`, `MaxLength`, `ShowCount`, `SearchButton`, `SearchButtonText`, `AutoSize`, `AutoSizeMinRows` and `AutoSizeMaxRows`.

## ToolTip delay
Set `ToolTip="..." ToolTipDelay="900"` on any UIElement.

## TextBox numeric input (v1.10.0)

`TextBox` can opt into numeric behavior without changing control type:

```xml
<TextBox InputMode="Number" NumberValue="8.5" Minimum="0" Maximum="20"
         Step="0.5" Precision="1" NumberControls="True"
         NumberKeyboard="True" ChangeOnWheel="False" ClampOnBlur="True" />
```

Numeric properties: `InputMode=Number`, `IsNumber`, `NumberValue`/`Value`, `Minimum`/`Min`, `Maximum`/`Max`, `Step`, `Precision`, `NumberControls`/`Controls`, `NumberKeyboard`/`Keyboard`, `ChangeOnWheel`, `ClampOnBlur`, and `DecimalSeparator`. Existing `Prefix`, `Suffix`, `InputSize`, `Variant`, `Status`, `IsReadOnly`, `IsEnabled`, and `AllowClear` continue to apply.

## Focus visuals and Control chrome (v1.17.2)

Every `UIElement` can configure focus color, thickness and stroke style. Box-shaped controls that enable Control chrome resolve normal, hover, pressed and focused borders through the same `ControlChromeState` pipeline; they do not paint a second independent UIElement focus ring.

```xml
<TextBox BorderColor="#475569"
         HoverBorderColor="#60A5FA"
         PressedBorderColor="#7C3AED"
         BorderThickness="1"
         BorderStyle="Solid"
         FocusBorderColor="#3B82F6"
         FocusBorderThickness="2"
         FocusBorderStyle="Dash" />
```

`FocusBorderStyle` / `BorderStyle` accept `Solid`, `Dash`/`Dashed`, `Dot`/`Dotted`, `DashDot`, and `DashDotDot`. Common `Control` chrome properties are `BorderColor`, `HoverBorderColor`, `PressedBorderColor`, `BorderThickness`, `BorderStyle`, and `ChromeBorderEnabled`.

`TextBox`, `ComboBox`, `DatePicker`, `ColorPicker`, `ListView`, `TreeView`, `DataGrid`, and other chrome-enabled controls share this pipeline. TextBox variants (`Outlined`, `Filled`, `Underlined`, `Borderless`) and validation status (`Warning`, `Error`) only modify the resolved chrome state; TextBox does not draw a second shell/focus border in `OnRender`.

```xml
<Border BorderColor="#60A5FA" BorderThickness="2" BorderStyle="DashDot" />
<TextBox Variant="Underlined" FocusBorderThickness="2" />
```


## Window theme

```xml
<Window Theme="OceanBlue">
```

`Theme` supports `Dark`, `Light`, `OceanBlue`, `NeonViolet`, `CrimsonEmber` and `MintTeal`. Short aliases `Ocean`, `Neon`, `Crimson` and `Teal` are accepted. Explicit colors on controls override the Window palette; supported unset colors resolve through semantic theme roles.

## BorderBeam

```xml
<Border BorderBeam="True" BorderBeamSize="120" BorderBeamLineWidth="3"
        BorderBeamDuration="2400" BorderBeamReverse="False" />
```

`BorderBeamColor` and `BorderBeamTailColor` are optional. Omitting the head color uses the Window accent color.


## SVG Icon, Button and FloatButton (v1.11.0)

```xml
<Icon Icon="Search" IconSize="24" Color="#22D3EE" />
<Icon Icon="Loading" IconSize="24" Spin="True" />
<Icon Data="M12 2 L22 12 L12 22 L2 12 Z" Filled="True" StrokeWidth="0" Color="#7C3AED" />

<Button Text="Search" Icon="Search" Type="Primary" />
<Button Text="Next" Icon="Right" IconPlacement="End" Color="Primary" Variant="Outlined" />
<Button Icon="Settings" Shape="Circle" Type="Primary" />

<FloatButton Icon="Plus" Type="Primary" ToolTip="Create" />
<FloatButton Icon="Palette" BadgeCount="3" ToolTip="Theme" />
<FloatButton Description="Publish" Icon="Upload" Shape="Square" Type="Primary" Width="104" Height="54" />
```

Icon properties include `Icon`/`Glyph`, `Data`/`SvgPath`, `IconSize`/`Size`, `Color`/`Foreground`, `StrokeWidth`, `Filled`, `ViewBoxWidth`, `ViewBoxHeight`, `Rotation` and `Spin`.

Button properties include `Type`, `Color`, `Variant`, `Danger`, `Ghost`, `IsEnabled`, `Loading`, `Block`, `Shape`, `ButtonSize`/`Size`, `Icon`, `IconPlacement` and `IconGap`.


## Navigation and information controls (v1.12.0)

```xml
<Anchor TargetOffset="12">
  <AnchorItem Title="Overview" TargetName="overview" />
  <AnchorItem Title="API" TargetName="api" />
</Anchor>

<Breadcrumb Path="C:\Projects\LumaUI\Examples" />

<TabControl TabType="Card" TabPlacement="Top" TabSize="Middle" Centered="True">
  <TabItem Header="Design" Icon="Palette" />
  <TabItem Header="Disabled" IsEnabled="False" />
</TabControl>

<Carousel AutoPlay="True" AutoPlayInterval="3000" Loop="True" Dots="True" Arrows="True" Effect="Fade">
  <Border Background="#172554" />
  <Border Background="#3B0764" />
</Carousel>

<RadioButton Text="Daily" GroupName="period" RadioVariant="Button" ButtonStyle="Solid" />

<!-- v1.14.0: group-level segmented radio layout -->
<RadioGroup RadioVariant="Button" ButtonStyle="Solid" Block="True" CornerRadius="10">
  <RadioButton Text="Hangzhou" IsChecked="True" />
  <RadioButton Text="Shanghai" />
  <RadioButton Text="Beijing" />
  <RadioButton Text="Chengdu" />
</RadioGroup>
<Rate Count="5" Value="3.5" AllowHalf="True" />

<Popover Title="Actions" Content="Additional information" Trigger="Click" Placement="Bottom">
  <Button Text="Open" />
</Popover>

<Timeline Mode="Alternate">
  <TimelineItem Title="10:00" Text="Started" DotColor="#3B82F6" />
  <TimelineItem Title="Pending" Text="Building" Loading="True" />
</Timeline>
```

`Breadcrumb` raises a C++ `SegmentClickHandler` with the clicked index and path prefix; it performs no filesystem access itself. `Popover` uses the existing Window popup overlay, and `Carousel`, `Anchor`, and Timeline loading animation reuse the Application master timer rather than creating additional Win32 timers.

## Menu hierarchy (v1.13.0)

`MenuBar Items="File|Edit|View|Tools|Help"` remains the compact XAML declaration for top-level menu headings. Hierarchical popup contents are built with `PopupMenu::AddSubMenu()` in C++ so command IDs and handlers remain explicit. LumaDemo demonstrates `View > Theme` and a deeper `Tools > Diagnostics > Rendering > Advanced` tree. Popup submenus do not create native menu windows.

## v1.15.2 ComboBox multiple-selection popup

`ComboBox MultiSelect="True"` keeps selected values unique. Equal duplicate entries in `Items` are shown only once in the popup. Already-selected rows use the current theme `Selection` surface plus a Check icon; clicking them toggles that unique value off without closing the popup.


## v1.15.1 TabControl additions

```xml
<TabControl TabType="Card" Editable="True" ShowAddButton="True">
  <TabItem Header="Pinned" Closable="False" />
  <TabItem Header="Document" Closable="True" />
</TabControl>

<TabControl TabType="Bookmark">
  <TabItem Header="Overview" />
  <TabItem Header="Review" />
</TabControl>
```

`Editable` enables close affordances and the optional add button. `Closable` is per `TabItem`. `Bookmark` headers use theme-derived semantic colors.


## v1.16.0 interaction properties

```xml
<Separator Orientation="Vertical" LineThickness="1" />
<Breadcrumb Path="C:\\Users\\Public\\Documents" Editable="True" RootIcon="Folder" SeparatorIcon="Right" />
```

`TabControl` overflow remains a single header strip. Top/Bottom placement consumes the mouse wheel as horizontal header scrolling while Left/Right placement consumes it as vertical header scrolling; no header scrollbar is created.

`Breadcrumb Editable=True` switches the existing breadcrumb surface into its internal TextBox editor on blank click/double-click/Ctrl+L/F4. Enter commits the path through `PathCommittedHandler`; Escape restores breadcrumb mode.

`Separator` is a visual divider. The v1.16.0 experimental sibling-resize behavior is superseded by `Splitter`; from v1.16.2 the old `Resizable` / `MinimumPaneSize` setters are compatibility no-ops.

## v1.16.1 Splitter

```xml
<Splitter Orientation="Horizontal" DividerSize="8" Lazy="False">
  <SplitterPanel DefaultSize="280" Min="140" Max="480" Collapsible="True">...</SplitterPanel>
  <SplitterPanel Min="220">...</SplitterPanel>
</Splitter>
```

`SplitterPanel` accepts `Size`, `DefaultSize`, `Min`, `Max`, `Resizable`, `Collapsible`, and `Collapsed`. `Splitter` accepts `Orientation`, `DividerSize`, and `Lazy`.

ListBox v1.16.1 XAML flags include `DragSortEnabled`, `StickyGroupHeaders`, `GroupHeaderHeight`, `HasMoreItems`, `LoadMoreThreshold`, and `SelectionVisualEnabled`; callback-driven grouping/custom rendering/loading is configured from C++.

## v1.16.2 Splitter regions and Slider

`SplitterPanel` is a Grid-derived region, so normal Grid definitions apply inside a Splitter:

```xml
<Splitter Orientation="Horizontal" DividerSize="8" Lazy="False">
  <SplitterPanel DefaultSize="280" Min="140" Rows="Auto,*" Columns="*,180">
    <TextBlock Grid.Row="0" Grid.ColumnSpan="2" Text="Workspace" />
    <Border Grid.Row="1" Grid.Column="0">...</Border>
    <Border Grid.Row="1" Grid.Column="1">...</Border>
  </SplitterPanel>
  <SplitterPanel Min="220">...</SplitterPanel>
</Splitter>
```

`Separator Resizable` is deprecated and ignored from v1.16.2. Separator is visual-only; use Splitter for resizing.

Slider properties include `Minimum`, `Maximum`, `Value`, `DefaultValue`, `Values` (`|` separated), `Step` or `Step="Null"`, `Marks` (`value:label|...`), `Dots`, `Included`, `Range`, `Orientation`, `Vertical`, `Reverse`, `Keyboard`, `Disabled` (boolean or `|`-separated per-handle flags), `DisabledHandles`, `DraggableTrack`, `Editable`, `MinCount`, `MaxCount`, `TooltipOpen`, `TooltipPlacement`, and `TooltipAutoAdjustOverflow`.

```xml
<Slider Minimum="0" Maximum="100" Range="True"
        Values="20|50|80" Disabled="False|True|False"
        Marks="0:0|25:25|50:50|75:75|100:100" Dots="True" />

<Slider Minimum="0" Maximum="100" Range="True"
        Values="20|50|80" Editable="True" MinCount="1" MaxCount="6" />
```


## FloatButton floating action groups (v1.17.1)

The default `MenuPresentation` remains `Popup`. Use `Floating` for Ant-style floating action groups.

```xml
<FloatButton Icon="Plus" MenuTrigger="Click" MenuPresentation="Floating"
             FloatingLayout="Directional"
             FloatMenuItems="Up,Up,Top|Left,Left,Left|Down,Down,Bottom|File,Document,Right|Message,Chat,Right" />

<FloatButton Icon="More" MenuTrigger="Click" MenuPresentation="Floating"
             FloatingLayout="Linear" MenuPlacement="Top"
             FloatMenuItems="File,Document,Top|Message,Chat,Top|Edit,Edit,Top" />
```

`FloatMenuItems` entries use `Icon,ToolTip,Direction` and are separated by `|`. Direction is used per item by `Directional`; `Linear` uses `MenuPlacement`.

## Root Window source forms (v1.18.9)

The root Window can be loaded from disk XAML, a disk ZIP package, raw XAML embedded as RCDATA, or a ZIP embedded as RCDATA. ZIP sources may be unencrypted or protected with the dependency-free ZipCrypto mode. See `WINDOW_LAYOUT_SOURCES_V1189.md` for complete API examples.

## ListView (v1.19.1)

```xml
<ListView View="Details"
          Columns="Name:300|Type:150|Size:120"
          Items="First|Second|Third"
          RowHeight="32"
          HeaderHeight="36"
          GroupHeaderHeight="30"
          IconSize="42"
          IconCellWidth="128"
          IconCellHeight="104"
          ListCellWidth="225"
          TileCellWidth="340"
          TileHeight="74"
          ContentHeight="94"
          SortColumn="0"
          SortDirection="Ascending"
          GridLinesVisible="True"
          AlternatingRows="True" />
```

`View` accepts `Icon`/`LargeIcon`, `List`/`SmallIcon`, `Details`/`Report`, `Tile`, or `Content`. XAML configures presentation and local items. Source-backed data, custom comparison callbacks and custom group-key callbacks are attached from C++.

## Unified single-column ListView (v1.19.4)

`ListBox` was removed. Historical version-specific examples above must be migrated to `ListView`. A tag rename alone is insufficient because ListView's default is Details. For a plain full-width list use:

```xml
<ListView View="List" ListLayout="SingleColumn"
          Items="One|Two|Three" SelectedIndex="0"
          RowHeight="34" GridLinesVisible="False" AlternatingRows="False"
          StickyGroupHeaders="True" DragSortEnabled="True" />
```

The ListView property adapter also supports SelectionVisualEnabled, SelectionAnimationEnabled, HasMoreItems, LoadMoreThreshold, VerticalOffset, HorizontalOffset and GroupHeaderHeight. ItemHeight is accepted as a RowHeight spelling on ListView; this is not a ListBox alias. Grouping, comparisons, variable-height and render/mark callbacks require C++. Read the migration table in `LISTVIEW_UNIFICATION_V1194.md` before porting callback code.

## Navigation (v1.20.2)

`<Navigation Mode="Inline" SelectedKey="home">` accepts NavigationItem, NavigationSubMenu, NavigationGroup and NavigationDivider model tags, not arbitrary UIElement children. Unique Key values are required except for generated dividers. SelectedKey/SelectedKeys/OpenKeys are applied after children have been read. See `NAVIGATION_V1202.md`.
