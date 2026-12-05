# LumaDesigner guide

[中文](DESIGNER_GUIDE.md) · English · [Project home](../readme_en.md)

LumaDesigner is the visual XAML layout tool included with LumaUI. Its workspace combines a toolbox, design canvas, document tree, property editor, and XAML editor. Use it to build window layouts, adjust control properties, and check interaction in a separate preview window.

This guide describes **LumaUI 1.20.29**. Designer saves LumaUI XAML. Application logic and event handlers remain in your C++ code.

![LumaDesigner workflow diagram](../images/diagrams/designer-workflow.svg)

*This illustration describes the workflow; it is not a screenshot of the Windows application.*

## 1. Build and launch

On Windows 10 or later, use Visual Studio 2022 with the **Desktop development with C++** workload and a Windows SDK:

1. Open `LumaSln.sln` in the repository root.
2. Select `Release | x64` and build the solution.
3. Set **LumaDesigner** as the startup project and run it. Alternatively, launch `LumaDesigner\.bin\x64\Release\LumaDesigner.exe` directly.

Startup loads `DesignerSample.xaml` from the executable directory. The sample includes a Canvas, form, Grid, TabControl, and target-bound floating panels. Use **文件 → 另存为 (File → Save As)** to create your own copy before editing.

Designer currently uses Chinese UI labels. This guide includes their English meaning for navigation.

## 2. Workspace

| Area | Purpose | Typical action |
|---|---|---|
| Top menus | File, Edit, View, Layout, Run, Resources, Help | Open, save, apply XAML, run preview |
| Toolbox on the left | 40 control/layout templates in 6 categories | Double-click to insert, or drag onto the canvas |
| Center canvas | Inspect layout and select, move, or resize elements | Click to select; drag; use the lower-right resize handle |
| XAML editor below the canvas | Edit the layout source | Highlighting, folding, formatting, apply source |
| Document tree at upper right | Inspect and change XAML hierarchy | Select nodes, reparent, reorder siblings |
| Property list at lower right | Edit properties by category | Double-click or F2; Enter to commit; Esc to cancel |

Drag the four dividers to resize workspace areas. **F8** shows or hides the XAML pane. **视图 → 恢复默认分区大小 (View → Reset pane sizes)** restores the initial arrangement. Pane sizes are retained for the current session only.

## 3. Create a settings window

### Start a document and add controls

Press **Ctrl+N**. A new document contains a Window and a root Canvas.

Select the Canvas in the document tree, then drag TextBox, CheckBox, and Button templates from the toolbox onto the canvas. You can also select a suitable container and double-click a toolbox template. When inserting by double-click, Designer looks for a compatible ancestor if the selected node cannot accept the requested type.

Set these values in the property list:

| Control | Property | Example |
|---|---|---|
| TextBox | `Name` / `Placeholder` | `userName` / `Enter your name` |
| CheckBox | `Name` / `Text` | `remember` / `Remember settings` |
| Button | `Name` / `Text` / `Type` | `saveButton` / `Save` / `Primary` |

`Name` lets application code find a control and supports some element references. Keep names unique within the window.

### Move and resize

**Free positioning is available for direct children of Canvas.** Dragging writes `Canvas.Left` and `Canvas.Top`. Dragging the lower-right handle writes `Width` and `Height`. Changes commit when the pointer is released, use a 4 DIP grid, and create one design-history entry per gesture.

Grid, StackPanel, WrapPanel, and other containers retain their own layout rules. Adjust `Grid.Row`, `Grid.Column`, `Margin`, `Padding`, `Spacing`, or sibling order as appropriate. Canvas positioning does not apply to every container. Designer asks before replacing a position or size binding with a dragged value.

### Edit properties

Select a control and double-click a property value, or select its row and press **F2**. Boolean and enum properties use a drop-down; ordinary values use a text editor. The context menu offers editing and reset-to-default actions. `Bounds` reports the calculated layout and is read-only.

A successful edit updates both source and canvas. An invalid property or candidate layout leaves the previous valid layout in place and displays an error.

## 4. Change the hierarchy

Use the document tree to edit parent/child relationships:

- Drop in the **middle** of a row to insert as a child.
- Drop at the **top or bottom edge** of a row to insert before or after it as a sibling.
- Hover over a collapsed node for about 600 ms during a drag to expand it.
- Press **Alt+Up / Alt+Down** to reorder the selected sibling.

In the bundled sample, drag `gridButton` onto the middle of `pages → pageOne` to move it into the first TabItem. Do not drop it directly onto `pages`: TabControl accepts TabItem children, not ordinary Buttons. Selecting content under a TabItem displays that page on the canvas.

A node cannot become its own descendant. A single-content container cannot receive a second content element. Invalid drops do not commit. **Delete** removes a selected node, while the root Window and root content layout are protected. A committed change updates the source, tree, and canvas together.

## 5. Edit, apply, and save XAML

The editor includes element/attribute/comment highlighting, line numbers, hierarchy guides, and folding for elements, comments, and CDATA.

1. Edit the XAML.
2. Optionally press **Ctrl+Shift+F** to format its structural indentation.
3. Press **Ctrl+Enter** to apply the source to the canvas.
4. Press **Ctrl+S** to save, or **Ctrl+Shift+S** to save a copy.

