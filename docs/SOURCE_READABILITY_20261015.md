# LumaSln v1.20.4 - source readability revision

Revision date: 2026-10-15  
Archive: `LumaSln_v1204_Readable_2026_10_15.zip`

## Scope

This is a **formatting-only revision of v1.20.4**, not a functional upgrade.
The runtime version macros and Window titles intentionally continue to identify
v1.20.4. Public APIs, class ownership, resource IDs, layout files, assets and all
Release build settings remain unchanged. No ListBox, new UI component, extra
timer or replacement layout algorithm was introduced.

All 204 original C++ headers and implementation files in LumaUI,
LumaKit, LumaDesigner and Examples were checked. 179 required
formatting changes; files that already met the style were left unchanged.

| Directory | C++ files checked | Files changed | Lines before | Lines after |
|---|---:|---:|---:|---:|
| LumaUI | 162 | 149 | 36043 | 55419 |
| LumaKit | 19 | 9 | 1106 | 1507 |
| LumaDesigner | 1 | 1 | 417 | 508 |
| Examples | 22 | 20 | 2774 | 5463 |

## Expanded code

The cleanup expands compact `for`, `while`, `if`, `else`, `switch`/`case`, nested
control flow and executable function bodies. Statements that were separated only
by semicolons on one line are placed on their own lines. Function definitions
are separated with a blank line. The profile uses four spaces, Allman block
braces and a 120-column soft limit for expressions and argument lists.

For example, the production TabControl code previously contained:

```cpp
for(UIElement* current=focused;current;current=current->Parent()){if(current==oldPage){focusWasInOldPage=true;break;}}
```

It is now formatted as:

```cpp
for (UIElement* current = focused; current; current = current->Parent())
{
    if (current == oldPage)
    {
        focusWasInOldPage = true;
        break;
    }
}
```

Existing single-statement branches without braces have a separate indented body
line. **No scope braces were inserted or removed.** Loop increments, statement
order, conditions, returns, pointer operations, includes, declarations and string
values are unchanged. Long SVG path strings and raw/string literals are not split
merely to satisfy the column limit. Macro continuations retain their semantics;
`LUI_FORMAT_NAME` is identified as a statement macro in the formatter profile.

The pre-existing test fixtures retain their original source formatting. One test
extractor (`Tests/NavigationRegression/xaml_generate.py`) was made insensitive to
whitespace so it still extracts the current production parser branches after the
cleanup. Its assertions and production behavior are unchanged.

## Ongoing formatting

The solution root now contains `.clang-format`. Formatting was performed with
clangd 17's built-in clang-format engine. A second pass over every source file
produced **zero edits**.

An optional helper uses an installed clang-format executable:

```text
python Tools/FormatSources.py --check
python Tools/FormatSources.py
python Tools/FormatSources.py --clang-format "C:/Tools/clang-format.exe" --check
```

The profile requires version 17 or newer; this delivery was verified with version
17. The helper and formatter are **not required to compile or run LumaSln**.

## Verification performed

- The complete before/after source token streams were compared independently with
  libclang 17 and a separate Python lexical checker: **204 files and
  363,836 source tokens matched**. Token boundaries, identifiers,
  operators, numeric/string literals, comment order and preprocessor directive
  structure were preserved. Only formatting whitespace was ignored.
- The readability/static check passed **1,281 checks**, including zero same-line
  control bodies (excluding empty statements and trailing do/while conditions).
- **12 portable behavioral suites passed, reporting 49,944 assertions**:
  Tab, Splitter/cursor/tree navigation, ListView, TextBlock, Popover/layout, input
  formats, text editing, masked input, menu placement, Navigation and icon registry.
- **24 independent public headers and 29 production implementation units** passed
  syntax checks against the existing test SDK declarations.
- **Eight suites passed with AddressSanitizer and UndefinedBehaviorSanitizer**:
  ListView, TextBlock, Popover/layout, masked input, text editing, menu placement,
  Navigation and control icons.
- Solution/project/filter files, all XAML, RC and resource ZIP/image files retained
  their baseline hashes. The embedded encrypted layout was decrypted and compared
  with the disk XAML. Resource ZIP members were successfully read with CRC checks.

The portable behavioral tests use actual relevant production implementations but
mock Win32, renderer, clipboard, text metrics and/or other host facilities.
**No Windows SDK/MSBuild compile/link or Windows desktop GUI test was performed.**
These source and portable checks must not be represented as a Windows runtime test.

Machine-readable records are included under `Tests/ReadabilityRegression/Results`.
Run this revision's static checks with:

```text
python Tests/ReadabilityRegression/run.py
```

Historical `validate_vNNNN.py` scripts include byte hashes and exact source-string
checks bound to their original releases. A formatting-only change necessarily
invalidates those old byte snapshots; the new lexical checks preserve the stronger
requirement that production code tokens must not change.

## Using the archive

Extract into a clean directory and open `LumaSln.sln`. Build using the same Visual
Studio 2022 configuration as v1.20.4. A Clean/Rebuild refreshes object/debug line
information after the source lines have moved. No additional library, resource
repack or project configuration change is necessary.
