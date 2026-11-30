# Navigation and information controls - v1.12.0

## Design decisions

This release expands the control set without duplicating existing semantics:

- `TabControl` is enhanced in place. It remains the application navigation/view-selection control.
- `Carousel` is a separate control because it has content-presentation semantics: autoplay, looping, dots/arrows and transition effects.
- `RadioButton` is enhanced in place with classic-radio and button-radio visuals.
- `Popover` is separate from `ToolTip`. ToolTip remains short, non-interactive help; Popover is a richer popup card and can host application-created interactive UI through `ContentFactory`.
- `Breadcrumb` is presentation/navigation only. It produces path-prefix click events but does not perform filesystem I/O, so the same control works for filesystem, project and logical paths.

## Anchor

`Anchor : Panel` owns `AnchorItem` children. `TargetName` resolves through `Window::FindName`. If the target is inside a `ScrollViewer`, clicking the item adjusts that viewer's vertical offset. The existing Application master clock is used for lightweight active-section tracking; no Win32 timer is created.

Key properties: `Direction`, `TargetOffset`, `ShowIndicator`; item properties: `Title`, `TargetName`, `TargetOffset`, `Level`.

## Breadcrumb

`Breadcrumb : Control` parses `/` and `\\` separated paths into segments, uses the shared SVG Icon library for root/separator/ellipsis symbols and collapses middle segments when available width is insufficient.

`SegmentClickHandler` receives `(index, pathPrefix)` so the host can perform filesystem navigation, history changes, URI navigation or any other application-specific action.

## TabControl

Added `TabType=Line|Card`, `TabPlacement=Top|Bottom|Left|Right`, `TabSize=Small|Middle|Large`, `Centered`, `TabItem.Icon`, and `TabItem.IsEnabled`. Existing animated selection remains. Top/bottom placement preserves the LumaUI multi-row strategy when tab count exceeds one row.

## Carousel

`Carousel : Panel` owns arbitrary child pages. It supports `SelectedIndex`, `AutoPlay`, `AutoPlayInterval`, `Loop`, `Dots`, `Arrows`, `Effect=None|Fade`, and dot positions Bottom/Top/Left/Right. Autoplay and fade use the shared master timer. Only the selected page participates in hit testing and focus traversal.

## RadioButton

The existing control now supports `RadioVariant=Radio|Button`, `ButtonStyle=Outline|Solid` and Small/Middle/Large sizing while preserving `GroupName` mutual exclusion.

## Rate

`Rate : Control` supports `Count`, `Value`, `AllowHalf`, `AllowClear`, `IsEnabled`, `Icon`, and `IconSize`. Stars are the default; any shared SVG icon name can be reused. Half values are rendered by clipping the active icon layer, not by a second special glyph.

## Popover

`Popover : Panel` wraps one trigger child. `Trigger=Click|Hover|Focus`; `Placement` supports Top/Bottom/Left/Right and corner-aligned variants; `Arrow` controls arrow spacing. Simple XAML uses `Title` and `Content`; richer applications may supply a `ContentFactory` returning any `UIElement` tree. The existing Window popup layer owns popup content.

## Timeline

`Timeline : Panel` owns `TimelineItem` nodes. It supports `Mode=Start|Alternate|End`, `Orientation=Vertical|Horizontal`, `Reverse`, and item spacing. Items support title, text, SVG icon, dot color and loading state. Loading repaints are driven by the shared master timer.

## Architecture constraints

The release preserves the existing Windows 10 / VS2022 architecture: project-owned code uses no `std`/STL, no C++ templates, no WTL/ATL/MFC, and no extra per-control Win32 timer.
