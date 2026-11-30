# LumaSln v1.20.15

## v1.20.15 Windows RPC macro build fix — 2026-10-23

- Renamed both floating-panel stack snapshot buffers from `small` to `stackSnapshot`.
  Windows SDK `rpcndr.h` defines `small` as `char`; the old identifier broke MSVC parsing.
- No `#undef`, compiler-warning suppression, allocation-policy or interaction changes.
- Added the RPC macro to the portable Windows fixture and now syntax-check
  `WindowFloatPresentations.cpp` in addition to the previously covered units.
- `Tests/WindowsBuildRegression/run.py --small-baseline-zip <v12014.zip>` checks that
  the original two translation units fail for this macro while the fixed ones compile.
- See `docs/BUILD_FIX_V12015.md` and `Tests/Reports/v12015/VERIFICATION.md` for scope.
  This package is not a claim of a Windows SDK/MSBuild build or native GUI test.


## v1.20.14 unified FloatPanel presentations — 2026-10-21

- Added Popover and Dialog modes to the existing FloatPanel host, not parallel public controls.
- Removed standalone Popover/PopoverPopup/ModalDialog sources, factories and Window modal APIs.
- Anchored Hover/Click/Focus/Manual presentations share pointer, popup and modal focus routing.
- Optional standard content supports confirm/KeepOpen/Pending, cancel/action and stale-token rejection.
- Reusable timed feedback, hover pause and countdown progress support composed Message/Notification examples.
- Demo adds Message, four-corner Notification, migrated Popover/confirmation and retained Dialog forms
  under FloatPanel. Three reusable slots per feedback position cap retained objects.
- Keep Fixed/Free/SnapEdges/AutoHide/Drawer and child layouts; distinguish AnchorTarget from PlacementTarget.
- Disk XAML and encrypted RCDATA layouts are synchronized; gallery has 41 pages.
- See docs/FLOAT_PRESENTATIONS_V12014.md and docs/VERIFICATION_V12014.md for breaking migrations and tests.
- Portable regressions do not replace Windows SDK/MSBuild linking or native GUI verification.

## v1.20.13 WrapPanel dense / masonry layout — 2026-10-21

- Replaced line-by-line placement with shortest-column masonry for equal-width items,
  and top-left free-rectangle backfilling for mixed sizes. Vertical mode transposes axes.
- Later small items may fill earlier gaps. Child objects, collection order, focus order
  and values are preserved; visual reading order is not guaranteed to match source order.
- Reuse packed coordinates for scroll-only Arrange. Spacing, Padding, child Margin,
  finite-width text measurement and the three live-resize Demo cases remain supported.
- Updated the visible and encrypted Demo layouts together. No additional runtime unit,
  timer, dependency or new XAML attribute is required.
- See `docs/WRAPPANEL_DENSE_V12013.md` and `docs/VERIFICATION_V12013.md`.
- Run `python Tests/WrapPanelRegression/run.py --sanitize` and `python Tests/validate_v12013.py`.
- Native Windows SDK/MSBuild linking and GUI verification have not been performed here.

## v1.20.12 WrapPanel flow layout — 2026-10-21

- Added `WrapPanel : Panel` in its own header/implementation. Horizontal wrap and vertical
  wrap preserve child order/state; each line advances by its largest cross-axis size.
- Support uniform `ItemWidth`/`ItemHeight` (Auto by default), two spacings and Padding.
  Item slots include Margin; explicit child dimensions/alignment still apply inside them.
- Added the WrapPanel gallery page with three independently resizable examples:
  equal width/unequal height, equal height/unequal width, and mixed sizes.
- Demo uses finite-width ScrollViewer viewports, three real Splitters, and a retained
  editor. Tree and Tab use the shared ControlWrapPanel icon.
- Updated XAML/property registration and embedded encrypted layout. No timer/dependency
  added; existing Release settings are unchanged.
- See `docs/WRAPPANEL_V12012.md` and `docs/VERIFICATION_V12012.md`.
- Run `python Tests/WrapPanelRegression/run.py --sanitize` and `python Tests/validate_v12012.py`.
- Portable tests do not replace Windows SDK/MSBuild linking or native GUI testing.

## v1.20.11 Collapse layouts and FloatPanel drawers — 2026-10-19

- `Collapse` / `CollapseItem` are retained content containers, not text-only rows. Use
  multiple expanded keys or Accordion, header/icon triggers, nested groups and extra actions.
- `FloatPanel Mode="Drawer"` slides from Left/Right/Top/Bottom. Window or local-target
  masks, close/Escape, focus return, a scrollable form and a second drawer are demonstrated.
- Existing Fixed/Free/SnapEdges/AutoHide behavior and Release policy are preserved.
- See `docs/COLLAPSE_DRAWER_V12011.md` and `docs/VERIFICATION_V12011.md`.
- Portable checks: `python Tests/FloatPanelRegression/run.py --collapse-drawer --combo-layout`
  (`--sanitize` adds ASan/UBSan); `python Tests/validate_v12011.py` checks project/resources.
- These checks do not replace Windows SDK/MSBuild linking or a native GUI run.

## v1.20.10 ComboBox edit viewport correction — 2026-10-19

- Fixed an initialization/layout bug: assigning editable Text before Arrange computed
  horizontal scrolling using a zero-width viewport and could leave the entire string
  outside the clip with only glyph overhang visible.
- Reconcile scroll after layout, clamp it to the measured text extent, and force zero
  when text fits or the viewport is empty. Layout correction does not restart blink,
  invalidate layout recursively, steal focus or insert another timer.
- Drawing, caret and pointer hit testing now share a finite text layout rectangle.
  Retain the one-pixel caret and existing real focus/hover cleanup from v1.20.9.
- Add a nonzero-metrics regression and an optional v1.20.9 negative control. The old
  fixture used a null text factory and never exercised this measured branch.
- Regenerated the embedded encrypted MainWindow.xaml with v1.20.10 branding.
- See docs/COMBOBOX_EDIT_VIEWPORT_V12010.md and Tests/ComboBoxEditRegression/README.md.
- Windows SDK/MSBuild linking and native GUI pixel validation have not been run here.

## v1.20.9 component polish — 2026-10-18

- Removed Transfer, its public data types, parser, properties, gallery and icon entry.
  Compose ListView + Button + layout in application code when a transfer workflow is needed.
- Badge adds Mode=Ribbon with folded-corner decoration, corner alignment, offset,
  ribbon height/inset/overhang and existing target/clip/input pass-through semantics.
- ComboBox now draws its caret as a pixel-aligned filled rectangle inside the edit
  viewport. Empty text does not draw a glyph and the shell back is painted only once.
  Focus and caret blink use existing Window/master-timer paths. Popup cleanup clears
  stale hover flags; click on an unfocusable page clears actual keyboard focus.
- TextBlock paragraph actions use blue More / Up and Copy / Check icons; no focus
  border, but Tab/keyboard activation remains available. Text values are unchanged.
- Button auto width uses cached DirectWrite text metrics (including CJK); fallback
  metrics are limited to detached/test hosts. Default focus border is inset so an
  enclosing FloatPanel cannot clip the ring. Toolbar examples omit per-button Width.
- ProgressBar adds Circle/Dashboard and Steps for all three shapes. Value changes
  animate up/down and re-target from the displayed value; hidden animation clients
  advance without requesting paint. Duration zero or AnimationEnabled=false snaps.
- The existing master-client loop does not skip a neighbor when a completed client
  unregisters itself. No new HWND, timer, dependency or project template was added.
- New independent ProgressBarDemo, six live shapes, decrease/increase/0/50/100 and
  animation toggle. Embedded encrypted XAML is regenerated. See docs/COMPONENT_POLISH_V1209.md.
- Current checks: Tests/validate_v1209.py and Tests/FloatPanelRegression/run.py --extensions --ubsan.
  This source package has not been built using Windows SDK/MSBuild or run on Windows.

## v1.20.8 component upgrade — 2026-10-18

- TextBlock keeps Text/Alert and adds wrapped paragraph ellipsis, expand/collapse,
  trailing full-text clipboard action, and horizontal/vertical Divider mode.
- Transfer is a two-list selector with stable keys, checked state separate from
  target membership, search, disabled records, pagination and one-way removal.
- Badge is a Window-owned passive adornment painted after its attached target.
  Count/dot/text/overflow, corner placement, offset and status colors are supported.
- FloatPanel can name a placement target; fixed/free/snapping/auto-hide geometry
  is restricted to the target's bounds, with ancestor viewport clipping. Missing/inactive targets
  suppress the panel instead of falling back to the Window.