**Applying and saving are separate operations.** While source changes are pending, the canvas retains the last valid layout and visual editing is paused. Saving writes the full current editor text, so a saved document may still contain unapplied or invalid changes. Apply successfully before saving a layout for use in an application.

Folding changes visibility only; it never removes source. Formatting can be undone and preserves attribute values, bindings, mixed content, and whitespace-sensitive content. Errors appear in the status area; XML errors with a line and column also select the corresponding source position.

Files are UTF-8. The editor currently limits input to 4 Mi UTF-16 code units. It is intended for layout documents, not large logs or arbitrary data files.

## 6. Run an independent preview

Press **F5** to create a separate LumaUI window from the valid XAML. Pending source is applied first. The window supports real input, tab switching, expansion, selection, and popup interaction. Close it using **运行 → 关闭预览 (Run → Close preview)**.

The design canvas is primarily for selection and layout. Check animations, temporary popups, Caption, and Glass behavior in the F5 window. Designer does not inject your application's callbacks, data sources, or services. Bind these in the application and run the application to test its behavior.

## 7. Assets and FloatPanel targets

### ZIP resources

Use **资源 → 选择资源 ZIP... (Resources → Select resource ZIP)**, set its password through the resource menu, and choose **应用资源并预览 (Apply resources and preview)**. Leave the password empty for an unencrypted archive. The password remains in the current Designer instance and is not written to XAML. Select the archive again after opening a document.

Relative file assets resolve against the XAML document directory. When integrating the layout, copy its assets too, or provide the resource ZIP through the loading options so that paths resolve as they did during design.

### Attach a floating panel

Select a FloatPanel under `Window.FloatPanels`. In the **浮层 (Floating panel)** property category, double-click **PlacementTarget** and choose a target in the main page. Designer can assign a unique `Name` if the target does not have one.

You can also drop the FloatPanel tree node onto the middle of a target row. This sets its placement target; ownership remains with `Window.FloatPanels`. Clearing PlacementTarget returns to the window's bounds. When the panel is selected, a green dashed outline marks the target area.

Select a target first, then double-click the FloatPanel toolbox template to create an attached panel. Use F5 to check the drag bounds of `Free` mode. See the [FloatPanel placement guide](DESIGNER_PLACEMENT_V12021.md) for the existing detailed example in Chinese.

## 8. Use the layout in a C++ application

Load the saved `.xaml` with `LUI::XamlReader`. The minimal application source is [HelloLuma/Main.cpp](../Examples/HelloLuma/Main.cpp):

```cpp
LUI::Window window;
LKT::String error;
if (!LUI::XamlReader::LoadWindow(L"MainWindow.xaml", window, &error))
{
    ::MessageBoxW(nullptr, error.CStr(), L"XAML error", MB_ICONERROR);
    return 2;
}

window.Show(showCommand);
return app.Run();
```

This fragment belongs inside an entry point after `LUI::Application` initializes successfully. Make the XAML available at the selected path, then use `window.FindName(L"saveButton")` to find named controls and bind your event handlers and data. Designer does not generate handlers or implement business behavior for a Button named Save.

See [LumaDemo/Main.cpp](../Examples/LumaDemo/Main.cpp) for resource loading and callback integration. Build the application and Designer against the same LumaUI headers and static library version.

## Keyboard reference

| Action | Shortcut |
|---|---|
| New / Open | Ctrl+N / Ctrl+O |
| Save / Save As | Ctrl+S / Ctrl+Shift+S |
| Apply source to canvas | Ctrl+Enter |
| Format XAML | Ctrl+Shift+F |
| Run preview | F5 |
| Show / Hide XAML | F8 |
| Undo / Redo | Ctrl+Z / Ctrl+Y, or Ctrl+Shift+Z |
| Edit selected property | F2 |
| Delete selected node | Delete |
| Move sibling up / down | Alt+Up / Alt+Down |
| Indent / Unindent in the source editor | Tab / Shift+Tab |
| Move focus out of the source editor | Ctrl+Tab / Ctrl+Shift+Tab |

Undo and clipboard commands follow the current editing target: the source editor uses text history, while the canvas and tree use design history.

## Current scope

Designer supports single-node selection, layout editing, property writeback, document history, and independent preview. It does not yet offer multi-selection alignment, a zoom factor, event-code generation, LSP/completion, or business-data-source design. LumaUI XAML is a subset, not the full WPF or WinUI XAML platform.

This documentation was checked against source. The Windows Designer was not built or run in the current Linux environment. Native UI, DPI, IME, and drag/drop behavior require a Windows build and interactive verification.

Implementation references: [application and menus](../LumaDesigner/DesignerApp.cpp), [canvas interaction](../LumaDesigner/DesignerSurface.cpp), [toolbox and properties](../LumaDesigner/DesignerCatalog.cpp), [property editing](../LumaDesigner/DesignerPropertyList.cpp), [tree drops](../LumaDesigner/DesignerTreeDrop.cpp), and [file I/O](../LumaDesigner/DesignerDocument.cpp).

## Runtime screenshots

<!-- LUMA:DESIGNER:BEGIN -->
**0/6 native captures available.** Images include usage annotations. Remaining entries require capture; see [the capture record](../images/capture-result.json).
<!-- LUMA:DESIGNER:END -->
