# LumaUI v1.4.0 DataGrid interaction

`DataGrid` keeps the v1.3 viewport-row virtualization model and adds interactive headers and explicit row/header events.

## Events

- `SelectionChangedHandler`: selected logical row changed.
- `RowClickHandler`: a completed single row click.
- `RowDoubleClickHandler`: a Windows double-click on a row.
- `ColumnHeaderClickHandler`: completed click on a header cell.
- `ColumnWidthChangedHandler`: a header separator drag changed a column width.

These are deliberately separate callbacks so selection changes are not confused with click or double-click semantics.

## Column resizing

Move the pointer within approximately 5 DIP of a header separator. The pointer changes to the horizontal resize cursor. Dragging changes only that `DataGridColumn` width. The row pool is not recreated and the logical row count does not affect UI object count.

`ColumnResizable="False"` disables separator dragging from XAML.

## Virtualization

Column resizing changes horizontal extent and cell geometry only. `DataGridRow` instances remain viewport-sized and continue to be rebound to logical data indices while scrolling.
