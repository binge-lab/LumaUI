# LumaUI v1.9.0 Editable ComboBox

`ComboBox` can now operate as either a traditional selector or a lightweight editable selector.

## XAML

```xml
<ComboBox
    IsEditable="True"
    Text="Custom profile"
    Items="Development|Testing|Production|Staging"
    Width="380"
    Height="44"
    DropDownRows="4" />
```

## Behavior

- `IsEditable="False"` preserves the existing selector behavior.
- `IsEditable="True"` allows text not present in `Items`.
- Selecting an existing item synchronizes `Text`.
- Editing to an exact item value synchronizes `SelectedIndex`; otherwise `SelectedIndex` becomes `-1` and the custom text is retained.
- The text area handles Left, Right, Home, End, Backspace, Delete, normal character input, and committed IME text.
- Clicking the text area places the caret using DirectWrite hit testing.
- Clicking the arrow area opens the existing windowless popup-layer `ListBox`; no EDIT HWND and no popup HWND are created.
- Long editable text scrolls horizontally enough to keep the caret visible.

## Caret geometry

The editable text and caret share the same content viewport. DirectWrite supplies the horizontal caret position. The caret height is derived from the current font metrics, then its top coordinate is calculated from the available ComboBox height:

```text
caretTop = contentTop + (contentHeight - caretHeight) / 2
```

This keeps the caret visually centered for different ComboBox heights and DPI values. `GetTextInputCaretRect` returns the same centered caret rectangle to the Window IME positioning logic.
