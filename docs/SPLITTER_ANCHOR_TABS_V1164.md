# LumaUI v1.16.4 - Splitter, Anchor and Tab overflow

## Splitter

`Splitter` remains the single owner of an interactive split layout. Direct children are `SplitterPanel` regions; each `SplitterPanel` inherits `Grid`, so every region can declare rows/columns and host arbitrary LumaUI content. Nested horizontal/vertical layouts are composed by placing another `Splitter` inside a `SplitterPanel`.

The visual divider is intentionally decoupled from pointer ergonomics. `DividerSize` defaults to 1 DIP, while an internal 8 DIP hit target is used for resize input. Hover/drag feedback uses a short center grip and `IDC_SIZEWE`/`IDC_SIZENS`; the full divider is not painted as a heavy accent bar.

`ShowCollapsibleIcon` accepts `Auto`, `True`/`Always`, and `False`/`Never`. When both adjacent panels are collapsible, the divider can show two independent arrow buttons. If one panel is collapsed, only its expand affordance remains and is moved into the visible neighbor so it does not fall outside the Splitter bounds.

## Anchor

A named target near the end of ScrollViewer content may be impossible to align to `TargetOffset` because the viewer clamps at `MaxOffset`. After `NavigateTo`, Anchor records the actual clamped offset and keeps the explicitly chosen `AnchorItem` active while that offset is unchanged. Once scrolling changes the offset, the lock is released and normal scroll-position tracking resumes.

## TabControl overflow

Overflow buttons are viewport paging controls, not previous/next-tab controls. One click moves by approximately `viewportExtent - oneHeaderExtent`, so several headers change at once with one-item overlap. The candidate scroll offset is then constrained to the valid interval in which the currently selected tab header remains fully visible. The same visibility guarantee is applied to mouse-wheel header scrolling.

Line-mode selection geometry is resynchronized after every header offset change.