- Button offers independent main/secondary split regions and click callbacks.
- The multiline editor demo hosts Select all / Copy / Clear / Send actions in an
  attached floating toolbar. Sending is a local demo callback, not a network call.
- Added ComponentUpgradeDemo and refreshed all encrypted embedded layout bytes.
- See docs/COMPONENT_UPGRADE_V1208.md, docs/VERIFICATION_V1208.md and
  Tests/validate_v1208.py. This source package has not been built with Windows SDK/MSBuild.

## v1.20.7 Windows compile hotfix — 2026-10-18

- Renamed FloatPanel auto-hide `near` parameters/locals to `pointerNearPanel`.
  Windows SDK minwindef.h defines `near` as an empty macro; the old identifier
  produced invalid declarations, conditions and argument lists after preprocessing.
- Removed six unused outer palette locals from PopupMenuView::OnRender. The existing
  per-level palette calculations remain unchanged; no shadow-warning suppression.
- Portable Windows.h now mirrors the legacy near/far/NEAR/FAR macro namespace.
  Updated floating-point test helpers and one drag-limit test variable accordingly.
- Added Tests/WindowsBuildRegression/run.py with active negative controls and strict
  shadow checks. This is not Windows SDK/MSBuild compilation or GUI validation.
- Preserved FloatPanel auto-hide behavior, project references and all Release flags.
  Historical source/resource checks: Tests/validate_v1207.py.
- See docs/BUILD_FIX_V1207.md and docs/VERIFICATION_V1207.md.

## v1.20.6 edge auto-hide — 2026-10-16

- FloatPanel SnapEdges can opt into AutoHide. On pointer leave it retracts to a themed edge strip; approaching the strip restores the retained panel without a click.
- Added leave/reveal delays, edge-line thickness and color, proximity distance and a short edge-directed clipping transition. The existing Window Master Timer supplies all ticks; no new timer, hook or HWND.
- Full child layout/Position/Bounds are retained. Hidden panels draw only the strip, do not consume input in the old body rectangle, and are excluded from focus/access-key/automation-root traversal.
- Mouse capture, drag, keyboard focus, associated popup menus, modal UI, move/resize and hidden/minimized hosts are protected. Clicking an unfocusable page background releases auto-hide panel editing focus.
- Fixed and Free behavior remains unchanged. AutoHide defaults off in the control and is explicitly enabled in the Demo snapping Navigation and the mixed toolbar when switched to SnapEdges.
- Demo adds left/right/bottom presets, Auto-hide on, Pin open, Restore navigation and a state display. Embedded encrypted layout is synchronized.
- See docs/FLOAT_PANEL_AUTOHIDE_V1206.md, docs/VERIFICATION_V1206.md and Tests/validate_v1206.py.


## v1.20.5 FloatPanel — 2026-10-16

- Removed the dedicated FloatButton implementation and XAML type; FloatPanel is now a public Panel-derived container for ordinary Button, Navigation and mixed visual content.
- Added Fixed, SnapEdges and Free modes, with configurable left/right/bottom default snap edges, a dedicated drag handle, shared capture cursor, cancel/commit semantics and client-content bounds.
- Window owns an independent persistent floating layer, separate from the transient PopupMenu/Popover slot. Floating editors and collapsed Navigation still open their normal menus.
- Added Window.FloatPanels XAML collection, AddFloatPanel C++ ownership API, focus/name/diagnostics/UIA integration and open/position callbacks.
- The FloatPanel gallery page demonstrates action Buttons, a snapping Navigation rail and a free mixed toolbar; the global Plus is an ordinary Button in a transparent fixed panel.
- Regenerated encrypted embedded layout ZIP. Release settings and the single Application Master Timer are unchanged.
- See docs/FLOAT_PANEL_V1205.md, docs/VERIFICATION_V1205.md and Tests/FloatPanelRegression/README.md.

## Readable source baseline

This feature release builds on v1.20.4 Readable, not the earlier compact-code archive.
The existing .clang-format policy and optional Tools/FormatSources.py are retained.
Historical SOURCE_READABILITY_20261015.md fingerprints describe the formatting-only
v1.20.4 snapshot; they are not intended to match the later feature revisions.
Current invariants are in Tests/validate_v1208.py.

## v1.20.4 control gallery icons

- Added 56 original 24x24 semantic SVG symbols to the existing Icon registry. The 57 original icon indices and names remain unchanged.
- All 40 root gallery pages have distinct control symbols; the tree copies each page's IconName, so explicit overrides and both surfaces stay in sync.
- All 100 XAML TabItem headers now have icons. Dynamic Add pages use ControlTabItem; no-icon future gallery pages use a semantic default or ControlPage fallback.
- Category headings use meaningful symbols instead of identical Folder icons. The Icons page previews the 40 gallery symbols.
- Left header icons remain decorative: no standalone Hover/Pressed/Focus, click, double-click or menu action. Existing text, menu, close and overflow interactions are unchanged.
- Resource-backed and disk-backed layouts are byte-identical after packaging. Add the new ControlIconCatalog.cpp project item when integrating manually.
- See docs/CONTROL_GALLERY_ICONS_V1204.md and Tests/ControlIconRegression/README.md. Portable tests are not a Windows/MSVC build.


## v1.20.3 collapsed Navigation

- Collapsed side navigation now draws only first-level icons: no text/extra labels, group headings, separators or inline descendants. Missing icons use shared Menu/File glyphs.
- Added canonical Collapsed/SetCollapsed with InlineCollapsed as an alias. Inline and Vertical share the compact rail; Horizontal ignores the preference until returning to a side mode.
- A collapsed rail and its nested flyouts always open on hover, even if the expanded trigger is Click. The configured trigger, expanded width, selection and inline open state are preserved.
- Root hover switching, disabled items, leaf tooltips, popup-boundary flipping, static-pointer/keyboard separation and actual pointer re-entry have regression coverage. Clicking an already-hover-open root keeps the menu open.
- Navigation Demo now starts at Collapsed sidebar with a real collapsed icon rail, explicit Expand/Collapse button, state text and a three-level menu. The encrypted root-layout ZIP is regenerated.
- See docs/NAVIGATION_COLLAPSED_V1203.md and docs/VERIFICATION_V1203.md. Tests use a simulated OS/renderer; no Windows SDK/MSBuild or real GUI certification.


## v1.20.2 Navigation

- Added Navigation and NavigationItem as independent public classes/files. Items are keyed data, not individual HWNDs or UIElements.
- Horizontal, Vertical and Inline layouts, collapsible icon rail, sibling accordion, grouped/disabled/danger items, SVG icons, extra labels, single/multiple selection and retained inline open state.
- Horizontal overflow uses the shared PopupMenu; flyouts support leading-anchor alignment, local Light/Dark palettes, selected/danger/group presentation, hover/click trigger and bounded master-timer delays.
- Keyboard focus is separate from selection; one Tab stop, arrow/Home/End/Page keys, Enter/Space and shared ampersand access keys. Pointer activation requires a matching release and honors capture cancellation.
- Added Navigation XAML/property parsing and three Demo pages with six configured samples. The existing category TreeView remains; Navigation is a new gallery entry.
- The encrypted root-layout package is regenerated. Release options and the sole Application Master Timer are unchanged.
- See docs/NAVIGATION_V1202.md and docs/VERIFICATION_V1202.md; portable tests are not Windows SDK/MSBuild or real GUI certification.


## v1.20.1 menu anchor placement

- Cursor menus now flip up/left before clamping. When the opposite side fits, bottom/right edges align with the cursor, not the editor or client edge.
- Root placement uses only the root menu's size. Submenus are positioned independently, flip left at the right edge, and stay in the client content viewport.
- Oversized menu columns clip and scroll with wheel and keyboard; hit testing follows the visible rows. Empty column-union gaps are outside-click areas.
- Popup content can resolve its own bounds without the owner's legacy fallback overwriting them; normal control-anchored popup placement is preserved.
- MenuBar, PopupMenu and private PopupMenuView implementations are now in their own files. Menu / edge placement demonstrates bottom/right editors, submenus and tall menus.
- See docs/MENU_PLACEMENT_V1201.md and docs/VERIFICATION_V1201.md. Portable tests are not Windows SDK/MSBuild or real GUI certification.

## v1.20.0 text editing and default context menu

