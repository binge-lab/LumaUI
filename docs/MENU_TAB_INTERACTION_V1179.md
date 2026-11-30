# LumaUI v1.17.9 - Menu focus and Tab overflow interaction

## MenuBar / PopupMenu

The Window popup layer remains exclusive for popup content. `UIElement::WantsPopupOwnerPointerRouting()` provides an explicit opt-in for pointer movement over the popup owner; `MenuBar` enables it while other popup owners retain the previous behavior. `MenuBar` uses that path to keep `m_hovered` and `m_active` separate: hover follows the physical cursor while active identifies the top-level item that owns the currently open popup. Moving to another enabled MenuBar item switches its popup immediately. `OnOwnedPopupClosed()` clears the active state.

`PopupMenuView` also clears a row highlight when the pointer is inside a menu column but on padding or a separator, preventing stale mouse/keyboard focus visuals.

## TabControl wheel navigation

The header strip, not the current header viewport page, is the wheel interaction surface. Each wheel notch moves `SelectedIndex` to the previous/next enabled tab. Navigation does not wrap at the collection ends. `SetSelectedIndex()` continues to call `EnsureSelectedHeaderVisible()`, so crossing a viewport boundary scrolls headers automatically.

## Overflow buttons

Horizontal tabs show Left/Right; vertical tabs show Up/Down.

- Single click: previous/next enabled tab.
- Double click: first enabled tab approximately one visible header page away.

A single arrow click changes the selection immediately. For double-click, the control records the `SelectedIndex` that existed before the first click; the `WM_*BUTTONDBLCLK` path computes the page target from that base index. This keeps single-click responsive while making the final double-click result exactly one page from the pre-click selection. No additional timer is created.

## Dynamic Add / Close

`AddTab()` and `CloseTab()` immediately invalidate the cached selection-indicator geometry, clamp the header scroll range and ensure the current selection remains visible. This makes the overflow controls valid as soon as the editable LumaDemo example crosses from non-overflow to overflow after repeated Add operations.

## Acceptance

1. Menu page: open File, move across Edit/View/Tools/Help without clicking. The active highlight and popup must follow the cursor.
2. Popup submenu: move over a separator/padding area; stale row highlight must clear.
3. Horizontal and vertical overflow tabs: wheel across more tabs than one visible viewport; SelectedIndex must continue through the complete collection.
4. Overflow arrow single click changes exactly one enabled tab immediately. Double-click finishes one visible page from the pre-click selection rather than adding a page on top of the first single step.
5. Editable tabs: press Add until overflow appears, then repeat wheel/single/double navigation and close several tabs. No stale arrow hit area or selection indicator is allowed.
