# LumaSln Accepted Implementation Requirements

This file records only accepted implementation directives for LumaSln. Compiler errors, debugging transcripts, rejected approaches, and superseded implementation mistakes are intentionally excluded.

## Project foundation

1. Develop with Visual Studio 2022 and VC++, with Windows 10 as the minimum supported operating system. Project comments, diagnostics, prompts, and user-visible sample text should be English for internationalization.
2. The solution is named `LumaSln`. Core projects are `LumaUI` (`LUI`) and `LumaKit` (`LKT`). LumaUI owns UI-related work; LumaKit owns reusable foundation/helper classes.
3. LumaUI uses Win32 + Direct2D + DirectWrite, the Windows message mechanism, and lightweight XAML parsing.
4. LumaKit provides project-owned foundation types such as strings, arrays/containers, buffers, synchronization primitives, and general helpers.
5. Do not use project-owned C++ templates. Do not use `std`/STL, WTL, ATL, or MFC. Add required foundation classes to LumaKit instead.
6. Preserve versioned release packaging using `LumaSln_vNNN_YYYY_MM_DD.zip` and keep a line-by-line `releases.txt` history.

## UI framework and tooling

7. Implement Grid, Canvas, keyboard/focus handling, TextBox, Brush, and Gradient support.
8. Maintain a complete `LumaDemo` application for visual and interaction acceptance testing.
9. Add `LumaDesigner` for fast XAML editing and preview.
10. Expand common desktop controls, including Menu, ComboBox, CheckBox, ListBox, TreeView, ToolTip, tray integration, RadioButton, ToggleSwitch, Slider, ProgressBar, TabControl, GroupBox, Border, Separator, and related practical controls.
11. LumaDemo should use multiple pages. Each page should demonstrate one control in multiple states/usages and expose as many useful properties as practical.
12. Keep the framework safe for multithreaded applications by enforcing UI-thread affinity and using Dispatcher for cross-thread UI work, with LumaKit synchronization primitives for shared non-UI data.

## Scrolling and large data

13. Multiline TextBox and other scrollable controls should support horizontal and vertical scrolling as appropriate.
14. Scrollbars should be overlay scrollbars: hidden by default, visible while the pointer is over the control, hidden after the pointer leaves, drawn above content, and directly draggable with the mouse.
15. Implement a table-style `DataGrid` distinct from layout `Grid`.
16. DataGrid must use virtualized row rendering. Very large data sets such as 100,000 rows must create only enough reusable row UI objects for approximately one viewport plus a small overscan area; scrolling rebinds those row visuals to new source indexes instead of materializing all rows.
17. DataGrid headers are clickable. Column separators are draggable for temporary column-width adjustment. Row selection, row click, and row double-click expose separate event callbacks.

## Windowless overlays and chrome

18. Menu popup positioning follows the current pointer coordinates by default when a pointer-origin popup is requested.
19. ComboBox drop-downs and Menu popups must not create additional popup HWNDs. They are LumaUI controls rendered in a higher Z-order popup/overlay layer of the same main Window.
20. Implement modal dialogs without creating a new native window: add a full-client semi-transparent dark overlay in the existing Window, center the dialog content inside it, keep underlying content visible, and prevent the modal from exceeding the main client area.
21. Window caption/chrome is drawn by LumaUI rather than using the native Windows caption. Preserve native-quality moving, resizing, minimize, maximize/restore, close, DPI behavior, and work-area-aware maximization.
- Since v1.20.24, Window.Caption accepts one owned visual root with normal layout/input/focus/binding/automation. CaptionHitTest Auto/Drag/Client separates dragging from controls. In v1.20.27 the Demo enables SystemCaptionButtons: Windows owns the actual minimize, maximize/restore and close buttons; LumaUI owns the Icon, centered title and About button. All Window menu entry points render through LumaUI PopupMenu. Native menu metadata is read only to preserve system labels and command policy; no native popup menu is displayed. DWM frame integration does not enable system blur, add a timer or create native child controls.

## Current visual interaction requirements