- TextBox unifies Ctrl+A/C/X/V, undo/redo, legacy Insert shortcuts and the default context menu through one command dispatcher.
- Ordinary, numeric and masked editors now share bounded 64-step undo/redo. Word deletion/navigation, logical-line/document selection and UTF-16 surrogate-safe boundaries are included.
- The default themed PopupMenu contains Undo, Redo, Cut, Copy, Paste, Delete and Select all; mouse and keyboard context-menu invocation preserve editing focus and the existing selection.
- Local editing shortcuts precede Window accelerators. Read-only, password, disabled, clipboard and mask policies are checked both on opening and command invocation.
- Added ContextMenuEnabled and customizable opening/command callbacks. Input / Editing demonstrates default, extended, read-only, password, masked and disabled menus.
- Window and Modal editors are supported. A TextBox already owned by the single general popup slot deliberately refuses a second popup to avoid destroying itself; keyboard editing remains available.
- See docs/TEXT_EDITING_CONTEXT_MENU_V1200.md and docs/VERIFICATION_V1200.md. Portable tests are not Windows SDK/MSBuild or real GUI certification.

## v1.19.9 example ghost hints

- Empty mask cells draw faint example glyphs rather than underscores. Separators and cell positions remain fixed.
- Added TextBox MaskExample, MaskGhostOpacity (default 0.35), MaskDisplayText and MaskExampleApplied, including XAML/property support.
- Example text is presentation-only: data, validation, caret, selection, clipboard and undo remain isolated from hints.
- Partially entered variable-width IPv4/IPv6 groups leave unused trailing cells blank, so an entered 1 does not appear to be 100.
- Existing MaskedText()/MaskPromptChar retain reversible structural snapshots; they are no longer the visual presentation.
- Input / Masked demos and embedded encrypted layout are synchronized. See docs/MASK_GHOST_EXAMPLES_V1199.md.

## v1.19.8 — persistent masked input

TextBox now supports visible fixed-slot masks. Input > Masked starts with blank IPv4/SN templates.
Use `InputEditMode="ValidationOnly"` for the previous free-text-plus-validation behavior.
See `docs/MASKED_INPUT_V1198.md` for editing/value semantics and migration notes.

## v1.19.8 TextBox format input

- Existing TextBox integrates format validation; normal text/Number/Suggestions stay in the same control.
- InputFormat covers network addresses, contact fields, GUID/serial numbers, digit/decimal encodings, date/time/version, masks and custom validators.
- Atomic interactive filtering, non-destructive programmatic values, commit-time normalization, validation callbacks and submit gating.
- Input page now has Formats / Basic tabs; 36 format samples and valid/invalid/validate-all actions.
- See `docs/INPUT_FORMATS_V1197.md` in the solution root; no new timer or external validation dependency.


## v1.19.6 constrained text layouts and Popover confirmation

- TextBlock examples use a compact padded parent, short messages and auto-width children. Explicit element sizes constrain Measure before descendants are measured; wrapping therefore uses the same width as Arrange.
- StackPanel and Grid accept Padding. Grid remeasures children with their resolved column widths before calculating auto row heights. ScrollViewer adds HorizontalScrollEnabled=false for viewport-constrained wrapping while preserving the previous two-axis default.
- Popover keeps Normal mode and adds Confirm (Popconfirm presentation), title/description, real OK/Cancel buttons, custom labels/icon, cancellable opening, confirmation result Close/KeepOpen/Pending, and generation-checked asynchronous completion on the UI thread.
- The shared private PopoverPopup has its own header/source pair. Default popup content is width-aware, scrolls long messages, wraps long action labels into stacked actions, tries the opposite placement and stays in the Window client content area.
- Window popup dismissal is generation-tagged; old close messages cannot dismiss a replacement. Removed Popover owners are detached safely. Actual closed notifications are delivered once, after owner focus restoration.
- The existing Popover gallery page now contains normal/confirm examples and a one-second asynchronous simulation driven only by the existing Master Timer.
- See docs/TEXTBLOCK_LAYOUT_POPOVER_CONFIRM_V1196.md and Tests/PopoverLayoutRegression/README.md. Portable tests use OS/render substitutes and are not MSBuild/Windows GUI validation.

## v1.19.5 per-control sources and TextBlock Alert

- Moved all 20 public controls out of CommonControls.cpp into named header/source pairs. CommonControls.h and AdvancedControls.h are include-only compatibility surfaces; both old implementation/stub translation units are removed.
- Control-specific cursor/capture methods now live next to their owning controls. Cursor.cpp retains only shared Window routing. BreadcrumbEditor has a private header/source pair. FloatButton implementation now lives in FloatButton.cpp rather than Button.cpp.
- TextBlock keeps plain text as its default and adds Alert presentation: Info/Success/Warning/Error, title/description, optional named SVG icon, banner, outlined/filled variants, close button/text, disabled close, cancellable close and after-close callback, ActionText and a collection of real Button actions.
- Alert closing uses the existing master clock, absolute-time fade/collapse, hidden-animation invalidation suppression and ResetAlert; it never deletes its sender in input dispatch. Ordinary text is still non-decorated by default.
- XAML supports TextBlock.Actions with Button children and CommandId. C++ events use function pointers plus context, not templates or STL.
- The gallery adds a TextBlock page under Feedback, with 10 alert examples, action/close callbacks, restore/veto controls and synchronized encrypted embedded layout resources.
- See docs/CONTROL_SPLIT_TEXTBLOCK_ALERT_V1195.md for APIs, refactor mapping, close/ownership contracts and verification limitations.

## v1.19.4 unified ListView

- Retired the standalone ListBox class, public header, build entries and XAML element. There is no alias or second list renderer.
- ListView now provides an explicit `ListLayout="SingleColumn"` in List mode, sticky grouping, variable-height rows, custom rendering/marks, display-order dragging, incremental loading and item/group scrolling. The five original view modes remain.
- Natural-order fixed-height sources use implicit indices without per-item order/height buffers. Sorted/grouped views allocate compact indices only when required; group captions are interned and merge-sort scratch is temporary. Variable-height rows use a cached double-precision prefix array and binary lookup.
- ComboBox, TextBox Suggestions and Breadcrumb popups use the same ListView, preserving editable-owner focus, acceptance and multi-selection marks. Single-select ComboBox accepts on item release or Enter, not on highlight changes.
- The gallery now has one ListView page with nested view/sort, single-column/100,000-row and custom-row/load-more demos. The navigation tree reads the remaining 38 actual root page headers.
- See `docs/LISTVIEW_UNIFICATION_V1194.md` for breaking API changes, callback contracts, memory tradeoffs and verification instructions.

## v1.19.3 Splitter interaction and gallery navigation

- Cursor refresh never replays a captured drag. Splitter commits both adjacent pane extents before one layout; repeated positions and min/max-clamped deltas do not re-layout.
- Splitter uses the shared point-aware cursor pipeline (SizeWE / SizeNS, Hand for collapse controls), including capture cancellation and Lazy preview.
- Left Tab icons are static artwork: no independent hover/pressed/focus, no click/double-click selection and no menu action. The right dropdown arrow remains interactive.
- LumaDemo adds a left categorized TreeView populated from all 39 real gallery headers, with guarded two-way selection synchronization. The root tabs and quick appearance button remain available.
- A 44-DIP diagnostic strip keeps the existing red FPS overlay clear of navigation controls; no FPS background is added.
- Disk, ZIP and RCDATA layout sources use the same regenerated MainWindow.xaml. See `docs/SPLITTER_NAVIGATION_V1193.md`.

## v1.19.2 Tab headers and cursors

- Per-header HoverBackColor/HoverTextColor/HoverBorderColor and matching Pressed properties, with per-TabItem overrides.
- Independent icon/menu/close/previous/next/add hit zones, mouse capture cancellation and release-to-activate close/menu/add.
- Explicit transparent and semitransparent Back remains alpha-safe under every state.
- Central WM_SETCURSOR routing, hit-zone cursors and capture-stable Hand/IBeam/resize cursors.
- Added Tabs and Cursors acceptance examples. Embedded encrypted root XAML is regenerated with the disk layout.
- See `docs/TAB_HOVER_CURSOR_V1192.md` for APIs and acceptance tests.

## v1.19.1 ListView and Tab header chrome

- Added a source-backed `ListView` with Icon, List, Details, Tile and Content views.
- Added custom comparison and grouping callbacks with independent ascending/descending directions.
- ListView rendering is viewport-based and keeps selection on stable source indices while sorting/grouping changes display order.
- TabControl overflow navigation and editable `+` chrome now inherit the TabControl Back brush and ARGB alpha; explicitly transparent tabs no longer receive an unrelated opaque button surface.
- LumaDemo adds a complete ListView page and a transparent editable/overflow TabControl acceptance case.


## v1.19.0 LumaDemo resource-link fix

- Added the canonical `Examples/LumaDemo/resource.h`.
- Rebuilt `LumaDemo.rc` with explicit `RCDATA` entries for raw XAML, the root ZIP package and the asset ZIP.
- `LumaDemo.vcxproj` now explicitly compiles the RC file in every configuration and adds the project directory to the RC include path.
- Retained `ResourceIds.h` as a source-compatibility wrapper.
- Added a startup preflight message that identifies the exact missing symbolic resource and build remediation if an old project file is still used.

