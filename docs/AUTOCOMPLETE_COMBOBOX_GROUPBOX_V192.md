# LumaUI v1.9.2 AutoComplete, editable ComboBox and GroupBox fixes

## AutoComplete

`AutoComplete` keeps suggestion highlighting separate from suggestion acceptance. The first suggestion is selected before the `SelectionChanged` callback is installed. After the popup is accepted by `Window::ShowPopup`, `m_popupList` is published as the live list pointer.

Programmatic Up/Down navigation temporarily suppresses the selection callback. Enter or a mouse-driven `ListBox` selection accepts the value, raises the selection callback, closes the popup, and restores focus to the AutoComplete control.

This removes the v1.9.1 failure where `SetSelectedIndex(0)` synchronously entered `OnSuggestionSelected`, called `CloseSuggestions`, and set `m_popupList` to null immediately after opening.

## Editable ComboBox

The editable ComboBox remains windowless. Its edit viewport is explicitly repainted from the same control background before text and caret rendering. When horizontal text scrolling clips a glyph at the leading boundary, a narrow background mask removes the DirectWrite anti-aliased fringe without covering the caret safety inset.

The popup list pointer is also assigned only after `Window::ShowPopup` succeeds.

## GroupBox

The GroupBox frame is rendered through clipped regions that omit the top-border span occupied by the measured header text. This creates a real border gap rather than relying on title text to visually cover an already-drawn line. The side and bottom portions of the rounded frame remain continuous.

## Architecture preserved

- One Application-level 10 ms master timer.
- Same-HWND popup/overlay layer.
- No project-owned C++ templates.
- No `std`/STL, WTL, ATL, or MFC in project-owned code.