22. TabControl automatically uses multiple header rows when there are too many tabs to fit while preserving a practical minimum tab width. The content area starts below all generated header rows.
23. ListBox, DataGrid, and TreeView items show a visible hover background when the pointer moves over an item, similar to PopupMenu hover feedback.
24. ListBox, DataGrid, and TreeView use a moving selection indicator rather than an instantaneous per-item color swap. When selection changes, the darker selected background block animates from the old item position to the new item position, visually behaving as one persistent object sliding behind the newly selected item.
25. TabControl uses a persistent animated selected-header background. When the selected tab changes, the background block slides from the old tab header to the new header and smoothly interpolates its position and size, matching the v1.6.0 ListBox-style selection motion.
26. Window-level focus transition animation is removed. A focused control renders its own FocusBorder state immediately; Window must not draw a moving focus overlay.
- Since v1.20.28, automatic Button text and icons resolve against the effective per-state fill. Explicit Foreground and Back overrides retain priority. Split regions resolve their states independently; classic indicator focus geometry is unchanged.
- Since v1.20.28, SystemCaptionButtons uses native DWM drawing with Glass disabled and Window-owned composited glyphs/tracking with Glass enabled. Composited normal backgrounds stay transparent over the existing LumaUI Glass image; hit roles and Windows system commands are retained. No ordinary Button substitutes, new HWND, timer, thread or system backdrop is introduced. Native pixels/Snap/GUI remain separate Windows validation.
- Since v1.20.27, Button, ToggleButton, Split Button and Radio button-style presentations do not draw a focus border. They retain keyboard focus, normal borders and hover/pressed feedback. CheckBox, Classic Radio and ToggleSwitch retain focus on their indicators, and input controls keep their own focus rules.
27. LumaUI uses exactly one Application-level Win32 master timer with a 10 ms interval. Tooltip delays, AnimationManager updates and future timer-like UI work are logical tasks driven by this master clock. Windows and controls must not create their own Win32 SetTimer/KillTimer pairs.
28. ComboBox supports an editable mode for user-defined text values while retaining the existing windowless ListBox popup. Its text caret must be vertically centered within the ComboBox content area, including when the control height changes.



## v1.9.1 accepted implementation requirements
- AutoComplete is a specialized TextBox-derived control: free text remains valid, while a windowless ListBox popup provides filtered suggestions.
- CheckBox supports Unchecked, Checked, and Indeterminate states; Indeterminate visually represents partial group selection.
- ColorPicker is an independent value-picker Control, not logic embedded into TextBox. Its windowless popup uses a continuous saturation/value plane, hue and alpha sliders, editable HEX/R/G/B/A fields, original/current previews and optional preset swatches. All color swatches/preview blocks use square-corner Rect geometry, not rounded rectangles.
- DatePicker is an independent value-picker Control with a date trigger and windowless calendar popup, not logic embedded into TextBox.
- Picker popups continue to use the existing Window popup layer and must not create child/native popup HWNDs.


## v1.9.2 accepted stability requirements
- AutoComplete suggestion initialization and keyboard highlight changes must not be treated as value acceptance. Mouse selection and Enter confirm the active suggestion.
- Popup-control member pointers are published only after Window successfully takes popup ownership; controls must not restore a pointer to a popup that has already been closed or rejected.
- Editable ComboBox must repaint its windowless edit viewport cleanly during horizontal scrolling and must not leave clipped foreground pixels at the leading edge.
- GroupBox header text interrupts the top border; no frame line may be visible behind the title glyphs.


## v1.9.3 accepted AutoComplete interaction requirements

- AutoComplete focus alone does not open suggestions; actual text input does.
- Suggestion popups preserve AutoComplete keyboard/caret/IME focus.
- Mouse item activation is distinct from ListBox SelectionChanged and must work for an already-selected row.
- Up/Down changes highlight only; Enter/mouse activation accepts and fills the suggestion.
- Backspace/Delete update suggestions and an empty query closes the popup.

## v1.9.9 accepted numeric TextBox requirements
- Numeric entry is integrated into the existing windowless TextBox rather than implemented as a separate native edit control.
- Number mode supports minimum/maximum bounds, step, precision, integrated up/down controls, keyboard stepping, optional wheel stepping, decimal separator selection, and a numeric value callback/API.
- Range limits do not fight in-progress typing. The user may temporarily type an out-of-range intermediate value; normalization/clamping occurs on blur or Enter when enabled.
- Prefix/suffix, InputSize, Variant, Status, AllowClear, read-only/disabled behavior, unified DirectWrite text/caret alignment, clipboard, focus, and UI Automation remain shared with ordinary TextBox.
- LumaDemo must demonstrate the practical number-input combinations and interactions.

