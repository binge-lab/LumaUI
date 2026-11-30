# RadioGroup v1.14.0

`RadioGroup` owns layout and mutual exclusion for a set of `RadioButton` controls. It follows the useful desktop semantics of Ant Design Radio.Group while remaining a windowless LumaUI panel.

## Properties

- `Block`: stretches the group to the available parent width. For horizontal button presentation, radio segments share the width equally.
- `Orientation`: `Horizontal` or `Vertical`.
- `RadioVariant`: `Radio` or `Button`.
- `ButtonStyle`: `Outline` or `Solid`.
- `RadioSize`: `Small`, `Middle`, or `Large`.
- `CornerRadius`: radius of the complete grouped outline.

## Segmented corner rule

Button groups render one shared border. Internal edges are square. In a horizontal group, only the first segment owns the two left outer corners and only the final segment owns the two right outer corners. Vertical groups apply the same rule to top and bottom outer corners.

## Example

```xml
<RadioGroup RadioVariant="Button" ButtonStyle="Solid" Block="True" CornerRadius="10">
  <RadioButton Text="A" IsChecked="True" />
  <RadioButton Text="B" />
  <RadioButton Text="C" />
</RadioGroup>
```

Contained radios are mutually exclusive by parent group and do not require `GroupName`. Existing standalone `RadioButton` grouping by `GroupName` remains supported.
