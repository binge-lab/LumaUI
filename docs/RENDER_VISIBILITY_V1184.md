# LumaUI v1.18.4 - render visibility / occlusion optimization

## FPS diagnostics
The Window FPS overlay now draws **red text only**. There is no background panel, border or shadow.

## Visibility culling
`RenderContext` tracks the current conservative clip bounds. `UIElement::Render` skips elements whose arranged bounds do not intersect the active Window/ancestor clip. This is especially important for content outside a `ScrollViewer` viewport.

## Opaque sibling occlusion
Default `Panel` and `Border` child rendering can skip a lower child when a later sibling guarantees full opaque rectangular coverage. The test is intentionally conservative: translucent, rounded, clipped/custom-path or unknown visuals do not suppress content behind them.

## Border Beam
Border Beam keeps its time epoch even while hidden/occluded, but it no longer calls `InvalidateVisual()` while it was not actually rendered in the latest Window render pass. When it becomes visible again, the next normal invalidation renders the beam at the current phase instead of restarting the animation.

This design separates **logical animation state** from **render work**: hidden controls may retain state but do not force redundant Direct2D drawing.