## v1.10.0 accepted focus and border-style requirements
- Focus color is part of the transition state. If the next control's focus border is red, the moving border must interpolate toward red instead of keeping a fixed Window color.
- The Window focus visual is animation-only; after completion it must not remain as a persistent overlay. The target control owns and renders the steady-state focus visual.
- UIElement exposes reusable focus-border color, thickness and stroke style. Chrome-enabled `Control` instances own focus-border rendering through the unified Control chrome pipeline and suppress a second UIElement focus ring. TextBox must not maintain a separate shell/focus renderer: variants and validation status only modify `ControlChromeState`.
- Border and TextBox support native stroke patterns: Solid, Dash/Dashed, Dot/Dotted, DashDot and DashDotDot. Focus borders support the same patterns through FocusBorderStyle.
- Window focus transition animation is intentionally absent; focus visuals are control-owned and require no transition timer.

## v1.16.1 accepted navigation/list requirements

- Line TabControl overflow exposes directional header-scroll controls: Left/Right for Top/Bottom placement and Up/Down for Left/Right placement. The Line selection indicator must move with the scrolled header viewport.
- Breadcrumb treats each segment label and following chevron as independent hit targets. Segment clicks truncate/navigate to that level; chevron clicks open a windowless ListBox of child folders and show a Down state while open.
- Resizable pane layout is named Splitter and uses SplitterPanel children. Splitter supports horizontal/vertical multi-pane layout, min/max, explicit/default/auto size, resizable, collapsible, lazy/live resize, resize lifecycle events, nesting and double-click reset. Since v1.20.23, Lazy defaults to true: a dashed preview tracks dragging, pane sizes commit only on left-button release, never during a pointer pause; explicit Lazy=false keeps live resizing. The 2026-11-13 revision removes the initial idle-commit behavior and its drag-specific animation registration. Separator remains the visual-divider compatibility control.
- ListBox retains virtualized rendering and adds optional variable-height/custom-render rows, grouping/sticky headers, imperative scroll-to APIs, drag sorting and infinite loading without introducing STL/templates or additional Win32 timers/windows.

## v1.16.2 accepted composite-layout and Slider requirements

- Breadcrumb path levels are composite items. The right chevron is an attached internal sub-button region like a numeric TextBox spinner, not a separately laid-out sibling Button. Segment and chevron retain separate hit/hover/click behavior.
- Splitter is one interactive layout control. Splitter-owned dividers are rendered/hit-tested internally; direct SplitterPanel regions derive from Grid so each region can independently use rows/columns and lay out arbitrary controls. Ordinary Grid stays static and reusable.
- Separator is visual-only from v1.16.2; legacy resizable setters remain no-op compatibility shims. New resize layout must use Splitter.
- ListBox grouping and sticky group headers must remain compatible with 100,000-row data sets. Grouped/variable-height positioning uses a cached prefix-offset index and binary viewport lookup; rows outside the viewport are not materialized as UIElement objects.
- Slider follows Ant Design Slider functional behavior that maps to native UI: single/range/multiple handles, whole/per-handle disabled, marks/dots/included, null step, horizontal/vertical, reverse, keyboard, draggable range, editable dynamic handles with min/max count, tooltips, change/change-complete callbacks and focus/blur behavior.
- React DOM/CSS-only Slider concepts are not reproduced as fake APIs; native theming/rendering and the existing same-window popup/rendering architecture are used instead.

## v1.16.4 interaction constraints

- Splitter default visual seam is thin (1 DIP) and must not use a thick accent-filled bar for normal hover. Keep a wider invisible resize hit target and the correct WE/NS resize cursor.
- Splitter collapse arrows are owned by Splitter itself. `ShowCollapsibleIcon` supports Auto/True/False; when both neighboring panels are collapsible, expose independent before/after actions. A collapsed outer pane must retain an expand affordance inside Splitter bounds.
- Anchor items at the end of a ScrollViewer must remain explicitly selectable even when `MaxOffset` prevents the target from reaching `TargetOffset`; scroll-driven active tracking resumes after the actual scroll offset changes.
- Tab overflow direction buttons are page-scroll controls, not one-tab previous/next controls. One click should move several headers and the selected header must remain fully visible for all header scrolling.


