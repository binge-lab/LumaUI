# LumaUI v1.15.2 - ComboBox multiple-selection consistency

`ComboBox MultiSelect="True"` treats values as a set.

- The popup keeps the first occurrence of each equal source item and does not display duplicates.
- A selected value is rendered with the current Window `Selection` theme token and the shared SVG `Check` icon.
- The ListBox single-selection indicator is disabled for a multi-select popup; visual state comes from the ComboBox selected-value set instead.
- Clicking an unselected row adds one tag. Clicking a selected row removes that tag. The popup remains open and updates immediately.
- `AddSelectedValue()` rejects an already-selected value. Custom input uses the same path, so a custom tag cannot duplicate an existing selected value.

The generic `ListBox` gains an optional `ItemMarkedHandler` and `SelectionVisualEnabled` switch so popup owners can present independent persistent item state without changing the ListBox selection/navigation model.
