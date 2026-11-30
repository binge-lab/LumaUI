# v1.19.4 - one ListView, complete ListBox migration

## Scope and breaking change

ListView is the sole public flat-list control. This release deletes
`UI/ListBox.h`, `src/ListBox.cpp`, their project/filter entries, the umbrella
include and the `<ListBox>` XAML factory. There is no typedef, alias, compatibility
subclass or second renderer. Existing external applications must migrate their
source and XAML as described below. Historical, version-labelled documents may
still mention ListBox and do not describe the current API.

The original five views remain: Icon, List, Details, Tile and Content. List mode
has two layouts: MultiColumn (the previous default) and SingleColumn (one
full-width item per row). ListView's default view is still Details, so simply
renaming a XAML tag does not reproduce the old single-column layout.

## Plain single-column use

```xml
<ListView Name="choices"
          View="List" ListLayout="SingleColumn"
          Items="Design|Engineering|Quality" SelectedIndex="0"
          RowHeight="34" FontSize="14"
          GridLinesVisible="False" AlternatingRows="False" />
```

```cpp
LUI::ListView choices;
choices.SetViewMode(LUI::ListViewMode::List);
choices.SetListLayout(LUI::ListViewListLayout::SingleColumn);
choices.SetGridLinesVisible(false);
choices.SetAlternatingRows(false);
choices.BeginUpdate();
choices.AddItem(L"Design");
choices.AddItem(L"Engineering");
choices.AddItem(L"Quality");
choices.EndUpdate();
choices.SetSelectedIndex(0);
```

An item with no icon in SingleColumn mode does not get a synthetic File icon or
an empty icon gutter. A mark callback may reserve its own mark gutter.
`BeginUpdate` / `EndUpdate` may be nested and batch model/layout updates.

## Migration map

| Earlier API | Current ListView API |
| --- | --- |
| `ListBox` | `ListView` with List + SingleColumn layout |
| `SetItemHeight` / `ItemHeight` | `SetRowHeight` / `RowHeight` |
| XAML `ItemHeight` | `RowHeight` recommended; `ItemHeight` spelling is also accepted on ListView |
| `SelectedItem()` / `ItemAt()` returning a model string | `GetSelectedItemText(text)` / `GetItemText(sourceIndex, 0, text)` |
| `Selector&` selection callback | `ListView&`, old source index, new source index, context |
| `SetSelectedIndex` returning bool | `void SetSelectedIndex`; use `SelectedIndex` to query the resulting selection |
| `ListScrollAlignment` | `ListViewScrollAlignment` |
| `SetGroupKeyProvider` with value/out-key | `SetGrouping` or `SetGroupKeyHandler`; bool callback with source index/out-key |
| Height callback with a stored item string | `ItemHeightProvider(ListView&, int sourceIndex, void*)`; query text explicitly only if needed |
| Physical item movement | `MoveItem(oldDisplayIndex, newDisplayIndex)` moves display positions, not source identities |

SelectedIndex and SelectedItem both notify bindings when selection changes.
SelectedItem reads as an empty string after deselection; replacing selected local
text, refreshing source data, clearing items or changing sources refreshes the
corresponding binding value.

ScrollToOffset/Index/Group, selection-visual enablement, sticky headers,
render/mark/invocation/reorder callbacks and load-more completion remain concepts
of the unified control, but callback parameter types must match ListView.
The old public `ItemsControl` and `Selector` are retained for ComboBox's own value
and tag model, not for a second list-rendering implementation.

## Source-backed virtualization and memory

An `IListViewSource` supplies count, primary/subitem text and optional icon and
description. No UIElement or persistent text object is allocated per source row.
Only viewport rows query text/icon/description for rendering. The control remains
UI-thread-affine; the source must outlive the ListView unless ownership was
transferred using `SetDataSource(source, true)`.

Natural order, no grouping, fixed row heights uses an implicit identity mapping
and no per-item order/height arrays. Enabling sorting allocates order and inverse
index arrays; merge-sort scratch exists only during ordering. Enabling grouping
adds per-item integer group IDs and one interned string per distinct group key.
A section stores one contiguous group's layout. Section selection and offset
lookup use binary search rather than scanning every group during painting.

A height provider causes a cached double-precision prefix array to be built.
Single-column/Details/Content items may have different heights. For grid-style
views, the height of one visual row is the maximum item height in that row.
Scrolling reuses the cache; changing width, mode, item order or the provider
invalidates it. If provider results change, call `InvalidateVirtualLayout()`.
Non-finite, non-positive or unreasonable heights use the view's normal height.

This does not make sorting/grouping/height construction constant-time. They still
visit the model, and custom comparison may query texts. Those builds currently
run on the UI thread. Use natural-order source mode for the lowest-cost path,
and batch mutations. For changing external data call `RefreshView()` on the UI
thread after publishing it safely.

`UsesImplicitOrder`, `CachedGroupNameCount` and `IndexCacheBytes` expose indexing
state. IndexCacheBytes counts numeric index/height buffers only; it is not total
process memory and excludes strings, local-item objects and section objects.
`RealizedItemCount`/`FirstRealizedItemIndex` describe the latest executed row
render pass, not the whole Window's control count.

## Groups, sticky headers and ordering

```cpp
bool GroupRows(LUI::ListView&, int index, LKT::String& key, void*)
{
    key = index < 1000 ? L"First batch" : L"Later batches";
    return true;
}

void ConfigureGroups(LUI::ListView& view)
{
    view.SetGrouping(&GroupRows, LUI::ListViewGroupDirection::Ascending);
    view.SetStickyGroupHeaders(true);
    view.SetGroupHeaderHeight(32.0f);
    view.ScrollToGroup(L"Later batches", LUI::ListViewScrollAlignment::Start);
}
```

