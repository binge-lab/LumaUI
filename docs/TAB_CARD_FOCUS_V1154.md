# LumaUI v1.15.4 - Connected Card Tabs and Focus Simplification

## Card tabs

`TabType="Card"` uses contiguous header rectangles. The selected header uses `Theme.Surface`, exactly like the page body. The border on their shared edge is omitted, producing one connected Windows-style tab page. Unselected headers use `Theme.SurfaceHover`. Card mode does not use the sliding full-header selection indicator; Line mode is unchanged.

The connection works for Top, Bottom, Left and Right placements. With multi-row top/bottom tabs, only a selected header on the row adjacent to the body can physically merge with the body edge.

## Focus

The Window-level moving focus overlay has been removed. `UIElement` and controls such as `TextBox` render their own focus state immediately when `IsFocused()` is true. `FocusBorderColor`, `FocusBorderThickness`, and `FocusBorderStyle` remain supported.

`Window::FocusTransitionAnimating()` remains as a source-compatibility method and always returns `false`.
