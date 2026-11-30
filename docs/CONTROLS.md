# LumaUI Control Hierarchy - v1.12.0

```text
UIElement
└─ FrameworkElement
   ├─ TextBlock
   ├─ Icon
   ├─ Separator
   ├─ Panel
   │  ├─ StackPanel
   │  │  └─ TabItem
   │  ├─ Grid
   │  ├─ Canvas
   │  ├─ Border
   │  ├─ GroupBox
   │  ├─ TabControl
   │  └─ ModalDialog
   ├─ ScrollViewer
   └─ Control
      ├─ Button
      │  ├─ FloatButton
      │  └─ ToggleButton
      │     ├─ CheckBox
      │     ├─ RadioButton
      │     └─ ToggleSwitch
      ├─ TextBox
      ├─ ItemsControl
      │  └─ Selector
      │     └─ ComboBox
      ├─ TreeView
      ├─ ListView
      ├─ MenuBar
      ├─ Slider
      ├─ ProgressBar
      └─ DataGrid
```

`ModalDialog` is a full-client windowless overlay owned by `Window` while active. It uses the same HWND and Direct2D surface as the normal content.

Supporting UI/platform classes are not part of the normal control inheritance tree:

- `Window` owns the real Win32 `HWND`, normal root content, and an optional active `ModalDialog` overlay.
- `PopupMenu` is a windowless LumaUI visual overlay rendered inside the owning Window popup layer.
- v1.13.0 adds `PopupMenu::AddSubMenu()` for arbitrary-depth hierarchical menu trees; open levels share the same popup layer and support mouse plus keyboard navigation.
- `ToolTip` wraps the native tooltip window used by `Window` for `UIElement::ToolTipText`.
- `TrayIcon` wraps `Shell_NotifyIconW` and owns a message-only callback window.
- `Dispatcher` marshals work from worker threads to the LumaUI UI thread.

## Category intent

- **Core**: `UIElement`, `FrameworkElement`, `Control`.
- **Containers/layout**: `Panel`, `StackPanel`, `Grid`, `Canvas`, `Border`, `GroupBox`, `TabControl`, `TabItem`, `ScrollViewer`.
- **Content/display**: `TextBlock`, `Icon`, `Separator`, `ProgressBar`.
- **Action/input**: `Button`, `FloatButton`, `ToggleButton`, `CheckBox`, `RadioButton`, `ToggleSwitch`, `TextBox`, `Slider`.
- **Items/selection**: `ItemsControl`, `Selector`, `ComboBox`; unified `ListView` derives directly from `Control`.
- **Hierarchical/table data**: `TreeView`, `ListView`, `DataGrid`, `Map`.
- **Commands/menu**: `MenuBar`, `PopupMenu`.
- **Modal interaction**: `ModalDialog` through `Window::ShowModal` and `Window::CloseModal`.
- **Windows integration**: `ToolTip`, `TrayIcon`.


## v1.12.0 navigation and information controls

- `Anchor : Panel` owns `AnchorItem : Control` children and resolves named targets through the owning Window.
- `Breadcrumb : Panel` presents a path as clickable segments or an optional internal TextBox editor without coupling LumaUI to filesystem I/O.
- `Carousel : Panel` owns arbitrary child pages and independently manages selected page, dots/arrows and autoplay transitions.
- `Rate : Control` uses the shared SVG Icon library and supports keyboard/mouse value selection.
- `Popover : Panel` wraps one trigger child and uses the existing Window popup overlay for rich floating content.
- `Timeline : Panel` owns `TimelineItem : Control` children and can lay them out vertically or horizontally.
- `TabControl` and `RadioButton` remain existing controls and are extended rather than duplicated.


## RadioGroup (v1.14.0)
`RadioGroup` is a Panel that owns radio mutual exclusion and supports block segmented button layout with shared rounded external corners.


## v1.16.0 behavior notes

