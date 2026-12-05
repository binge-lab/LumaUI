# 当前公开 API 源码索引（v1.20.28）

由 `Tools/GenerateApiIndex.py` 从当前公开头文件生成。这里只列本类公开声明的方法名/回调签名；继承方法请看基类。方法名不是 XAML/Binding 属性承诺。内部重写、默认参数与所有权以链接头文件为准。

| 类型 / 头文件 | 直接声明的回调入口 | 读取接口（const候选） |
|---|---|---|
| **DoubleAnimation** · [Animation.h](../LumaUI/include/LumaUI/Core/Animation.h) | — | — |
| **AnimationManager** · [Animation.h](../LumaUI/include/LumaUI/Core/Animation.h) | — | `HasAnimations` |
| **Application** · [Application.h](../LumaUI/include/LumaUI/Core/Application.h) | — | `D2DFactory`, `DWriteFactory`, `GetDispatcher` |
| **BindingSpec** · [Binding.h](../LumaUI/include/LumaUI/Core/Binding.h) | — | — |
| **ActiveBinding** · [Binding.h](../LumaUI/include/LumaUI/Core/Binding.h) | — | — |
| **BindingManager** · [Binding.h](../LumaUI/include/LumaUI/Core/Binding.h) | — | `Count`, `FailedTransferCount`, `LastError`, `UnresolvedCount` |
| **CodeToken** · [CodeDocument.h](../LumaUI/include/LumaUI/Core/CodeDocument.h) | — | — |
| **CodeLine** · [CodeDocument.h](../LumaUI/include/LumaUI/Core/CodeDocument.h) | — | — |
| **CodeScope** · [CodeDocument.h](../LumaUI/include/LumaUI/Core/CodeDocument.h) | — | — |
| **CodeSnapshot** · [CodeDocument.h](../LumaUI/include/LumaUI/Core/CodeDocument.h) | — | — |
| **CodeDocument** · [CodeDocument.h](../LumaUI/include/LumaUI/Core/CodeDocument.h) | — | `Anchor`, `CanRedo`, `CanUndo`, `Caret`, `Language`, `Line`, `LineCount`, `LineFromOffset`, `LongestColumns`, `MaxLength`, `NextPosition`, `PhysicalLine`, `Scope`, `ScopeCount`, `SelectedText`, `SelectionEnd`, `SelectionStart`, `TabSize`, `Text`, `Token`, `TokenCount`, `VisibleCount` |
| **Dispatcher** · [Dispatcher.h](../LumaUI/include/LumaUI/Core/Dispatcher.h) | — | `CheckAccess`, `ThreadId` |
| **RoutedEventArgs** · [Events.h](../LumaUI/include/LumaUI/Core/Events.h) | — | — |
| **MouseEventArgs** · [Events.h](../LumaUI/include/LumaUI/Core/Events.h) | — | — |
| **MouseWheelEventArgs** · [Events.h](../LumaUI/include/LumaUI/Core/Events.h) | — | — |
| **ContextMenuEventArgs** · [Events.h](../LumaUI/include/LumaUI/Core/Events.h) | — | — |
| **KeyEventArgs** · [Events.h](../LumaUI/include/LumaUI/Core/Events.h) | — | — |
| **TextInputEventArgs** · [Events.h](../LumaUI/include/LumaUI/Core/Events.h) | — | — |
| **ImeCompositionEventArgs** · [Events.h](../LumaUI/include/LumaUI/Core/Events.h) | — | — |
| **FocusEventArgs** · [Events.h](../LumaUI/include/LumaUI/Core/Events.h) | — | — |
| **InputFormatOptions** · [InputFormatValidator.h](../LumaUI/include/LumaUI/Core/InputFormatValidator.h) | — | — |
| **InputValidationResult** · [InputFormatValidator.h](../LumaUI/include/LumaUI/Core/InputFormatValidator.h) | — | `Accepted` |
| **InputFormatValidator** · [InputFormatValidator.h](../LumaUI/include/LumaUI/Core/InputFormatValidator.h) | — | — |
| **MaskedInput** · [MaskedInput.h](../LumaUI/include/LumaUI/Core/MaskedInput.h) | — | `BuildExample`, `DefaultExample`, `Display`, `DisplayExample`, `FilledCount`, `FirstEmptySlot`, `IsComplete`, `IsConfigured`, `IsFilled`, `IsSlot`, `Length`, `NextGroup`, `NextSlot`, `Pattern`, `PreviousGroup`, `PreviousSlot`, `Profile`, `RawValue`, `SameSlots`, `SlotCount`, `Value` |
| **PropertyEngine** · [Property.h](../LumaUI/include/LumaUI/Core/Property.h) | — | — |
| **ResourceArchive** · [ResourceArchive.h](../LumaUI/include/LumaUI/Core/ResourceArchive.h) | — | `Contains`, `GetBytes`, `GetTextUtf8`, `IsLoaded`, `Password` |
| **PropertySetter** · [Resources.h](../LumaUI/include/LumaUI/Core/Resources.h) | — | — |
| **Style** · [Resources.h](../LumaUI/include/LumaUI/Core/Resources.h) | — | `BasedOn`, `Key`, `SetterAt`, `SetterCount`, `TargetType` |
| **ControlTemplate** · [Resources.h](../LumaUI/include/LumaUI/Core/Resources.h) | — | `Key`, `SetterAt`, `SetterCount`, `TargetType` |
| **ResourceValue** · [Resources.h](../LumaUI/include/LumaUI/Core/Resources.h) | — | — |
| **ResourceDictionary** · [Resources.h](../LumaUI/include/LumaUI/Core/Resources.h) | — | `ApplyStyle`, `ApplyTemplate`, `FindImplicitStyle`, `FindStyle`, `FindTemplate`, `FindValue`, `ResolveValue` |
| **ThemePalette** · [Theme.h](../LumaUI/include/LumaUI/Core/Theme.h) | — | — |
| **Brush** · [Brush.h](../LumaUI/include/LumaUI/Graphics/Brush.h) | — | `CreateNativeBrush` |
| **SolidColorBrush** · [Brush.h](../LumaUI/include/LumaUI/Graphics/Brush.h) | — | `CreateNativeBrush`, `GetColor` |
| **LinearGradientBrush** · [Brush.h](../LumaUI/include/LumaUI/Graphics/Brush.h) | — | `CreateNativeBrush`, `EndColor`, `EndPoint`, `StartColor`, `StartPoint` |
| **Color** · [Color.h](../LumaUI/include/LumaUI/Graphics/Color.h) | — | — |
| **Point** · [Geometry.h](../LumaUI/include/LumaUI/Graphics/Geometry.h) | — | — |
| **Size** · [Geometry.h](../LumaUI/include/LumaUI/Graphics/Geometry.h) | — | — |
| **Rect** · [Geometry.h](../LumaUI/include/LumaUI/Graphics/Geometry.h) | — | `Contains` |
| **Thickness** · [Geometry.h](../LumaUI/include/LumaUI/Graphics/Geometry.h) | — | — |
| **TextFlowMetrics** · [RenderContext.h](../LumaUI/include/LumaUI/Graphics/RenderContext.h) | — | — |
| **RenderContext** · [RenderContext.h](../LumaUI/include/LumaUI/Graphics/RenderContext.h) | — | `CreateRoundedGeometry`, `CreateSvgPathGeometry`, `DWriteFactory`, `GeometryContainsPoint`, `HitTestTextPoint`, `HitTestTextPosition`, `IsRectVisible`, `MeasureText`, `MeasureTextFlow`, `NativeTarget`, `RenderPassId` |
| **Clipboard** · [Clipboard.h](../LumaUI/include/LumaUI/Platform/Clipboard.h) | — | — |
| **ToolTip** · [ToolTip.h](../LumaUI/include/LumaUI/Platform/ToolTip.h) | — | — |
| **TrayIcon** · [TrayIcon.h](../LumaUI/include/LumaUI/Platform/TrayIcon.h) | `SetEventHandler`, `SetMenuCommandHandler` | `IsCreated`, `IsFlashing` |
| **Anchor** · [Anchor.h](../LumaUI/include/LumaUI/UI/Anchor.h) | `SetActiveChangedHandler` | `ActiveItem`, `Direction`, `TargetOffset` |
| **AnchorItem** · [AnchorItem.h](../LumaUI/include/LumaUI/UI/AnchorItem.h) | — | `IsActive`, `Level`, `QueryCursor`, `TargetName`, `TargetOffset`, `Title` |
| **AutoComplete** · [AutoComplete.h](../LumaUI/include/LumaUI/UI/AutoComplete.h) | — | — |
| **Badge** · [Badge.h](../LumaUI/include/LumaUI/UI/Badge.h) | — | `AcceptsPointerAction`, `AdornmentBounds`, `BadgeVisible`, `Count`, `DisplayText`, `Dot`, `IsDisplayed`, `Mode`, `Offset`, `OverflowCount`, `Placement`, `ProvidesOpaqueCoverage`, `RibbonHeight`, `RibbonInset`, `RibbonOverhang`, `ShowZero`, `Small`, `Status`, `Target`, `TargetName`, `Text` |
| **Border** · [Border.h](../LumaUI/include/LumaUI/UI/Border.h) | — | `BorderBeam` |
| **Breadcrumb** · [Breadcrumb.h](../LumaUI/include/LumaUI/UI/Breadcrumb.h) | `SetPathCommittedHandler`, `SetSegmentClickHandler` | `Editable`, `GetFocusVisual`, `IsEditing`, `Path`, `PathThrough`, `QueryCursor`, `SegmentCount` |
| **Button** · [Button.h](../LumaUI/include/LumaUI/UI/Button.h) | `SetClickHandler`, `SetSplitClickHandler` | `AcceptsPointerAction`, `Block`, `ColorMode`, `Danger`, `FontSize`, `GetFocusVisual`, `GetIconPlacement`, `Ghost`, `IconName`, `IsEnabled`, `Loading`, `QueryCursor`, `Shape`, `SizeMode`, `Split`, `SplitBounds`, `SplitEnabled`, `SplitIcon`, `SplitWidth`, `Text`, `Type`, `UsesCustomFocusVisual`, `Variant` |
| **Canvas** · [Canvas.h](../LumaUI/include/LumaUI/UI/Canvas.h) | — | — |
| **Carousel** · [Carousel.h](../LumaUI/include/LumaUI/UI/Carousel.h) | `SetSelectionChangedHandler` | `PresentsChild`, `QueryCursor`, `SelectedIndex` |
| **CheckBox** · [CheckBox.h](../LumaUI/include/LumaUI/UI/CheckBox.h) | `SetStateChangedHandler` | `GetFocusVisual`, `IsIndeterminate`, `IsThreeState`, `State` |
| **CodeEditor** · [CodeEditor.h](../LumaUI/include/LumaUI/UI/CodeEditor.h) | `SetChangedHandler` | `CanRedo`, `CanUndo`, `CaretIndex`, `ContextMenuEnabled`, `FoldingEnabled`, `FontFamily`, `FontSize`, `GetTextInputCaretRect`, `HasComposition`, `HorizontalOffset`, `IsInputEnabled`, `IsReadOnly`, `Language`, `LastFormatError`, `MaxLength`, `Model`, `QueryCursor`, `SelectedText`, `SelectionAnchor`, `SelectionLength`, `SelectionStart`, `ShowLineNumbers`, `SyntaxHighlighting`, `TabSize`, `Text`, `VerticalOffset` |
| **Collapse** · [Collapse.h](../LumaUI/include/LumaUI/UI/Collapse.h) | `SetChangeHandler` | `Accordion`, `ActiveKeys`, `AnimationDuration`, `AnimationEnabled`, `Bordered`, `Collapsible`, `ContentPadding`, `ExpandIconPlacement`, `FindItem`, `Ghost`, `HeaderHeight`, `ItemSpacing` |
| **CollapseItem** · [CollapseItem.h](../LumaUI/include/LumaUI/UI/CollapseItem.h) | `SetExpandedChangedHandler` | `AcceptsPointerAction`, `ArrowBounds`, `AutomationChildAt`, `AutomationChildCount`, `BodyBounds`, `Collapsible`, `ExpansionProgress`, `Extra`, `FocusVisualPadding`, `GetFocusVisual`, `Header`, `HeaderBounds`, `IconName`, `IsExpanded`, `Key`, `PresentsChild`, `ProvidesOpaqueCoverage`, `QueryCursor`, `ShowArrow` |
| **ColorPicker** · [ColorPicker.h](../LumaUI/include/LumaUI/UI/ColorPicker.h) | `SetColorChangedHandler` | `GetFocusVisual`, `IsOpen`, `QueryCursor`, `SelectedColor`, `Value` |
| **ComboBox** · [ComboBox.h](../LumaUI/include/LumaUI/UI/ComboBox.h) | `SetMultiSelectionChangedHandler`, `SetTextChangedHandler` | `AllowCustomValues`, `GetFocusVisual`, `GetTextInputCaretRect`, `IsEditable`, `IsOpen`, `IsValueSelected`, `MultiSelect`, `QueryCursor`, `SelectedValues`, `Text` |
| **ControlAppearanceState** · [Control.h](../LumaUI/include/LumaUI/UI/Control.h) | — | — |
| **Control** · [Control.h](../LumaUI/include/LumaUI/UI/Control.h) | — | `BackBrush`, `BackColor`, `BackgroundBrush`, `BorderEnabled`, `BorderStyle`, `BorderThickness`, `ChromeBorderEnabled`, `CornerRadius`, `DisabledBackColor`, `EffectiveForeground`, `FocusBackColor`, `Foreground`, `GetFocusVisual`, `HoverBackColor`, `IsInputEnabled`, `Padding`, `PressedBackColor`, `ProvidesOpaqueCoverage`, `UsesCustomFocusVisual` |
| **IDataGridSource** · [DataGrid.h](../LumaUI/include/LumaUI/UI/DataGrid.h) | — | `GetCellText`, `RowCount` |
| **DataGridColumn** · [DataGrid.h](../LumaUI/include/LumaUI/UI/DataGrid.h) | — | `Header`, `Width` |
| **DataGridRow** · [DataGrid.h](../LumaUI/include/LumaUI/UI/DataGrid.h) | — | `DataIndex` |
| **DataGrid** · [DataGrid.h](../LumaUI/include/LumaUI/UI/DataGrid.h) | `SetColumnHeaderClickHandler`, `SetColumnWidthChangedHandler`, `SetRowClickHandler`, `SetRowDoubleClickHandler`, `SetSelectionChangedHandler` | `ColumnAt`, `ColumnCount`, `ColumnResizable`, `ColumnWidth`, `DataSource`, `FirstRealizedDataIndex`, `FontSize`, `GetCellText`, `HeaderHeight`, `HorizontalOffset`, `QueryCursor`, `RealizedRowCount`, `RowCount`, `RowHeight`, `SelectedIndex`, `SelectionIndicatorY`, `VerticalOffset` |
| **DateValue** · [DatePicker.h](../LumaUI/include/LumaUI/UI/DatePicker.h) | — | `IsValid` |
| **DatePicker** · [DatePicker.h](../LumaUI/include/LumaUI/UI/DatePicker.h) | `SetDateChangedHandler` | `Date`, `GetFocusVisual`, `IsOpen`, `QueryCursor`, `Value` |
| **DockPane** · [Docking.h](../LumaUI/include/LumaUI/UI/Docking.h) | — | `Closable`, `FloatRect`, `GetFocusVisual`, `Pinnable`, `PreferredSize`, `Side`, `Title` |
| **DockManager** · [Docking.h](../LumaUI/include/LumaUI/UI/Docking.h) | — | `ActiveDragPane`, `PreviewSide` |
| **FloatPanel** · [FloatPanel.h](../LumaUI/include/LumaUI/UI/FloatPanel.h) | `SetActionHandler`, `SetAfterOpenChangedHandler`, `SetCancelHandler`, `SetConfirmHandler`, `SetOpenChangedHandler`, `SetOpeningHandler`, `SetPositionChangedHandler` | `AcceptsPointerAction`, `ActionText`, `ActualPlacement`, `Anchor`, `AnchorTarget`, `AnchorTargetName`, `Arrow`, `AutoAdjustOverflow`, `AutoCloseDelay`, `AutoCloseRemaining`, `AutoHide`, `AutoHideDelay`, `AutoHideDuration`, `AutoHideLineColor`, `AutoHideLineThickness`, `AutoHideRevealDelay`, `AutoHideRevealDistance`, `AutoHideState`, `AutoHideStripRect`, `BorderThickness`, `CancelDisabled`, `CancelText`, `Closable`, `CloseOnOutsideClick`, `Confirmation`, `ConfirmationId`, `CornerRadius`, `Description`, `Disabled`, `DragHandleHeight`, `DragHandleVisible`, `DrawerClosable`, `DrawerCloseBounds`, `DrawerDuration`, `DrawerKeyboard`, `DrawerMask`, `DrawerMaskClosable`, `DrawerMaskColor`, `DrawerPlacement`, `DrawerProgress`, `DrawerSize`, `EdgeMargin`, `FocusVisualPadding`, `GetFocusVisual`, `GetOrientation`, `HasIconColor`, `HasPlacementTarget`, `IconColor`, `IconName`, `IsAutoHidden`, `IsConfirmPending`, `IsDragging`, `IsDrawerAnimating`, `IsInputEnabled`, `IsModalPresentation`, `IsOpen`, `IsPresented`, `KeyboardDismiss`, `Mask`, `MaskClosable`, `Mode`, `Offset`, `OkDanger`, `OkDisabled`, `OkText`, `OkType`, `Padding`, `PauseOnHover`, `Placement`, `PlacementTarget`, `PlacementTargetAvailable`, `PlacementTargetName`, `Position`, `PresentationBounds`, `ProvidesOpaqueCoverage`, `QueryCursor`, `ShowAutoCloseProgress`, `ShowCancel`, `ShowIcon`, `SnapEdges`, `SnappedEdge`, `Spacing`, `Title`, `Tone`, `TransitionDuration`, `Trigger` |
| **FrameworkElement** · [FrameworkElement.h](../LumaUI/include/LumaUI/UI/FrameworkElement.h) | — | — |
| **GridLength** · [Grid.h](../LumaUI/include/LumaUI/UI/Grid.h) | — | — |
| **GridLengthArray** · [Grid.h](../LumaUI/include/LumaUI/UI/Grid.h) | — | `Count`, `IsEmpty` |
| **Grid** · [Grid.h](../LumaUI/include/LumaUI/UI/Grid.h) | — | `ActualColumnSize`, `ActualRowSize`, `ColumnLength`, `Columns`, `Padding`, `RowLength`, `Rows` |
| **GroupBox** · [GroupBox.h](../LumaUI/include/LumaUI/UI/GroupBox.h) | — | `Header` |
| **IconDefinition** · [Icon.h](../LumaUI/include/LumaUI/UI/Icon.h) | — | — |
| **Icon** · [Icon.h](../LumaUI/include/LumaUI/UI/Icon.h) | `SetClickHandler` | `AcceptsPointerAction`, `Data`, `HoverColor`, `IconName`, `IconSize`, `PressedColor`, `QueryCursor`, `Rotation`, `Spin` |
| **ImageControl** · [ImageControl.h](../LumaUI/include/LumaUI/UI/ImageControl.h) | — | `GetImageAlignmentX`, `GetImageAlignmentY`, `ImageOpacity`, `Interpolation`, `IsLoaded`, `IsSourceLoaded`, `PixelHeight`, `PixelWidth`, `Source`, `Stretch` |
| **ItemsControl** · [ItemsControl.h](../LumaUI/include/LumaUI/UI/ItemsControl.h) | — | `FontSize`, `ItemAt`, `ItemCount`, `ItemHeight` |
| **IListViewSource** · [ListView.h](../LumaUI/include/LumaUI/UI/ListView.h) | — | `GetItemDescription`, `GetItemIcon`, `GetItemText`, `ItemCount` |
| **ListViewColumn** · [ListView.h](../LumaUI/include/LumaUI/UI/ListView.h) | — | `Header`, `Width` |
| **ListView** · [ListView.h](../LumaUI/include/LumaUI/UI/ListView.h) | `SetColumnClickHandler`, `SetGroupKeyHandler`, `SetItemClickHandler`, `SetItemDoubleClickHandler`, `SetItemInvokedHandler`, `SetItemMarkedHandler`, `SetItemRenderHandler`, `SetItemReorderedHandler`, `SetLoadMoreRequestedHandler`, `SetSelectionChangedHandler`, `SetSortCompareHandler` | `CachedGroupNameCount`, `ColumnAt`, `ColumnCount`, `ColumnWidth`, `ContentHeight`, `DataSource`, `DisplayIndexOfItem`, `DisplayItemCount`, `DragSortEnabled`, `FirstRealizedItemIndex`, `FontSize`, `GetItemDescription`, `GetItemIcon`, `GetItemText`, `GetSelectedItemText`, `GroupCount`, `GroupDirection`, `GroupHeaderHeight`, `GroupKeyProvider`, `GroupingEnabled`, `HasMoreItems`, `HeaderHeight`, `HitTestItem`, `HorizontalOffset`, `HoveredIndex`, `IconCellHeight`, `IconCellWidth`, `IndexCacheBytes`, `ItemAtDisplayIndex`, `ItemBounds`, `ItemCount`, `LastBuildSucceeded`, `ListCellWidth`, `ListLayout`, `LoadMoreThreshold`, `QueryCursor`, `RealizedItemCount`, `RealizedItemEstimate`, `RowHeight`, `SelectedIndex`, `SelectionAnimationEnabled`, `SelectionIndicatorY`, `SelectionVisualEnabled`, `SortColumn`, `SortDirection`, `StickyGroupHeaders`, `TileCellWidth`, `TileHeight`, `UsesImplicitOrder`, `VerticalOffset`, `ViewMode` |
| **MapRegion** · [Map.h](../LumaUI/include/LumaUI/UI/Map.h) | — | `ChildLayerId`, `FillColor`, `HasExplicitFill`, `Id`, `Name`, `PathCount` |
| **MapAnchor** · [Map.h](../LumaUI/include/LumaUI/UI/Map.h) | — | `ColorValue`, `Description`, `HasExplicitColor`, `IconName`, `MinimumZoom`, `Name`, `X`, `Y` |
| **MapLayer** · [Map.h](../LumaUI/include/LumaUI/UI/Map.h) | — | `AnchorAt`, `AnchorCount`, `ClipSvgPath`, `Id`, `Level`, `RegionAt`, `RegionCount`, `Title`, `ViewBoxHeight`, `ViewBoxWidth` |
| **Map** · [Map.h](../LumaUI/include/LumaUI/UI/Map.h) | `SetAnchorHoveredHandler`, `SetAnchorInvokedHandler`, `SetLayerChangedHandler`, `SetRegionHoveredHandler`, `SetRegionInvokedHandler` | `CanNavigateUp`, `CurrentLayer`, `GetFocusVisual`, `HoveredAnchor`, `HoveredRegion`, `LayerById`, `Zoom` |
| **MenuBarItem** · [MenuBar.h](../LumaUI/include/LumaUI/UI/MenuBar.h) | — | — |
| **MenuBar** · [MenuBar.h](../LumaUI/include/LumaUI/UI/MenuBar.h) | `SetMenuClickHandler` | `ItemBounds`, `QueryCursor`, `WantsPopupOwnerPointerRouting` |
| **Navigation** · [Navigation.h](../LumaUI/include/LumaUI/UI/Navigation.h) | `SetItemClickHandler`, `SetOpenChangedHandler`, `SetSelectionChangedHandler`, `SetSubMenuTitleClickHandler` | `AcceptsPointerAction`, `Accordion`, `Collapsed`, `CollapsedToolTips`, `CollapsedWidth`, `Enabled`, `FindItem`, `FocusedKey`, `FontSize`, `GetKeyPath`, `HoveredKey`, `InlineCollapsed`, `InlineIndent`, `IsCollapsedRail`, `IsInputEnabled`, `IsSelected`, `ItemBounds`, `ItemCount`, `ItemHeight`, `KeepOwnedPopupOnPointerDown`, `Mode`, `Multiple`, `OpenKeys`, `OverflowButtonBounds`, `ProvidesOpaqueCoverage`, `QueryCursor`, `RootAt`, `RootCount`, `Selectable`, `SelectedKey`, `SelectedKeys`, `SubMenuCloseDelay`, `SubMenuOpenDelay`, `Theme`, `TriggerSubMenuAction`, `UsesCustomFocusVisual`, `VerticalOffset`, `VisibleRowCount`, `WantsPopupOwnerPointerRouting` |
| **NavigationItem** · [NavigationItem.h](../LumaUI/include/LumaUI/UI/NavigationItem.h) | — | `ChildAt`, `ChildCount`, `Danger`, `Dashed`, `Enabled`, `Extra`, `IconName`, `Key`, `Label`, `Parent`, `Selectable`, `Selected`, `Theme`, `Title`, `Type` |
| **Panel** · [Panel.h](../LumaUI/include/LumaUI/UI/Panel.h) | — | `AutomationChildAt`, `AutomationChildCount`, `BackBrush`, `BackColor`, `BackgroundBrush`, `ChildAt`, `ChildCount`, `ProvidesOpaqueCoverage` |
| **PopupMenuItem** · [PopupMenu.h](../LumaUI/include/LumaUI/UI/PopupMenu.h) | — | — |
| **PopupMenu** · [PopupMenu.h](../LumaUI/include/LumaUI/UI/PopupMenu.h) | `PathHandler`, `SetPathChangedHandler`, `SetRootKeyHandler` | `HasPalette`, `ItemAt`, `ItemCount`, `LeadingAlignment`, `MaximumDepth`, `Palette`, `PathContext`, `PathHandler`, `RootKey`, `RootKeyContext`, `Show`, `ShowAdjacent`, `ShowAtCursor`, `SubMenuClick`, `SubMenuCloseDelay`, `SubMenuOpenDelay` |
| **ProgressBar** · [ProgressBar.h](../LumaUI/include/LumaUI/UI/ProgressBar.h) | — | `AnimationDuration`, `AnimationEnabled`, `DisplayedValue`, `GapDegree`, `GapPlacement`, `IsAnimating`, `Maximum`, `Minimum`, `ProgressType`, `ProvidesOpaqueCoverage`, `RoundCaps`, `ShowValue`, `Status`, `StepGap`, `Steps`, `StrokeWidth`, `Value` |
| **RadioButton** · [RadioButton.h](../LumaUI/include/LumaUI/UI/RadioButton.h) | — | `GetFocusVisual`, `GroupName`, `RadioStyle`, `VariantMode` |
| **RadioGroup** · [RadioGroup.h](../LumaUI/include/LumaUI/UI/RadioGroup.h) | — | `Block`, `CornerRadius`, `GetOrientation`, `IsFirstRadio`, `IsLastRadio`, `UsesButtonPresentation` |
| **Rate** · [Rate.h](../LumaUI/include/LumaUI/UI/Rate.h) | `SetValueChangedHandler` | `Count`, `IsInputEnabled`, `QueryCursor`, `Value` |
| **ScrollState** · [ScrollViewer.h](../LumaUI/include/LumaUI/UI/ScrollViewer.h) | — | `Extent`, `MaxOffset`, `Offset`, `ThumbOffset`, `ThumbSize`, `Viewport` |
| **OverlayScrollBars** · [ScrollViewer.h](../LumaUI/include/LumaUI/UI/ScrollViewer.h) | — | `Draw`, `IsDragging`, `IsInteractiveAt`, `PointerWithin`, `Thickness` |
| **ScrollViewer** · [ScrollViewer.h](../LumaUI/include/LumaUI/UI/ScrollViewer.h) | — | `AutomationChildAt`, `AutomationChildCount`, `Content`, `HorizontalOffset`, `HorizontalScrollEnabled`, `QueryCursor`, `ShowScrollBars`, `VerticalOffset` |
| **Selector** · [Selector.h](../LumaUI/include/LumaUI/UI/Selector.h) | `SetSelectionChangedHandler` | `SelectedIndex`, `SelectedItem` |
| **Separator** · [Separator.h](../LumaUI/include/LumaUI/UI/Separator.h) | — | `Resizable` |
| **Slider** · [Slider.h](../LumaUI/include/LumaUI/UI/Slider.h) | `SetChangeCompleteHandler`, `SetValueChangedHandler`, `SetValuesChangedHandler` | `ActiveHandle`, `Dots`, `DraggableTrack`, `Editable`, `GetFocusVisual`, `GetOrientation`, `HandleCount`, `HandleDisabled`, `HandleValue`, `Included`, `IsEnabled`, `IsInputEnabled`, `KeyboardEnabled`, `MarkCount`, `Maximum`, `MaximumHandleCount`, `Minimum`, `MinimumHandleCount`, `QueryCursor`, `Range`, `Reverse`, `Step`, `StepToMarksOnly`, `TooltipAutoAdjustOverflow`, `TooltipMode`, `TooltipPlacement`, `Value` |
| **Splitter** · [Splitter.h](../LumaUI/include/LumaUI/UI/Splitter.h) | `SetResizeEndHandler`, `SetResizeHandler`, `SetResizeStartHandler` | `DividerSize`, `GetOrientation`, `Lazy`, `QueryCursor`, `ShowCollapsibleIcon` |
| **SplitterPanel** · [SplitterPanel.h](../LumaUI/include/LumaUI/UI/SplitterPanel.h) | — | `Collapsed`, `Collapsible`, `DefaultSize`, `MaximumSize`, `MinimumSize`, `PaneSize`, `Resizable` |
| **StackPanel** · [StackPanel.h](../LumaUI/include/LumaUI/UI/StackPanel.h) | — | `GetOrientation`, `Padding`, `Spacing` |
| **TabControl** · [TabControl.h](../LumaUI/include/LumaUI/UI/TabControl.h) | `SetAddRequestedHandler`, `SetCloseRequestedHandler`, `SetHeaderHoverChangedHandler`, `SetHeaderMenuInvokedHandler`, `SetSelectionChangedHandler` | `AcceptsPointerAction`, `Editable`, `GetFocusVisual`, `HeaderAppearance`, `HeaderMinWidth`, `HeaderWidth`, `HoverBackColor`, `HoverBorderColor`, `HoverTextColor`, `HoveredHeaderIndex`, `HoveredHeaderPart`, `Placement`, `PresentsChild`, `PressedBackColor`, `PressedBorderColor`, `PressedTextColor`, `QueryCursor`, `SelectedIndex`, `SelectionIndicatorHeight`, `SelectionIndicatorWidth`, `SelectionIndicatorX`, `SelectionIndicatorY`, `ShowAddButton`, `TypeMode`, `WantsPopupOwnerPointerRouting` |
| **TabItem** · [TabItem.h](../LumaUI/include/LumaUI/UI/TabItem.h) | — | `Closable`, `HasHeaderMenu`, `Header`, `HeaderAppearance`, `HeaderMenuItems`, `HeaderWidth`, `HoverBackColor`, `HoverBorderColor`, `HoverTextColor`, `IconName`, `PressedBackColor`, `PressedBorderColor`, `PressedTextColor`, `TabEnabled` |
| **TabHeaderHit** · [TabTypes.h](../LumaUI/include/LumaUI/UI/TabTypes.h) | — | — |
| **TabHeaderAppearance** · [TabTypes.h](../LumaUI/include/LumaUI/UI/TabTypes.h) | — | — |
| **TextBlock** · [TextBlock.h](../LumaUI/include/LumaUI/UI/TextBlock.h) | `SetAlertActionHandler`, `SetAlertClosedHandler`, `SetAlertClosingHandler`, `SetCopiedHandler`, `SetExpandedChangedHandler` | `AcceptsPointerAction`, `ActionDisabled`, `ActionText`, `AlertIcon`, `AutomationChildAt`, `AutomationChildCount`, `Banner`, `BorderEnabled`, `ChildAt`, `ChildCount`, `Closable`, `CloseDisabled`, `CloseDuration`, `CloseIcon`, `CloseText`, `Copyable`, `CornerRadius`, `Description`, `DescriptionFontSize`, `DisplayText`, `DividerStyle`, `DividerThickness`, `Ellipsis`, `EllipsisRows`, `Expandable`, `Expanded`, `FontSize`, `GetAlertType`, `GetAlertVariant`, `GetDividerOrientation`, `HasOverflow`, `IsAlert`, `IsClosed`, `IsClosing`, `IsEnabled`, `IsInputEnabled`, `Mode`, `ProvidesOpaqueCoverage`, `QueryCursor`, `ShowIcon`, `Text`, `TextWrapping`, `Title`, `TitlePlacement` |
| **TextBox** · [TextBox.h](../LumaUI/include/LumaUI/UI/TextBox.h) | `SetContextMenuCommandHandler`, `SetContextMenuOpeningHandler`, `SetInputRejectedHandler`, `SetInputValidatorHandler`, `SetNumberChangedHandler`, `SetSubmitHandler`, `SetSuggestionSearchHandler`, `SetSuggestionSelectedHandler`, `SetTextChangedHandler`, `SetValidationChangedHandler` | `AcceptsReturn`, `AllowClear`, `AllowIPv6ZoneId`, `AutoSize`, `AutoSizeMaxRows`, `AutoSizeMinRows`, `BlockInvalidSubmit`, `BuildDefaultContextMenu`, `CanExecuteEditCommand`, `CanRedo`, `CanUndo`, `CaretIndex`, `ChangeOnWheel`, `CharacterCase`, `ClampOnBlur`, `CodeFolding`, `CodeFormatError`, `CodeModel`, `CodeTabSize`, `ContextMenuEnabled`, `DecimalSeparator`, `EditMode`, `EffectiveStatus`, `ExactLength`, `FilterInput`, `FontSize`, `GetTextInputCaretRect`, `HasMaximum`, `HasMinimum`, `HasSearchButton`, `HasSelection`, `HorizontalOffset`, `InputFormat`, `InputMask`, `InputMode`, `IsCodeMode`, `IsContextMenuOpen`, `IsEnabled`, `IsInputValid`, `IsMaskComplete`, `IsMaskedInput`, `IsNumberMode`, `IsPassword`, `IsReadOnly`, `Language`, `MaskDisplayText`, `MaskExample`, `MaskExampleApplied`, `MaskGhostOpacity`, `MaskPromptChar`, `MaskedText`, `MaxLength`, `Maximum`, `MinLength`, `Minimum`, `NormalizeOnCommit`, `NumberControls`, `NumberKeyboard`, `PasswordRevealButton`, `PasswordVisible`, `Placeholder`, `Precision`, `Prefix`, `QueryCursor`, `RawInputText`, `Required`, `SearchButtonText`, `SelectedText`, `SelectionLength`, `SelectionStart`, `ShowCount`, `ShowLineNumbers`, `SizeMode`, `Status`, `Step`, `Suffix`, `Suggestions`, `SuggestionsEnabled`, `SyntaxHighlighting`, `Text`, `TrimInput`, `TryGetNumberValue`, `ValidationErrorText`, `ValidationMessage`, `ValidationResult`, `ValidationState`, `ValidationTrigger`, `Variant`, `VerticalOffset`, `WordWrap` |
| **Timeline** · [Timeline.h](../LumaUI/include/LumaUI/UI/Timeline.h) | — | — |
| **TimelineItem** · [TimelineItem.h](../LumaUI/include/LumaUI/UI/TimelineItem.h) | — | `EffectiveDotColor`, `IconName`, `Loading`, `Text`, `Title` |
| **ToggleButton** · [ToggleButton.h](../LumaUI/include/LumaUI/UI/ToggleButton.h) | `SetCheckedChangedHandler` | `IsChecked` |
| **ToggleSwitch** · [ToggleSwitch.h](../LumaUI/include/LumaUI/UI/ToggleSwitch.h) | — | `CheckedText`, `GetFocusVisual`, `RotateIcon`, `UncheckedText` |
| **TreeNode** · [TreeView.h](../LumaUI/include/LumaUI/UI/TreeView.h) | — | — |
| **ITreeViewSource** · [TreeView.h](../LumaUI/include/LumaUI/UI/TreeView.h) | — | `GetNodeIcon`, `GetNodeText`, `HasChildren`, `IsCheckboxDisabled`, `IsInitiallyExpanded`, `IsNodeDisabled`, `IsNodeSelectable`, `NodeCount`, `ParentIndex` |
| **TreeView** · [TreeView.h](../LumaUI/include/LumaUI/UI/TreeView.h) | `SetCheckChangedHandler`, `SetDropHandler`, `SetExpandChangedHandler`, `SetLoadRequestedHandler`, `SetSelectionChangedHandler` | `DataSource`, `FirstRealizedNodeIndex`, `GetNodeText`, `HitTestNode`, `IsNodeChecked`, `IsNodeExpanded`, `IsNodeHalfChecked`, `IsNodeSwitcherAt`, `IsScrollBarAt`, `NodeAt`, `NodeBounds`, `NodeCount`, `NodeCountValue`, `QueryCursor`, `RealizedRowCount`, `SelectedIndex`, `SelectionIndicatorY`, `VerticalOffset`, `VirtualSourceMode`, `VisibleNodeCountValue` |
| **UIElement** · [UIElement.h](../LumaUI/include/LumaUI/UI/UIElement.h) | `SetInputEventHandler`, `SetPropertyChangedHandler` | `AcceptsPointerAction`, `AdornedBounds`, `AutomationChildAt`, `AutomationChildCount`, `BackBrush`, `BackColor`, `BindingAt`, `BindingCount`, `BorderEnabled`, `BorderStyle`, `BorderThickness`, `Bounds`, `CanvasLeft`, `CanvasTop`, `CaptionHitTestValue`, `CheckAccess`, `ClipCornerRadius`, `ClipPath`, `ClipPathViewBoxHeight`, `ClipPathViewBoxWidth`, `ClipToBounds`, `ContainsPopupPoint`, `CornerRadius`, `Cursor`, `DesiredSize`, `DisabledBackColor`, `FocusBackColor`, `FocusBorderColor`, `FocusBorderStyle`, `FocusBorderThickness`, `FocusVisualPadding`, `Focusable`, `GetFocusVisual`, `GetFocusVisualStyle`, `GetHorizontalAlignment`, `GetTextInputCaretRect`, `GetVerticalAlignment`, `GridColumn`, `GridColumnSpan`, `GridRow`, `GridRowSpan`, `Height`, `HoverBackColor`, `IsFocused`, `IsInputEnabled`, `IsPointerWithin`, `IsPressed`, `IsTabStop`, `KeepOwnedPopupOnPointerDown`, `Margin`, `Name`, `Opacity`, `OwningWindow`, `Parent`, `PresentsChild`, `PressedBackColor`, `ProvidesOpaqueCoverage`, `QueryCapturedCursor`, `QueryCursor`, `ResolveThemeColor`, `TabIndex`, `ToolTipDelay`, `ToolTipText`, `UsesCustomFocusVisual`, `WantsPopupKeyboardRouting`, `WantsPopupOwnerPointerRouting`, `WasRenderedInCurrentWindowPass`, `Width` |
| **Watermark** · [Watermark.h](../LumaUI/include/LumaUI/UI/Watermark.h) | — | `Inherit` |
| **WrapPanel** · [WrapPanel.h](../LumaUI/include/LumaUI/UI/WrapPanel.h) | — | `GetOrientation`, `HorizontalSpacing`, `ItemHeight`, `ItemWidth`, `Padding`, `VerticalSpacing` |
| **WindowOptions** · [Window.h](../LumaUI/include/LumaUI/Window/Window.h) | — | — |
| **Window** · [Window.h](../LumaUI/include/LumaUI/Window/Window.h) | `SetCaptionChangedHandler` | `ActiveModalPanel`, `Animations`, `AssetBaseDirectory`, `AssetResources`, `AutomationRootAt`, `AutomationRootCount`, `BackColor`, `Background`, `BadgeAt`, `BadgeCount`, `CaptionContent`, `CaptionHeight`, `CheckAccess`, `ClientDipToScreen`, `Content`, `CurrentFps`, `CurrentRenderPassId`, `DipToPixelsValue`, `Dpi`, `DpiScale`, `ElementScreenRect`, `FindName`, `FloatPanelAt`, `FloatPanelCount`, `FloatPanelViewport`, `FocusTransitionAnimating`, `FocusedElement`, `FpsOverlayEnabled`, `FrostedGlassBlurRadius`, `FrostedGlassCacheMargin`, `FrostedGlassCaptureExclusionActive`, `FrostedGlassEnabled`, `FrostedGlassGpuAccelerated`, `FrostedGlassInteractiveFps`, `FrostedGlassMoveResizeModeValue`, `FrostedGlassOutlineThickness`, `FrostedGlassPreferGpu`, `FrostedGlassQualityMode`, `FrostedGlassTint`, `FrostedGlassWorkerActive`, `FrostedGlassWorkerBusy`, `Handle`, `HasModal`, `HasPopup`, `HasThemeAccentOverride`, `HitTestScreenPoint`, `IsPopupOpenFor`, `IsVisible`, `IsWindowMaximized`, `IsWindowMinimized`, `LastFrameMs`, `OwnerHandle`, `PixelsToDipValue`, `PlacementTargetViewport`, `PopupContent`, `QuitOnClose`, `ResolveAssetPath`, `Resources`, `ScreenPixelToClientDip`, `SystemCaptionButtons`, `SystemCaptionButtonsBounds`, `SystemCaptionButtonsComposited`, `SystemCaptionButtonsWidth`, `Theme`, `ThemeColorValue`, `ThemePaletteValue`, `Title` |
| **XamlDiagnostic** · [XamlReader.h](../LumaUI/include/LumaUI/Xaml/XamlReader.h) | — | — |
| **XamlWindowLoadOptions** · [XamlReader.h](../LumaUI/include/LumaUI/Xaml/XamlReader.h) | — | — |
| **XamlReader** · [XamlReader.h](../LumaUI/include/LumaUI/Xaml/XamlReader.h) | — | — |

