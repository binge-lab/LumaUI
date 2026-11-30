# LumaUI v1.16.8 Geometry / Clip and Map

## Unified geometry and clipping

`UIElement::Render` owns the content-clip lifecycle. `ClipToBounds=True` chooses the least-expensive valid Direct2D path:

- rectangular visual boundary: `PushAxisAlignedClip`;
- rounded or custom visual boundary: cached `ID2D1Geometry` + `PushLayer` geometric mask;
- focus visual and Control chrome: rendered after the content mask is popped.

The cached geometry is invalidated when layout bounds, corner radius or clip-path metadata changes. `UIElement::BuildClipGeometry()` is virtual, and every element also accepts an optional SVG `ClipPath` plus `ClipPathViewBoxWidth/Height`; shape controls can still override the builder when they own a different geometry model. `UIElement`/`Panel` hit testing reuses the same cached geometry when available, preventing visual/hit-test disagreement.

`RenderContext` exposes reusable geometry operations: SVG path creation, rounded geometry creation, geometry fill/stroke, geometry hit testing, arbitrary geometry clips and nested transforms. Do not wrap every draw primitive in a Layer: rectangular clips remain axis-aligned and one container mask should normally cover all of its virtual children.

## Map

`Map` is a native windowless Direct2D vector control. Data is supplied through `MapLayer`, `MapRegion` and `MapAnchor`; no browser/WebView is involved.

A region can contain several SVG path fragments. The fragments are treated as one logical unit for hover and invocation, which covers islands and split SVG assets. A layer can additionally define `SetClipSvgPath()` so all vector regions are clipped by an SVG mask. Path and mask geometries are built once and cached; rendering, clipping and hit testing use the same Direct2D geometry model.

Interaction:

- mouse wheel zoom around cursor position;
- mouse drag pan;
- double-click a region to enter its child layer;
- wheel zoom can automatically drill when the configured threshold is reached;
- Backspace/Escape or the overlay back button returns one level;
- each layer may define independent labels and anchor/landmark points; anchors expose hover/invoke callbacks and optional description metadata.

The LumaDemo sample uses four displayed vector layers: world countries, China province-level sample, Beijing district-level sample and Chaoyang street-level sample containing Sanlitun. The deeper local polygons are illustrative geometry created to validate control behavior; production applications should inject their own authoritative administrative data.