- `TabControl`: one clipped scrollable header strip with wheel overflow and no scrollbar.
- `Separator`: v1.16.0 temporarily exposed sibling-resize properties; this experimental behavior is superseded by `Splitter` and the properties are compatibility no-ops from v1.16.2.
- `Breadcrumb`: optional Explorer-like editable address mode and path-committed callback.
- Focus visuals: generic UIElement/Control defaults are off; button/input controls explicitly opt in.
- Control glyphs: use the shared SVG `Icon` catalog rather than local text glyphs or ad-hoc path geometry.

## v1.16.1 additions

- `Splitter` / `SplitterPanel`: dedicated multi-pane resizable layout with horizontal/vertical orientation, per-pane sizing constraints, collapse, lazy resize and reset behavior.
- `Breadcrumb`: segment labels and chevrons are independently interactive; chevrons open child-directory ListBox popups.
- `TabControl`: Line overflow exposes directional scroll controls and keeps its selected indicator synchronized with the scrolled header viewport.
- `ListBox`: fixed-height virtualization plus optional variable heights, custom row rendering, grouping/sticky headers, imperative scrolling, drag sorting and infinite-load callbacks.

## v1.16.2 control clarifications

- `Breadcrumb`: each visible level is one composite `[segment | chevron]` item. The chevron is an attached internal sub-button area; it opens the folder popup while the segment body navigates/truncates the path.
- `Splitter`: one control owns all dividers and resize interaction. `SplitterPanel` now derives from `Grid`, so a pane may declare `Rows`/`Columns` and contain multiple child controls. Keep ordinary `Grid` static; nest Splitter only when a more complex split topology is required.
- `Separator`: visual divider only. Legacy resize properties are compatibility no-ops; use `Splitter` for all resizable regions.
- `ListBox`: grouping/sticky group headers are implemented. Fixed-height lists use O(1) viewport lookup; grouped/variable-height lists use a cached prefix-offset table plus O(log n) binary lookup. LumaDemo verifies 100,000 grouped rows without per-row UIElement creation.
- `Slider`: supports Ant Design-style single/range/multi-handle values, disabled control/handles, marks/dots/null step/included mode, vertical/reverse, keyboard, draggable range, editable dynamic nodes, min/max node counts, tooltips and change-complete callbacks.

## v1.16.8 geometry and map

- `UIElement`: `ClipToBounds` is now framework-level. Rectangle clips use the Direct2D axis-aligned fast path; rounded/custom clips use a cached `ID2D1Geometry` mask. Optional `ClipPath` + view-box properties make an SVG path available as a generic element mask. The cached geometry is also used by hit testing when available.
- `RenderContext`: reusable SVG/rounded geometry creation, geometry fill/stroke/hit testing, arbitrary geometry clips and nested transforms.
- `Map : Control`: windowless Direct2D vector map with `MapLayer`, `MapRegion` and `MapAnchor`. Regions accept multiple SVG fragments, layers may provide an SVG clip mask, cached geometry drives render/clip/hover hit testing, and regions can link to child layers for zoom/double-click drill-down. Anchors support metadata plus hover/invoke callbacks.

## v1.19.1 ListView

`ListView : Control` provides native-Windows-inspired Icon, List, Details, Tile and Content views. It supports local items or an `IListViewSource`, stable source-index selection, visible-viewport rendering, custom comparison callbacks, custom group-key callbacks and independent ascending/descending sort/group directions. See `LISTVIEW_TAB_CHROME_V1191.md`.

## v1.19.4 list consolidation (current API)

ListView is now the only public flat-list control. Historical ListBox entries above describe earlier versions and are not valid class/XAML names in this release. ComboBox, TextBox Suggestions and Breadcrumb use ListView internally. Use `View="List" ListLayout="SingleColumn"` for one full-width item per row, or keep the original multi-column List view. Sticky groups, variable heights, custom row drawing/marks, drag ordering, load-more callbacks and scrolling are part of this same control. See `LISTVIEW_UNIFICATION_V1194.md`.

## Navigation (v1.20.2)

`Navigation` adds Horizontal, Vertical and Inline keyed navigation, collapsed rails and shared PopupMenu flyouts. Public item data lives in `NavigationItem.h`; selection is independent from business routing. See `NAVIGATION_V1202.md` for complete APIs and limits.
