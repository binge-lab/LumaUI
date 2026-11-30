# ColorPicker v1.9.5

ColorPicker now uses a continuous DevTools-style editor instead of a fixed palette as its primary UI.

## Interaction

- The large plane edits saturation on X and value/brightness on Y.
- The first horizontal bar edits hue.
- The checkerboard horizontal bar edits alpha.
- Dragging any of the three surfaces updates `SelectedColor`, `Value`, bindings and `ColorChangedHandler` live.
- Current and opening/original colors are shown together. Clicking Original restores the opening color.
- HEX, R, G, B and A% cells are mouse-focusable editors. The first typed character replaces the existing field value. Enter commits/ends editing; Escape leaves field editing.
- Preset swatches remain available for fast common-color selection. Trigger, Current/Original preview, and preset swatches use strict rectangular geometry with square corners.
- Clicking outside the popup uses the existing Window popup dismissal path.

## Value convention

Opaque colors serialize as `#RRGGBB`. Colors with alpha below 100% serialize as `#AARRGGBB`, which is the 8-digit convention already implemented by `Color::TryParse`.

## Architecture

The picker remains a standalone typed-value `Control`. It is not embedded into TextBox. The popup remains in the owning Window's same-HWND popup layer and does not create a native child/editor window. No additional timers are introduced.
