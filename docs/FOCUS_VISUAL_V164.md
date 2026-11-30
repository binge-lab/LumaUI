# LumaUI v1.6.4 Window Focus Visual

> Historical behavior: this persistent Window-owned focus model is superseded by v1.10.0. See `FOCUS_TRANSITION_V1100.md` for the current transient-transition/control-owned steady-state model.

LumaUI v1.6.4 keeps the v1.6.3 selection-animation behavior and adds one Window-level focus indicator inspired by the v1.7.0 visual design.

## Behavior

- A single cyan focus outline belongs to the Window rather than individual controls.
- When focus moves, the outline interpolates X, Y, width, height, and corner radius from the old control geometry to the new control geometry.
- Transition duration is 220 ms with ease-in/ease-out motion.
- RadioButton, CheckBox, ToggleSwitch, and Slider expose focus geometry appropriate to their visible interactive shape. Other Controls use their arranged bounds and CornerRadius.
- TextBox still draws its caret and IME composition visuals while focused; only its old static focus border is replaced by the Window-level focus visual.

## Isolation from selection animations

The focus transition does not use AnimationManager. Its state remains independent from AnimationManager; beginning with v1.6.5, both are advanced by the single Application-level 10 ms master clock while keeping separate animation state. Start and target focus rectangles are snapshots for the duration of a transition, preventing layout changes from modifying selection-animation state or pulling the focus outline off its intended path.

## Rendering order

The focus indicator is drawn after content, popup, caption, and modal rendering so the active focus outline remains visible above the focused LumaUI control.

## Tab pages

TabControl contributes only the selected page to keyboard focus traversal. If the currently focused element belongs to the old page when the selected tab changes, focus is transferred to the first focusable element in the new page. This permits the Window focus outline to animate between pages without allowing focus to remain in hidden content.

