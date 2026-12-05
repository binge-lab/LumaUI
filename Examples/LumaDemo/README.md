# LumaDemo v1.20.29

The Demo caption uses LumaUI `Button.Icon` for Minimize, Maximize/Restore and Close.
Normal backgrounds are transparent, icon foreground follows the active theme,
and Close hover/pressed backgrounds use the theme Danger color. The About action
and app Icon menu remain nonfocusable; window state changes synchronize the
Maximize/Restore glyph and Tooltip. Caption actions preserve existing editor focus.

The client icon buttons do not implement the Windows 11 maximize-hover Snap menu.
`SystemCaptionButtons` remains available to applications choosing native caption
handling. See [caption behavior](../../docs/CAPTION_THEME_BUTTONS_V12029.md) and
[verification](../../docs/VERIFICATION_V12029.md). Rebuild the encrypted RCDATA
resource together with the application. Native Windows build/GUI checks are pending.

## Earlier release notes

# LumaDemo v1.20.18

New: Events & Data (typed form I/O, observations, chained/TwoWay/OneTime bindings, DataGrid refresh). See ../../docs/DATA_BINDING.md. Native release gate is not yet run; rebuild RC for the updated embedded layout.

# LumaDemo v1.20.15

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

## v1.20.10 component polish — 2026-10-18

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


## FloatPanel samples

Open Layout & containers > FloatPanel. The global bottom-right Plus opens a composed Button toolbar. Snap Navigation uses left/right/bottom edges; Free mixed toolbar contains Buttons, TextBox and ToggleSwitch. Panel content is retained when hidden; popup menus use the separate Window popup slot. See ../../docs/FLOAT_PANEL_V1205.md.


## v1.20.5 control gallery icons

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

## v1.19.8 persistent mask editing

- Input opens on the Masked page with empty IPv4/SN/GUID/MAC/OTP/Date/IPv6/phone/code templates.
- Fixed separators and prompt slots remain visible when unfocused or cleared.
- TryGetInputValue checks structural completeness and semantic validation before returning business data.
- Previous 36-format examples remain on Validation, explicitly using InputEditMode=ValidationOnly.
- See docs/MASKED_INPUT_V1198.md for character-slot, clipboard, navigation and value semantics.

## v1.19.7 TextBox format input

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

## v1.19.1 ListView / transparent Tab chrome

- The ListView page switches one source through Icon, List, Details, Tile and Content modes and demonstrates custom item comparison plus custom group-key callbacks in both directions.
- The Tabs page includes an explicitly transparent editable overflow strip; its paging and `+` button backgrounds inherit the TabControl Back alpha.


## v1.19.0 resource build fix

LumaDemo now contains the conventional Visual Studio `resource.h` and `LumaDemo.rc`. The project explicitly compiles `LumaDemo.rc` in every configuration and embeds three `RCDATA` entries:

- `IDR_LUMA_DEMO_RESOURCES` (201): `Resources\DemoResources.zip`
- `IDC_FILE_MAIN_WINDOW_XAML` (202): `MainWindow.xaml`
- `IDC_MAIN_ZIP` (203): `Resources\MainWindowPackage.zip`

`ResourceIds.h` remains as a compatibility wrapper. After replacing an older project, run **Clean Solution** and **Rebuild Solution** so the new `.res` is linked into `LumaDemo.exe`.


## v1.19.0 layout source examples

LumaDemo includes raw `MainWindow.xaml` and encrypted `main.zip` RCDATA examples. See `docs/WINDOW_LAYOUT_SOURCES_V1189.md` for the four supported load calls.


## v1.18.8 frosted move/resize fallback modes

- Themes/Frosted Glass exposes both `SolidColor` and `OutlineFrame` move/resize fallback modes.
- `OutlineFrame` applies a hollow HWND region during interactive movement/resizing and skips normal content rendering until the operation settles.


- `LumaDemo.vcxproj` is now included directly in the root `LumaSln.sln`, so the full solution builds LumaKit, LumaUI, LumaDesigner and LumaDemo together.
- All Release configurations use the static CRT (`/MT`) and disable compiler buffer-security checks (`/GS-`); Release also sets `SDLCheck=false` (`/sdl-`) because `/sdl` overrides `/GS-`.
- Executable Release targets (`LumaDesigner` and `LumaDemo`) also disable linker NX compatibility (`/NXCOMPAT:NO`).
- Debug settings are unchanged. The standalone `Examples/LumaDemo/LumaDemo.sln` remains available for focused demo-only work.