## v1.18.9 Window layout source loading

`XamlReader` now loads a root Window from four deployment forms: disk XAML, sidecar ZIP, raw RCDATA XAML, and RCDATA ZIP. ZIP sources may be plain or ZipCrypto-protected and use `MainWindow.xaml` by default.


## v1.18.8 frosted move/resize fallback modes

- Preserved the existing `SolidColor` fallback while adding `OutlineFrame`.
- `OutlineFrame` temporarily reduces the native Window to a hollow focus-colored frame during move/resize and skips normal visual-tree rendering.
- The full Window returns immediately after movement settles; solid fallback remains until the covered-region fingerprint is validated or a new frosted backdrop is ready.
- Added C++ and XAML mode/thickness controls plus LumaDemo acceptance buttons.


## v1.18.6 keyboard / menu / packaged resources / tray

- Tab / Shift+Tab focus traversal now supports stable `TabIndex` ordering and `IsTabStop`.
- Added Window accelerators plus MenuBar/PopupMenu access-key navigation (`&File`, Alt+F, arrows, item mnemonics).
- MenuBar and PopupMenu items support shared SVG icons and popup shortcut labels.
- Added DuiLib-style resource packaging: `ResourceArchive` reads standard STORE ZIP packages from files/memory/Win32 RCDATA, including optional traditional PKZIP/ZipCrypto passwords. `res://` images resolve through the owning Window resource archive.
- LumaDemo embeds an encrypted `DemoResources.zip` as RCDATA and resolves an image through `Window.Resources` + `{StaticResource}` + `res://`. `Tools/PackResources.py` creates matching packages.
- TrayIcon adds a built-in right-click menu and Master-Timer-driven flashing, with a complete notification-area demo page.

## v1.18.5 performance diagnostics / virtual TreeView / animation culling

- FPS diagnostics now uses lower-alpha red text and reports FPS, frame time, total UI elements, actually rendered UI elements, process Working Set / Private memory and active animation-client count.
- Added `ITreeViewSource`, a DataGrid-style source virtualization contract. TreeView keeps compact state + visible-index buffers, fetches text only for viewport rows, and LumaDemo demonstrates a 1,000,000-node source.
- Applied render-aware animation invalidation to BorderBeam, Button Loading, spinning Icon, ToggleSwitch transition, Carousel transition/autoplay, Timeline loading and FloatButton flyout animation. Hidden/clipped/occluded visuals keep logical time/state but do not continuously invalidate the HWND.


## v1.18.4 render visibility optimization

- Window FPS diagnostics are red text only; the overlay no longer draws a background panel or border.
- RenderContext tracks conservative Window/ancestor clip bounds and UIElement skips drawing when completely outside the active visible region.
- Panel/Border child rendering can skip fully covered lower siblings when a later sibling guarantees opaque rectangular coverage.
- Border Beam retains its animation epoch while hidden/occluded, but stops invalidating the Window until it becomes rendered again.

## v1.18.0 root-solution integration and Release build policy

- Added `Examples/LumaDemo/LumaDemo.vcxproj` to the root `LumaSln.sln`; root-solution Debug/Release Win32/x64 configurations now include LumaDemo alongside LumaKit, LumaUI and LumaDesigner.
- Every Release C++ target explicitly uses `RuntimeLibrary=MultiThreaded` (`/MT`) and `BufferSecurityCheck=false` (`/GS-`).
- Release executable targets explicitly use `DataExecutionPrevention=false` (`/NXCOMPAT:NO`). Static-library projects do not have a link step, so NXCOMPAT is applied only to executable link targets.
- Debug configurations are unchanged. The existing standalone `Examples/LumaDemo/LumaDemo.sln` is retained for convenience.

## v1.17.9 Menu focus and Tab overflow interaction

- MenuBar now remains pointer-aware while it owns a PopupMenu. Moving File -> Edit -> View -> Tools -> Help switches the open popup immediately and keeps the active/highlight state under the cursor; closing the popup clears the active state. PopupMenu also clears stale row highlight on separator/padding positions.
- Window popup input routing now permits pointer-move feedback to the popup owner without exposing arbitrary child controls behind the popup layer.
- TabControl mouse wheel now changes `SelectedIndex` through the complete tab collection instead of only scrolling the current header viewport. Disabled tabs are skipped and the selected header is automatically brought into view.
- Overflow Left/Right or Up/Down buttons now use single-click = previous/next enabled tab and double-click = one header page. Single-click responds immediately; the double-click path remembers the first click's original SelectedIndex and computes its page target from that base, so the final result is one page rather than one tab plus one page.
- Dynamic `AddTab` / close paths immediately clamp/rebuild header scrolling and selection-indicator state, covering the LumaDemo editable-tabs case where overflow appears only after repeated Add operations.


## v1.17.8 asynchronous frosted-glass interaction

- Added a single `FrostedGlassWorker` producer. Desktop capture, downsample and blur run off the UI thread; Direct2D HWND drawing stays UI-thread-affine.
- Added front/result backdrop swapping so worker results publish by exchanging CPU-side blurred buffers/placement metadata only. No UI render-target object crosses threads.
- Interactive move/resize uses adaptive low resolution: 1/4 below 1.5M client pixels, 1/5 from 1.5M to 3M, and 1/6 above 3M.
- Added latest-generation scheduling: a new move/resize request supersedes older pending work, and stale completed frames are discarded before presentation.
- Existing expanded movement cache remains the first line of defense: movement inside the current cache performs no capture or blur. If the cache is exceeded, the worker refreshes at the configured interactive FPS.
- `WM_EXITSIZEMOVE` queues a forced normal-quality refresh. Manual `RefreshFrostedGlass()` also queues the worker on the normal modern path and returns immediately.
- Added `FrostedGlassWorkerActive()` and `FrostedGlassWorkerBusy()` diagnostics. Systems without safe capture exclusion retain the existing synchronous hidden-snapshot fallback to avoid recursive self-capture.


## v1.17.7 Direct2D effect GUID link hotfix

- Added `dxguid.lib` to the linker directives emitted by the frosted-glass implementation. This supplies the Windows SDK GUID definitions for `CLSID_D2D1GaussianBlur` and `CLSID_D2D1Crop` when `LumaUI.lib` is linked into an application.
- No GPU blur, cache, quality, XAML or public frosted-glass behavior changed from v1.17.6.

## v1.17.6 frosted-glass performance pipeline

- Replaced the full-resolution CPU Gaussian hot path with a GPU-first Direct2D 1.1 effect pipeline on the DXGI capture adapter. The desktop region is cropped on the GPU, downsampled first, blurred with `CLSID_D2D1GaussianBlur`, then only the small blurred surface is read back for the existing HWND Direct2D renderer.
- Added quality-aware downsampling: High=1/2, Normal=1/3, Performance=1/4, while Auto selects by current client pixel count. Blur radius is scaled with the downsample ratio.
- Added an expanded blurred desktop cache around the Window. Interactive movement inside that cache only changes the `DrawBitmap` source rectangle; it does not recapture or recalculate Gaussian blur.
- Interactive move/resize repaints from the cache. If the Window leaves the cached region, the master timer performs a low-resolution refresh at the configured interactive FPS; releasing the mouse performs a full-quality refresh.
- CPU fallback no longer performs an O(radius) Gaussian kernel. It downsamples first and uses a three-pass running-sum box blur, preserving usable performance on effect/rotation fallback paths.
- New Window/XAML controls: `FrostedGlassQuality=Auto|High|Normal|Performance`, `FrostedGlassCacheMargin`, `FrostedGlassInteractiveFps`, and `FrostedGlassPreferGpu`. Runtime exposes the matching setters plus `FrostedGlassGpuAccelerated()`.
- The existing rule remains unchanged: LumaUI owns capture, blur, cache and tint; DWM/Acrylic blur APIs are not used.

## v1.17.5 Theme demo visibility fix

- The Themes tab is now scrollable.
- ARGB Back alpha and frosted-glass acceptance controls are moved directly below the theme selector so they are visible on the first screen.
- The ARGB sample now uses a semi-transparent white Back over an opaque blue parent to make alpha blending unmistakable.
- The underlying v1.17.4 frosted-glass implementation is unchanged.

## v1.17.4 ARGB Back alpha and LumaUI-owned frosted background

