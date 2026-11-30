# LumaUI Framework Services - v1.1.0

## ResourceDictionary
`Window.Resources` supports keyed string/solid/linear-gradient resources, explicit styles/templates and implicit styles. `StaticResource` is resolved recursively with a bounded depth.

## Style
A Style has `TargetType`, optional `x:Key`, optional `BasedOn`, and Setter children. An unkeyed Style is implicit for its target type. Local XAML attributes are applied after Style/Template values.

## ControlTemplate
LumaUI v1.1.0 intentionally uses a lightweight setter-based ControlTemplate recipe instead of WPF's arbitrary visual-tree template language. It provides reusable control appearance recipes without introducing a second object tree or heavyweight dependency-property system.

## Binding
`{Binding ElementName=name, Path=Text, Mode=OneWay}` and `TwoWay`/`OneTime` are supported. Bindings are registered after the visual tree is attached to a Window and use the shared PropertyEngine for transfer.

## Animation
`Window.Animations` accepts `DoubleAnimation` with TargetName, Property, optional From, To, Duration, Easing and AutoReverse. Numeric properties currently include Width, Height, Opacity, CornerRadius, FontSize and ScrollViewer offsets.

## Popup
ComboBox uses the owning Window visual popup layer. The drop-down is a windowless ListBox arranged above normal content; it creates no popup HWND and closes on outside click or Escape.

## Scrolling
`ScrollViewer` owns one child and provides vertical/horizontal offsets, clipping, wheel scrolling and lightweight scroll indicators. `ListBox` and `TreeView` use the same `ScrollState` calculations for viewport, extent, clamping and thumb metrics.


PopupMenu also uses the same visual popup layer and no longer uses HMENU or TrackPopupMenuEx.
