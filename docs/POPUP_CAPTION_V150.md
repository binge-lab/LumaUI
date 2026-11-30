# LumaUI v1.5.0 Popup and Caption Architecture

## Visual layers

A Window uses one HWND and one Direct2D surface. Rendering order is: application content, popup overlay, custom caption, modal overlay. ComboBox and PopupMenu use the popup overlay and never create a second HWND.

## Popup behavior

`Window::ShowPopup()` takes ownership of one UIElement and arranges it at a client-DIP rectangle. The popup is clipped/repositioned to the owning Window. Clicking outside closes the popup. Escape closes it. Popup focus remains inside the same HWND.

ComboBox creates only a ListBox for its drop-down. PopupMenu creates a LumaUI PopupMenuView. There is no WS_POPUP, WS_EX_TOOLWINDOW, HMENU or TrackPopupMenuEx in these implementations.

## Custom caption

The default Window style excludes `WS_CAPTION`. LumaUI draws the caption inside the client surface, including title text and minimize, maximize/restore and close buttons. The blank caption region starts window dragging. Double-click toggles maximize/restore. Resize edges are supplied through `WM_NCHITTEST`; `WM_GETMINMAXINFO` respects the monitor work area.

XAML Window supports `CustomCaption` and `CaptionHeight`.
