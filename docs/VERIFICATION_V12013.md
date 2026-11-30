# v1.20.13 WrapPanel dense layout — verification record

Baseline: `LumaSln_v12012_2026_10_21.zip`. This release changes WrapPanel placement
semantics from row flow to masonry/dense packing. No native Windows build is claimed.

## Executed checks on this revision

| Check | Result |
|---|---|
| `python Tests/WrapPanelRegression/run.py` | PASS: 10,517 layout assertions + 50 production property/factory checks |
| Same runner with `--sanitize` | PASS: AddressSanitizer + UndefinedBehaviorSanitizer, same checks |
| Runner with `--baseline-archive <v12012.zip>` | Expected failure: old WrapPanel header/source fails compact-height assertion (`94` instead of old `151` DIP) |
| `python Tests/PopoverLayoutRegression/run.py` | PASS: 1,116 existing parent-layout / Popover assertions |
| `python Tests/InteractionRegression/run.py` | PASS: 640 existing Splitter / Tab / cursor / navigation assertions |
| `python Tests/ControlIconRegression/run.py` | PASS: 6,114 existing control-icon assertions |
| `python Tests/ControlSplitRegression/run.py` | PASS: 31 standalone public headers, 40 real translation units with test SDK declarations |
| WrapPanel.cpp with `-Wshadow -Werror` and empty `near/far/NEAR/FAR` macros | PASS: final header and implementation compile in the portable syntax check |
| `python Tests/validate_v12013.py` | PASS: 2,162 project/source/XML/encrypted-resource invariants |
| Runtime-change audit | Only WrapPanel implementation/header plus version branding changed; solution/project/filter files unchanged, no removed files |

Logs are included under `Tests/results/v12013/`. `negative_control.log` intentionally
contains an assertion failure: it is the test against the old v1.20.12 implementation,
not a failure in the delivered revision. `source_changes.json` records the baseline hash
and changed-file inventory before final report generation.

## Important behavioral coverage

- Equal-width shortest-column placement, including 1,000 measured children.
- Equal-height shorter items backfilling holes skipped by earlier longer items.
- Mixed-size rectangles backfilling bounded cavities below a spanning wide item.
- Height as well as width is checked: too-tall items cannot enter a shallow cavity.
- 96 deterministic random inputs compared with independent exhaustive integer-coordinate
  top-left placement. The reference does not call the runtime packing helper.
- Pairwise spacing and non-overlap under 21 widths; positive fractional metrics.
- Vertical transposition, zero-area / oversized children, empty panel, negative/nonfinite
  optional properties, explicit child sizes/alignment, nested Padding and Margin.
- DesiredSize uses actual bottom/right extents; ScrollViewer offsets reconcile and Grid
  Auto rows follow the dense content instead of a former row maximum.
- Position-only Arrange reuses cached geometry without remeasuring children.
- Resize and add/remove preserve retained instances and per-item test state.
- Disk XAML, packaged input XAML and decrypted embedded MainWindow.xaml match byte-for-byte.
  The ZIP entry inventory, STORE compression, encryption and CRCs are checked.

## Limits of these checks

WrapPanel and the relevant parent layout methods are real production code. Controlled
intrinsic/text-wrap metrics replace native DirectWrite, and OS, rendering and parts of
the host are test doubles. Property tests execute extracted production branches; XML is
read with ElementTree, not a real XmlLite reader. These tests do not validate native
font pixels, compositor behavior, Windows accessibility, or MSVC ABI/link behavior.

No Windows SDK/MSBuild whole-solution compilation/linking or native Windows GUI session
was executed. No performance guarantee is inferred from assertion counts. Mixed-size
dense packing is more expensive than a simple linear row layout and is not virtualized.

## Native acceptance

Open the full solution in a new directory. Clean Solution, then Rebuild Solution with
Release | x64; build resources as well as C++. Existing /MT, /GS-, /sdl- and executable
/NXCOMPAT:NO configuration is unchanged.

Visit Layout & containers -> WrapPanel. Resize each Splitter and the Window. Verify that
shorter cards receive following cards immediately, smaller buttons backfill old gaps,
and mixed-size controls remain non-overlapping. Type into the third example's TextBox,
check its CheckBox and resize again: values and control instances must remain intact.
