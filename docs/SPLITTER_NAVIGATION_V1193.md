# LumaSln v1.19.3 - Splitter, static tab artwork, gallery tree

## Splitter and cursor path

The previous capture path could re-enter Splitter::OnMouseMove from a posted
Window pointer refresh. Each pass then requested another layout/refresh. The
new path updates the cached captured cursor only; actual mouse movement still
arrives through the Window input dispatcher.

Two pane extents are written as a pair before requesting one layout. Repeated
positions and repeated movement beyond either pane's minimum/maximum are no-ops.
Both Live and Lazy modes clamp to the feasible interval for the pair. Mouse-up
commits its actual final position; capture loss cancels the gesture. In Lazy
mode cancellation discards the preview; Live mode retains its last committed
sizes. ResizeEnd occurs on release, not on cancellation.

Splitter uses `QueryCursor`: horizontal layout has a vertical separator and
`SizeWE`; vertical layout has a horizontal separator and `SizeNS`. Collapse and
expand buttons use `Hand`. No Splitter-local SetCursor/SetTimer is added.

Platform references:
- GetMessage queue ordering: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getmessage
- Cursor dispatch and capture: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-setcursor
- Capture loss: https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-capturechanged

## Decorative left tab icon

`TabItem::Icon` remains a named SVG image. It has no button frame, hover tint,
pressed displacement, focused state, menu-open state, selection action, or
click/double-click handler. Its normal/selected/disabled tint may follow the
Tab's state, not its pointer state.

The icon region remains hit-testable to prevent click-through but returns false
from `AcceptsPointerAction`. Window checks this before changing keyboard focus
or beginning capture. Default `QueryCursor` there is Arrow. A HeaderMenu without
an explicit Icon no longer synthesizes a left menu icon; the right dropdown
arrow is the sole pointer menu entry. Header text/body, close, page arrows and
Add retain the previous release/click behavior and transparent Back contract.

The enum value `TabHeaderPart::MenuIcon` is retained for source compatibility,
but is inactive and is no longer emitted. Keyboard Tab navigation and existing
header arrow/Home/End navigation are unchanged.

## Demo navigation

Layout: optional FPS diagnostic strip, then a 232-DIP navigation tree on the
left, a 1-DIP separator, and the existing gallery TabControl on the right.
The bottom-right appearance FloatButton remains independent.

All 39 current top-level gallery pages are included. Nested example Tabs are
not listed as separate pages. Group labels and members:

| Category | Pages |
| --- | --- |
| Appearance & themes | Themes, Icons, Image, Focus, Cursors |
| Buttons & input | Button, FloatButton, CheckBox, Radio, Toggle, Input, ComboBox, Suggestions, ColorPicker, DatePicker, Slider, Rate |
| Data & collections | ListBox, ListView, TreeView, DataGrid |
| Layout & containers | Scroll, Border, GroupBox, Splitter, Grid, Dock |
| Navigation | Anchor, Breadcrumb, Tabs |
| Feedback & overlays | Progress, Carousel, Popover, Timeline, Modal |
| Graphics & system | Map, Watermark, Menu, Tray |

`GalleryNavigation` is Demo-only. It reads leaf labels from `TabItem::Header`,
uses a classification table only for categories, and sends future unknown
headers to Other. Tree-to-Tab selection resolves the current index by page
identity rather than a hardcoded ordinal. Tab-to-Tree selection expands the
containing category and uses TreeView's normal ensure-visible behavior. Neither
direction explicitly steals focus. A guard prevents recursive notifications.
Categories are not page links; they only expand/collapse.

The controller uses the Demo TreeView/TabControl selection-handler slots. Call
`Rebuild()` after changing the gallery page collection or labels. Call `Detach()`
before replacing the Window's entire content tree. In Main.cpp the controller
is declared after Window so that handlers are detached before Window destruction.

## Native acceptance checklist

1. Rebuild the full solution in VS2022 x64 Release. Verify the embedded root ZIP
   has the new tree; no stale sidecar XAML should be required.
2. Layout & containers -> Splitter: drag horizontal, vertical/nested, and Lazy
   dividers; hold still with the mouse button down, drag to min/max, and release.
   The UI must remain responsive. Test Alt+Tab/capture loss while dragging.
3. Verify SizeWE/SizeNS during drag, Hand on collapse/expand, Arrow elsewhere.
4. Navigation -> Tabs: move/click/double-click the left artwork. No menu opens,
   selection/focus does not change, and no icon button decoration is painted.
   The right chevron, close, +/- navigation controls retain their own feedback.
5. Visit every leaf in the left tree. Each must select the matching right page.
   Change pages with the right Tab header, wheel, arrow keys and overflow arrows;
   the tree must reflect the new selection and expand its category as needed.
6. Test tree scrolling and category collapse/expand. The red FPS text stays in
   the reserved top strip with no background, border or shadow.

## Validation scope

Automated tests compile actual Splitter, Tab, selected Window input/cursor
methods and GalleryNavigation with the production class headers. OS, painting,
layout host and TreeView internals are mocked. These tests do not substitute for
Windows SDK/MSBuild linking or native UI/capture/Direct2D verification.
