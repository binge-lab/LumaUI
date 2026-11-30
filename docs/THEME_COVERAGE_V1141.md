# LumaUI v1.14.1 - Theme coverage fix

This maintenance release removes dark hard-coded chrome from ComboBox popup lists, AutoComplete suggestion lists, ListBox, DataGrid, ColorPicker and DatePicker.

When a control does not explicitly set colors, it resolves Window theme semantic roles: Surface, SurfaceHover, Border, Text, MutedText, Selection and Focus. Explicit Background/Foreground values continue to override theme defaults.

ColorPicker hue/SV/alpha gradients and preset swatches intentionally remain intrinsic color data rather than theme colors.

Overlay scrollbars now accept theme-derived track/thumb colors; ListBox, DataGrid, ScrollViewer, multiline TextBox and TreeView use the current Window theme.
