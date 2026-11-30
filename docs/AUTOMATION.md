# LumaUI UI Automation - v1.1.0

LumaUI answers `WM_GETOBJECT` with `UiaReturnRawElementProvider`. The raw provider exposes the logical visual tree as UI Automation fragments and provides Name, AutomationId, ClassName, ControlType, focus state, enabled state and screen bounds.

Implemented patterns:
- `Button`: Invoke
- `CheckBox`: Toggle
- `TextBox`: Value

Automation actions that mutate UI state are marshalled to the UI Dispatcher when necessary, preserving the same UI-thread-affinity rule used by application code.

Use Windows Inspect, Accessibility Insights or Narrator to validate the provider tree and patterns.
