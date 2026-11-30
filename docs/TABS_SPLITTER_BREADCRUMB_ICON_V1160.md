# LumaUI v1.16.0 - Tabs, Splitter, Breadcrumb and Icon consolidation

## Tab overflow
TabControl uses one clipped header viewport. Top/Bottom placement scrolls its header offset horizontally; Left/Right placement scrolls vertically. Mouse-wheel input is handled only while the pointer is over the header viewport, and no ScrollBar is instantiated. The selected header is automatically brought into view after selection.

## Focus policy
Generic `UIElement::GetFocusVisual` and `Control::GetFocusVisual` return false. Button-family controls and input controls explicitly provide focus geometry; TextBox retains its custom focus rendering. This prevents gallery/display/navigation controls from receiving an automatic border merely because they are focusable.

## Separator splitter
`Resizable=True` turns Separator into a drag target. A vertical separator changes the widths of its immediate previous/next siblings; a horizontal separator changes their heights. `MinimumPaneSize` constrains both sides. The implementation uses the existing Window mouse capture path and creates no native child window.

## Editable Breadcrumb
`Editable=True` adds an internal borderless TextBox without creating an HWND. Blank-click, double-click, Ctrl+L and F4 enter edit mode. Enter commits, Escape cancels. `PathCommittedHandler` reports the resulting string; filesystem navigation remains application policy.

## Popover and shared SVG glyphs
Popover arrows are composed from shared Triangle SVG icons: an outlined layer in `Theme.Border` plus a filled layer in `Theme.Surface`. Window caption controls, TreeView expand/collapse, PopupMenu submenu chevrons and bookmark-tab geometry also use the shared Icon collection.