- `Back`, `BackColor`, `HoverBackColor`, `PressedBackColor`, `FocusBackColor` and `DisabledBackColor` preserve the ARGB A channel. `#80FFFFFF` therefore makes only the control Back layer 50% translucent while text, icons, children and borders remain unchanged. `UIElement Opacity` still multiplies the entire visual subtree.
- Window adds an optional frosted-glass background without using DWM/Acrylic blur effects. `FrostedGlassBackdrop` captures the desktop composition through DXGI Desktop Duplication, crops the pixels under the Window client area, applies a separable Gaussian blur in LumaUI, uploads the result as a Direct2D bitmap, and paints a theme-aware ARGB tint over it.
- Interactive move/resize defers the expensive capture until `WM_EXITSIZEMOVE`; programmatic move/resize requests are coalesced through a posted refresh message. The existing blurred bitmap is stretched during live resize instead of recalculating blur every mouse move.
- When supported by the OS, Window display-affinity exclusion is used only to keep the LumaUI HWND out of capture. It is not a blur implementation. On systems where exclusion is unavailable, the hidden initial desktop snapshot remains the safe fallback so the Window does not recursively blur itself.
- XAML Window attributes: `FrostedGlass`, `FrostedGlassBlurRadius`, `FrostedGlassTint=#AARRGGBB`, and `FrostedGlassUseThemeTint`. Runtime APIs include `SetFrostedGlassEnabled`, `SetFrostedGlassBlurRadius`, `SetFrostedGlassTint`, `ClearFrostedGlassTint` and `RefreshFrostedGlass`.


## v1.17.3 appearance inheritance / ImageControl / themed caption

- `UIElement` now defines the common appearance vocabulary while `Control` implements the shared interactive rendering pipeline. Canonical public names use `Back` rather than `Background`: `Back/BackColor`, `HoverBackColor`, `PressedBackColor`, `FocusBackColor` and `DisabledBackColor`, alongside the common border/focus/corner APIs. Concrete controls customize appearance through virtual state/render overrides rather than parallel border/focus systems or type-switch code.
- `UIElement::Render` owns the common opacity/clip lifetime and calls Control Back/Border render stages; `ControlAppearanceState` resolves Normal/Hover/Pressed/Focused/Disabled for those stages, painting Back before content and the final Border/Focus after content clipping. TextBox variants/validation now only modify the resolved state; the shell/focus renderer remains the shared Control implementation. Legacy `Background`/`ChromeBorderEnabled` spellings remain compatibility aliases, while new XAML uses `Back`/`BorderEnabled`.
- Added native `ImageControl` using Windows Imaging Component decoding plus Direct2D bitmap rendering. It supports file `Source`, `None/Fill/Uniform/UniformToFill`, horizontal/vertical image alignment, Linear/NearestNeighbor interpolation, image opacity, render-target recreation, and the common UIElement geometry/rounded clip pipeline. LumaDemo includes a packaged PNG and Image gallery.
- The custom Window caption now resolves its Back, text/icons, hover/pressed button fills, separator and close-button danger state entirely from the active Theme, so Light/Dark/custom theme switches update caption and content together. Window/XAML canonical background naming is also `Back`.
- See `docs/APPEARANCE_IMAGE_CAPTION_V1173.md` for the inheritance and rendering contract.

## v1.17.2 unified Control chrome / focus pipeline

- `Control` now resolves normal, hover, pressed, focused and disabled chrome through one `ControlChromeState` pipeline and renders the final border only after content clipping. Focus chrome uses the same `FocusBorderColor`, `FocusBorderThickness` and `FocusBorderStyle` data as the framework focus API instead of a separate hard-coded path.
- Chrome-enabled controls suppress the independent `UIElement` focus ring, preventing double focus rendering. Controls that do not opt into chrome keep their existing control-specific/UIElement focus geometry.
- `TextBox` no longer draws its own shell/focus border in `OnRender`. It opts into Control chrome, uses the common 1-DIP normal / 2-DIP focus geometry and only overrides state resolution for `Outlined`, `Filled`, `Underlined`, `Borderless`, `Warning`, `Error` and disabled semantics. Caret, IME, selection and integrated number/action buttons remain TextBox content.
- `ComboBox`, `DatePicker` and `ColorPicker` now opt into the same Control chrome path as TextBox/ListBox/TreeView/DataGrid, so their normal, hover and focus borders resolve through the same theme/state logic instead of only drawing a separate UIElement focus ring.
- `Control` exposes common `BorderColor`, `HoverBorderColor`, `PressedBorderColor`, `BorderThickness`, `BorderStyle` and `ChromeBorderEnabled` property handling. Outline and underline chrome share the same theme/state resolver.
- Rounded/custom geometry chrome is rendered from the same cached visual geometry used by the v1.16.8 clipping system; ordinary rounded rectangles use an inset stroke so border/focus placement is consistent and content cannot cover the final chrome.

## v1.17.1 FloatButton floating action groups

- FloatButton now supports a second menu presentation: `MenuPresentation="Floating"`. The existing standard `PopupMenu` presentation remains the default.
- Floating groups support `FloatingLayout="Linear"` (Top/Right/Bottom/Left via `MenuPlacement`) and `FloatingLayout="Directional"`, where every action independently chooses Top/Right/Bottom/Left. Multiple actions on one direction continue outward, matching cross/radial command layouts.
- The open floating group overlays a circular Close action at the original owner location, uses real windowless Button children with hover/pressed/tooltip behavior, closes on action/background/outside click or Escape, and animates outward through the existing Window master timer.
- XAML `FloatMenuItems` uses `Icon,ToolTip,Direction|...`; C++ can use `AddFloatingMenuItem`. `FloatingItemSize` and `FloatingGap` control density.
- Added the built-in `Message` SVG icon and new LumaDemo linear/directional floating-group acceptance examples.

## v1.17.0 FloatButton / global quick-mode menu

- FloatButton now supports Ant-inspired click/hover menu triggers, Top/Right/Bottom/Left popup placement, menu open/close API, open-change/menu command callbacks, badge count, badge dot, content/description, disabled state, circle/square shapes and existing Button type/variant styling.
- PopupMenu gained ShowAdjacent(), so floating actions and other affordances can place a standard windowless menu relative to an anchor control while preserving the normal hover/keyboard/outside-click close behavior.
- UIElement gained HorizontalAlignment / VerticalAlignment. The LumaDemo root now uses those normal layout properties to keep a persistent FloatButton in the bottom-right corner as the Window resizes.
- The global LumaDemo FloatButton opens a standard popup menu for Dark, Light, Ocean Blue, Neon Violet, Crimson Ember and Mint Teal appearance modes.
- The FloatButton gallery demonstrates click/hover menus, menu placement, badge count, badge dot, disabled state, tooltip, square content and primary/default styles.

## v1.16.9 MSVC map SVG literal hotfix

- Split oversized Map demo SVG path literals into runtime `LKT::String::Append()` chunks so MSVC does not emit C2026.
- Geometry and map behavior are unchanged from v1.16.8.

## v1.16.8 unified geometry clipping / layered Map

- Promoted rounded clipping from a DataGrid-specific fix into the shared UIElement render pipeline. `ClipToBounds` now selects the cheap axis-aligned Direct2D clip for rectangles and a cached Direct2D geometry-mask layer for rounded/custom visual geometry. The same cached geometry participates in hit testing; focus/chrome are rendered after content clipping. ListBox, TreeView, DataGrid, ScrollViewer, ComboBox, TextBox, Border, Watermark, Carousel, TabControl and docking surfaces opt into the shared clipping path where appropriate.
- `RenderContext` adds reusable SVG/rounded geometry creation, fill/stroke, arbitrary geometry clipping and nested transform support. `UIElement` also exposes generic SVG `ClipPath` + view-box metadata, so SVG path geometry can be cached and reused for rendering, clipping and hit testing instead of reparsing on every frame.
- Added native `Map`, `MapLayer`, `MapRegion` and `MapAnchor` controls/models. Map regions accept multiple SVG path fragments, layers can provide SVG clipping masks, and cached Direct2D geometry is shared by vector fill/border/hover hit testing. The control supports pointer-centred wheel zoom, panning, double-click or zoom-threshold drill-down, back navigation, labels and interactive per-layer anchors/landmarks with optional metadata.
- LumaDemo adds a four-stage drill sample: world countries -> China province-level sample -> Beijing district-level sample -> Chaoyang street-level sample, including Sanlitun and landmarks. The world layer uses low-resolution Natural Earth country geometry; deeper China sample tessellations are intentionally illustrative control-test data and are not intended as authoritative administrative boundaries.

## v1.16.7 menu / Grid cleanup / rounded clipping / ListBox grouping