- FPS overlay now shows low-opacity red diagnostics: FPS, frame ms, total/drawn UI elements, Working Set/Private memory and active animation count.
- TreeView page includes an `ITreeViewSource` demonstration with 1,000,000 nodes; only viewport labels are requested from the source.
- Continuous visual effects use render-aware invalidation, so hidden/occluded Loading, Spin Icon, Carousel, Timeline, ToggleSwitch and BorderBeam states do not force redundant repaints.

## v1.17.9 Menu / Tabs acceptance

- Menu page: click one top-level menu, then move horizontally across File / Edit / View / Tools / Help. The active top-level highlight and open PopupMenu must follow the cursor without another click. Moving across separators/padding must not leave a stale highlighted row.
- Tabs page: wheel over any TabControl header to change `SelectedIndex` one enabled tab per wheel notch across the complete collection; crossing the visible header page must automatically reveal the new selection.
- Overflow buttons: single-click Left/Right or Up/Down changes one enabled tab immediately; double-click finishes at one visible header page from the selection that existed before the first click.
- Editable card tabs: repeatedly press Add until overflow appears, then verify the same click/double-click/wheel behavior. Closing tabs must keep the selected header and Line indicator synchronized.


## v1.17.8 asynchronous frosted-glass interaction

- Frosted-glass capture/blur refresh now runs on one background producer thread when capture exclusion is available. The UI thread only draws the newest completed backdrop.
- Interactive move/resize uses 1/4, 1/5 or 1/6 downsample depending on current client pixel count.
- Latest-request generation wins: outdated blur jobs are discarded instead of queued behind newer geometry.
- Releasing the resize/move gesture queues a final normal-quality frame.
- The existing GPU Gaussian path remains preferred; the worker also owns the CPU box-blur fallback so neither path blocks input/rendering.

## v1.17.7 Direct2D effect GUID link hotfix

- Added the Windows SDK `dxguid.lib` default-library directive from `FrostedGlassBackdrop.cpp` so `CLSID_D2D1GaussianBlur` and `CLSID_D2D1Crop` resolve when LumaUI is consumed as a static library.
- No frosted-glass runtime behavior changed.

## v1.17.6 frosted-glass performance acceptance

- The root Window uses `FrostedGlassQuality="Auto"`, a 192-DIP cache margin and 30 FPS low-quality interactive fallback.
- Enable frosted glass on the Themes page, drag/resize the Window, then use Refresh snapshot. The status reports whether the latest capture used GPU Gaussian or the CPU box-blur fallback.
- Movement within the cached region should repaint the cached backdrop rather than recomputing blur.

## v1.17.5 visible alpha/frost acceptance

- Themes is now a scrollable page instead of a clipped stack.
- ARGB Back alpha and Enable / Refresh / Disable frosted-glass controls are placed immediately after the theme selector.
- The transparency sample visibly composites `#66FFFFFF` over an opaque blue Back.

## v1.17.4 alpha/frost acceptance

- Themes page includes an explicit `Back=#55FFFFFF` sample proving that ARGB A affects only the Back layer while text remains opaque.
- Themes page adds Enable / Refresh / Disable controls for the Window frosted background. The status line reports whether live capture exclusion is active or the hidden initial desktop snapshot is being used as the safe fallback.
- Window title identifies v1.17.5.


## v1.17.3 appearance / ImageControl / caption acceptance

- Input controls now use the common `ControlAppearanceState` pipeline. Verify TextBox, ComboBox, DatePicker and ColorPicker normal/hover/pressed/focus borders and any explicitly supplied `BackColor`, `HoverBackColor`, `PressedBackColor` or `FocusBackColor`.
- The Image page loads `Assets\ImageDemo.png` through `ImageControl` and demonstrates Uniform, UniformToFill with rounded geometry clipping, and Fill with nearest-neighbor interpolation/image opacity.
- Switch the global bottom-right FloatButton among Dark/Light/custom themes and verify the custom Window caption Back, text/icons, system-button hover/pressed fills and separator change with the rest of the Window.
- New XAML uses `Back`; `Background` remains a legacy parser alias only.

## v1.17.1 FloatButton floating-group acceptance

- On the FloatButton page, open the Directional example: it expands one Up, one Left, one Down and two Right actions around the central Close button.
- Open the Linear / Top example and verify multiple circular actions expand upward in sequence.
- Floating child actions have normal hover/pressed/tooltip behavior. Click an action, the central Close button, a blank area in the group, outside the popup, or press Escape to dismiss.
- The original PopupMenu-based examples and the global bottom-right theme FloatButton remain available.

