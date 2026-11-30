# LumaUI v1.15.1 - Editable Tabs, Bookmark Tabs and Theme-aware Slider/Progress

## Editable tabs
`TabControl Editable="True"` shows a plus button and close buttons for `TabItem` values whose `Closable` property is true.

C++ APIs:
- `TabControl::AddTab(TabItem*)`
- `TabControl::AddTab(const LKT::String&)`
- `TabControl::CloseTab(int)`
- `SetAddRequestedHandler(...)`
- `SetCloseRequestedHandler(...)`

The add callback may return a fully populated `TabItem`. Close callbacks can veto a close by returning false.

## Bookmark tabs
`TabType="Bookmark"` renders SVG bookmark-shaped headers. Colors are selected only from semantic Window theme roles (Accent, Focus, Warning and Danger); no application color is required.

## Slider and ProgressBar themes
When application code does not explicitly set colors, Slider uses Theme Border for the track, Accent for the active range and Surface for the thumb. ProgressBar uses SurfaceHover for the track, Accent for progress and Text for optional value text. Explicit foreground/background settings continue to override Theme defaults.
