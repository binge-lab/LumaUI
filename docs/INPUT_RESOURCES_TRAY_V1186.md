# LumaUI v1.18.6 - keyboard, menus, resources and tray

## Keyboard focus
`Tab` and `Shift+Tab` traverse focusable controls. `UIElement::TabIndex` provides stable ordering and `IsTabStop=False` removes an element from Tab traversal without making it non-focusable programmatically.

## Accelerators and menu access keys
`Window::AddAccelerator` registers Ctrl/Alt/Shift + virtual-key commands. Menu text uses the Windows-style ampersand convention (`&File`, `&Refresh`). `Alt` or `F10` enters menu-keyboard mode; `Alt+<key>` activates a visible MenuBar entry, including switching between top-level menus while a popup is open. Popup menus accept item mnemonics as well as arrows/Enter/Escape. MenuBar and PopupMenu items accept shared SVG Icon names, and popup rows may display shortcut text such as `Ctrl+R`.

## Resource packages
`ResourceArchive` loads standard ZIP STORE entries from file, memory or Win32 RCDATA. Packages may use traditional PKZIP/ZipCrypto password encryption. This matches the lightweight DuiLib-style deployment pattern and intentionally avoids zlib/STL dependencies. ZipCrypto is compatibility/obfuscation rather than modern strong cryptography.

`ImageControl` accepts `res://path/in/package.png`. A Window can declare `ResourceZipId` and `ResourceZipPassword`; XAML resources can map logical names to those URIs through `{StaticResource}`.

`Tools/PackResources.py <input_dir> <output.zip> --password <password>` creates compatible ZIPs. LumaDemo embeds `Resources/DemoResources.zip` as RCDATA ID 201.

## Tray
`TrayIcon` now has built-in menu items, command callbacks, balloon notifications and flashing. LumaDemo includes Hide-to-tray, restore-on-double-click and a right-click context menu. Flashing alternates the real icon with a transparent icon using the existing Application 10 ms Master Timer; no additional Win32 timer is created.