## v1.17.0 FloatButton acceptance

- A persistent FloatButton is anchored to the bottom-right of the whole gallery through Grid alignment and remains there during resize.
- Click the global Palette FloatButton to open the standard PopupMenu and switch among six Window themes.
- On the FloatButton page verify click/hover menu triggers, Top/Left placement, count badge, dot badge, disabled state, tooltip and square content.

## v1.16.7 acceptance coverage

- Grid page: Pixel/Auto/Star sizing, RowSpan/ColumnSpan and mixed span sizing.
- Dock page: DockManager/DockPane drag preview and Left/Right/Top/Bottom/Center/Float docking.
- Tabs page: adaptive text-width headers, fixed HeaderWidth and per-tab HeaderMenu; Bookmark presentation removed.
- Carousel page: Top/Bottom/Left/Right indicator positions.
- TreeView page: check cascade/strict mode, line/icon, directory mode, search, disabled/selectable nodes, drag/drop and virtual viewport rendering.
- ListBox/TreeView/DataGrid: normal + hover + focus + pressed border states; sticky ListBox group headers are opaque.
- Watermark page: repeated rotated overlay text over a complete content subtree.

## v1.16.2 acceptance coverage

- Breadcrumb page verifies a single composite `[segment | chevron]` item surface. The attached chevron has its own hover/click state and opens child directories; clicking the segment truncates the path.
- Splitter page verifies one Splitter-owned multi-region layout. A SplitterPanel demonstrates Rows/Columns directly because every region is a Grid-derived layout surface.
- ListBox page populates 100,000 rows, groups them in 10,000-row groups and keeps a sticky group header. Advanced viewport lookup uses cached prefix offsets plus binary search instead of scanning all preceding rows.
- Slider page covers basic/range/multi-handle, whole and per-handle disabled state, marks/dots, step=null, included=false, reverse, vertical, draggable range, dynamic editable nodes, tooltip modes and keyboard behavior.
- Tabs page continues to verify Line-mode overflow buttons and selection-line synchronization for horizontal and vertical headers.

## v1.16.1 acceptance coverage

- Tabs page verifies Line-mode overflow buttons and selection-line synchronization for horizontal and vertical headers.
- Breadcrumb page verifies independent segment and chevron hit targets plus directory-child popup navigation.
- Splitter page verifies multi-pane, horizontal/vertical, min/max, collapse, lazy drag and double-click reset behavior.
- ListBox page verifies the retained virtualized list path plus drag-sort; grouping, custom rows, ScrollTo and infinite loading are exposed through the public API for application-driven demos.

## v1.16.0 acceptance coverage

- Tabs page includes horizontal and vertical overflow samples. Put the pointer over the header strip and use the wheel; headers move but no scrollbar appears.
- Focus borders should remain on button-like/input-like controls while ordinary gallery/navigation/display controls do not receive a generic focus border.
- Separator page includes draggable vertical and horizontal splitters that resize adjacent panes.
- Breadcrumb page is an Explorer-style address bar with Back/Forward/Up/Refresh icon buttons and an editable breadcrumb. Double-click, click blank space, Ctrl+L or F4 to edit; Enter commits and Escape cancels.
- Popover arrows have an outline using the same theme border as the balloon card.
- Icons page includes the control-internal SVG glyphs now shared by Window/Menu/TreeView/Tabs/Popover.

## v1.15.4 acceptance coverage

- Card tabs: headers are contiguous; the selected header uses the same Theme Surface as the body and the shared border edge is removed so the page reads as one connected surface.
- Window focus animation has been removed; focus visuals are entirely owned by individual controls.

- GroupBox titles should sit slightly higher and remain centered over the top-border gap.
- In the ComboBox multiple-selection sample, reopening the popup must show already-selected rows with a clearly stronger theme-colored background, Accent outline and Accent check icon; unselected rows keep the normal Surface/Hover appearance.

## v1.15.2 acceptance coverage

- ComboBox multiple-selection demo starts with two selected tags; reopening the popup shows checked/theme-selected rows for those values. The demo Items deliberately contains a duplicate `Win32` entry to verify the popup de-duplicates source values.

## v1.15.1 acceptance coverage

