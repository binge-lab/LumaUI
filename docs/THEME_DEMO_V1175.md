# LumaUI v1.17.5 - Themes acceptance visibility

The v1.17.4 implementation already contained ARGB Back alpha and frosted-window handlers, but the Themes TabItem exceeded the visible height and had no ScrollViewer. The acceptance controls were therefore below the clipped viewport.

v1.17.5 makes the Themes page scrollable and moves the ARGB transparency and frosted-glass controls directly under the theme selector. The alpha sample composites `Back=#66FFFFFF` over an opaque blue parent so the Back-only alpha semantics are visually obvious.