- Tab header dropdowns now use the shared `PopupMenu` infrastructure: menu rows have normal hover feedback, keyboard/Escape behavior, and Window-level outside-click dismissal instead of being hand-painted inside `TabControl`.
- Removed `GridSplitter` completely from the public API, XAML reader and Grid demo. Grid remains a WPF-style static track layout with Pixel/Auto/Star and RowSpan/ColumnSpan; interactive resizing stays with the dedicated `Splitter` control.
- Added rounded geometric clipping to `RenderContext` and applied it to DataGrid so virtual rows, headers and overlay scrollbars cannot bleed through rounded corners.
- Reworked ListBox grouping toward Ant Design Listy semantics: accent-tinted opaque group headers, row separators, sticky headers that are pushed out by the next group, rounded clipping, and an explicit Design/Engineering/Marketing demo while retaining 100k-row virtualization.

## v1.16.6 hotfix

- Restored the three missing `TabControl` header-menu geometry/hit-test implementations: `HeaderMenuButtonRect`, `HeaderMenuPopupRect`, and `HeaderMenuItemAt`.
- Header-menu accessory placement now avoids the close button on editable tabs and supports Top/Bottom/Left/Right tab placements.
- No public API changes.

## v1.16.5 Grid / docking / TreeView / watermark / adaptive tabs

- Grid now has stronger WPF-style span measurement and a native `GridSplitter` for row/column resizing, preview drag and double-click reset. LumaDemo adds a dedicated Grid page with Pixel/Auto/Star, spans and splitters.
- Added the first native docking workspace: `DockManager` + `DockPane`, with title dragging, Left/Right/Top/Bottom/Center docking guides, preview, in-workspace floating panes and safe close ownership. LumaDemo adds a Dock page.
- TabControl removes the Bookmark presentation. Horizontal headers auto-size to text by default, can be fixed by `HeaderWidth`, and an item can expose an attached right-side menu chevron with `HeaderMenu`.
- Carousel indicators can be placed on Top/Bottom/Left/Right; the demo shows all four directions.
- `Control` now exposes reusable normal/hover/focus/pressed chrome-border state. ListBox, TreeView and DataGrid opt into it by default. Sticky ListBox group headers use an opaque surface to prevent scrolled row text bleeding through.
- TreeView was expanded around Ant Design Tree behavior: checkable cascade/strict checking, disabled/disable-checkbox/selectable nodes, line/icon rendering, directory mode, click/double-click expand actions, custom switcher icons, async-load callback, search filtering, drag/reparent, virtual viewport rendering and scroll-to-node.
- Added a reusable `Watermark` panel wrapper that overlays repeated rotated text after its child content without taking input, so it can cover any subtree rather than being tied to Window or Grid.

## v1.16.4 Splitter polish / Anchor end-selection / paged Tab overflow

- `Splitter` now uses a thin Ant-style seam (1 DIP by default) with an 8 DIP invisible drag target. Hover/drag feedback is a compact center grip instead of filling a thick divider bar. `ShowCollapsibleIcon=Auto|True|False` controls paired collapse affordances; collapsed panes keep an in-bounds expand button. Nested horizontal/vertical Splitters are demonstrated without per-pane border boxes.
- `Anchor` keeps an explicitly clicked or keyboard-selected item active when the owning `ScrollViewer` reaches its maximum offset before that target can align to `TargetOffset`. The lock is released as soon as the user scrolls away, so the final demo items are now selectable.
- Tab overflow Left/Right/Up/Down buttons now page by roughly one viewport (with one header of overlap) rather than moving one header at a time. The computed page range is clamped so the selected tab header remains fully visible, and the Line indicator stays synchronized with the paged header offset.

## v1.16.3 build fix

- Restored the `LUI::ProgressBar::ProgressBar()` implementation that was accidentally removed while expanding Slider in v1.16.2. This fixes the linker error `LNK2019/LNK1120 unresolved external symbol LUI::ProgressBar::ProgressBar()`.
- `ProgressBar` behavior is otherwise unchanged; its original default corner radius remains 6 DIP.

## v1.16.2 composite Breadcrumb / Grid-region Splitter / 100k ListBox / Slider parity

- Breadcrumb now treats every visible path level as one composite item: `[segment | attached chevron]`. The chevron is an internal sub-button region like the spinner area of a numeric TextBox; segment and chevron keep independent hit behavior without looking like separate sibling buttons.
- `Splitter` remains one interactive layout control. Its direct `SplitterPanel` regions now inherit `Grid`, so each region can declare Rows/Columns and lay out multiple controls. Ordinary `Grid` remains the static general-purpose layout primitive. `Separator` is visual-only from this release; its old sibling-resize setters are retained only as no-op source compatibility.
- ListBox advanced virtualization now builds a prefix-offset cache for grouped and/or variable-height data, uses binary search to enter the viewport, and caches group start indices for `ScrollToGroup`. Grouping + sticky headers therefore remain practical with 100,000 rows without creating one UIElement per row.
- Slider is expanded against Ant Design Slider 6.6.x behavior: single/range/multi-handle values, whole/per-handle disabled state, marks/dots, step-null discrete marks, included mode, horizontal/vertical, reverse, keyboard, draggable track, editable add/remove nodes with min/max count, tooltip modes/placement/formatter/overflow adjustment, change/change-complete callbacks and focus/blur API.

## v1.16.1 Tab/Breadcrumb/Splitter/ListBox expansion

- Line TabControl overflow now reserves directional header buttons (Left/Right or Up/Down), and the selected Line indicator is recalculated whenever the header viewport scrolls.
- Breadcrumb path segments and chevrons are independent hit targets. Segment clicks truncate/navigate the path; chevron clicks open a windowless ListBox populated from the selected directory's child folders.
- Added the real `Splitter` + `SplitterPanel` layout controls. Multi-pane horizontal/vertical layouts support size/default size, min/max, resizable, collapsible/collapsed, lazy drag preview, double-click reset and resize lifecycle callbacks. `Separator` remains available for compatibility as a lightweight visual divider.
- ListBox keeps its fast fixed-height virtual viewport path and adds optional variable row heights, custom row rendering, grouping/sticky group headers, ScrollToOffset/Index/Group, drag sorting and infinite-load callbacks.

## v1.16.0 interaction cleanup, splitter and Explorer breadcrumb

- TabControl overflow is now a single clipped header strip. Top/Bottom headers scroll horizontally with the mouse wheel; Left/Right headers scroll vertically. No header scrollbar is rendered.
- Framework focus visuals are opt-in for button/input controls instead of being inherited by every Control/UIElement. TextBox, ComboBox, DatePicker, ColorPicker and Button-family controls keep focus feedback; general display/navigation controls do not get an automatic focus border.
- `Separator Resizable="True"` acts as a lightweight splitter and resizes its two adjacent StackPanel panes while preserving their combined size.
- `Breadcrumb Editable="True"` provides a Windows File Explorer-style address mode: blank click/double-click/Ctrl+L/F4 enters text editing, Enter commits, Escape cancels.
- Popover arrows use two shared SVG Icon layers so both the fill and `Theme.Border` outline follow the popup card.
- Remaining control glyphs were centralized into the SVG Icon collection, including Window caption glyphs, menu submenu chevrons, TreeView expand/collapse glyphs, bookmark-tab geometry and Popover arrow triangles.

## v1.15.4 connected Card tabs and focus simplification

- `TabType="Card"` now renders contiguous headers with no inter-tab gaps. The selected header and page body both use `Theme.Surface`, and their shared border edge is removed so they form one connected page surface.
- Card mode no longer uses the sliding selected-header fill; Line mode keeps its selection indicator animation.
- The Window-level focus transition overlay has been removed. Focus changes immediately show the target control's own `FocusBorderColor`, thickness and stroke style.


## v1.15.3 GroupBox alignment and stronger multi-select state

- GroupBox title text is lifted slightly so it visually aligns with the interrupted top border instead of appearing low.
- ListBox persistent marked rows now use a stronger theme Selection surface plus an Accent outline and Accent check icon.
- ComboBox `MultiSelect=True` uses that marked-row state, so reopening the popup clearly distinguishes values already present in `SelectedValues` from unselected items in every theme, including Light.
- No per-control literal demo colors are introduced; the stronger selected-state rendering remains theme-driven.

## v1.15.2 ComboBox multi-select consistency

- Multi-select ComboBox popup rows now expose selected state with the theme Selection surface plus the shared SVG Check icon.
- The popup de-duplicates equal source Items so each value appears only once even if the Items source accidentally contains duplicates.
- `SelectedValues` remains set-like: `AddSelectedValue()` and custom-tag commit never add the same value twice.
- Clicking a checked popup row removes that value; clicking an unchecked row adds it, and the popup repaints immediately without closing.
- LumaDemo preselects two values and deliberately includes a duplicate source item to make both behaviors directly testable.

## v1.15.1 editable tabs and theme-aware range controls

