# LumaSln v1.20.4 verification

Baseline archive: LumaSln_v1203_2026_10_15.zip.
Baseline SHA-256: f2c63b4898830716065283cfc251d10ab5b40778aba0f40a6c9cfd34992b0a45.

## Executed successfully

| Command/check | Observed result |
|---|---|
| `python Tests/ControlIconRegression/run.py` | 5,494 assertions passed. Compiles real Icon, catalog and Tab implementations with simulated base/window host and SVG draw-call recorder. |
| `python Tests/ControlIconRegression/run.py --sanitize` | The same 5,494 assertions passed with AddressSanitizer/UndefinedBehaviorSanitizer; no sanitizer diagnostics. This is the same suite, not a second set of distinct test cases. |
| `python Tests/InteractionRegression/run.py` | 607 assertions passed: Splitter/cursor/Tab, actual GalleryNavigation and real icon registry; OS/layout/TreeView rendering are mocked. |
| `python Tests/TabHeaderRegression/run.py` | 260 existing Tab header assertions passed with host/render mocks. |
| `python Tests/ControlSplitRegression/run.py` | 24 public headers and 29 existing implementation units passed independent C++17 syntax checks using test SDK declarations. |
| `python Tests/NavigationRegression/run.py` | 138 XAML-model/parser/property assertions plus 729 Navigation/model/layout/popup/keyboard assertions passed; simulated OS/renderer/pull-reader. |
| `python Tests/MenuPlacementRegression/run.py` | 28,833 existing menu placement/Window layout/input/focus assertions passed with simulated OS/renderer. |
| `python Tests/validate_v1204.py` | 2,311 source/config/XAML/resource checks passed across four VS projects; all 40 root and 100 total TabItem icons resolve; encrypted layout equals disk. |
| SVG visual check | All 56 new paths rasterized with CairoSVG at 48px and 16px and inspected as one contact sheet. This checks SVG artwork, not native Direct2D screenshots. |

The large assertion counts include loops across colors, placements and coordinate combinations. They are not counts of unique end-to-end Windows scenarios.

## Compatibility checks

The original 57 icon names and enumeration order are retained; the 56 new definitions are appended. Tree leaf icons exactly mirror each TabItem's configured value. Runtime explicit overrides, fallback for a future page, rename/Rebuild, grouping and bidirectional selection were exercised.

TabControl.cpp, TabItem.cpp, TreeView.cpp, Cursor.cpp, Navigation.cpp, TextBox.cpp and PopupMenuView.cpp are byte-for-byte unchanged from the baseline. Hash comparisons are recorded in Tests/control_icons_v1204.json and checked by validate_v1204.py. This release adds glyphs and demo mapping, not a new pointer/selection/input mechanism.

New LumaUI/src/ControlIconCatalog.cpp is included in the project and filters. Release /MT, /GS-, /sdl- and application /NXCOMPAT:NO are checked and unchanged. RCDATA IDs 201/202/203 are unchanged. The encrypted MainWindowPackage.zip is regenerated with the existing password, CRC-checked, and tested against a wrong password.

## Not executed

No Windows SDK/MSBuild build or native Windows GUI run was performed. Real Direct2D/GPU output, Windows DPI transitions, and actual user input still require native acceptance. No GUI screenshot or performance measurement is claimed.

Recommended native acceptance: Clean/Rebuild Release x64; confirm icons in all seven tree categories and all 40 gallery pages; click tree rows and Tab text to check selection synchronization; hover/click header artwork to confirm its inert Arrow behavior; test close/menu/overflow/Add separately; inspect the Icons page under light and dark themes. Four-source layout loading remains the existing implementation; byte equality was checked rather than executing all four sources under Windows.
