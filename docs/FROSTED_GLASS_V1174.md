# LumaUI v1.17.4 - ARGB Back alpha and frosted Window background

## Control Back alpha

LumaUI uses `#AARRGGBB` for ARGB colors. The A component belongs to the Back layer only:

```xml
<TextBox Back="#66FFFFFF" HoverBackColor="#88FFFFFF" />
```

`Opacity` remains a separate UIElement property and multiplies Back, content, children, border and focus together.

Direct2D receives the original alpha through `Color -> SolidColorBrush -> ID2D1Brush`; there is no manual pre-flattening against the Window color.

## Frosted Window background

The frost pipeline deliberately does not call DWM/Acrylic blur effects.

1. DXGI Desktop Duplication obtains the desktop-composition pixels.
2. The client-area rectangle is cropped from the desktop frame.
3. LumaUI applies a separable Gaussian blur on CPU BGRA pixels.
4. The blurred buffer is uploaded to an `ID2D1Bitmap`.
5. Window paints that bitmap before normal LumaUI content, then paints an ARGB tint.

```xml
<Window FrostedGlass="True"
        FrostedGlassBlurRadius="18"
        FrostedGlassTint="#70111827">
    ...
</Window>
```

Runtime:

```cpp
window.SetFrostedGlassEnabled(true);
window.SetFrostedGlassBlurRadius(18.0f);
window.SetFrostedGlassTint(LUI::Color::FromArgb(112, 17, 24, 39));
window.RefreshFrostedGlass();
```

`ClearFrostedGlassTint()` returns to the current Theme WindowBack color with a framework alpha.

## Capture refresh policy

- Interactive move/resize: reuse/stretch the current bitmap while dragging and capture once on `WM_EXITSIZEMOVE`.
- Programmatic move/resize: coalesce requests through one posted refresh message.
- Initial creation: capture while the Window is still hidden, giving a clean fallback image.
- Modern Windows: LumaUI asks the OS to exclude its own HWND from capture, so the refreshed desktop frame represents what is underneath the Window. This exclusion is only a capture aid; it does not provide blur.

The capture backend currently targets the display containing the Window center. A Window spanning several displays uses the selected output plus fallback pixels for the part outside that output.
