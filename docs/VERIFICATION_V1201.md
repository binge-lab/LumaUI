# v1.20.1 verification

These results were obtained from the delivered source tree. They are not Windows SDK/MSBuild or real Windows GUI certification. Compilation uses Clang C++17 with portable test SDK declarations. OS, DirectWrite metrics, clipboard and drawing hosts are simulated.

## Executed tests

| Suite | Result | Notes |
|---|---|---|
| MenuPlacementRegression | 28,833 assertions passed | Includes deterministic geometry sweeps; this is an assertion count, not 28,833 distinct features. ASan/UBSan enabled. |
| TextEditingRegression | 394 assertions passed | Real TextBox, PopupMenu, PopupMenuView and extracted production Window layout/input/focus/popup lifecycle; ASan/UBSan enabled. |
| PopoverLayoutRegression | 1,116 assertions passed | Ordinary/confirmation popovers and parent layout regressions; ASan/UBSan enabled. |
| TabHeaderRegression | 260 assertions passed | Real TabItem/TabControl methods with host doubles. |
| InteractionRegression | 378 assertions passed | Splitter, cursor and navigation regression. |
| ListViewRegression | 2,894 assertions passed | Source/model/input/scroll regression. |
| TextBlockRegression | 1,092 assertions passed | Alert and parent layout behavior. |
| MaskedInputRegression | 3,225 model + 242 editor assertions passed | Fixed mask and ghost value isolation. |
| InputFormatRegression/run.py | 361 table + 4,356 generated oracle cases passed | Rerun separately to completion after an earlier aggregate command hit its execution time limit. |
| InputFormatRegression/run_editor.py | 70 demo + 133 editor cases passed | Existing format editing paths. |
| ControlSplitRegression | 22 public headers + 27 source files passed syntax checks | Includes the separate menu classes. |
| MenuPlacementDemo.cpp | Standalone syntax check passed | Portable declarations; does not validate RC/MSBuild or a graphical screenshot. |
| validate_v1201.py | 1,580 checks passed | Project items, Release settings, XAML, resource IDs, ZIP decoding and encrypted/disk layout identity. |

## Placement coverage

The placement suite exercises the actual presenter and extracted production Window::LayoutContent, ShowPopup, input hit testing, left/right outside clicks and keyboard routing. It does not replace these functions with a new geometric model. Platform GetClientRect, screen/client conversion and simulated dpi values are test doubles.

Covered: four quadrants, exact fit and fractional boundary crossings, 96/120/144/192 DPI host parameters, negative monitor-origin parameters, mouse point vs editor bounds, caret menu anchoring, preservation of selection/focus, repeated layout, resize then restore, nested left-opening columns, holes in a union rectangle, submenu clicks in the actual displayed column, tall-menu wheel and key access, empty/tiny viewports and depth limits. A stationary synthetic mouse re-hit after a keyboard-open does not steal keyboard navigation; actual pointer movement resumes hover handling.

Commands:

```text
python Tests/MenuPlacementRegression/run.py --sanitize
python Tests/TextEditingRegression/run.py --sanitize
python Tests/PopoverLayoutRegression/run.py --sanitize
python Tests/ControlSplitRegression/run.py
python Tests/validate_v1201.py
```

All test executables/temporary objects are outside the release archive. The archive contains sources and the reproducible test scripts, not a prebuilt Windows executable.

## Remaining real-environment acceptance

Build Debug/Release × Win32/x64 with VS2022. Manually verify four-corner placement, custom/native caption modes, real 125%/150%/200% DPI monitors, nested menus opened left, window resize while the menu is open, and right-click/Shift+F10 with an existing text selection. Check text clipping/font metrics, OS cursor appearance, real clipboard, native notifications/tray and real input methods. No claim is made that these Windows-only checks have already run.
