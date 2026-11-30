# v1.18.7 TrayIcon hidden-window creation hotfix

`CreateWindowExW` dispatches `WM_NCCREATE` before returning the new HWND. In v1.18.6, `TrayIcon::StaticWndProc` found the `TrayIcon*` from `CREATESTRUCT`, then forwarded to the instance `WndProc`. The instance default path called `DefWindowProcW(m_window, ...)`, but `m_window` was still null because `EnsureWindow()` had not yet received the return value from `CreateWindowExW`. This could cause `WM_NCCREATE` to fail and `CreateWindowExW` to return null.

The hotfix binds the real HWND during `WM_NCCREATE`, writes `GWLP_USERDATA`, returns TRUE explicitly, and clears both on `WM_NCDESTROY`. The helper remains a hidden top-level `WS_POPUP | WS_EX_TOOLWINDOW` owner so `TrackPopupMenu` dismisses correctly when the main application window is hidden.
