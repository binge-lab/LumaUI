# LumaUI v1.15.0

## Radio
Only classic radio marks and `RadioGroup Block=True` segmented presentation are promoted. Both support horizontal and vertical orientation.

## Theme coverage
CheckBox, ToggleSwitch, TreeView and GroupBox use semantic Window theme colors when explicit colors are absent.

## TextBox suggestions
Use `Suggestions="A|B|C"`, `SuggestionRows`, and `SuggestionCaseSensitive` directly on TextBox. The legacy AutoComplete type is retained only for source/XAML compatibility.

## ToggleSwitch
Supports `CheckedText`, `UncheckedText`, `CheckedIcon`, `UncheckedIcon`, and `RotateIcon`. State motion uses the existing Window master animation timer.

## ComboBox multiple mode
Use `MultiSelect=True` or `Mode=Multiple`. Selected values render as removable tags. `AllowCustomValues=True` lets Enter commit arbitrary input as a tag.

## Border dots
`BorderStyle=Dot` / `Dotted` uses round dash caps for true dotted rendering.
