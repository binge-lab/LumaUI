# LumaUI v1.17.6 - Frosted glass performance

## Pipeline

The normal path is `DXGI Desktop Duplication -> GPU crop -> downsample -> Direct2D GaussianBlur -> reduced readback -> cached Direct2D bitmap -> Window Back`. The expensive full-resolution CPU Gaussian from v1.17.4/1.17.5 is no longer the normal path.

The current Window renderer is still an `ID2D1HwndRenderTarget`, so v1.17.6 reads back only the reduced blurred cache and uploads that small bitmap to the HWND render target. This keeps the control renderer unchanged while removing the dominant CPU convolution cost. A future swap-chain/`ID2D1DeviceContext` Window backend can remove this final reduced readback without changing the public frost API.

## Downsample quality

- `High`: 0.50 scale.
- `Normal`: approximately 0.333 scale.
- `Performance`: 0.25 scale.
- `Auto`: 0.50 for small clients, 0.333 for normal clients, 0.25 for very large clients.
- Interactive cache-miss refresh always uses 0.25.

The blur radius is multiplied by the same scale before the GPU effect, so the upscaled visual blur remains close to the requested full-resolution radius.

## Movement cache

Each full refresh captures a region larger than the client rect. While the Window remains inside that cache, moving or moderate resizing only changes the source rectangle passed to `DrawBitmap`; no new capture or blur occurs. `WM_MOVE` invalidates for a cheap cached repaint.

When an interactive move/resize leaves the cached region, the existing 10 ms master timer throttles a low-resolution refresh according to `FrostedGlassInteractiveFps`. `WM_EXITSIZEMOVE` performs a forced full-quality refresh.

## CPU fallback

If Direct2D effects are unavailable or the duplicated output is rotated, LumaUI reads the desktop frame, downsamples first, then performs three running-sum box-blur passes. This is O(width*height) per pass and does not grow with the requested kernel width like the old Gaussian loop.

## Window/XAML settings

- `FrostedGlassQuality=Auto|High|Normal|Performance`
- `FrostedGlassCacheMargin` (DIPs)
- `FrostedGlassInteractiveFps` (0 disables interactive cache-miss refresh; maximum 60)
- `FrostedGlassPreferGpu`
- existing `FrostedGlass`, `FrostedGlassBlurRadius`, `FrostedGlassTint`, `FrostedGlassUseThemeTint`

Runtime also provides `FrostedGlassGpuAccelerated()` to report whether the latest completed backdrop generation used the GPU effect path.
