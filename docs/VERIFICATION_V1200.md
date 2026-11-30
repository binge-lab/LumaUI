# v1.20.0 verification report

Baseline: LumaSln v1.19.9. Verified on the Linux tooling host on 2026-10-13.

## Executed checks

| Check | Result | Actual scope |
|---|---:|---|
| New TextEditingRegression | 394 assertions passed | Production TextBox, MaskedInput, InputFormatValidator, ListView, Control and PopupMenu/MenuBar, plus extracted production Window input/focus/popup methods; OS/layout doubles |
| Same new suite with AddressSanitizer + UndefinedBehaviorSanitizer | 394 assertions passed; no reported sanitizer error | Separate instrumented build; this is the same set, not an additional 394 distinct checks |
| Existing mask-model tests | 3,225 assertions passed | Production MaskedInput/InputFormatValidator model |
| Existing masked TextBox editor tests | 242 assertions passed | Production editor and test glyph-render capture; OS/render doubles |
| Existing format TextBox editor tests | 133 assertions passed | Production editor; OS/render doubles |
| Existing format Demo fixtures | 70 scenarios passed | 35 built-in formats/configurations, valid and invalid; custom business validator excluded from fixture generation |
| Tests/validate_v1200.py | 1,527 checks passed | Source/configuration/XAML/resource integrity; 4 projects, 39 root gallery pages |
| New InputEditingDemo.cpp | Syntax check passed | C++17 with portable test SDK declarations |

There are 4,064 distinct behavior/model assertions or fixture scenarios in the executed sets above. Static package checks are reported separately. These counts do not mean 4,064 real Win32 messages or real GUI actions were executed.

## Coverage of the new suite

The new tests cover edit-key aliases; ordinary undo/redo and 64-step bound; read-only, password and disabled policies; preview-before-accelerator ordering; word/line/document operations; CRLF and UTF-16 surrogate boundaries; masked value and structural-fragment clipboard round trips; ghost-data isolation; atomic invalid paste; IME pre-edit versus committed text; real PopupMenu enabled states, mnemonic/keyboard dispatch, custom opening/cancellation/commands; retained editor focus; Modal editors; and the refusal of a self-destructive nested popup replacement.

The test clipboard injects missing owner, busy clipboard, failed allocation/locking/EmptyClipboard/SetClipboardData, and unterminated external payloads. It is a model, not the Windows clipboard service. The current-thread active HWND is a synthetic value in these tests.

## Execution notes

- Normal and ASan/UBSan suites were built separately. During development, unchanged production object files were reused within the same configuration; every changed source was recompiled. Normal and instrumented objects were not mixed.
- The existing 242 masked-editor and 133+70 format-editor tests were linked against the verified normal production objects, the actual new PopupMenu/Window test harness and a glyph-capturing host where required. Their test source/fixtures are unchanged; this avoids treating the old simplified menu stub as a real-menu test.
- The shipped TextEditingRegression runner intentionally recompiles all source units each run; the local development mtime cache script is not included in the source archive.
- The complete historical Tab, Splitter, ListView, TextBlock and Popover suites were not all rerun for this release. The new tests compile and exercise some of those shared paths, but do not replace their full historical suites.

## Resource and build consistency

- Disk MainWindow.xaml equals Resources/MainPackageInput/MainWindow.xaml and the decoded MainWindow.xaml inside Resources/MainWindowPackage.zip.
- Embedded root layout remains ZipCrypto-encrypted STORE ZIP, using the existing LumaDemo#2026 demo password; wrong-password rejection and entry CRC are checked.
- RCDATA IDs 201/202/203 and RC project compilation remain present.
- InputEditingDemo.cpp/.h are included in VCXPROJ and Filters; all referenced source items exist.
- Release /MT, /GS-, /sdl- and executable /NXCOMPAT:NO remain set; Debug policy is unchanged.
- Production changes add no STL/template dependency or independent Win32 timer.

## Not executed / limits

No Windows SDK/MSBuild compilation or link, real RC.exe run, real Direct2D presentation, Windows clipboard contention, actual IME host, negative-coordinate multi-monitor context menu, mouse capture GUI session or Windows accessibility test was executed.

This package is source plus reproducible portable tests, not a Windows binary-certified release. Use a clean output directory and rebuild the full Release | x64 solution in VS2022. Check read-only/password, selection retention, context-menu invocation, shortcuts conflicting with application accelerators, and masked fragments on Windows.

Window owns one general popup slot. A TextBox inside that slot cannot open a second default context menu in this release; it refuses safely and retains keyboard editing. Main Window and ModalDialog editors are supported.
