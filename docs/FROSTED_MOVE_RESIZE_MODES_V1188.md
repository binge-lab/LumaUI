# LumaUI v1.18.8 - Frosted move/resize fallback modes

## Modes

`FrostedGlassMoveResizeMode::SolidColor` preserves the v1.18.3 behavior: while a frosted Window is moving or resizing, the blurred backdrop is suppressed and the normal Window `Back` is used. Controls may continue to render.

`FrostedGlassMoveResizeMode::OutlineFrame` changes the HWND to a temporary hollow rectangular region while the native move/resize loop is active. Only a theme-focus-colored frame is rendered; content, popups, caption and FPS diagnostics are skipped for that pass. The full HWND region is restored as soon as movement settles. The Window then uses the solid fallback while it validates the covered desktop region and publishes any required new blurred backdrop.

## API

```cpp
window.SetFrostedGlassMoveResizeMode(LUI::FrostedGlassMoveResizeMode::OutlineFrame);
window.SetFrostedGlassOutlineThickness(4.0f);
```

## XAML

```xml
<Window FrostedGlass="True"
        FrostedGlassMoveResizeMode="OutlineFrame"
        FrostedGlassOutlineThickness="4">
```

Accepted mode aliases are `OutlineFrame`, `Frame`, `Outline`, and `SolidColor`. The default remains `SolidColor` for backward compatibility. No additional timer is introduced.
