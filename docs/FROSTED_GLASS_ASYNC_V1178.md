# LumaUI v1.17.8 - asynchronous frosted-glass interaction

## Goal

Keep move/resize input and normal Direct2D painting responsive by moving expensive desktop capture/downsample/blur work off the Window UI thread. This is deliberately one producer worker, not multi-threaded UI drawing.

## Pipeline

1. The UI thread first reuses the existing expanded blurred cache whenever the current client screen rectangle remains inside it. No worker request is made.
2. When an interactive move/resize leaves the cache, the 10 ms master timer submits at most `FrostedGlassInteractiveFps` requests.
3. Interactive requests use reduced scale: 1/4 for smaller clients, 1/5 for medium clients, and 1/6 for very large clients.
4. `FrostedGlassWorker` owns its own DXGI/D3D/Direct2D effect capture pipeline. It never touches the HWND render target.
5. New requests replace pending request state and increment a generation. A completed frame is published only when its generation is still current.
6. A successful worker result swaps only presentation-ready pixel buffers, capture rect, scales and GPU/fallback diagnostic metadata into the Window's front backdrop.
7. The Window creates/updates the HWND `ID2D1Bitmap` only on the UI thread and paints the newest front backdrop.
8. `WM_EXITSIZEMOVE` forces a final non-interactive refresh using the configured Auto/High/Normal/Performance quality.

## Threading contract

- Layout, input, `ID2D1HwndRenderTarget`, element rendering and device bitmap creation remain UI-thread-affine.
- The worker uses one low-priority Win32 thread. It is a producer only.
- Stale work is discarded instead of accumulated.
- Window destruction synchronously stops the producer before the HWND/user-data lifetime ends.
- When capture exclusion is unavailable, visible-window worker capture is intentionally not used; the prior hidden-snapshot safe fallback remains.

## Why not many drawing threads

The dominant interactive win comes from fewer pixels, fewer blur refreshes, cache reuse and not blocking the message/render thread. Multiple threads drawing into the same Direct2D Window target would complicate device/resource ownership for little gain.
