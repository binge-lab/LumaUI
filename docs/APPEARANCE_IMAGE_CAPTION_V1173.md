# LumaUI v1.17.3 - unified appearance inheritance, ImageControl and themed caption

## 1. Appearance inheritance contract

v1.17.3 formalizes the visual inheritance model used by LumaUI.

- `UIElement` owns the public appearance vocabulary.
- `Control` implements the normal interactive appearance pipeline.
- Concrete controls override appearance resolution/render phases only when their visual semantics genuinely differ.

The canonical background vocabulary is shortened to **Back** throughout new public APIs and XAML:

- `Back` / `BackColor`
- `HoverBackColor`
- `PressedBackColor`
- `FocusBackColor`
- `DisabledBackColor`

`Background` is accepted only as a legacy XAML/source alias where compatibility is useful. New code should use `Back`.

`UIElement` also exposes the common border/focus/corner contract so a custom visual can participate without requiring type checks in the property engine:

- `BorderEnabled`
- `BorderColor`
- `HoverBorderColor`
- `PressedBorderColor`
- `DisabledBorderColor`
- `BorderThickness`
- `BorderStyle`
- `FocusBorderColor`
- `FocusBorderThickness`
- `FocusBorderStyle`
- `CornerRadius`

## 2. Control implementation

`Control::ResolveAppearanceState()` resolves one state per frame:

1. Disabled
2. Pressed
3. Focused
4. Hover
5. Normal

The resulting `ControlAppearanceState` contains the resolved Back and Border values. `UIElement::Render()` owns the single render lifetime so opacity and geometry clipping apply consistently. It invokes virtual Back/Border stages implemented by Control. The default order is:

1. Push element opacity
2. Resolve state and render Control Back
3. Push content clip / render content and children / pop content clip
4. Resolve state and render final Control Border / Focus border
5. Draw the generic UIElement focus visual only when the Control does not own focus chrome
6. Pop element opacity

This keeps content from painting over the final control outline and also keeps Back/Border inside the same opacity lifetime as content. Rounded/custom controls continue to share the unified Direct2D geometry/clip cache introduced in v1.16.8.

Derived controls should override `ResolveAppearanceState`, `RenderBack`, `RenderBorder`, or `IsControlDisabled` rather than introducing a parallel focus/border subsystem. `TextBox` is the reference implementation: validation/variant semantics alter the resolved state, while Control still performs the actual shell/focus rendering.

## 3. ImageControl

`ImageControl` is a native WIC + Direct2D image viewer.

Supported decoding is determined by installed Windows Imaging Component codecs. The built-in Windows codecs cover common PNG, JPEG, BMP, GIF, TIFF and ICO content. The first decoded frame is used.

Core properties:

```xml
<ImageControl Source="Assets\\ImageDemo.png"
              Stretch="UniformToFill"
              ImageHorizontalAlignment="Center"
              ImageVerticalAlignment="Center"
              Interpolation="Linear"
              ImageOpacity="1"
              CornerRadius="16" />
```

`Stretch` supports `None`, `Fill`, `Uniform`, and `UniformToFill`. `Interpolation` supports `Linear` and `NearestNeighbor`.

The decoded WIC bitmap source is device independent. A Direct2D bitmap is lazily created for the active render target and recreated if the target changes. Because ImageControl is a normal Control/UIElement, it automatically participates in opacity, layout, theme-independent geometry clipping, corner radius, focus/border appearance, and custom SVG clip paths.

## 4. Window caption theme behavior

The custom Window caption no longer uses fixed dark colors. Every draw resolves the active Window theme:

- caption Back: `Theme.Surface`
- caption text/icons: `Theme.Text`
- button Hover: `Theme.SurfaceHover`
- button Pressed: `Theme.Selection`
- separator: `Theme.Border`
- close Hover/Pressed: `Theme.Danger`

Changing Window theme/accent invalidates the Window, so caption visuals update together with content without a separate caption theme table.

## 5. Compatibility

The following pre-v1.17.3 names remain thin aliases in selected C++ entry points or XAML parsing so older samples do not immediately fail:

- `Background` -> `Back`
- `SetBackground` -> `SetBackColor`
- `ChromeBorderEnabled` -> `BorderEnabled`

They are compatibility names only. New LumaUI code should use the v1.17.3 vocabulary.
