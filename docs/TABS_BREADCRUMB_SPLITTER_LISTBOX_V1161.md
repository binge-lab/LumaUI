# LumaUI v1.16.1 - Tab overflow, Breadcrumb navigation, Splitter and ListBox

## TabControl Line overflow

When header content exceeds the available header strip, Top/Bottom placement reserves Left/Right controls and Left/Right placement reserves Up/Down controls. The header viewport remains clipped. Mouse-wheel and button scrolling share the same `ScrollHeaderBy` path. Every header offset change immediately re-synchronizes the cached Line selection indicator, so it moves with the selected header.

## Breadcrumb filesystem interaction

Breadcrumb keeps editable address mode, and adds independent hit regions for each path segment and its following chevron. Clicking the segment truncates/navigates the displayed path to that level. Clicking the chevron toggles a windowless popup ListBox populated with child directories using `FindFirstFileW`/`FindNextFileW`. Selecting a folder extends the path and commits it. The popup uses the existing Window popup layer and creates no HWND.

## Splitter

`Splitter` is the resizable layout control; `Separator` remains a lightweight compatibility divider. `Splitter` owns two or more `SplitterPanel` children and supports horizontal/vertical layouts, per-panel `Size`, `DefaultSize`, `Min`, `Max`, `Resizable`, `Collapsible`, `Collapsed`, lazy drag preview, live resize, collapse handles, double-click reset, nesting, and resize start/change/end callbacks.

Example:

```xml
<Splitter Orientation="Horizontal" DividerSize="8" Lazy="False">
  <SplitterPanel DefaultSize="280" Min="140" Max="480" Collapsible="True">...</SplitterPanel>
  <SplitterPanel Min="220">...</SplitterPanel>
  <SplitterPanel DefaultSize="220" Min="140" Max="360">...</SplitterPanel>
</Splitter>
```

## ListBox / Listy-style capabilities

The ordinary fixed-height ListBox path remains virtual: rendering starts directly from the visible index and only visits viewport rows. Optional advanced APIs add:

- variable row-height callback;
- custom row rendering callback for complex content;
- grouping and sticky group headers;
- `ScrollToOffset`, `ScrollToIndex`, and `ScrollToGroup`;
- drag sorting with reorder callback;
- threshold-based infinite-load callback with an explicit completion latch.

All behavior remains windowless and continues to use the shared overlay scrollbar and Application animation/master-timer infrastructure.
