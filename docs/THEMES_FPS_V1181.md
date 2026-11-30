# v1.18.1 - FPS Overlay + Additional Themes

## FPS overlay
- Window adds an optional red performance overlay.
- API: `SetFpsOverlayEnabled(bool)`, `FpsOverlayEnabled()`, `CurrentFps()`, `LastFrameMs()`.
- XAML root Window supports `ShowFpsOverlay="True"`.
- The overlay reports the recent average FPS and the last frame time in milliseconds. It is intentionally lightweight and reflects actual repaint throughput rather than a synthetic timer.

## New themes
Four new `ThemeKind` values were added based on the supplied visual references:
- `SunsetSurf`
- `OrchidHaze`
- `SolarBloom`
- `PearlSilk`

They are available through both C++ (`Window::SetTheme`) and XAML (`Theme=` on Window). LumaDemo exposes them on the Themes page, the menu hierarchy and the global FloatButton menu.

## v1.18.2 linker/performance hotfix (2026-10-08)
- Restored the missing out-of-line definition of `Window::SetFpsOverlayEnabled(bool)` to resolve LNK2001.
- When the FPS overlay is enabled, the existing 10 ms Master Timer invalidates the Window continuously so the diagnostic reflects sustained GUI repaint performance.
