# LumaUI v1.19.1 — ListView and Tab header chrome inheritance

## TabControl overflow and add chrome

The overflow navigation buttons (`<`, `>`, `^`, `v`) and editable `+` button are internal TabControl header chrome. They no longer introduce an independent opaque surface.

- An explicit `TabControl::BackBrush()` is reused directly, including ARGB alpha and gradient stops.
- `Back="#00000000"` makes the paging and add-button backgrounds transparent while preserving their SVG icons and hit targets.
- A semi-transparent Back produces the same semi-transparent paging/add surfaces.
- With no explicit Back, Card tabs use the normal theme header surface; Line tabs remain transparent.
- `UIElement::Opacity` continues to apply to the entire TabControl visual tree independently of Back alpha.

Example:

```xml
<TabControl Back="#00000000"
            Editable="True"
            ShowAddButton="True"
            HeaderMinWidth="140">
  ...
</TabControl>
```

## ListView

`ListView : Control` is a windowless Direct2D collection control inspired by the native Windows ListView. It supports five presentations over one stable source-index model:

- `Icon`: large-icon grid.
- `List`: compact small-icon multi-column grid.
- `Details`: report/table view with columns and a horizontally scrollable header.
- `Tile`: multi-column tiles with primary and secondary text.
- `Content`: full-width rich rows with icon, title, description and metadata.

### Local items

```cpp
LUI::ListView list;
list.AddColumn(L"Name", 280.0f);
list.AddColumn(L"Type", 140.0f);
const int item = list.AddItem(L"Readme", L"File");
list.SetItemText(item, 1, L"Document");
```

### Source-backed data

For large collections, attach `IListViewSource`. ListView keeps stable source indices plus a compact display-order array and only requests text/icon data for visible items during rendering.

```cpp
class MySource final : public LUI::IListViewSource
{
public:
    int ItemCount() const noexcept override { return 100000; }
    bool GetItemText(int item, int subItem, LKT::String& text) const override;
    bool GetItemIcon(int item, LKT::String& icon) const override;
    bool GetItemDescription(int item, LKT::String& text) const override;
};

list.SetDataSource(&source, false);
```

### Custom sorting

A comparison callback receives stable source indices. Direction is applied by ListView after the callback result.

```cpp
int CompareItems(LUI::ListView& sender, int left, int right, void* context)
{
    // Return negative, zero or positive.
}

list.SetSort(0,
    LUI::ListViewSortDirection::Ascending,
    &CompareItems,
    context);
```

Calling `SetSortDirection(Descending)` reverses the callback result without changing the callback.

### Custom grouping

A group callback returns the caption/key for each stable source index. Group direction and item-sort direction are independent.

```cpp
bool GroupItem(LUI::ListView&, int item, LKT::String& key, void* context)
{
    key = L"Documents";
    return true;
}

list.SetGrouping(&GroupItem,
    LUI::ListViewGroupDirection::Ascending,
    context);
```

Use `Descending` to reverse group order or `None` to temporarily disable grouping while retaining the callback.

### XAML

```xml
<ListView View="Details"
          Columns="Name:300|Type:150|Size:120"
          RowHeight="32"
          HeaderHeight="36"
          IconCellWidth="128"
          IconCellHeight="104"
          ListCellWidth="225"
          TileCellWidth="340"
          TileHeight="74"
          ContentHeight="94"
          SortColumn="0"
          SortDirection="Ascending" />
```

XAML view names accept `Icon`/`LargeIcon`, `List`/`SmallIcon`, `Details`/`Report`, `Tile`, and `Content`. Custom compare/group callbacks remain C++ runtime hooks.