## Tab header state and cursors (updated v1.20.23)

TabControl and TabItem expose independent Hover/Pressed Back, Text and Border colors. The left icon and title belong to one Header hit region and share hover, pressed foreground and selection behavior. Chevron, close, overflow and add remain separate action regions. Hover must never change selection or keyboard focus. Close/menu/add require release over the same enabled target; capture loss cancels. Explicit transparent Back stays transparent; semitransparent/gradient backgrounds are painted once, with gradient coordinates tied to the Tab bounds. Per-header borders/text are independent of Back alpha, while overflow/add keep their transparent-border compatibility rule.

Window owns client cursor routing. Auto resolves the hit zone (Hand for clickable, IBeam for text, resize cursors for splitters/column edges), with optional Cursor overrides. While captured, keep the original hit-zone cursor until release/cancel. A disabled input ancestor forces Arrow; nonclient Window resize cursors remain native. Layout-triggered re-hit is a coalesced posted message, not a new timer.


## v1.19.3 - pointer refresh, decorative icons and gallery navigation

- Separate layout/cursor refresh from hardware mouse movement: while a control owns capture, a posted pointer refresh updates the cursor only. Do not invoke the captured control's drag handler from that notification.
- Publish a Splitter pair's two sizes before one layout pass. Identical cursor deltas and repeated movement beyond limits are no-ops. Live resize retains its committed sizes on capture loss; Lazy mode discards an uncommitted preview.
- Splitter resolves resize/collapse cursors only through QueryCursor and the Window cursor/capture path. Do not add direct SetCursor calls or independent timers to the control.
- Updated in v1.20.23: left Tab artwork is part of its Header, sharing the title's hover/pressed tint and header selection. It has no independent button chrome, focus or command. HeaderMenu only adds the right dropdown button; do not invent a left menu action. Preserve the inactive Icon / MenuIcon enum values for compatibility.
- UIElement::AcceptsPointerAction(Point) allows a decorative region to reject pointer focus/capture/click while staying hit-testable, preventing click-through to obscured content. Keyboard access to the Tab remains unchanged.
- The Demo navigation tree reads labels from current TabItem headers, groups familiar pages, and falls back to Other for new ones. Use stable page identity for mapping and guard Tree/Tab synchronization. Category nodes only expand/collapse.
- Regenerate the encrypted root ZIP after every Demo XAML update so disk/ZIP/RCDATA sources remain identical.

## v1.19.4 accepted list consolidation

Only one public ListView and one flat-list rendering pipeline are maintained. First preserve single-column, grouped/sticky, variable-height, custom-render, marked-row, drag, loading and scrolling use cases; then migrate every popup, XAML, property, accessibility and demo consumer. Delete standalone ListBox source/header/factory/project entries, with no typedef or thin second-class compatibility wrapper. Preserve five view modes, source-index selection, theme/cursor/focus rules and the unique master timer. Natural unsorted/ungrouped data must not allocate O(N) display-order or fixed-height metadata. Query callbacks are read-only; load-more callbacks occur after rendering/layout through the existing master tick.


## v1.19.5 source organization and TextBlock status presentation
- Public controls implemented in CommonControls.cpp must have individual same-name .h/.cpp files. The legacy umbrella headers may include those headers but may not own declarations/implementations. Build and regression source lists must follow the split.
- TextBlock owns the Alert presentation; no independent Alert class or second text renderer is added. Default plain text stays undecorated. Interactive close/actions are actual Button children with common focus/cursor/capture behavior.
- Closing callbacks are cancellable; closing never synchronously deletes the object. Preserve absolute animation time while hidden, issue no per-frame hidden repaint, and reuse the sole Application master clock.
- Keep disk and encrypted RCDATA ZIP MainWindow.xaml byte-identical, including the TextBlock.Actions demo.


## v1.19.6 effective requirements

