# Icon, Button and FloatButton - v1.11.0

## Icon architecture

`Icon` is a windowless `FrameworkElement`. Built-in icons are stored as SVG path-data in a normalized 24 x 24 viewBox. The path geometry contains no fixed color; the caller supplies color at render time. This lets the same icon follow theme text/accent colors or a control's current foreground state.

The Direct2D `RenderContext::DrawSvgPath` path renderer supports the SVG path commands used by the built-in collection: `M/m`, `L/l`, `H/h`, `V/v`, `C/c`, `S/s`, `Q/q`, `T/t`, `A/a` and `Z/z`. Geometry is scaled from the configured viewBox into the destination rectangle and can be filled or stroked.

### XAML

```xml
<Icon Icon="Search" IconSize="24" />
<Icon Icon="Delete" IconSize="24" Color="#EF4444" />
<Icon Icon="Loading" IconSize="24" Spin="True" Color="#7C3AED" />
<Icon Icon="ArrowUp" IconSize="24" Rotation="45" />
```

Custom SVG path-data is supported without adding a new C++ icon:

```xml
<Icon Data="M12 2 L15 9 L22 12 L15 15 L12 22 L9 15 L2 12 L9 9 Z"
      ViewBoxWidth="24" ViewBoxHeight="24"
      Filled="True" StrokeWidth="0" Color="#22D3EE" />
```

`Color` is dynamic. Built-in SVG definitions do not embed a fill/stroke color.

### Built-in icon names

`Close`, `Search`, `Eye`, `EyeInvisible`, `Up`, `Down`, `Left`, `Right`, `Plus`, `Minus`, `Check`, `Info`, `Warning`, `Question`, `Calendar`, `Clock`, `User`, `Home`, `Settings`, `Edit`, `Delete`, `Download`, `Upload`, `Copy`, `Menu`, `More`, `Refresh`, `Palette`, `Loading`, `ArrowUp`, `ArrowDown`, `Link`, `Star`, `Heart`.

The icon collection is reused by framework controls rather than redrawing symbols independently. In v1.11.0 this includes TextBox clear/search/password/number controls, ComboBox arrows, ColorPicker dropdown, DatePicker calendar/navigation, Button icons and FloatButton icons.

## Button

`Button` now exposes a coherent semantic styling model while preserving explicit `Background`, `Foreground`, `CornerRadius` and focus overrides.

### Type

```xml
<Button Text="Primary" Type="Primary" />
<Button Text="Default" Type="Default" />
<Button Text="Dashed" Type="Dashed" />
<Button Text="Text" Type="Text" />
<Button Text="Link" Type="Link" />
```

### Color and variant

`Color="Default|Primary|Danger"` combines with `Variant="Solid|Outlined|Dashed|Filled|Text|Link"`. `Danger="True"` is a shorthand semantic danger state.

### Size and shape

`ButtonSize="Small|Middle|Large"`; `Shape="Default|Round|Circle"`.

### Icons

```xml
<Button Text="Search" Icon="Search" Type="Primary" />
<Button Text="Next" Icon="Right" IconPlacement="End" />
<Button Icon="Settings" Shape="Circle" Type="Primary" ToolTip="Settings" />
```

Button icons are rendered from the central SVG icon collection with the button's current foreground color. Loading uses the shared `Loading` SVG icon and the existing Window master animation timer.

Additional behavior: `Loading`, `IsEnabled`, `Ghost`, `Block`, `IconGap` and keyboard activation by Enter/Space.

## FloatButton

`FloatButton` derives from `Button`, so it reuses semantic styling, SVG icons, focus handling, click handling and tooltip support. It defaults to a 48 x 48 primary circular action.

```xml
<FloatButton Icon="Plus" Type="Primary" ToolTip="Create" />
<FloatButton Icon="Delete" Danger="True" Variant="Solid" ToolTip="Delete" />
<FloatButton Icon="Palette" BadgeCount="3" ToolTip="Theme" />
<FloatButton Description="Publish" Icon="Upload" Shape="Square"
             Type="Primary" Width="104" Height="54" />
```

FloatButton does not create a separate HWND. Place it in a top visual layer (for example a `Canvas`) when an application wants the action to float above page content.

## Animation / timers

Icon `Spin=True` and Button `Loading=True` register with the existing Window/Application master animation tick. No control creates an independent Win32 `SetTimer`.