The Radio page now shows only classic and Block presentations, each in horizontal and vertical orientation. ToggleSwitch demonstrates text/icon content and animated movement. TextBox demonstrates integrated suggestions, and ComboBox demonstrates multiple selection with removable tags and custom tags. All new samples continue to omit literal control colors so theme coverage remains visible.

## v1.14.1 Theme coverage

The Light theme now validates ComboBox/TextBox suggestions popup lists, ListBox, DataGrid, ColorPicker and DatePicker without per-control colors. These controls resolve Window semantic theme colors by default.

## v1.14.0 RadioGroup

The Radio page now demonstrates only classic and `Block=True` RadioGroup presentations, each in horizontal and vertical orientation.


Open `LumaDemo.sln` with Visual Studio 2022 and build x64 Debug or Release.

The demo is now a multi-page control gallery. Each tab concentrates on one common control and demonstrates several properties or interaction modes.


## v1.13.0 theme-only gallery and hierarchical Menu

`MainWindow.xaml` contains no literal hexadecimal color values. Controls are intentionally left to resolve semantic colors from the active Window theme so the gallery exposes any remaining controls that are not theme-aware.

The Menu page now demonstrates hierarchical `PopupMenu`: `View > Theme` switches among Dark, Light, Ocean Blue, Neon Violet, Crimson Ember and Mint Teal; `Tools > Diagnostics > Rendering > Advanced` demonstrates deeper nesting. Menus stay windowless and reuse the Window popup layer.


## v1.12.1 theme presets

The new Themes page demonstrates runtime Window theme switching across Dark, Light, Ocean Blue, Neon Violet, Crimson Ember and Mint Teal. The four added presets are based on the supplied Color Hunt palettes. The sample intentionally omits per-control colors so semantic theme tokens drive Button, TextBox, TextBlock, Border, focus, selection and BorderBeam visuals.

## v1.12.0 navigation / display acceptance

- Anchor page: named targets inside ScrollViewer and active-link tracking.
- Breadcrumb page: Windows-style filesystem paths, clickable prefixes and compact collapse behavior.
- Tabs page: line/card, icons, disabled item, centered headers and side placement.
- Carousel page: autoplay, loop, dots/arrows, fade transition and keyboard navigation.
- Radio page: classic and Radio.Button outline/solid forms in three sizes.
- Rate page: whole/half/custom-icon/disabled examples.
- Popover page: click/hover/focus triggers and multiple placements.
- Timeline page: alternate, horizontal, reverse, icon and loading nodes.

## v1.11.0 Icon / Button / FloatButton acceptance

- Open the `Icons` page and verify built-in SVG icons at different runtime colors, a rotated icon, a spinning Loading icon, filled Star/Heart icons and custom `Data` SVG paths.
- Verify TextBox clear/search/password/number controls, ComboBox/ColorPicker arrows and DatePicker calendar/navigation use the same icon collection.
- On the `Button` page verify Primary/Default/Dashed/Text/Link types; semantic colors and variants; icon start/end placement; Small/Middle/Large; Round/Circle; Loading/Disabled/Ghost and Block modes.
- Open the `FloatButton` page and verify circular/square floating actions, tooltips, danger/default/primary styles and badge count.
- Loading/spinning visuals must use the shared master animation timer; no independent Win32 timer is introduced.

Recommended acceptance checks:

1. Button, CheckBox, RadioButton and ToggleSwitch input/focus behavior.
2. ComboBox windowless popup-layer behavior.
3. ListBox and TreeView wheel scrolling plus draggable overlay scrollbar thumbs.
4. Multiline TextBox selection, clipboard, IME input and both horizontal/vertical overlay scrollbars.
5. Slider mouse drag and keyboard behavior.
6. ProgressBar ranges and value display.
7. TabControl page switching.
8. Focus: verify that each control immediately draws its own focus state and no Window-level sliding outline appears.
9. ScrollViewer horizontal/vertical overlay scrolling over deliberately oversized content.
10. Border, GroupBox and Separator visual properties.
11. MenuBar/windowless PopupMenu and TrayIcon integration.


## v1.10.1 focus / border acceptance

- Move focus among the Cyan/Solid, Red/Dashed and Green/Dotted buttons. The moving outline must smoothly interpolate color and geometry; dash style changes discretely during the transition.
- At the end of the 220 ms transition there must be no persistent Window overlay; only the focused control's own focus visual remains.
- Verify `BorderStyle` renders Solid, Dash, Dot, DashDot and DashDotDot examples using native Direct2D strokes.


## v1.9.6 Input acceptance