- Unspecified TextBlock Width follows the slot assigned by its parent, not the top-level Window or an unconstrained scrolling extent. Vertical StackPanel and Grid content subtract their Padding; Border also subtracts its stroke. Wrapped height must be measured at the effective width. Keep plain TextBlock and Alert usage compatible.
- Keep the TextBlock gallery compact using a padded 720-DIP parent and short labels; leave normal children auto width. Width-constrained ScrollViewer content uses HorizontalScrollEnabled=false rather than a second hard-coded child width.
- Add lightweight confirmation as Popover Mode=Confirm, not another public widget. Use real Button children for cancel/confirm, shared cursor/focus/theme/render culling and the existing popup owner layer.
- Confirmation business code runs only on Confirm. Opening can be denied; explicit Cancel has its own callback. Outside click/Escape only dismiss, never confirm. Async result tokens must match the still-open pending attempt and completion runs on the UI thread.
- Popup helpers and Demo event code use individual .h/.cpp files. No new Win32 timer, std/STL, or project templates.

## v1.19.7 formatted TextBox requirements

- Keep one TextBox/Input editor. Add InputFormat and an independent InputFormatValidator rather than separate IPv4/email/masked native windows. Preserve normal text, Number stepping, Suggestions, password, selection and cursor paths.
- Separate permissive intermediate edits from final syntax validation. Character/length rejection is atomic for formatted typing, paste and IME commit; preserve the old value and selection rather than silently stripping internal bad characters. IME pre-edit is not committed text.
- SetText preserves invalid programmatic format values. Normalize only at an explicit/blur/submit commit boundary, not each keystroke; do not rewrite read-only values. Fixed masks can fill literals when a complete raw value is committed, but do not claim interactive placeholders or arbitrary regex support.
- Use local deterministic rules for addresses, contact fields, identifiers, date/time and encodings; document practical subsets. Format validity does not prove allocation, reachability, account existence, identifier uniqueness or authorization. Custom validation callbacks handle business rules and must not block the UI thread.
- Expose required/length/case/trim/filter/validation timing and error callbacks. Invalid TextBox submit is blocked by default without trapping focus or overriding global shortcuts. Preserve explicit status colors after validation feedback clears.
- Keep formatter/parser in its own header/source and Demo handlers in InputFormatDemo.h/.cpp. UI inputs stretch within parent Padding; update disk and encrypted embedded XAML together. No new timer or external validation dependency.


## v1.19.8 — fixed input templates
TextBox format editing uses persistent prompt slots and immutable literals, not just final validation. IPv4 displays ___.___.___.___; SN displays _____-_____-_____-_____. Deletion clears data only. Fixed-cell advances, hit testing and caret positions share display-mask indices. Short IP groups do not require zero padding. MaskedText is presentation; TryGetInputValue requires complete slots/groups plus final validation. Variable-length formats retain ValidationOnly. All mask logic remains in its own MaskedInput.h/.cpp and uses no extra HWND/Timer/STL.


## v1.19.9 - Masked input example ghosts

Empty slots use faint examples instead of visible underscores, while fixed literals remain part of the mask. Real data and the example layer stay strictly separate; hints never satisfy required/completeness rules or enter clipboard, undo snapshots, Text() or TryGetInputValue(). Short IP groups leave trailing optional positions empty to avoid appending fake digits visually. Preserve slot/caret geometry and parent padding. Cache parsed examples on configuration changes, not per frame. Expose MaskExample and MaskGhostOpacity through C++ and XAML; keep structural MaskedText/MaskPromptChar compatible.


## v1.20.1 — cursor-anchored menu placement

- PopupMenu point anchors are client DIPs. Prefer down/right; flip up/left before clamping, preserving bottom/right edge equality with the anchor whenever that side fits.
- Use the root menu dimensions, not speculative submenu-tree bounds, for root placement. Independently place open submenu columns and hit-test the actual columns.
- Preserve editor focus/selection and default editing commands. Do not replace a mouse anchor with the popup owner's bounds during Window layout.
- Clip and scroll over-tall menus; keep keyboard rows visible. An unchanged pointer re-hit after layout must not steal keyboard selection.
- Keep MenuBar, PopupMenu and private PopupMenuView in separate class files. No new Win32 Timer; retain the single Master Timer and existing build policy.

## Navigation (v1.20.2)

- Keep Navigation and NavigationItem in standalone same-named headers/translation units.
- Reuse shared PopupMenu, SVG icons, theme/ARGB, Cursor and the sole master timer.
- Separate keyed selected state, expanded state and pointer/keyboard focus; never route a page on hover alone.
- Retain original gallery TreeView; register Navigation as a new categorized page.
- Update disk XAML and embedded encrypted root-layout ZIP together.
