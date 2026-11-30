# LumaUI v1.4.0 windowless modal dialog

LumaUI modal dialogs are part of the existing `LUI::Window` visual tree and do not create another native window.

## Model

1. The normal Window content is rendered first.
2. `ModalDialog` is arranged to the complete client area.
3. A black semi-transparent overlay is rendered above the normal content.
4. The dialog surface is centered in the overlay.
5. The requested dialog size is clamped to the main Window client size minus an outer margin.
6. Hit testing, mouse input and Tab focus use the modal layer while it is active, so controls underneath remain visible but cannot be operated.

## API

```cpp
LUI::StackPanel* content = new LUI::StackPanel();
// Add dialog controls to content.

LUI::ModalDialog* modal = window.ShowModal(content, 640.0f, 360.0f);
modal->SetOverlayColor(LUI::Color::FromArgb(155, 0, 0, 0));

// Safe to request from a control callback inside the modal.
window.CloseModal();
```

`CloseModal()` posts the close operation to the Window message queue. This avoids destroying a Button or its visual ancestors while that Button is still executing its own event callback.

Escape closes the active modal layer. Resizing the main Window re-arranges and re-centers the dialog automatically.
