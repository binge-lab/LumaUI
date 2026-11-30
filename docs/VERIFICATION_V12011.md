# LumaSln v1.20.11 — verification record

Date: 2026-10-19. Source base: supplied v1.20.10 archive.

## Tests actually run

| Suite | Final result | What this establishes |
|---|---|---|
| FloatPanelRegression --collapse-drawer --combo-layout | 7,709 assertions passed | Production panel/drawer/collapse logic, extracted real Window input/focus/layout, existing retained controls and measured ComboBox path |
| Same suite --sanitize | 7,709 assertions passed; no ASan/UBSan report | Portable memory/undefined-behavior check of the exercised paths |
| New CollapseDrawerRegression contribution | 259 assertions (included in 7,709 above) | Keys, accordion, content retention, Padding, header trigger regions, keyboard, reversible animation, hidden-body focus, close-popup-on-fold, four-edge drawers, mask hit cancellation, stacked/local focus and deferred restoration |
| NavigationRegression | 151 pull-reader checks + 729 behavior assertions passed | Existing Navigation model/parser subset, icon rail, popup and keyboard integration |
| TextEditingRegression | 394 assertions passed | Existing editor/menu/clipboard fault behavior with updated Window routing |
| InteractionRegression | 629 assertions passed | Actual Splitter, Tab, Cursor, gallery mapping with test OS/layout/TreeView |
| TabHeaderRegression | 260 assertions passed | Existing Tab header selection, static icon and interaction behavior |
| TextBlockRegression | 1,092 assertions passed | Existing Alert/layout/control callbacks under its test host |
| PopoverLayoutRegression | 1,116 assertions passed | Existing Popover/confirmation lifecycle and parent-layout behavior |
| ControlIconRegression --sanitize | 5,980 assertions passed; no ASan/UBSan report | Real catalog/Icon/Tab, current 60 control symbols, recorded SVG calls, new gallery symbol and unchanged static icon interaction |
| ControlSplitRegression | 30 public headers + 39 implementation units passed syntax check | Test-SDK C++ syntax; not a Windows SDK link |
| WindowsBuildRegression | Header, six production units and three negative controls passed | near/far macro collisions, local-shadow diagnostics, current FloatPanel/Drawer/Collapse/Window layer/menu files |
| validate_v12011.py | 2,077 invariants passed | Project entries and filters, Release CRT/security flags, XAML keys/extra elements, callbacks, gallery, one timer, decrypted resource consistency |

Do not sum the 259 or other printed nested counters again: they are already inside the
7,709 aggregate fixture. Different suites also overlap in behaviors; they are not a
count of independent end-user acceptance scenarios.

## Important fixes exercised in the new tests

- Folding a body removes it from focus/hit-test/automation enumeration while retaining
  its objects and values. An editor popup is dismissed by the existing posted generation
  message; focus then falls back to the nearest presented header instead of the hidden editor.
- Drawer animations reverse from current progress and maintain distinct IsOpen/IsPresented.
  Input is blocked during motion. Zero-duration operations that run inside popup callbacks
  defer focus completion until that popup has really closed.
- Local masks stay within placement target clipping; no target => no fullscreen fallback.
- Existing Fixed/Free/SnapEdges and 163 edge-auto-hide assertions continue to pass.
- Added control icons are appended after the shipped catalog so preceding registry indices
  do not shift. The current icon test manifest includes the previously added Badge entry.

## Commands

```
python Tests/FloatPanelRegression/run.py --collapse-drawer --combo-layout
python Tests/FloatPanelRegression/run.py --collapse-drawer --combo-layout --sanitize
python Tests/NavigationRegression/run.py
python Tests/TextEditingRegression/run.py
python Tests/InteractionRegression/run.py
python Tests/TabHeaderRegression/run.py
python Tests/TextBlockRegression/run.py
python Tests/PopoverLayoutRegression/run.py
python Tests/ControlIconRegression/run.py --sanitize
python Tests/ControlSplitRegression/run.py
python Tests/WindowsBuildRegression/run.py
python Tests/validate_v12011.py
```

Clang C++17 with MS extensions was used with the bundled test headers. Updated runners
explicitly link FloatPanelDrawer.cpp; this is not a dummy substitute for production code.
The bundled individual PASS lines are in Tests/results/v12011/pass-lines.txt.

## Resource and archive checks

All .vcxproj/.filters/XAML files parse, referenced source files exist and Release settings
are unchanged. MainWindow.xaml equals Resources/MainPackageInput/MainWindow.xaml and the
password-decrypted MainWindow.xaml in Resources/MainWindowPackage.zip byte for byte.
The embedded archive remains encrypted STORE + ZipCrypto with the existing demo password;
no unrequested compression/encryption dependency was introduced. Root gallery has 42 pages;
Window.FloatPanels has the original five panels and three closed-by-default drawers.
Final archive CRC and external SHA-256 are checked by the packaging step.

## Not performed / limits

- No genuine Windows SDK/MSBuild compile/link or executable is delivered. In particular,
  the entire Window WndProc and full XmlLite Demo loader are not executed by portable hosts.
- No native Direct2D/DirectWrite rasterization, screenshot comparison, GPU/DPI visual test,
  physical clipboard/IME session or screen-reader acceptance was run.
- The XAML integration checker parses actual XML structurally and validates names/keys;
  it is not a claim to have launched the embedded Demo in Windows.
- No fixed-time performance, FPS or scalability benchmark is claimed.
- clang-format was not available in this environment; new implementation bodies are expanded
  and the existing .clang-format is retained, but a fresh formatter-idempotence run is not claimed.

Recommended native acceptance: clean new directory, open root LumaSln.sln, Rebuild
Release|x64 (and Debug/Win32 where supported); test Collapse retained fields/keyboard,
four drawer edges, Esc, mask, local attachment, second drawer, form validation and old
floating toolbars. Recompile .rc so the EXE does not keep its previous embedded layout.
