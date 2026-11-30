# LumaUI v1.9.1 AutoComplete and Pickers

AutoComplete derives from TextBox because its primary semantic is free text editing with optional suggestions.
ColorPicker and DatePicker derive from Control because their primary semantic is typed value selection; text is only a presentation of the value.
All suggestion/picker surfaces use the existing windowless Window popup layer.
CheckBox now exposes CheckState with Unchecked, Checked, and Indeterminate states.
