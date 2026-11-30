# LumaUI v1.19.2 - Tab headers and pointer cursors

## Tab state model

Tab headers remain lightweight regions painted by TabControl, not individual HWNDs or UIElements.
`TabHeaderHit` identifies both the index and one of:
`Header`, `Icon`, `MenuIcon`, `Menu`, `Close`, `ScrollBackward`, `ScrollForward`, `Add`, `None`.
Hover and pressed hits are separate from `SelectedIndex` and keyboard focus.

TabControl and individual TabItem headers support the following XAML properties and C++ setters/getters:

| XAML / getter | Setter | Meaning |
| --- | --- | --- |
| HoverBackColor | SetHoverBackColor | Header hover background |
| HoverTextColor | SetHoverTextColor | Header hover text/icon foreground |
| HoverBorderColor | SetHoverBorderColor | Header hover border |
| PressedBackColor | SetPressedBackColor | Header pressed background |
| PressedTextColor | SetPressedTextColor | Header pressed text/icon foreground |
| PressedBorderColor | SetPressedBorderColor | Header pressed border |

A property explicitly set on a TabItem overrides only that property from TabControl. Other header
properties still inherit from the TabControl. These TabItem state properties affect its header, not its page body.
Omitted properties resolve from the active Window theme. The public raw property getters return the configured
value; `HeaderAppearance()` also exposes explicit-value flags. They do not resolve theme inheritance.

```xml
<TabControl Name="tabs" TabType="Card" Editable="True"
    HoverBackColor="#FF263B55" HoverTextColor="#FF8BD5FF" HoverBorderColor="#FF4EBBFF"
    PressedBackColor="#FF183149" PressedTextColor="#FFFFFFFF" PressedBorderColor="#FF82E7DC">
    <TabItem Header="Welcome" Icon="Home" Closable="False" />
    <TabItem Header="Settings" Icon="Settings" HeaderMenu="Refresh|Pin|Properties"
        HoverTextColor="#FFFFCE80" />
</TabControl>
```

Use the existing menu callback for actions; the left icon opens the same menu as the right chevron
when `HeaderMenu` is present. A plain left icon without a menu selects the tab like its title.

```cpp
void HeaderHover(LUI::TabControl& tabs, int oldIndex, int newIndex, void* context)
{
    // newIndex == -1 means that no actual tab header is hovered.
    // Moving between sub-buttons within one header does not repeat this callback.
    // Do not call SetSelectedIndex here unless hover-to-select is intentionally desired.
}

tabs.SetHeaderHoverChangedHandler(&HeaderHover, context);
int hoveredIndex = tabs.HoveredHeaderIndex();
LUI::TabHeaderPart hoveredPart = tabs.HoveredHeaderPart();
```

### Input and cancellation

- Mouse movement updates hover, never selection or keyboard focus.
- Header/title clicks select immediately. The menu icon, chevron, close and add buttons activate
  only after release over the same enabled hit region and, for a per-tab action, the same TabItem object.
- Dragging away or losing capture cancels close/menu/add. Re-entering during capture restores pressed feedback.
- Overflow buttons keep immediate one-enabled-tab stepping. Double-click paging is measured from the
  original first-click selection so the final result is not one step plus a page.
- Disabled headers, disabled navigation directions and blank header space show an arrow, not a hand.
- Hovered embedded buttons get their own glyph/outline feedback; their background is shared with the header.
- Arranging, scrolling, adding/removing tabs and dismissing a popup schedules one coalesced pointer re-hit
  through the Window. This is a posted message, not another timer.
- Top, Bottom, Left and Right use the same hit-state implementation. Vertical row placement starts at the
  viewport after the previous-arrow strip. Text reserves both close and menu spaces when both are present.

### Back alpha and gradient continuity

The complete body/header/auxiliary region is partitioned and each Back area is painted once. An explicit
Tab Back with alpha zero remains transparent in hover and pressed states even if HoverBackColor is opaque.
For an explicit semitransparent Back, a state alpha cannot increase the original alpha. Gradient state
brushes retain the original TabControl-relative coordinates and endpoint alpha (or a lower explicit state alpha).
Unknown custom brushes are left intact rather than guessed or flattened.

Text, icons, selection indicators and per-header borders are separate from Back alpha. The previous special
rule for overflow/add chrome is retained: an explicitly transparent Back also suppresses those auxiliary
button borders; their foreground/pressed offset still supplies feedback. Whole-element `Opacity` retains
its original visual-tree meaning. With no explicit Back, Line is transparent in its normal state and Card
uses theme Surface colors.

## Cursor dispatch

`UIElement` adds:

```cpp
void SetCursor(LUI::CursorKind value) noexcept;
LUI::CursorKind Cursor() const noexcept;
virtual LUI::CursorKind QueryCursor(LUI::Point point) const noexcept;
virtual bool IsInputEnabled() const noexcept;
void InvalidateCursor() noexcept;
virtual void OnMouseCaptureLost();
```

`CursorKind` supports `Auto`, `Arrow`, `Hand`, `IBeam`, `SizeWE`, `SizeNS`, `SizeNWSE`,
`SizeNESW`, `SizeAll`, `Cross`, `Wait`, `No`. XAML `Cursor="..."` uses the same names;
`Text` and `I-Beam` are accepted aliases for `IBeam`.

Auto asks the hit control for a point-aware cursor, then its ancestors when it returns Auto. An explicit
Cursor on the hit element wins; any disabled input ancestor forces Arrow. A custom clickable control can
return Hand in QueryCursor only for its actual action region. Call InvalidateCursor after changing the
meaning of its hit zones without moving/resizing it.

```xml
<Button Text="Automatic Hand" />
<TextBox Text="Automatic IBeam; clear button uses Hand" AllowClear="True" />
<Button Text="Explicit override" Cursor="Arrow" />
<Border Cursor="Cross"><TextBlock Text="Custom interaction region" /></Border>
```

Built-in handling covers Button (and CheckBox/RadioButton/ToggleSwitch/FloatButton descendants), TextBox,
ComboBox, MenuBar/PopupMenu, selectors, tab headers, date/color pickers, Breadcrumb, Carousel controls,
Rate, Slider and scrollbars. Splitter dividers and DataGrid column edges keep their resize cursors.
Read-only text remains selectable and uses IBeam. TextBox embedded action buttons use Hand, not IBeam.
A disabled or loading Button is noninteractive and shows Arrow. Custom Window caption buttons use Hand;
native resize edges/corners stay under Windows' nonclient cursor handling.

The Window handles client `WM_SETCURSOR` and explicitly updates the cursor on move/down/up. At mouse-down
it snapshots the hit-zone cursor. During capture, movement outside the control does not change Hand into
Arrow or IBeam; release/cancel resumes normal hit-based resolution. `WM_CAPTURECHANGED` and `WM_CANCELMODE`
clear pressed/drag state rather than accidentally activating the control. System cursor handles are shared
user32 resources and are not destroyed by LumaUI. No Win32 timer was added.

Reference approach (not a DuiLib dependency): DuiLib CButtonUI requests Hand via UIEVENT_SETCURSOR, while
Windows documents WM_SETCURSOR for noncaptured pointer movement. Therefore a windowless captured drag
also needs cursor updates outside the WM_SETCURSOR branch.

- DuiLib reference: https://github.com/duilib/duilib/blob/master/DuiLib/Control/UIButton.cpp
- Windows message contract: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-setcursor

## Demo and acceptance

Open the Tabs page to test the custom header palette, per-item overrides, both menu entrances, close,
editable overflow and add. Transparent and alpha-gradient samples verify that state changes never introduce
an opaque rectangle. Bottom and Right samples supplement Top and Left. `tabHoverStatus` reports header index
changes and menu actions. Open the Cursors page for Hand/IBeam/capture/disabled/explicit override tests; use
the Splitter/DataGrid pages for resize cursors.

The changed MainWindow.xaml is copied into `Resources/MainPackageInput` and the encrypted
`Resources/MainWindowPackage.zip` is regenerated. All four disk/resource layout-loading modes therefore
see the same new Demo. Resource IDs and the Release build policy are unchanged.

### Checks in this delivery

A portable headless test compiles the actual TabItem/TabControl implementation and real framework headers
against test-only host/render/base mocks. It executes 204 assertions covering geometry, hover notification,
selection independence, release cancellation, enabled navigation, double-click page origin, state inheritance,
transparent/gradient alpha and single Back coverage. This does NOT exercise Direct2D rasterization, real HWND
capture, WM_SETCURSOR dispatch or Windows/MSVC ABI/linking. See `Tests/TabHeaderRegression`.

New cursor and property source units, the actual Tab implementation, MenuBar and DatePicker also receive
C++17 syntax checks with SDK declaration stubs. Project/XAML XML, source inclusion, unchanged Release
settings and the encrypted layout payload are checked separately. Native Windows SDK/MSBuild and an
interactive Windows desktop are not available in the delivery environment; Windows build and graphical
acceptance are still required.

Use a fresh extraction and `Clean Solution` then `Rebuild Solution` in VS2022. Include the updated
`LumaUI.vcxproj` and `LumaUI.vcxproj.filters`: the new `src/Cursor.cpp` must compile into LumaUI.lib.
Because UIElement's virtual interface changed, do not mix old object/library files with this release.
