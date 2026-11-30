# LumaSln v1.20.9 — verification scope

Baseline: LumaSln_v1208_2026_10_18.zip. Date: 2026-10-18.

## Executed checks

| Command/suite | Observed result |
|---|---|
| FloatPanelRegression/run.py --extensions --sanitize | 6,560 total assertions; AddressSanitizer and UndefinedBehaviorSanitizer passed |
| New ProgressPolishRegression tests (included above) | 5,779 assertions, including recording-renderer invariants; NOT additional to the 6,560 |
| Existing auto-hide tests (included above) | 163 assertions; NOT additional to the 6,560 |
| TextBlockRegression/run.py | 1,092 Alert/measurement/control assertions passed |
| TabHeaderRegression/run.py | 260 assertions passed |
| InteractionRegression/run.py | 618 Splitter/Tab/cursor/navigation assertions passed |
| NavigationRegression/run.py | 729 total, including 151 XAML pull-reader checks, passed |
| PopoverLayoutRegression/run.py | 1,116 assertions passed |
| TextEditingRegression/run.py | 394 assertions passed |
| MenuPlacementRegression/run.py | 28,833 assertions passed |
| ListViewRegression/run.py | 2,894 assertions passed |
| ControlSplitRegression/run.py | 28 public headers +37 real implementation translation units syntax checks passed |
| WindowsBuildRegression/run.py | production macro/shadow checks and failure controls passed |
| validate_v1209.py | 1,744 source/project/XML/resource checks passed |

The extension suite also ran with UBSan alone before the simultaneous-completion regression was added.
The final 6,560-count suite was rerun with ASan+UBSan. Counts include repeated loops and low-level drawing
parameter assertions and are not counts of independent GUI scenarios.

## What the new tests exercise

Real ProgressBar implementation: start/end, both directions, durations, interruption continuity,
immediate target binding, hidden updates without paint requests, non-finite values, degenerate/large
ranges, circle/dashboard gap directions, stepped paths and extreme dimensions. Six clients completing
in a single production master-client loop all receive the completion tick, without skipping neighbors.

The recording renderer observes the actual generated ring paths/rectangles. A six-style SVG using
those paths was rendered through CairoSVG and visually inspected as a geometry-only check. It is NOT
an application screenshot or a Direct2D rendering test. DirectWrite percentage text is tested through
recorded calls, not a Windows font rasterizer.

Real Badge Ribbon attachment/placement/pass-through/drawing, fold bounds and tint. Real Button auto
measurement fallback, paragraph blue icons, no paragraph action focus border, inset normal Button
focus border. Real ComboBox focus/blink paths and Window popup/hover cleanup with synthetic pointer
input; zero caret draw calls when unfocused or in its hidden blink phase; one physical-pixel caret
rectangle at 96 and144 DPI. Existing paragraph clipboard tests keep full text and failure handling.

## Test host maintenance

Removed Transfer-only behavior/parser tests together with the removed control. Existing Navigation
parser extraction endpoint now ends before ReadElement (there is no ReadTransferContent). The popup
fixture extracts the new production ClearPointerHoverState helper. The older interaction fixture now
provides root-name lookup for placement-target resolution introduced in v1.20.8.

ProgressPolishRegression is compiled by FloatPanelRegression --extensions to share production Window,
layout, popup, clipboard and state code; see that run.py for exact sources versus test doubles.

## Explicit limits

No Windows SDK/MSBuild build or native executable link was performed. No Windows desktop, true
WM_* delivery, GPU/Direct2D rasterization, IME, actual clipboard contention, DirectWrite fallback-font
metrics or live mouse-cursor screenshot was tested. The test SDK includes Windows near/far macros,
but is not the complete Microsoft headers or ABI.

The reported ComboBox screen artifacts are addressed by state and rendering-path corrections;
the exact screenshots cannot be reproduced or certified on this Linux host. Perform the manual
Windows acceptance steps in COMPONENT_POLISH_V1209.md.

Current source checks validate VS project paths/configuration/resource entries and decrypt the
embedded ZIP to compare every entry. They do not invoke rc.exe. Historical validate_v119*.py through
validate_v1208.py are release snapshots; use validate_v1209.py for the current tree.

## Repeat

```sh
python -S Tests/FloatPanelRegression/run.py --extensions --sanitize
python -S Tests/ControlSplitRegression/run.py
python -S Tests/WindowsBuildRegression/run.py
python -S Tests/validate_v1209.py
```

Optional geometry capture for diagnostics only:

```sh
LUMA_PROGRESS_SVG=/tmp/progress.svg python -S Tests/FloatPanelRegression/run.py --extensions --ubsan
```

Source constraints preserved: no std/STL or project templates, no additional Win32 timer/host
window, Release /MT /GS- /sdl- and executable /NXCOMPAT:NO, no bundled .obj/.lib/.exe artifacts.
