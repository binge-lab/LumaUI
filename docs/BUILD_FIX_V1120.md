# v1.12.0 link build fix

This package fixes unresolved external symbols for the v1.12.0 controls when a local Visual Studio workspace does not compile newly-added translation units into `LumaUI.lib`.

The affected implementations are `Anchor`, `AnchorItem`, `Breadcrumb`, `Carousel`, `Rate`, `Popover`, `Timeline`, `TimelineItem`, and `FloatButton`.

For build robustness, the advanced navigation/information control implementation is compiled from the long-lived `CommonControls.cpp` translation unit, and `FloatButton` is compiled from the long-lived `Button.cpp` translation unit. `AdvancedControls.cpp` and `FloatButton.cpp` remain compatibility stubs, so both current and stale project source lists avoid duplicate symbols.

This is a build-only correction. Public APIs and v1.12.0 behavior are unchanged.
