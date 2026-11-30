# Menu and Theme-only Demo v1.13.0

## Hierarchical PopupMenu

`PopupMenu::AddSubMenu()` returns an owned child menu that can contain commands, separators, and further submenus. The tree is copied into one windowless popup view before display, so stack-local menu builders remain safe after `Show()` returns.

```cpp
LUI::PopupMenu menu;
LUI::PopupMenu* theme = menu.AddSubMenu(L"Theme");
if (theme)
{
    theme->AddItem(1, L"Dark");
    theme->AddItem(2, L"Light");
}
menu.ShowAtCursor(window, handler, context, &menuBar);
```

Submenu columns are rendered in the existing `Window` popup layer. No native `HMENU`, popup HWND, STL container, C++ template, or additional timer is introduced. The implementation accepts up to 16 simultaneously visible nested levels and the data tree itself can be deeper.

Keyboard behavior: Up/Down moves within the active menu, Right opens a submenu, Left returns to its parent, Enter/Space activates, and Escape closes the popup.

## Theme-only LumaDemo

The v1.13.0 `MainWindow.xaml` intentionally contains no literal `#RRGGBB`/`#AARRGGBB` values. The demo also avoids explicit `Color=` properties; semantic states are expressed through properties such as `Type="Primary"` or `Danger="True"`, which resolve through the active theme.

`View > Theme` exposes all Window themes. The gallery is intended to reveal controls that still use hard-coded internal defaults so those controls can be migrated to semantic theme roles in later versions.

## ModalDialog defaults

When overlay/dialog/border colors are not explicitly assigned, `ModalDialog` now resolves them from `WindowBackground`, `Surface`, and `Border`. Explicit setter calls retain precedence.
