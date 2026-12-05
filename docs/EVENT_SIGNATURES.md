# 回调声明摘录

原样归一化换行的公开 typedef；context/对象寿命约束见 EVENTS.md。

## Dispatcher

[声明头文件](../LumaUI/include/LumaUI/Core/Dispatcher.h)

```cpp
typedef void (*Callback)(void* context);
```

## TrayIcon

[声明头文件](../LumaUI/include/LumaUI/Platform/TrayIcon.h)

```cpp
typedef void (*EventHandler)(TrayIcon& sender, unsigned int mouseMessage, void* context);
typedef void (*MenuCommandHandler)(TrayIcon& sender, unsigned int commandId, void* context);
```

## Anchor

[声明头文件](../LumaUI/include/LumaUI/UI/Anchor.h)

```cpp
typedef void (*ActiveChangedHandler)(Anchor& sender, AnchorItem* item, void* context);
```

## Breadcrumb

[声明头文件](../LumaUI/include/LumaUI/UI/Breadcrumb.h)

```cpp
typedef void (*SegmentClickHandler)(Breadcrumb& sender, int index, const LKT::String& path, void* context);
typedef void (*PathCommittedHandler)(Breadcrumb& sender, const LKT::String& path, void* context);
```

## Button

[声明头文件](../LumaUI/include/LumaUI/UI/Button.h)

```cpp
typedef void (*ClickHandler)(Button& button, RoutedEventArgs& args, void* context);
```

## Carousel

[声明头文件](../LumaUI/include/LumaUI/UI/Carousel.h)

```cpp
typedef void (*SelectionChangedHandler)(Carousel& sender, int oldIndex, int newIndex, void* context);
```

## CheckBox

[声明头文件](../LumaUI/include/LumaUI/UI/CheckBox.h)

```cpp
typedef void (*StateChangedHandler)(CheckBox& sender, CheckState state, void* context);
```

## CodeEditor

[声明头文件](../LumaUI/include/LumaUI/UI/CodeEditor.h)

```cpp
typedef void (*ChangedHandler)(CodeEditor& sender, void* context);
```

## Collapse

[声明头文件](../LumaUI/include/LumaUI/UI/Collapse.h)

```cpp
typedef void (*ChangeHandler)(Collapse& sender, const LKT::String& activeKeys, void* context);
```

## CollapseItem

[声明头文件](../LumaUI/include/LumaUI/UI/CollapseItem.h)

```cpp
typedef void (*ExpandedChangedHandler)(CollapseItem&, bool expanded, void* context);
```

## ColorPicker

[声明头文件](../LumaUI/include/LumaUI/UI/ColorPicker.h)

```cpp
typedef void (*ColorChangedHandler)(ColorPicker& sender, const Color& color, void* context);
```

## ComboBox

[声明头文件](../LumaUI/include/LumaUI/UI/ComboBox.h)

```cpp
typedef void (*TextChangedHandler)(ComboBox& sender, const LKT::String& text, void* context);
typedef void (*MultiSelectionChangedHandler)(ComboBox& sender, void* context);
```

## DataGrid

[声明头文件](../LumaUI/include/LumaUI/UI/DataGrid.h)

```cpp
typedef void (*SelectionChangedHandler)(DataGrid& sender, int oldIndex, int newIndex, void* context);
typedef void (*RowEventHandler)(DataGrid& sender, int rowIndex, void* context);
typedef void (*ColumnHeaderClickHandler)(DataGrid& sender, int columnIndex, void* context);
typedef void (*ColumnWidthChangedHandler)( DataGrid& sender, int columnIndex, float oldWidth, float newWidth, void* context);
```

## DatePicker

[声明头文件](../LumaUI/include/LumaUI/UI/DatePicker.h)

```cpp
typedef void (*DateChangedHandler)(DatePicker& sender, const DateValue& date, void* context);
```

## FloatPanel

[声明头文件](../LumaUI/include/LumaUI/UI/FloatPanel.h)

