# LumaUI Architecture - v1.1.0

## Layering

```text
Application code / LumaDesigner / LumaDemo
                |
              LumaUI
                |
              LumaKit
                |
            Win32 / CRT
```

LumaKit does not depend on LumaUI.

## Windowless visual model

Each `LUI::Window` owns one native `HWND`. Normal LumaUI controls are windowless and form a lightweight visual tree below the Window.

```text
Window (HWND)
└─ root UIElement
   └─ Grid / StackPanel / Canvas
      ├─ TextBlock
      ├─ Button / CheckBox
      ├─ TextBox
      ├─ ListView / ComboBox
      └─ TreeView / MenuBar
```

Windows Shell integrations such as `PopupMenu`, `ToolTip` and `TrayIcon` use native Win32 facilities behind LumaUI wrappers.

## Core hierarchy

`UIElement` owns layout bounds, hit testing, focus participation, input hooks, Window attachment and common attached-layout state.

`FrameworkElement` is the semantic base for full framework-level visual elements and remains the extension point for future alignment/style/data-context behavior.

`Control` adds visual control properties such as Background, Foreground, Padding and CornerRadius.

`Panel` owns child `UIElement` objects through `LKT::OwnPtr` and implements recursive render, hit-test, focus collection and Window attachment.

See `CONTROLS.md` for the v1.1.0 hierarchy.

## Coordinate system

LumaUI uses DIPs (device-independent pixels) internally.

- Win32 client pixels are converted to DIPs at the Window boundary.
- layout, hit testing and rendering use DIPs.
- the Direct2D render target is synchronized with the Window DPI.
- `WM_DPICHANGED` updates the DPI and relayouts content.

## Rendering

- Win32 owns the top-level Window and message loop.
- Direct2D renders shapes, fills, borders and gradients.
- DirectWrite renders and measures text.
- `RenderContext` is the narrow rendering API exposed to controls.

## Input and focus

Window receives native messages and routes them into the windowless tree:

```text
Win32 mouse/keyboard message
        ↓
Window converts pixel coordinates to DIPs
        ↓
HitTest / logical focus
        ↓
UIElement input callback
```

Tab and Shift+Tab move logical focus through focusable UI elements. Mouse wheel events are routed to the hit element for ListView and TreeView scrolling.

## Threading

LumaUI v1.1.0 uses UI-thread affinity.

- a Window and its attached visual tree belong to one UI thread;
- visual mutation is guarded by `CheckAccess()` once elements are attached;
- `Dispatcher::Post` and `Dispatcher::Invoke` marshal work from worker threads;
- the Dispatcher pending queue is protected by `LKT::Mutex`;
- LumaKit provides `Mutex`, `ReadWriteLock`, `Event` and `AtomicInt32` for shared non-UI state;
- Direct2D resources stay on the UI thread.

See `THREADING.md`.

## LumaKit foundation

LumaUI does not use `std::`, STL containers/strings, WTL, ATL or MFC in project-owned code. Core reusable primitives include:

- `LKT::String`
- `LKT::StringArray`
- `LKT::Vector<T>`
- `LKT::OwnPtr<T>`
- `LKT::ByteBuffer`
- `LKT::Mutex`
- `LKT::ReadWriteLock`
- `LKT::Event`
- `LKT::AtomicInt32`

## XAML

`XamlReader` uses XmlLite and directly creates LumaUI objects. It remains intentionally smaller than WPF XAML. The current parser supports the core layout controls and CheckBox/ListView/ComboBox/TreeView/MenuBar controls. ListView is the unified list implementation as of v1.19.4.

## LumaDesigner

LumaDesigner is a developer tool in the main solution. Its multiline source editor still uses native Win32 EDIT; preview windows are real LumaUI Window objects loaded through XamlReader. The separation lets LumaUI evolve without making its single-line TextBox pretend to be a code editor.

## Unified flat-list pipeline (v1.19.4)

ListView directly owns source-index selection, optional display ordering, grouping, viewport geometry, clipped rendering and overlay scrolling. Popup users select its SingleColumn layout rather than maintaining a second list renderer. ItemsControl/Selector remain for ComboBox's public value/tag model, not as an additional rendered list. See `LISTVIEW_UNIFICATION_V1194.md`.