False/empty group keys fall into `Other`. Group direction None disables grouping.
Group direction and item sorting are independent. Sort comparisons return any
negative/zero/positive int, including INT_MIN; the framework normalizes the sign
before applying descending order. Equal items use stable source-index order.

Sticky headers use an opaque theme-tinted fill and push off at the next group.
Rows under the pinned header cannot receive clicks through it. Item and group
scrolling accounts for the pinned header; alignment is Auto, Start, Center or End.
Selection is always a source index even after display ordering changes.

## Variable-height rows and custom painting

```cpp
float HeightForRow(LUI::ListView&, int index, void*)
{
    return index % 3 == 0 ? 66.0f : 34.0f;
}

void DrawRow(LUI::ListView& view, LUI::RenderContext& context,
             int, const LKT::String& text, const LUI::Rect& rect, void*)
{
    context.DrawText(text, rect, 14.0f, view.EffectiveForeground());
}
```

Install with SetItemHeightProvider and SetItemRenderHandler. The custom renderer
replaces built-in item content, but shared hover/selection/mark chrome and row
clipping remain. The supplied rectangle excludes the optional mark gutter.
Each render callback runs inside the current row and viewport clip; fully clipped
rows are skipped. A marked row does not imply ListView owns a multi-selection
model: use ItemMarkedHandler to read caller-owned mark state and ItemInvokedHandler
to change it. ComboBox uses this mechanism for multi-selection tags.

Source, sort, group, height, render and mark callbacks are read-only queries.
They must not rebuild the collection or destroy controls. Mutations belong in
invocation, load completion or dispatcher callbacks after query processing ends.

## Acceptance, focus and dragging

SelectionChanged observes highlight changes. ItemInvoked performs acceptance on
matching press/release or Enter/Space and receives a copied label, so acceptance
may safely replace the popup's model. If ItemInvoked and ItemClick are both set,
ItemInvoked takes precedence; one activation does not execute two mutation
callbacks. Closing a popup is posted by the existing Window popup mechanism.

ComboBox, TextBox Suggestions and Breadcrumb use this one control. Suggestion
popups stay nonfocusable; editable-owner keyboard focus is preserved. Editable
ComboBox forwards open-popup arrows/PageUp/PageDown and Enter to the list while
retaining text caret handling for editing keys. Multi-select acceptance changes
the mark/tag without closing the popup. Single-select ComboBox now accepts on
release/Enter rather than closing merely because the highlight changed.

SetDragSortEnabled(true) enables manual display ordering when SortDirection is
None. Drag starts after a small movement threshold, shows a preview and uses the
existing master timer for edge scrolling. Release outside, Escape or capture loss
cancels the uncommitted move. Grouped drag is restricted to the same group key.
MoveItem changes the display permutation only, and ItemReordered reports display
positions. The selected source item is unchanged. External code that persists an
order should store the display permutation or update its own source explicitly.
An ungrouped manual permutation survives appending new source/local items.
Explicit sort/group reconfiguration, SetDataSource, ClearItems or ResetDisplayOrder
resets it; grouped rebuilds reapply the configured grouping order.

## Incremental loading and animation

SetHasMoreItems(true), SetLoadMoreThreshold(DIP) and SetLoadMoreRequestedHandler
arm loading near the bottom. The request is queued during layout/scroll/paint and
invoked on the existing master tick after rendering has unwound. It is latched
until CompleteLoadMore() is called. A hidden list does not request more batches.
For asynchronous fetches, dispatch data publication, RefreshView and
CompleteLoadMore back to the UI thread. SetHasMoreItems(false) when exhausted.
No network or background data fetch is built into ListView itself.

SelectionAnimationEnabled controls the 180 ms selection transition in row-based
views. Hidden/clipped/occluded rows retain logical progress without requesting
animation-only Window repaints; visibility restoration uses the current state.
All animation and load scheduling reuses the existing 10 ms master timer.

## Demo and deployment

The single ListView gallery entry now has three internal pages: Views and sorting;
Single column (100,000 source-backed grouped rows, sticky headers and drag sample);
Custom rows and loading (variable heights, custom text, click marks and incremental
24-row batches up to 240). The separate ListBox page was removed. The left
navigation tree still derives names from real TabItems and now contains 38 root
pages. The embedded encrypted MainWindowPackage.zip is regenerated from the same
XAML as the disk layout; all four root-layout source choices remain available.

Use a fresh full extraction rather than copying over an old source directory;
otherwise the deleted files remain on disk even though the new project excludes
them. Clean and Rebuild the root solution in VS2022, Release|x64 (and Win32 when
needed). Do not combine old .obj/.lib files with new headers. Release CRT and
security-switch policies, resource compilation and standalone demo solution are
unchanged.

## Verification boundaries

Run:

```sh
python Tests/TabHeaderRegression/run.py
python Tests/InteractionRegression/run.py
python Tests/ListViewRegression/run.py --sanitize
python Tests/validate_v1194.py
```

The ListView suite compiles the production ListView implementation, scroll model
and cursor path with portable Windows/render doubles. It also syntax-checks the
complete property adapter and extracted affected popup methods against actual
public headers. The million-item scenarios are model/geometry tests, not a native
Windows rendering benchmark. ASan/UBSan cover the instrumented portable test
process. They do not validate MSBuild, RC compilation, PE linking, HWND message
loops, IME, UI Automation runtime or GPU drawing. Those still need VS2022 and
Windows acceptance testing.
