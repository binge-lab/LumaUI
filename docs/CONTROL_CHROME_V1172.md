# LumaUI v1.17.2 unified Control chrome / focus

`Control` is the single border-state renderer for controls that opt into chrome with `SetChromeBorderEnabled(true)`.

## State resolution

`ControlChromeState` carries the final visual state, presentation, border color, thickness, stroke style, bounds and corner radius. The default resolver evaluates disabled, pressed, focused, hover and normal states. Focus uses the common UIElement `FocusBorderColor`, `FocusBorderThickness` and `FocusBorderStyle` values.

`Control::Render()` first lets `UIElement::Render()` draw/clamp the control content, then resolves and paints chrome. This keeps the border/focus feedback above virtual rows, text, scrollbars and other inner content. Chrome-enabled controls return true from `UsesCustomFocusVisual()` so UIElement does not paint a second focus ring.

## Geometry

- Ordinary rectangle/rounded rectangle chrome uses an inset stroke.
- Controls with a custom SVG/path clip use the same cached Direct2D geometry for clipping and chrome.
- `Outline`, `Underline` and `None` are supported presentations.

## TextBox

TextBox enables Control chrome with a 1 DIP normal border and the framework-standard 2 DIP focus border. It no longer draws its own shell border in `OnRender`.

TextBox only alters the resolved state:

- `Outlined`: outline is visible normally.
- `Filled`: border appears for focus or warning/error.
- `Underlined`: the common state is rendered as an underline.
- `Borderless`: no normal/focus shell; warning/error can still expose validation chrome.
- `Warning` / `Error`: replace the state color with theme warning/danger colors.
- Disabled: uses the common disabled chrome resolution.

Caret, IME composition, selection, prefix/suffix, clear/reveal/search actions and numeric spinner UI remain TextBox content and render inside the common geometry clip.

## XAML/property surface

Common `Control` properties now include:

```xml
BorderColor="#64748B"
HoverBorderColor="#60A5FA"
PressedBorderColor="#7C3AED"
BorderThickness="1"
BorderStyle="Solid"
FocusBorderColor="#3B82F6"
FocusBorderThickness="2"
FocusBorderStyle="Solid"
ChromeBorderEnabled="True"
```

Controls may override `ResolveChromeState` for semantic variants/status, but should not reproduce border drawing in `OnRender`.