```cpp
typedef void (*OpenChangedHandler)(FloatPanel& sender, bool open, void* context);
typedef void (*PositionChangedHandler)(FloatPanel& sender, Point position, FloatPanelEdge edge, void* context);
typedef bool (*OpeningHandler)(FloatPanel&, void* context);
typedef FloatPanelConfirmResult (*ConfirmHandler)(FloatPanel&, void* context);
typedef void (*CancelHandler)(FloatPanel&, void* context);
typedef void (*ActionHandler)(FloatPanel&, void* context);
typedef void (*AfterOpenChangedHandler)(FloatPanel&, bool open, void* context);
```

## Icon

[声明头文件](../LumaUI/include/LumaUI/UI/Icon.h)

```cpp
typedef void (*ClickHandler)(Icon& icon, RoutedEventArgs& args, void* context);
```

## ListView

[声明头文件](../LumaUI/include/LumaUI/UI/ListView.h)

```cpp
typedef int (*CompareHandler)(ListView& sender, int leftItemIndex, int rightItemIndex, void* context);
typedef bool (*GroupKeyHandler)(ListView& sender, int itemIndex, LKT::String& groupKey, void* context);
typedef void (*SelectionChangedHandler)(ListView& sender, int oldItemIndex, int newItemIndex, void* context);
typedef void (*ItemEventHandler)(ListView& sender, int itemIndex, void* context);
typedef void (*ColumnClickHandler)(ListView& sender, int columnIndex, void* context);
typedef void (*ItemInvokedHandler)(ListView&, int sourceIndex, const LKT::String&, void*);
typedef bool (*ItemMarkedHandler)(ListView&, int sourceIndex, const LKT::String&, void*);
typedef float (*ItemHeightProvider)(ListView&, int sourceIndex, void*);
typedef void (*ItemRenderHandler)( ListView&, RenderContext&, int sourceIndex, const LKT::String&, const Rect&, void*);
typedef void (*ItemReorderedHandler)(ListView&, int oldDisplayIndex, int newDisplayIndex, void*);
typedef void (*LoadMoreRequestedHandler)(ListView&, void*);
```

## Map

[声明头文件](../LumaUI/include/LumaUI/UI/Map.h)

```cpp
typedef void (*RegionEventHandler)(Map& sender, MapRegion* region, void* context);
typedef void (*AnchorEventHandler)(Map& sender, MapAnchor* anchor, void* context);
typedef void (*LayerChangedHandler)(Map& sender, MapLayer* layer, void* context);
```

## MenuBar

[声明头文件](../LumaUI/include/LumaUI/UI/MenuBar.h)

```cpp
typedef void (*MenuClickHandler)(MenuBar& sender, unsigned int id, void* context);
```

## Navigation

[声明头文件](../LumaUI/include/LumaUI/UI/Navigation.h)

```cpp
typedef void (*ItemClickHandler)(Navigation&, const LKT::String& key, void* context);
typedef void (*KeysChangedHandler)(Navigation&, const LKT::StringArray& keys, void* context);
typedef void (*SubMenuTitleClickHandler)(Navigation&, const LKT::String& key, void* context);
```

## PopupMenu

[声明头文件](../LumaUI/include/LumaUI/UI/PopupMenu.h)

```cpp
typedef void (*CommandHandler)(unsigned int commandId, void* context);
typedef void (*PathChangedHandler)(const unsigned int* subMenuIds, int count, void* context);
typedef void (*RootKeyHandler)(KeyEventArgs& args, void* context);
```

## Rate

[声明头文件](../LumaUI/include/LumaUI/UI/Rate.h)

```cpp
typedef void (*ValueChangedHandler)(Rate& sender, double value, void* context);
```

## Selector

[声明头文件](../LumaUI/include/LumaUI/UI/Selector.h)

```cpp
typedef void (*SelectionChangedHandler)(Selector& sender, int oldIndex, int newIndex, void* context);
```

## Slider

[声明头文件](../LumaUI/include/LumaUI/UI/Slider.h)

```cpp
typedef void (*ValueChangedHandler)(Slider& sender, double oldValue, double newValue, void* context);
typedef void (*ValuesChangedHandler)(Slider& sender, int activeHandle, void* context);
typedef void (*ChangeCompleteHandler)(Slider& sender, int activeHandle, void* context);
typedef void (*TooltipFormatter)( Slider& sender, int handleIndex, double value, LKT::String& text, void* context);
```

