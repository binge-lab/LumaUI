# LumaUI v1.15.3 - GroupBox and ComboBox visual refinement

## GroupBox

The header text is drawn 2 DIP higher than the previous release. The border-gap geometry is unchanged; only the text layout origin is lifted so the glyphs visually center on the interrupted top border.

## ComboBox multiple selection

`ListBox::ItemMarkedHandler` is the persistent state used by a multi-select `ComboBox`. A marked item now renders with:

- the current theme `Selection` color with a minimum alpha of 0.58,
- a 1 DIP `Accent` outline,
- the shared SVG Check icon in `Accent`,
- normal theme-aware foreground text.

The state is still computed from `ComboBox::SelectedValues`, so the popup always reflects the tag collection and no duplicate value can be selected.
