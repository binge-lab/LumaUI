# Overlay scrolling model

LumaUI v1.2.0 standardizes scrolling around `ScrollState` and `OverlayScrollBars`.

## Behavior

- Scrollbars do not reserve layout space.
- Scrollbar thumbs are rendered over content.
- Scrollbars become visible while the pointer is within the scrolling control.
- Scrollbars are hidden when the pointer leaves the control, unless a thumb drag is still active.
- Vertical and horizontal thumbs support direct mouse dragging.
- Mouse wheel scrolling continues to use the same `ScrollState` offset.
- Thumb size is derived from viewport/extent ratio with a minimum interactive size.

## Current users

- ScrollViewer: horizontal + vertical overlay bars.
- TextBox: horizontal + vertical overlay bars when content exceeds the viewport. Multiline editors can therefore scroll in both axes when `WordWrap="False"`.
- ListBox: vertical overlay bar.
- TreeView: vertical overlay bar.
- ComboBox popup: receives the same behavior through its ListBox implementation.

## Coordinate model

All scrolling calculations are performed in LumaUI DIP coordinates. The Windows host remains responsible for pixel/DIP conversion at the Win32 message boundary.
