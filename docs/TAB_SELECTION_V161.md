# LumaUI v1.6.1 - Tab header selection motion

This patch is based strictly on LumaUI v1.6.0.

## Behavior

`TabControl` keeps one persistent rounded selected-header indicator. When `SelectedIndex` changes, the indicator animates from the current header rectangle to the target header rectangle. X, Y, width, and height are animated independently through the existing `AnimationManager`.

The timing intentionally matches the v1.6.0 list-style selection motion: 180 ms with `EaseOut`. Multi-row tab headers are supported because the target rectangle includes both row and column position.

No other post-v1.6.0 feature is included in this patch.
