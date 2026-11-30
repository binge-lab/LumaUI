# LumaUI v1.18.3 - event-driven frosted-glass refresh

## Interactive move/resize

When a frosted Window is moved or resized, LumaUI no longer captures/blurs the desktop in real time. The Window temporarily paints its normal solid `Back` color. `WM_ENTERSIZEMOVE` starts the fallback and `WM_EXITSIZEMOVE` performs a final region validation. Programmatic `WM_MOVE`/`WM_SIZE` sequences use a short 90 ms settle/debounce before validation.

## External top-level Window changes

LumaUI installs a shared `SetWinEventHook` observer while at least one frosted Window is active. It listens for top-level create/destroy/show/hide/reorder/location changes plus foreground and move/size-system events. The callback only posts a private Window message; all LumaUI state changes remain on the UI thread.

Before recapturing, LumaUI enumerates visible top-level Windows intersecting the frosted Window's current screen rectangle and computes a geometry/z-order fingerprint. A capture/blur is requested only when that fingerprint or the LumaUI Window's screen rectangle changed. Events outside the covered region therefore do not trigger a backdrop rebuild.

## Important scope

Window lifecycle/geometry callbacks detect creation, destruction, visibility, movement, resize and z-order changes. They do not by themselves detect changing pixels inside a stationary Window (video, animation, blinking caret, etc.). DXGI Desktop Duplication remains the capture source; a future dirty-rectangle watcher can be layered on top when live stationary-content tracking is desired.
