# Theme Presets v1.12.1

LumaUI now provides six Window themes: `Dark`, `Light`, `OceanBlue`, `NeonViolet`, `CrimsonEmber`, and `MintTeal`.

The four new presets are based on the user-supplied Color Hunt palettes:

- Ocean Blue: `#0F2854 #1C4D8D #4988C4 #BDE8F5`
- Neon Violet: `#450693 #8C00FF #FF3F7F #FFC400`
- Crimson Ember: `#280905 #740A03 #C3110C #E6501B`
- Mint Teal: `#016B61 #70B2B2 #9ECFD4 #E5E9C5`

## XAML

```xml
<Window Theme="OceanBlue">
```

Accepted short aliases are `Ocean`, `Neon`, `Crimson`, and `Teal`.

## Override precedence

1. Explicit control color/property
2. Explicit Window `AccentColor` override
3. Selected Window theme semantic token
4. Control fallback

`Window::SetTheme()` switches to the preset's own accent unless an explicit Window accent override exists. `Window::ClearThemeAccent()` removes that override.

## Semantic roles

The existing semantic roles remain stable: WindowBackground, Surface, SurfaceHover, Border, Text, MutedText, Accent, AccentHover, Focus, Selection, Danger, and Warning. No control needs to know a preset's raw RGB values.
