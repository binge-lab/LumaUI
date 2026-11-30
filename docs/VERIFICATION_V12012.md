# LumaSln v1.20.12 — verification

Date: 2026-10-21. Base: supplied LumaSln_v12011_2026_10_19.zip.

## Executed in this delivery

| Command/check | Result |
|---|---|
| Tests/WrapPanelRegression/run.py | 620 layout assertions + 50 production property/factory checks passed |
| Tests/WrapPanelRegression/run.py --sanitize | Same 670 checks passed under AddressSanitizer + UndefinedBehaviorSanitizer |
| Tests/ControlSplitRegression/run.py | 31 standalone public headers and 40 implementation units passed portable syntax checking |
| Full Property.cpp, clang++ -fsyntax-only with existing test SDK declarations | Passed |
| Tests/ControlIconRegression/run.py --sanitize | 6,114 icon checks passed |
| Tests/InteractionRegression/run.py | 640 Splitter/Tab/cursor/gallery checks passed |
| Tests/TabHeaderRegression/run.py | 260 Tab checks passed |
| Tests/PopoverLayoutRegression/run.py --sanitize | 1,116 Popover and parent-layout checks passed |
| Tests/validate_v12012.py | 2,141 source/project/XML/resource invariants passed |

Logs for this delivery are under Tests/results/v12012. Tests/validate_v12012.py is
based on the previous version's integration checks and adds WrapPanel-specific checks;
its count includes inherited checks, not 2,141 entirely new cases.

## What the tests actually execute

WrapPanel and parent layout algorithms are production code. Layout assertions use
controlled-size test children; property tests execute extracted production branches.
Win32, rendering, fonts and some host functions use portable test doubles. Native
XmlLite is not executed: ElementTree validates the XML and the property/factory checks
exercise the new registration paths separately. A screenshot/native-font comparison
has not been performed.

The shared icon is appended, so existing BuiltInAt numeric positions are preserved.
The master gallery now has 43 pages. Each of the three new cases has its own real
Splitter and finite-width ScrollViewer. The three initial item counts are 8, 12 and 8.
Disk layout and embedded encrypted ZIP layout have identical bytes; every packaged
resource entry was decrypted and checked against its source. No external image/font
files were added for WrapPanel.

## Native validation still required

Windows SDK/MSBuild compilation/linking and native GUI execution have not been run.
In VS2022, open LumaSln.sln from a fresh directory, Clean and Rebuild Release | x64.
Check Layout & containers → WrapPanel. Drag and double-click each divider, resize the
Window, check vertical scrolling, keyboard navigation and the retained input value.
Verify readable clipping and gaps on the actual display scaling used by the application.

The original /MT, /GS-, /sdl- and executable /NXCOMPAT:NO configurations are unchanged.
