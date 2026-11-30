# LumaUI v1.10.0 Focus Transition and Stroke Styles

## Focus ownership

The Window no longer owns a persistent focus outline. A Window-level focus visual exists only while focus is moving from one focusable element to another. At rest, the focused element renders its own focus state.

This avoids the previous double-ownership model where one fixed cyan Window outline stayed above the control after the animation had ended.

## Transition state

The transition snapshots both old and new focus visuals and interpolates:

- X/Y position
- width/height
- corner radius
- stroke thickness
- RGBA color

Stroke patterns cannot be continuously interpolated, so the source style is used for the first half and the target style for the second half. The transition duration remains 220 ms and is advanced by the single Application 10 ms master clock.

If focus changes again before the current transition finishes, the next transition starts from the currently rendered animation snapshot instead of jumping back to a control rectangle.

## Steady-state focus

`UIElement` exposes:

- `FocusBorderColor`
- `FocusBorderThickness`
- `FocusBorderStyle`

Most controls use the common UIElement focus renderer. Controls with variant-specific focus rendering, currently TextBox, use the same style data but render their own final focus geometry. `FocusVisualPadding()` guarantees the Window animation target and the control's final geometry coincide.

## Stroke styles

`StrokeStyle` is a non-template public enum backed by Direct2D stroke styles:

- Solid
- Dash (XAML alias: Dashed)
- Dot (XAML alias: Dotted)
- DashDot
- DashDotDot

`RenderContext::DrawRectangle`, `DrawRoundedRectangle`, and `DrawLine` accept an optional StrokeStyle. `Border.BorderStyle`, `TextBox.BorderStyle`, and `UIElement.FocusBorderStyle` expose this capability to controls/XAML.
