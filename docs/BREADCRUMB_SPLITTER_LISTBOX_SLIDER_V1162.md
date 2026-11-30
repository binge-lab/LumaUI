# LumaUI v1.16.2 - Breadcrumb, Splitter, ListBox and Slider

## Breadcrumb: one composite item per path level

A filesystem level such as `C:>` or `Users>` is one Breadcrumb item. It is not modeled as two sibling Button controls. The item owns two internal hit regions:

- the segment body (`C:`, `Users`, ...), which navigates/truncates to that level;
- the attached chevron area (`>` / `v`), which behaves like the spinner-button area attached to a numeric TextBox.

Both regions can hover/click independently, but the visual surface remains one joined item with a single outer shape and an internal divider. Clicking the chevron opens the existing windowless popup layer with a ListBox of child directories. Windows segment navigation keeps a trailing backslash, for example `C:\Users\`.

## Splitter: one interactive layout control, Grid-capable regions

`Grid` remains the static two-dimensional layout primitive. Resizing behavior is not injected into every Grid because that would make ordinary Grid layout interactive and would couple basic measurement with pointer-drag state.

`Splitter` is the single interactive resizable control. Its divider geometry, hit testing, drag state, collapse state and lazy preview are owned and rendered internally by that Splitter. Direct children are logical `SplitterPanel` regions, not Separator widgets. `SplitterPanel` derives from `Grid`, so every region may itself declare `Rows`, `Columns`, `Grid.Row`, `Grid.Column`, spans and arbitrary child controls.

```xml
<Splitter Orientation="Horizontal" DividerSize="8">
  <SplitterPanel DefaultSize="260" Min="140" Rows="Auto,*" Columns="*,180">
    <TextBlock Grid.Row="0" Grid.ColumnSpan="2" Text="Workspace" />
    <Border Grid.Row="1" Grid.Column="0">...</Border>
    <Border Grid.Row="1" Grid.Column="1">...</Border>
  </SplitterPanel>
  <SplitterPanel Min="220">...</SplitterPanel>
</Splitter>
```

Horizontal and vertical Splitters may still be nested for complex two-dimensional compositions, matching the composition model of Ant Design Splitter while keeping each Splitter instance internally coherent.

`Separator` is visual-only from v1.16.2. `SetResizable` and `SetMinimumPaneSize` remain source-compatible no-op setters so old source still compiles, but all new resizable layouts must use Splitter.

## ListBox: grouping plus 100,000-row virtualization

ListBox grouping is implemented through `GroupKeyProvider`, with optional sticky group headers. Rendering remains viewport-only: ListBox stores item data, but it does not create a UIElement for every row.

Two positioning paths are used:

1. fixed-height, ungrouped list: O(1) index/offset conversion;
2. grouped and/or variable-height list: an O(n) prefix-offset cache is built when layout metadata changes, then viewport entry uses O(log n) binary search and rendering visits only visible rows.

The cache records item starts, row starts, group-boundary flags, and a compact group-name/first-index table. `ScrollToGroup()` therefore searches the group table rather than rescanning all 100,000 items. `InvalidateVirtualLayout()` is available when application-owned provider metadata changes without changing item count. LumaDemo exercises 100,000 rows with grouping and a sticky header.

## Slider: Ant Design functional parity for native LumaUI

The v1.16.2 Slider maps the functional behavior of Ant Design Slider into a native windowless control:

- single value, range and arbitrary multiple handles;
- `Minimum`, `Maximum`, `Value` / `Values`, `DefaultValue` alias and `Step`;
- `Step="Null"` discrete operation using marks plus min/max;
- `Marks`, `Dots` and `Included`;
- horizontal/vertical orientation and reverse axis;
- whole-control disabled state and per-handle disabled boundaries;
- keyboard operation, including discrete mark stepping;
- draggable range track;
- editable dynamic handles: click to add, drag away or Delete/Backspace to remove;
- editable `MinCount` / `MaxCount`;
- tooltip Auto/Always/Never, Tooltip-style Top/Bottom/Left/Right and corner placements, custom formatter and overflow adjustment;
- value-change, values-change and change-complete callbacks;
- inherited `Focus()` plus Slider `Blur()`.

`editable` and `draggableTrack` are mutually exclusive. Any disabled handle disables editable mode, and disabled handles act as movement boundaries for other handles.

Web-only React concepts such as DOM `classNames`, CSS `styles`, and `getPopupContainer` do not map to a native Direct2D control. Their native equivalents are the LumaUI theme/rendering APIs and the existing same-window rendering/popup architecture; no DOM or browser popup container is introduced.
