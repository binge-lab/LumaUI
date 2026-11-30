# LumaUI v1.9.8 TextBox vertical alignment

Single-line TextBox rendering now uses one shared geometry for drawing and input hit testing.

- `TextLineHeight()` measures the DirectWrite line height for the current `FontSize`.
- `TextLayoutRect()` vertically centers that line box inside `TextRect()` for single-line inputs.
- Text rendering uses `DWRITE_PARAGRAPH_ALIGNMENT_NEAR` because the layout rectangle itself is already centered.
- Selection, mouse hit testing, caret placement and IME composition use the same layout rectangle.
- `AdjustCaretVisualRect()` reduces the visual caret from the DirectWrite line box to the current `FontSize`, centered within the line box.
- Single-line vertical scroll extent is fixed to the viewport; multiline behavior is unchanged.
