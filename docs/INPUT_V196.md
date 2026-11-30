# Input / TextBox v1.9.6

LumaUI v1.9.6 expands `TextBox` into the framework's general-purpose desktop input control while keeping the existing windowless DirectWrite editor, selection, clipboard, IME and scrolling implementation.

The design is informed by practical Input patterns commonly used by Ant Design: clearable inputs, prefix/suffix adornments, multiple sizes and visual variants, search submission, password reveal, character limits/counts, validation status and auto-sized multiline editors. The implementation remains native LumaUI rather than reproducing the web component hierarchy.

## Added TextBox capabilities

- `AllowClear`: reserves an inline clear action only while editable text exists.
- `Prefix` / `Suffix`: lightweight textual adornments that participate in the text viewport calculation.
- `InputSize` / `Size`: `Small`, `Middle`, `Large` presets.
- `Variant`: `Outlined`, `Filled`, `Borderless`, `Underlined`.
- `Status`: `Normal`, `Warning`, `Error` border feedback.
- `IsEnabled`: input-level disabled state; disabled inputs are not focusable or editable.
- `IsPassword`: masks committed text with bullets.
- `PasswordRevealButton` / `PasswordVisible`: inline show/hide behavior without creating another HWND.
- `MaxLength`: constrains typing, paste, IME commits and programmatic `SetText` values.
- `ShowCount`: displays current character count and optional maximum.
- `SearchButton` / `SearchButtonText`: integrated action button; mouse click and Enter use the same `SubmitHandler`.
- `AutoSize`, `AutoSizeMinRows`, `AutoSizeMaxRows`: multiline height follows logical row count within configured limits.

## Interaction rules

- Placeholder text remains visible while an empty editor has focus.
- Clear, password-reveal and search actions are separate hit targets and do not reposition the caret.
- Search submission works with Enter or the integrated search button.
- Password contents cannot be copied or exposed through UI Automation Value retrieval while `IsPassword=True`.
- Read-only inputs remain selectable/copyable; disabled inputs are non-focusable and non-editable.
- Existing multiline overlay scrolling, IME composition, selection, clipboard and caret navigation continue to use the same TextBox implementation.

## XAML examples

```xml
<TextBox Placeholder="Search..." AllowClear="True"
         SearchButton="True" SearchButtonText="Search" />

<TextBox IsPassword="True" PasswordRevealButton="True"
         Placeholder="Password" />

<TextBox Prefix="https://" Suffix=".com" Placeholder="domain" />

<TextBox MaxLength="64" ShowCount="True" Status="Warning" />

<TextBox AcceptsReturn="True" WordWrap="True" AutoSize="True"
         AutoSizeMinRows="2" AutoSizeMaxRows="6" />
```

## Demo coverage

The LumaDemo `Input` page contains interactive examples for basic/clearable input, all three sizes, four variants, prefix/suffix, search callback, password visibility, max-length count, validation status, read-only/disabled behavior, auto-sized TextArea and fixed multiline scrolling.