## 实际字面量属性通知

下面仅提取生产实现中 `NotifyPropertyChanged(L"...")` 的字面量调用；变量属性名、继承通知和条件分支请阅读实现。存在setter不代表一定通知。

| 实现文件 | 通知名称 |
|---|---|
| [Badge.cpp](../LumaUI/src/Badge.cpp) | `Count` |
| [Carousel.cpp](../LumaUI/src/Carousel.cpp) | `SelectedIndex` |
| [CheckBox.cpp](../LumaUI/src/CheckBox.cpp) | `CheckState`, `IsIndeterminate` |
| [CodeEditor.cpp](../LumaUI/src/CodeEditor.cpp) | `CodeFormatError`, `FoldingEnabled`, `FontFamily`, `FontSize`, `IsEnabled`, `IsReadOnly`, `Language`, `ShowLineNumbers`, `SyntaxHighlighting`, `TabSize`, `Text` |
| [Collapse.cpp](../LumaUI/src/Collapse.cpp) | `ActiveKeys` |
| [CollapseItem.cpp](../LumaUI/src/CollapseItem.cpp) | `IsExpanded`, `Key` |
| [ColorPicker.cpp](../LumaUI/src/ColorPicker.cpp) | `Color`, `Value` |
| [ComboBox.cpp](../LumaUI/src/ComboBox.cpp) | `IsEditable`, `SelectedValues`, `Text` |
| [Control.cpp](../LumaUI/src/Control.cpp) | `Back`, `BackColor`, `DisabledBackColor`, `FocusBackColor`, `HoverBackColor`, `PressedBackColor` |
| [DataGrid.cpp](../LumaUI/src/DataGrid.cpp) | `RowCount`, `SelectedIndex` |
| [DatePicker.cpp](../LumaUI/src/DatePicker.cpp) | `Date`, `Value` |
| [FloatPanel.cpp](../LumaUI/src/FloatPanel.cpp) | `AutoHide`, `AutoHideState`, `IsAutoHidden`, `IsOpen` |
| [FloatPanelDrawer.cpp](../LumaUI/src/FloatPanelDrawer.cpp) | `IsOpen` |
| [Icon.cpp](../LumaUI/src/Icon.cpp) | `HoverColor`, `PressedColor` |
| [ImageControl.cpp](../LumaUI/src/ImageControl.cpp) | `Source` |
| [ListView.cpp](../LumaUI/src/ListView.cpp) | `SelectedIndex`, `SelectedItem` |
| [Navigation.cpp](../LumaUI/src/Navigation.cpp) | `Collapsed`, `InlineCollapsed`, `Mode`, `OpenKeys`, `SelectedKey`, `SelectedKeys` |
| [ProgressBar.cpp](../LumaUI/src/ProgressBar.cpp) | `Value` |
| [Rate.cpp](../LumaUI/src/Rate.cpp) | `Value` |
| [Selector.cpp](../LumaUI/src/Selector.cpp) | `SelectedIndex`, `SelectedItem` |
| [Slider.cpp](../LumaUI/src/Slider.cpp) | `Value`, `Values` |
| [TabControl.cpp](../LumaUI/src/TabControl.cpp) | `SelectedIndex` |
| [TextBlock.cpp](../LumaUI/src/TextBlock.cpp) | `AlertType`, `Description`, `FontSize`, `IsClosed`, `Mode`, `Text`, `Title` |
| [TextBlockParagraph.cpp](../LumaUI/src/TextBlockParagraph.cpp) | `Expanded` |
| [TextBox.cpp](../LumaUI/src/TextBox.cpp) | `CodeFolding`, `CodeLanguage`, `CodeTabSize`, `ContextMenuEnabled`, `InputEditMode`, `InputFormat`, `InputMask`, `InputMode`, `IsInputValid`, `MaskComplete`, `MaskDisplayText`, `MaskExample`, `MaskExampleApplied`, `MaskGhostOpacity`, `MaskedText`, `MaxLength`, `NumberValue`, `RawInputText`, `Required`, `ShowLineNumbers`, `SyntaxHighlighting`, `Text`, `ValidationMessage`, `ValidationState` |
| [ToggleButton.cpp](../LumaUI/src/ToggleButton.cpp) | `IsChecked` |
| [TreeView.cpp](../LumaUI/src/TreeView.cpp) | `SelectedIndex` |
| [UIElement.cpp](../LumaUI/src/UIElement.cpp) | `ClipPath`, `ClipPathViewBoxHeight`, `ClipPathViewBoxWidth`, `Height`, `Margin`, `Name`, `Opacity`, `ToolTip`, `Width` |

完整回调参数见 [EVENT_SIGNATURES](EVENT_SIGNATURES.md)，可机器读取的结果见 [api-index.json](api-index.json)。
