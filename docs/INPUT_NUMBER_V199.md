# LumaUI v1.9.9 numeric TextBox

Numeric input is integrated into the existing windowless `TextBox` instead of introducing a second edit implementation.

## Core behavior

- `InputMode="Number"` enables numeric validation.
- `Minimum` and `Maximum` define optional bounds. Typing is not forcibly clamped on every keystroke; the user may finish an intermediate value, then blur/Enter performs normalization when `ClampOnBlur=True`.
- `Step` drives the integrated spinner buttons, Up/Down keys, and optional mouse wheel.
- `Precision=-1` keeps a compact decimal representation; `0..12` rounds and formats to that number of decimal places when normalized or stepped.
- `NumberControls` shows integrated up/down actions at the trailing edge.
- `NumberKeyboard` enables Up/Down stepping.
- `ChangeOnWheel` is opt-in and only steps while the numeric TextBox is focused.
- `DecimalSeparator` controls decimal entry/display (`.` by default). Both `.` and `,` typed or pasted are normalized to the configured separator.
- `NumberValue`/`SetNumberValue` provide numeric value access; `TryGetNumberValue` reports whether current editable text is a complete number.
- `NumberChangedHandler` is raised when the edited text represents a valid number.

## Editing model

Empty text and partial states such as `-`, `+`, `.` and `-.` are allowed while typing so editing does not fight the user. Invalid alphabetic input, duplicate decimal separators, or misplaced signs are rejected. Paste and committed IME text go through the same numeric candidate validation.

## Existing TextBox features retained

Number mode reuses TextBox caret/selection/clipboard/DirectWrite layout, prefix/suffix, sizes, variants, status, clear action, read-only/disabled behavior, UI Automation and the unified LumaUI focus/input path. It does not create a native EDIT HWND.

## Deliberate limits

This version uses `double` for `NumberValue`; it does not attempt arbitrary-precision `stringMode`. Application-specific formatter/parser callbacks are also not added yet; `Prefix`/`Suffix` and `DecimalSeparator` cover the common desktop cases while keeping the API non-template and deterministic.