## Splitter

[声明头文件](../LumaUI/include/LumaUI/UI/Splitter.h)

```cpp
typedef void (*ResizeHandler)( Splitter& sender, int dividerIndex, float beforeSize, float afterSize, void* context);
```

## TabControl

[声明头文件](../LumaUI/include/LumaUI/UI/TabControl.h)

```cpp
typedef void (*HeaderHoverChangedHandler)(TabControl& sender, int oldIndex, int newIndex, void* context);
typedef void (*SelectionChangedHandler)(TabControl& sender, int oldIndex, int newIndex, void* context);
typedef TabItem* (*AddRequestedHandler)(TabControl& sender, void* context);
typedef bool (*CloseRequestedHandler)(TabControl& sender, int index, void* context);
typedef void (*HeaderMenuInvokedHandler)( TabControl& sender, int tabIndex, int menuIndex, const LKT::String& text, void* context);
```

## TextBlock

[声明头文件](../LumaUI/include/LumaUI/UI/TextBlock.h)

```cpp
typedef bool (*AlertClosingHandler)(TextBlock& sender, void* context);
typedef void (*AlertClosedHandler)(TextBlock& sender, void* context);
typedef void (*AlertActionHandler)(TextBlock& sender, unsigned int command, void* context);
typedef void (*ExpandedChangedHandler)(TextBlock& sender, bool expanded, void* context);
typedef void (*CopiedHandler)(TextBlock& sender, bool success, void* context);
```

## TextBox

[声明头文件](../LumaUI/include/LumaUI/UI/TextBox.h)

```cpp
typedef bool (*ContextMenuOpeningHandler)(TextBox& sender, PopupMenu& menu, void* context);
typedef void (*ContextMenuCommandHandler)(TextBox& sender, unsigned int commandId, void* context);
typedef void (*TextChangedHandler)(TextBox& sender, void* context);
typedef void (*SubmitHandler)(TextBox& sender, const LKT::String& text, void* context);
typedef void (*NumberChangedHandler)(TextBox& sender, double value, void* context);
typedef void (*SuggestionSelectedHandler)(TextBox& sender, const LKT::String& value, void* context);
typedef void (*SuggestionSearchHandler)(TextBox& sender, const LKT::String& value, void* context);
typedef InputValidationState (*InputValidatorHandler)( TextBox& sender, const LKT::String& value, bool finalValidation, LKT::String& message, void* context);
typedef void (*ValidationChangedHandler)(TextBox& sender, const InputValidationResult& result, void* context);
typedef void (*InputRejectedHandler)(TextBox& sender, InputValidationError reason, void* context);
```

## ToggleButton

[声明头文件](../LumaUI/include/LumaUI/UI/ToggleButton.h)

```cpp
typedef void (*CheckedChangedHandler)(ToggleButton& sender, bool checked, void* context);
```

## TreeView

[声明头文件](../LumaUI/include/LumaUI/UI/TreeView.h)

```cpp
typedef void (*SelectionChangedHandler)(TreeView& sender, int oldIndex, int newIndex, void* context);
typedef void (*NodeEventHandler)(TreeView& sender, int nodeIndex, void* context);
typedef void (*CheckChangedHandler)( TreeView& sender, int nodeIndex, bool checked, bool halfChecked, void* context);
typedef void (*DropHandler)(TreeView& sender, int dragIndex, int dropIndex, void* context);
```

## UIElement

[声明头文件](../LumaUI/include/LumaUI/UI/UIElement.h)

```cpp
typedef void (*InputEventHandler)(UIElement& sender, InputEventKind kind, const RoutedEventArgs& args, void* context);
typedef void (*PropertyChangedHandler)(UIElement& sender, const LKT::String& property, void* context);
```

## Window

[声明头文件](../LumaUI/include/LumaUI/Window/Window.h)

```cpp
typedef void (*CaptionChangedHandler)(Window& sender, void* context);
typedef void (*AcceleratorHandler)(Window& sender, unsigned int commandId, void* context);
```
