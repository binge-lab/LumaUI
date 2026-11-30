# LumaUI v1.18.5 - performance diagnostics, TreeView source virtualization and animation culling

## FPS diagnostics

`Window::SetFpsOverlayEnabled(true)` / `ShowFpsOverlay="True"` now renders two background-free low-alpha red text lines:

- FPS and most recent frame interval
- total UIElement count and number actually drawn in the current render pass
- process Working Set and Private memory
- active master-timer animation-client count

Memory/process counters are sampled with the FPS rolling sample rather than on every paint.

## TreeView source virtualization

`ITreeViewSource` mirrors the `IDataGridSource` model. A source supplies stable flattened pre-order indices, parent indices, child presence and viewport text. TreeView stores only compact expansion/check state plus an integer visible-index table; it does not allocate a `TreeNode`, `UIElement` or persistent label string for every source node.

The source ordering contract is: parents precede descendants and each subtree occupies one contiguous index range. This permits O(N) visible-index rebuilding after structural expansion/filter changes and O(1) visible-row lookup during scroll/render. `VisibleRowOfNode` uses binary search. Rendering requests labels/icons only for viewport rows.

LumaDemo includes a generated 1,000,000-node source (1000 groups x 1000 records) to exercise scrolling, selection and expand/collapse without materializing one million nodes.

## Render-aware animation invalidation

Animation clients continue to advance logical time/state on the existing 10 ms master timer. `UIElement::InvalidateAnimationVisual()` invalidates only when that element participated in the current Window render pass. This is applied to BorderBeam, Button Loading, Icon Spin, ToggleSwitch, Carousel, Timeline loading and FloatButton flyout transition. When an element becomes visible again, rendering uses current time/state rather than restarting the effect.
