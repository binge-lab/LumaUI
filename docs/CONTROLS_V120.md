# LumaUI v1.2.0 control set

LumaUI v1.2.0 expands the common desktop-control baseline while keeping the framework windowless by default, Win32-native at the host boundary, and free of project-owned C++ templates, std/STL, WTL, ATL and MFC.

## Core visual hierarchy

- UIElement
  - FrameworkElement
    - TextBlock
    - Panel
      - StackPanel
      - Grid
      - Canvas
      - Border
      - GroupBox
      - TabControl
        - TabItem pages
    - ScrollViewer
    - Control
      - Button
        - ToggleButton
          - CheckBox
          - RadioButton
          - ToggleSwitch
      - TextBox
      - ItemsControl
        - Selector
          - ListBox
          - ComboBox
      - TreeView
      - MenuBar
      - Slider
      - ProgressBar
    - Separator

## Common controls available in v1.2.0

Button, CheckBox, RadioButton, ToggleSwitch, TextBox, ComboBox, ListBox, TreeView, MenuBar, Slider, ProgressBar, TabControl/TabItem, GroupBox, Border, Separator, ScrollViewer, TextBlock, StackPanel, Grid and Canvas.

Platform services continue to include ToolTip, PopupMenu and TrayIcon.

## Demo gallery

`Examples/LumaDemo/MainWindow.xaml` is a multi-page control gallery. Each tab focuses on one control or one scrolling primitive and demonstrates multiple properties or interaction states.


## RadioGroup (v1.14.0)
`RadioGroup` is a Panel that owns radio mutual exclusion and supports block segmented button layout with shared rounded external corners.
