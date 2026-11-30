# LumaUI v1.9.3 AutoComplete interaction fixes

## Required behavior

1. Giving `AutoComplete` keyboard focus must not open the suggestion list.
2. Actual text input opens/refilters suggestions when matches are available.
3. Opening or refreshing the suggestion popup must not remove keyboard, caret, or IME focus from the editor.
4. Up/Down only changes the active suggestion highlight.
5. Enter accepts the active suggestion.
6. A mouse click accepts the clicked suggestion even when that row was already selected/highlighted.
7. Accepting a suggestion writes its value into the editor, raises the AutoComplete select callback, closes the popup, and leaves focus in the editor.
8. Backspace/Delete refilter the popup; deleting the query to empty closes it.

## Implementation

- `Window::ShowPopup(..., preserveOwnerFocus)` provides an opt-in non-focus-stealing popup mode. The default remains `false`, preserving existing ComboBox/Menu/DatePicker/ColorPicker behavior.
- AutoComplete uses `preserveOwnerFocus=true` and marks its popup `ListBox` non-focusable, so mouse interaction does not transfer text focus.
- `ListBox::ItemInvokedHandler` separates explicit mouse activation from `SelectionChanged`. This is required because clicking an already-selected item is an invocation even though its selected index did not change.
- AutoComplete no longer binds acceptance to `SelectionChanged`; selection is navigation state, while Enter/item invocation is acceptance.

The existing one-master-timer architecture and no-template/no-std-STL/WTL/ATL/MFC rules remain unchanged.