- TabControl adds editable-card behavior with a built-in add button, per-tab close buttons, `AddRequestedHandler`, `CloseRequestedHandler`, `AddTab()` and `CloseTab()`.
- Added `TabType="Bookmark"`; bookmark headers are SVG-shaped and derive their colors from semantic Window theme roles.
- Slider track, active range and thumb now follow the active Window theme unless explicitly overridden.
- ProgressBar track, progress fill and optional value text now follow the active Window theme unless explicitly overridden.
- LumaDemo demonstrates editable tabs and bookmark tabs without hard-coded colors.

## v1.15.0 control consolidation and theme consistency

- Radio is intentionally reduced to classic RadioGroup and Block segmented RadioGroup presentations; the demo includes horizontal and vertical examples for both.
- CheckBox, ToggleSwitch, TreeView and GroupBox now resolve text, indicator, selection, surface and border colors from Window theme tokens by default.
- Auto-complete suggestions are integrated directly into TextBox through `Suggestions`; `AutoComplete` remains only as a source-compatibility wrapper.
- TextBox numeric spinner hover painting is clipped inside rounded geometry and uses the same effective border color for its divider.
- ToggleSwitch adds checked/unchecked text, checked/unchecked SVG icons, optional icon rotation and master-timer-driven toggle animation.
- ComboBox adds multiple selection with removable theme-aware tags plus optional custom tag input.
- Dotted borders now use rounded dash caps so `Dot`/`Dotted` renders as actual dots.

## v1.14.1 theme coverage

- Removed dark constructor defaults from `ComboBox`, `ListBox`, `DataGrid`, `ColorPicker`, and `DatePicker`. When no explicit color is set, these controls now resolve semantic colors from the owning Window theme.
- ComboBox and AutoComplete popup lists inherit the same themed `ListBox` surface, hover, selection, text and scrollbar colors.
- DataGrid body, alternating rows, hover, selection, header, grid lines and resize indicator now use `Surface`, `SurfaceHover`, `Selection`, `Border`, `Text`, and `Focus` theme roles.
- ColorPicker keeps intrinsic color-space visuals (SV/hue/alpha/preset colors) but its popup chrome, labels, numeric fields, borders and main control now follow the theme.
- DatePicker main control and calendar popup now follow Surface/Border/Text/MutedText/SurfaceHover/Selection theme roles.
- Overlay scrollbars can be rendered with theme-derived track/thumb colors; scrolling controls use them by default.
- Explicit `Background` / `Foreground` settings still override theme defaults.


## v1.13.0 hierarchical menus and theme-only demo

- `PopupMenu` now owns arbitrary-depth submenus through `AddSubMenu()`. Nested levels are rendered inside the existing Window popup layer with no `HMENU` and no additional `HWND`.
- Multi-level menus support mouse hover/click plus keyboard Up/Down/Left/Right/Enter/Escape navigation.
- `MenuBar` and popup-menu surfaces resolve their colors from Window theme tokens instead of constructor-assigned literals.
- LumaDemo removes all literal hexadecimal control colors from `MainWindow.xaml`; visual colors now come from the selected Window theme and semantic control roles.
- LumaDemo `View > Theme` exposes all six themes and changes the Window theme immediately. `Tools > Diagnostics > Rendering > Advanced` demonstrates deeper menu nesting.
- `ModalDialog` default overlay, surface and border now resolve from theme tokens when the application does not set explicit colors.


## v1.12.1 theme presets

- Expanded `ThemeKind` from Dark/Light to six presets: Dark, Light, OceanBlue, NeonViolet, CrimsonEmber and MintTeal.
- The four new palettes are based on the supplied Color Hunt color sets and map into the existing semantic theme roles instead of hard-coding palette colors into controls.
- `Window::SetTheme()` now adopts the selected theme's own accent unless `AccentColor`/`SetThemeAccent()` explicitly overrides it. `ClearThemeAccent()` restores the preset accent.
- LumaDemo adds a Themes page with runtime switching, palette swatches and a theme-aware control sample.
- Also hardens the prior hover crash fix: tooltip text/delay are captured before `OnMouseEnter`; delayed tooltip display no longer dereferences the hovered UIElement after re-entrant callbacks.

## v1.12.0 hover re-entrancy hotfix

- `Window::ProcessMouseMove` no longer dereferences `m_hovered` after `OnMouseEnter` or `OnMouseLeave` callbacks unless the same hover target is still active.
- Popup-opening controls such as hover-triggered `Popover` can synchronously reset Window interaction state without causing tooltip scheduling to dereference a null hover pointer.
- Mouse move hit testing is refreshed after hover callbacks so popup/capture changes take effect immediately.


## v1.12.0 build-link fix

This package includes a link-robustness correction for `Anchor`, `AnchorItem`, `Breadcrumb`, `Carousel`, `Rate`, `Popover`, `Timeline`, `TimelineItem`, and `FloatButton`. Their implementation code is compiled through long-lived source units (`CommonControls.cpp` and `Button.cpp`) so an older Visual Studio workspace/project source list cannot omit the new object files from `LumaUI.lib`. Public APIs and v1.12.0 behavior are unchanged.




## v1.12.0

- Added `Anchor` / `AnchorItem` for named-element navigation inside `ScrollViewer`, with vertical or horizontal presentation, target offsets and scroll-synchronized active indication.
- Added `Breadcrumb` as an Explorer-style path control with clickable path prefixes, shared SVG icons and automatic middle-segment collapse at narrow widths.
- Expanded `TabControl` with Line/Card styles, Top/Bottom/Left/Right placement, Small/Middle/Large sizing, centered headers, per-tab icons and disabled tabs while retaining LumaUI multi-row overflow.
- Added `Carousel` as a separate content-switching control with autoplay, loop, dots, arrows, four dot positions, keyboard navigation and master-timer fade transitions.
- Expanded `RadioButton` with Small/Middle/Large sizing and Ant-inspired `RadioVariant=Button` outline/solid modes.
- Added `Rate` with configurable count, shared SVG icons, half values, hover preview, clear-on-repeat and keyboard adjustment.
- Added independent `Popover` rather than overloading `ToolTip`; it supports click/hover/focus triggers, 12 placements, optional arrow spacing and custom interactive popup content factories.
- Added vertical/horizontal `Timeline` with Start/Alternate/End modes, reverse ordering, custom icon/dot nodes and master-timer loading indication.
- Added dedicated LumaDemo pages for Anchor, Breadcrumb, Tabs, Carousel, Rate, Popover and Timeline, and expanded the Radio page.

## v1.11.0

- Added a reusable SVG-path `Icon` collection with runtime color, size, rotation, fill/stroke and shared-master-timer spin support. TextBox, ComboBox, ColorPicker and DatePicker now reuse the same icons for common glyphs instead of drawing local symbols.
- Expanded `Button` with Ant-inspired semantic Type/Color/Variant combinations, Small/Middle/Large sizes, Round/Circle shapes, SVG icons with start/end placement, Loading, Ghost, Block, Danger and Disabled behavior.
- Added windowless `FloatButton`, reusing Button/Icon/Tooltip behavior and supporting circular or square content plus compact badge count.
- Added dedicated LumaDemo `Icons` and `FloatButton` pages and expanded the `Button` page.
- Added `RenderContext::DrawSvgPath` so icon geometry is described by SVG path data and colored at runtime.

## v1.10.1

- Added Window-level `Theme="Dark|Light"` and `AccentColor` defaults. When a supported visual property is not explicitly set, controls can resolve semantic theme colors such as surface, border, text, muted text, accent, focus and selection. Explicit XAML/C++ colors still win.
- Added animated `BorderBeam` to `Border`, driven by the existing 10 ms master timer; no additional Win32 timer is created. The beam follows rounded-rectangle geometry and supports size, line width, duration, direction, head color and tail color.
- Default Button, TextBox, TextBlock, Border and focus visuals now participate in theme resolution while preserving explicit per-control overrides.

Luma is a lightweight native Windows UI stack targeting Visual Studio 2022 and Windows 10 or later.

## Projects

- `LumaKit` (`LKT`) - non-UI foundation helpers and non-template containers.
- `LumaUI` (`LUI`) - Win32 + Direct2D + DirectWrite windowless UI framework, XAML, input, resources, binding, animation and UI Automation.
- `LumaDesigner` - XAML editing and preview tool.
- `Examples/LumaDemo` - multi-page control gallery and acceptance application.

## v1.10.0 focus transition and border strokes

