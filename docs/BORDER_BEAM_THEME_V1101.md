# BorderBeam + Window Theme (v1.10.1)

## BorderBeam

`Border` can render a moving beam on top of its normal border. It is driven by LumaUI's existing 10 ms Master Timer; no independent `SetTimer` is created.

```xml
<Border BorderBeam="True"
        BorderBeamSize="120"
        BorderBeamLineWidth="3"
        BorderBeamDuration="2400"
        CornerRadius="14" />
```

Optional properties: `BorderBeamColor`, `BorderBeamTailColor`, `BorderBeamReverse`. If `BorderBeamColor` is omitted, the Window theme accent is used.

## Window theme

```xml
<Window Theme="Dark" AccentColor="#7C3AED">
```

`Theme` supports `Dark`, `Light`, `OceanBlue`, `NeonViolet`, `CrimsonEmber` and `MintTeal` as of v1.12.1. The palette exposes semantic colors for window background, surface, hover surface, border, text, muted text, accent, accent hover, focus, selection, danger and warning.

The rule is **explicit value wins**. A control that does not explicitly set a supported color resolves the semantic color from its owning Window. In v1.10.1 this is wired into the Window background plus the default visual paths of Button, TextBox, TextBlock, Border and focus visuals. The same semantic palette is intended to be adopted progressively by the remaining controls instead of adding more hard-coded RGB literals.


### v1.12.1 preset palettes

- `OceanBlue`: `#0F2854 #1C4D8D #4988C4 #BDE8F5`
- `NeonViolet`: `#450693 #8C00FF #FF3F7F #FFC400`
- `CrimsonEmber`: `#280905 #740A03 #C3110C #E6501B`
- `MintTeal`: `#016B61 #70B2B2 #9ECFD4 #E5E9C5`

`AccentColor` remains an explicit override. Without an explicit accent, switching `Window::SetTheme()` now adopts the target preset's own accent instead of carrying the previous theme accent forward. `ClearThemeAccent()` returns a Window to the selected theme's default accent.
