# LumaUI v1.9.7 build hotfix

## Root cause

`TextBox.cpp` introduced `TextBox::MoveCaret` and `TextBox::MoveVertical` in v1.9.6, but the two private helper declarations were accidentally omitted from `TextBox.h`. MSVC therefore rejected the qualified definitions as non-members. Once that happened, every unqualified `TextBox` member used inside those function bodies was reported as undefined, producing a misleading cascade involving `m_text`, caret/selection state, IME composition state, `CaretRect`, and `HitTestIndex`.

## Fix

The header now declares both helpers with the exact implementation signatures:

```cpp
void MoveCaret(LKT::usize next, bool extendSelection);
void MoveVertical(int direction, bool extendSelection);
```

`DatePicker::SetValue` also uses `swscanf_s` instead of the deprecated `swscanf`.

The missing `LumaUI.lib` message is a downstream linker error caused by the failed LumaUI compilation, not a separate library-path defect.

## Rebuild requirement

After replacing v1.9.6 with this source tree, clean the old intermediate/output folders before rebuilding so no failed v1.9.6 objects are reused:

- `LumaKit/.build` and `LumaKit/.bin`
- `LumaUI/.build` and `LumaUI/.bin`
- `LumaDesigner/.build` and `LumaDesigner/.bin`
- `Examples/LumaDemo/.build` and `Examples/LumaDemo/.bin`

Build `LumaSln.sln` rather than linking an old manually copied `LumaUI.lib`. The project references already establish the correct LumaKit -> LumaUI -> application build order.