- Window focus motion is now a transient transition layer rather than a persistent focus outline. While focus moves, position, size, corner radius, stroke thickness and RGBA color interpolate from the old control to the new control.
- When the transition completes, the Window animation layer is removed completely and the focused control renders its own stable focus state.
- `FocusBorderColor`, `FocusBorderThickness` and `FocusBorderStyle` are available on every `UIElement`; target colors therefore participate in the focus transition (for example cyan to red).
- Added native Direct2D stroke styles `Solid`, `Dash`, `Dot`, `DashDot` and `DashDotDot`. `Border` and `TextBox` expose `BorderStyle`; focus visuals expose `FocusBorderStyle`.
- LumaDemo includes focus-transition examples with different colors/corner radii/stroke styles and Border examples for all supported line styles.

## v1.9.9 numeric TextBox

- Added `InputMode="Number"` directly to `TextBox`; no separate HWND or duplicate edit implementation.
- Numeric mode supports `Minimum`/`Maximum`, `Step`, `Precision`, integrated up/down controls, Up/Down keyboard stepping, optional mouse-wheel stepping, decimal separator selection, prefix/suffix, read-only/disabled states, existing size/variant/status styling and `NumberChangedHandler`.
- Free typing may temporarily exceed the configured range; blur/Enter normalizes the value and, when `ClampOnBlur=True`, clamps it into range.
- The LumaDemo Input page now contains interactive numeric examples.

## v1.9.8 build hotfix

- Declared the `TextBox::MoveCaret` and `TextBox::MoveVertical` helpers in `TextBox.h`, matching their existing implementations in `TextBox.cpp`. This fixes the MSVC cascade that reported `MoveCaret`/`MoveVertical` as non-members and then treated `m_text`, `m_caretIndex`, `m_selectionAnchor`, `m_composition`, `CaretRect` and `HitTestIndex` as undefined inside those bodies.
- Replaced the deprecated `swscanf` call in `DatePicker::SetValue` with `swscanf_s`.
- No v1.9.6 Input behavior was removed; this release is a compile-correctness hotfix.

## v1.9.6 Input / TextBox

- Expanded `TextBox` with clearable input, prefix/suffix adornments, Small/Middle/Large size presets and Outlined/Filled/Borderless/Underlined variants.
- Added integrated search submission, password masking/reveal, character count/MaxLength, Warning/Error status and input-level disabled/read-only behavior.
- Added multiline AutoSize row limits while preserving DirectWrite selection, clipboard, IME and overlay scrolling.
- Added a dedicated LumaDemo Input page covering the new features and an interactive search callback example.
- Preserved the single 10 ms Application master timer, same-HWND/windowless architecture, and no-template/no-std-STL/WTL/ATL/MFC rules.

## v1.9.5 ColorPicker swatch geometry

- ColorPicker trigger color indicator is now a strict rectangular swatch with square corners.
- Popup Current/Original previews and preset color swatches are strict rectangles with square corners.
- Preset hover indication also uses rectangular geometry so the complete swatch treatment is visually consistent.
- Saturation/value selector, hue/alpha controls, popup frame and numeric editors retain their existing geometry.

## v1.9.4 ColorPicker redesign

- Replaced the basic fixed swatch popup with a Chrome DevTools-inspired continuous color editor.
- Added a two-dimensional saturation/value plane, continuous hue strip and checkerboard alpha strip with drag interaction.
- Added current/original color previews; clicking Original restores the opening color.
- Added directly editable HEX, R, G, B and A% fields plus compact preset swatches.
- Color changes are live while dragging or editing and the popup remains open until dismissed.
- `ColorPicker::Value()` now preserves transparency as `#AARRGGBB` when alpha is below 100%, matching the existing 8-digit `Color::TryParse` convention.
- Preserved the same-HWND popup model, single Application master timer and no-template/no-STL rules.

## v1.9.3 AutoComplete interaction fixes

- Focusing or clicking an `AutoComplete` no longer opens suggestions by itself; the popup opens after actual text input.
- AutoComplete suggestion popups preserve editor keyboard/IME focus while remaining mouse-interactive.
- Suggestion mouse clicks use a dedicated `ListBox` item-invoked callback, so clicking the already-highlighted first row still accepts and fills the text.
- Up/Down remains highlight-only; Enter accepts the active row; Backspace/Delete refresh or close suggestions as text changes.
- `Window::ShowPopup` now has an opt-in `preserveOwnerFocus` mode; existing popup users keep their previous focus behavior by default.

## v1.9.2 stability fixes

- Fixed AutoComplete popup lifetime and initial-selection behavior. The first suggestion can be highlighted without firing the acceptance callback or clearing the live popup pointer.
- AutoComplete Up/Down navigation now moves the active suggestion without accepting it; Enter and mouse selection perform acceptance.
- Editable ComboBox explicitly repaints its windowless edit viewport and masks the leading DirectWrite clip fringe during horizontal text scrolling.
- ComboBox publishes its popup-list pointer only after the Window successfully owns the popup.
- GroupBox now leaves a real gap in its top border behind the header text instead of drawing the border through the title glyphs.
- Preserved the single 10 ms Application master timer, same-HWND popup architecture, and all no-template/no-STL project rules.

## v1.9.1 highlights

- Added `AutoComplete` as a specialized `TextBox`-derived free-input control with filtered suggestions rendered through the existing windowless popup layer.
- Extended `CheckBox` with `Unchecked`, `Checked`, and `Indeterminate` states plus optional three-state cycling.
- Added `ColorPicker` as an independent typed-value control with color preview, hexadecimal value display, and a windowless palette popup.
- Added `DatePicker` as an independent typed-value control with `yyyy-MM-dd` values and a windowless month-calendar popup.
- Kept `TextBox` focused on text editing: AutoComplete reuses it by inheritance, while ColorPicker and DatePicker remain separate controls because their primary semantics are typed value selection.
- Preserved the Application-level single 10 ms master timer, the same-HWND popup architecture, and all no-template/no-STL project rules.

## v1.3.0 historical highlights

- The v1.3.0 native PopupMenu behavior has been superseded by the v1.6.5 windowless popup layer.
- Added virtualized `DataGrid` with `IDataGridSource`, reusable `DataGridRow` containers and a 100,000-row acceptance data source.


## v1.2.1 hotfix

LumaUI v1.2.1 fixes the XAML parser helper-list construction failure reported by MSVC. `AttributeList` and `PendingAnimationList` now explicitly provide non-template default constructors. Declaring deleted copy constructors had suppressed implicit default-constructor generation in v1.2.0. No control behavior or public API semantics are changed by this hotfix.

## v1.2.0 highlights

LumaUI v1.2.0 added a broader common-control set: RadioButton, ToggleSwitch, Slider, ProgressBar, TabControl/TabItem, GroupBox, Border and Separator, while retaining Button, CheckBox, TextBox, ComboBox, ListBox, TreeView, MenuBar, ScrollViewer, layouts, ToolTip, PopupMenu and TrayIcon.

Scrolling is now unified around a shared overlay-scrollbar implementation. TextBox, ListBox, TreeView and ScrollViewer use the same thumb sizing/offset model. Scrollbars appear while the pointer is inside the control, are painted above content, disappear when the pointer leaves, and support direct thumb dragging. Multiline TextBox supports horizontal and vertical scrolling when content exceeds its viewport; set `WordWrap="False"` to allow horizontal overflow.

LumaDemo has been redesigned as a tabbed control gallery so each page demonstrates one control with multiple property combinations.

## Build requirements

- Visual Studio 2022
- MSVC v143
- Windows 10 SDK or later
- Minimum runtime target: Windows 10
- Unicode
- C++17 language mode for compiler compatibility, while project-owned code deliberately avoids C++ templates and the standard template library.

## Permanent project rules

Project-owned code does not use C++ templates, `std::`, STL containers/strings, WTL, ATL or MFC. Reusable primitive/container/helper functionality belongs in LumaKit. LumaUI may depend on LumaKit; LumaKit must never depend on LumaUI. Source comments, diagnostics and UI samples are written in English.


## v1.6.5 window chrome and popup model

- ComboBox drop-downs are windowless visual overlays inside the owning LumaUI Window.
- PopupMenu is rendered by LumaUI and no longer uses HMENU/TrackPopupMenuEx.
- Window owns three visual layers: normal content, popup overlay, and modal overlay.
- The default Window caption is fully client-drawn by LumaUI with minimize, maximize/restore, close and draggable title area.
- The default native style does not use WS_CAPTION. Resize hit testing is retained through custom WM_NCHITTEST handling.

## v1.6.5 timer architecture

- Based on the stable v1.6.4 branch.
- Replaced Window-owned ToolTip, property-animation, and focus-animation timers with one Application-level 10 ms master timer.
- Multiple LumaUI windows register with the Application clock and do not create additional Win32 timers.
- Animation/selection/focus state remains isolated; only the scheduling clock is shared.
- No control feature set was changed in this release.
