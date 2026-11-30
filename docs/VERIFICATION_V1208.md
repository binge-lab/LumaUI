# LumaSln v1.20.8 verification — 2026-10-18

## Baseline and completed edits

Built from the actual user upload `LumaSln_v1207_2026_10_18(1).zip`, SHA-256:
`2bc624d6db71b043e29515de738396fbcd0df6949f158f221b1d946beed8134c`.

Completed source areas: TextBlock paragraph/Divider, passive target Badge and its Window
ownership, target-constrained FloatPanel, Transfer, split Button, XAML/property routing,
gallery icons/navigation, Demo event handlers, VCXPROJ/filters and encrypted RCDATA layout.

No native `.lib` or `.exe` is included. This package has not been compiled or run
with Windows SDK/MSBuild/VS2022 or a real Windows GUI.

## Executed checks

| Command / fixture | Actual result | Boundaries |
|---|---|---|
| `python -S Tests/FloatPanelRegression/run.py --extensions --ubsan` | **1,128 assertions passed**, including **673 new component assertions** and the previous **455 FloatPanel assertions** | Real new control sources, extracted real UIElement/Window methods, real clipboard helper; OS, graphics and text measurement doubles |
| Transfer XAML subset (included in the 673 above) | **30 assertions passed** | Production parser block with deterministic pull-reader; not native XmlLite |
| `Tests/TextBlockRegression/run.py` | **1,092 assertions passed** | Existing Alert, closing/layout and input behavior; mocked OS/text/drawing |
| `Tests/PopoverLayoutRegression/run.py` | **1,116 assertions passed** | Existing Popconfirm and parent layout; mocked OS/text/drawing |
| `Tests/NavigationRegression/run.py` | **729 assertions passed** | Includes 151 XAML-model/parser/property assertions; no native window |
| `Tests/TextEditingRegression/run.py` | **394 assertions passed** | Actual editor/menu routing and clipboard fault model |
| `Tests/TextEditingRegression/run.py --placement` | **28,833 assertions passed** | Geometric placement/host input cases, not screenshots or Windows tests |
| `Tests/ControlSplitRegression/run.py` | **28 public standalone headers + 37 real implementation units passed syntax checks** | Linux clang C++17 with test SDK declarations |
| `Tests/WindowsBuildRegression/run.py` | **7 named checks passed** | Header/macros, active near/far/shadow negative controls, production FloatPanel/WindowFloatPanels/PopupMenuView |
| `Tests/validate_v1208.py` | **1,388 checks passed** | Paths, source/project membership, Release settings, XML, attachment names, callback wiring, layout ZIP/password/inventory |

Counts inside a fixture are subsets, not additional independent totals. The 673 new
assertions include the 30 transfer-parser assertions. The old 455 FloatPanel
assertions already include 163 auto-hide assertions.

The extension fixture also compiles `ComponentUpgradeDemo.cpp`, not only core
controls. Dedicated interaction assertions check a genuine ListView mouse-up
callback and Space handling for transfer checks, split-region cross-release
cancellation, clipboard fault ownership, complete-copy data, Badge protrusion and
passive hit behavior, target deletion/rebinding, inactive-page suppression and
drag clamping inside the target.

## Sanitizers

The complete 1,128-assertion extension fixture successfully ran with
`-fsanitize=undefined -fno-sanitize-recover=all`.

An AddressSanitizer + UBSan binary was built, but ASan could not initialize its
shadow mapping in this environment and did **not** enter the test main function.
The process hard virtual-address-space limit is 4 TB; ASan attempted approximately
15 TB of shadow mapping. Therefore no ASan pass is claimed for this release.
The fixture retains `--sanitize` for an environment that can reserve the mapping.

## Mock fixture maintenance

The older text-editing/menu and Navigation fixtures needed explicit no-op
ArrangeBadges and a minimal name-lookup host because they do not contain a Badge
collection. Badge and attachment behavior is tested separately by the extension
fixture with the actual Badge/WindowBadges implementation. This is test-host
scaffolding, not production suppression.

Production text flow uses DirectWrite measurement and hit-test metrics. Portable
paragraph tests exercise the detached fallback and layout invariants; they do not
prove exact native glyph metrics, emoji shaping or DPI pixel output.

## Static/build configuration and resources

- Root LumaSln.sln retains LumaDemo and all existing project references.
- Every new `.cpp`/`.h` is included in the corresponding project and filters.
- Four Debug/Release x Win32/x64 configurations retained.
- Release static CRT /MT, /GS-, /sdl- and executable /NXCOMPAT:NO retained.
- Exactly one framework SetTimer call remains: the existing Application Master Timer.
- Windows near/far macro names are neither reused for local variables nor undefined.
- No project-owned std:: or template declarations added.
- Main gallery now has 42 pages; Transfer/Badge added with shared icons.
- Five Window.FloatPanels exist, including the editor-attached toolbar.
- Window.Badges references existing named controls, with no self-attachment.
- Original MainWindow.xaml equals Resources/MainPackageInput/MainWindow.xaml.
- Encrypted MainWindowPackage.zip is STORE/ZipCrypto, password LumaDemo#2026,
  and all decrypted entries match their input bytes exactly.
- Existing RCDATA IDs 201, 202 and 203 retained.

## Required native acceptance

After extracting to a new directory: open the root solution, Clean Solution,
Rebuild Solution, Release | x64. Check actual MSVC diagnostics before running.

On Windows, inspect parent width/padding with real text wrapping; expand and
copy the full original paragraph; mouse/keyboard split Button actions; Transfer
search/paging/checking/moving; badges at target corners under scroll/clipping;
attached toolbar movement, page switches and editor commands. This is the
native acceptance work not performed by the Linux fixtures above.

## Artifacts

The full distribution ZIP contains source, project/resource files, Tools, Tests
and documentation, but not temporary objects, test executables, Python caches,
machine-specific paths or system font files. The adjacent SHA-256 file identifies
the actual generated archive.