- Verify AllowClear appears only when editable text exists and clears without moving focus away from the input.
- Compare Small/Middle/Large and Outlined/Filled/Borderless/Underlined examples.
- Verify Prefix/Suffix never overlap editable text.
- Submit the Search example with both Enter and the Search button; both must update the result label.
- Verify password masking and Show/Hide behavior.
- Verify MaxLength blocks further typing/paste and ShowCount updates.
- Verify Error/Warning status borders, read-only selection and disabled non-focusability.
- Verify AutoSize TextArea grows from 2 to at most 5 logical rows and fixed multiline editing still scrolls.


## v1.3.0 virtual DataGrid

The DataGrid page binds a generated 100,000-row data source. DataGrid realizes only enough `DataGridRow` UI objects for the viewport plus a small overscan margin. Scrolling reuses those row visuals and requests text only for visible data indices.

PopupMenu demonstrations use the Window popup layer and current cursor position; no HMENU or popup HWND is created.


## v1.4.0 DataGrid interaction

The DataGrid page now validates clickable headers, draggable column separators, row selection, row click, row double-click and column-width-changed callbacks while retaining viewport row virtualization.

## v1.4.0 windowless modal

The Modal page opens `Window::ShowModal(...)`. No new HWND is created. The existing Window draws a semi-transparent full-client overlay and centered dialog surface above the normal content, traps input/focus inside the modal layer, and clamps the dialog to the current client size.


## v1.6.5 popup and caption acceptance

- Open ComboBox pages and confirm no additional taskbar/tool window or popup HWND is created.
- Open MenuBar popup menus and confirm they render above the page inside the same Window.
- Click outside a popup or press Escape to close it.
- Verify the custom caption title and minimize/maximize/close buttons.
- Drag the empty caption area, double-click it to maximize/restore, and resize from all window edges/corners.

## v1.6.5 interaction acceptance

- Resize the main Window narrow enough that the control-gallery tabs cannot preserve `HeaderMinWidth`; tab headers should wrap to additional rows and page content should move below the complete header area.
- On ListBox, TreeView, and DataGrid pages, move the pointer between items to verify the lighter hover background.
- Change selection repeatedly, including before the previous movement finishes. The darker selected background should behave as one persistent indicator sliding from the previous item to the newly selected item.
- Scroll while an item remains selected. The moving/selected indicator should remain aligned with the scrolled content.
- On the 100,000-row DataGrid page, selection animation must not increase `RealizedRowCount`; virtualization remains viewport-sized.



## v1.9.4 acceptance

- Clicking/focusing TextBox suggestions leaves the popup closed until actual text is entered.
- Typing opens/refilters suggestions without moving keyboard/caret/IME focus away from TextBox suggestions.
- TextBox suggestions opens with the first suggestion highlighted but does not immediately accept it or close the popup.
- TextBox suggestions Up/Down only moves the suggestion highlight; Enter or a mouse click accepts and fills the item, including the already-highlighted first row.
- Backspace/Delete refilter suggestions; deleting the query to empty closes the popup.
- Editable ComboBox text scrolling leaves no white/foreground fringe at the leading edge of the edit viewport.
- GroupBox header text has a clean top-border gap with no border line drawn behind the glyphs.

## v1.9.1 acceptance

- TextBox suggestions: type partial text, verify the suggestion popup filters, select a suggestion by mouse/keyboard, and verify arbitrary text remains valid.
- CheckBox: verify Unchecked, Checked, Indeterminate, and optional three-state cycling.
- ColorPicker: use the DevTools-style saturation/value plane, hue bar, alpha bar, editable HEX/R/G/B/A fields, original-color restore and preset swatches; preview/value updates live.
- DatePicker: open the calendar popup, move between months, select a day, and use Delete to clear the selected value.


## Numeric TextBox

The Input tab demonstrates TextBox number mode with min/max, step, precision, spinner controls, keyboard stepping, decimal separator, wheel stepping, prefix/suffix, sizes/status and a NumberChanged callback.


## v1.18.1 additions
- Window FPS overlay diagnostics (red overlay).
- Four new themes: Sunset Surf, Orchid Haze, Solar Bloom and Pearl Silk.

- Menu demo covers Tab focus, Alt access keys, icons and Ctrl accelerators.
- The image sample can load through `{StaticResource DemoPackedImage}` -> `res://Assets/ImageDemo.png` from encrypted RCDATA ZIP ID 201.
- The Tray tab demonstrates notification-area menu, balloon and flashing without creating a second timer.
