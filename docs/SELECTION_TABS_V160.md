# LumaUI v1.6.0 - Multi-row tabs and item interaction

## Multi-row TabControl

`TabControl` keeps a practical minimum header width (`HeaderMinWidth`, default 110 DIP). The number of columns is calculated from the arranged control width. When all tabs cannot fit in one row, additional header rows are generated automatically. The content viewport begins below the total header area (`rowCount * HeaderHeight`).

## Hover feedback

`ListBox`, `TreeView`, and `DataGrid` track the item or virtual row under the pointer and paint a lightweight hover background. The hover layer is separate from selection.

## Moving selection indicator

These three controls render selected state as one persistent background indicator. A selection change animates the indicator Y coordinate from its current position to the new selected item using the existing `AnimationManager` with EaseOut interpolation. Item text and row UI remain stationary. DataGrid virtualization is unchanged; the indicator is one control-level visual and does not allocate row objects.

If selection changes again while the indicator is moving, the next animation starts from the indicator's current interpolated position, which avoids snapping. Scroll offsets are applied at render time so the indicator stays aligned while the viewport scrolls.
