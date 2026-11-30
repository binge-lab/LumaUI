# LumaSln v1.20.4 — 控件树与 Tab 页头图标

基线：LumaSln v1.20.3。此次只增加和接入图标，不修改输入、菜单、Navigation 收起态、Tab 命中及 Splitter 的交互实现。

## 1. 覆盖范围

现有 40 个主控件展示页均配置不同的语义图标。左侧 7 个分类也使用分类图标，分类叶子与对应 TabItem 共用同一个 IconName。所有 100 个 XAML TabItem（含内层演示子页）都有图标；原有内层显式图标保留。动态 Add 的示例页使用 ControlTabItem。

新增 56 个共享 SVG 符号，包含 40 个展示页符号及 16 个基础/组合控件符号。它们是 Icon 内置表的一部分，不需要图片文件、字体文件、外部图标包或联网。旧的 57 个名称与枚举索引保持不变，新增符号追加到后面。

这不会自动给每一个 Button/TextBox 实例加上内容图标，图标用于控件类型标识，可通过 Icon、TabItem.Icon、TreeView 节点 Icon 等已有接口显式使用。

## 2. 主展示页映射

| 页头 | 图标名称 | 含义 |
|---|---|---|
| Themes | `ControlTheme` | 主题配色 |
| Icons | `ControlIcon` | 矢量图标 |
| Image | `ControlImage` | 图像 |
| Focus | `ControlFocus` | 焦点 |
| Cursors | `ControlCursor` | 光标 |
| Button | `ControlButton` | 按钮 |
| FloatButton | `ControlFloatButton` | 悬浮操作按钮 |
| CheckBox | `ControlCheckBox` | 复选框 |
| Radio | `ControlRadioButton` | 单选按钮 |
| Toggle | `ControlToggleSwitch` | 开关 |
| Input | `ControlTextBox` | 输入框 |
| ComboBox | `ControlComboBox` | 下拉框 |
| Suggestions | `ControlSuggestions` | 输入建议 |
| ColorPicker | `ControlColorPicker` | 颜色选择器 |
| DatePicker | `ControlDatePicker` | 日期选择器 |
| Slider | `ControlSlider` | 滑块 |
| Rate | `ControlRate` | 评分 |
| ListView | `ControlListView` | 列表视图 |
| TreeView | `ControlTreeView` | 树视图 |
| DataGrid | `ControlDataGrid` | 数据表格 |
| Grid | `ControlGrid` | 网格布局 |
| Splitter | `ControlSplitter` | 分割器 |
| Dock | `ControlDockManager` | 停靠布局 |
| Scroll | `ControlScrollViewer` | 滚动容器 |
| Border | `ControlBorder` | 边框容器 |
| GroupBox | `ControlGroupBox` | 分组框 |
| Navigation | `ControlNavigation` | 导航 |
| Anchor | `ControlAnchor` | 锚点 |
| Breadcrumb | `ControlBreadcrumb` | 面包屑 |
| Tabs | `ControlTabControl` | 标签页 |
| TextBlock | `ControlTextBlock` | 文本 |
| Progress | `ControlProgressBar` | 进度条 |
| Carousel | `ControlCarousel` | 轮播 |
| Popover | `ControlPopover` | 气泡浮层 |
| Timeline | `ControlTimeline` | 时间线 |
| Modal | `ControlModalDialog` | 模态对话框 |
| Map | `ControlMap` | 地图 |
| Watermark | `ControlWatermark` | 水印 |
| Menu | `ControlMenuBar` | 菜单 |
| Tray | `ControlTrayIcon` | 托盘 |

其余可复用符号：

`ControlPage`, `ControlPanel`, `ControlStackPanel`, `ControlCanvas`, `ControlSeparator`, `ControlSplitterPanel`, `ControlRadioGroup`, `ControlTabItem`, `ControlAnchorItem`, `ControlTimelineItem`, `ControlDockPane`, `ControlPopupMenu`, `ControlToggleButton`, `ControlToolTip`, `ControlNavigationItem`, `ControlWindow`.

## 3. 设置与同步

XAML：

```xml
<TabItem Header="ListView" Icon="ControlListView">
    <!-- 展示内容 -->
</TabItem>

<Icon Icon="ControlTreeView" Width="24" Height="24" IconSize="20" />
```

C++：

```cpp
page->SetIcon(L"ControlListView");
tree->SetNodeIcon(nodeIndex, L"ControlListView");
```

Demo 由 `GalleryNavigation::Rebuild()` 构建分类树。它先为未设 Icon 的页头补齐默认图标，再把该页的 `IconName()` 复制给叶子节点。因此业务指定的图标优先，不会被默认映射覆盖；未来未知名称的新页使用 `ControlPage`，不丢失页面。

运行时改页头、图标或根页面集合后，调用 Demo 已有的 `GalleryNavigation::Rebuild()` 更新树，随后继续按页面对象保持树与 Tab 双向选择同步。本次没有新增属性变更订阅，也不声称无需 Rebuild 即可同步运行时图标修改。

默认分类和图标映射集中在 `Examples/LumaDemo/GalleryNavigation.cpp` 的 Categories 表中。磁盘主布局同时显式配置 Icon，以便四种布局加载方式及独立使用布局都能显示页头图标；测试核对两处一致。

## 4. 视觉与交互

所有新符号使用 24×24 设计网格和一致的 1.65 线宽，TreeView/Tab 在现有图标槽内按 DIP 缩放。不烘焙颜色，正常、选中和禁用颜色仍由各控件主题状态提供；透明 Back 仍只影响背景，不改变内容图标的颜色或透明度。

Tab 页头左侧图标保持纯静态：无独立 Hover/Pressed/Focus，单击或双击不切换页面、不打开菜单。鼠标在该区域保持 Arrow。点击页头正文切换页面，只有右侧菜单箭头打开页头菜单；Close、翻页、Add 仍走原有事件处理。

控件树的图标属于现有整行节点，点击节点按原有逻辑选中并切换 Tab，不给图标另挂第二套处理。

## 5. 文件与资源

- `LumaUI/src/ControlIconCatalog.h/.cpp`：私有图标数据及查询。
- `LumaUI/src/Icon.cpp`：共享查询/枚举入口接入新目录。
- `Examples/LumaDemo/GalleryNavigation.cpp`：默认与分类映射、树继承页头图标。
- `Examples/LumaDemo/MainWindow.xaml`：主/子页头和 Icons 展示页。
- `Examples/LumaDemo/Main.cpp`：动态 Add 的静态图标。
- `.vcxproj/.filters` 已加入新编译单元。

已把相同布局复制到 MainPackageInput 并重建加密 MainWindowPackage.zip。原资源 ID 201、202、203 和密码不变；磁盘 XAML、磁盘 ZIP、RCDATA XAML、RCDATA ZIP 的数据均保持一致。

## 6. 编译与检查

使用完整源码包，在新目录打开根 LumaSln.sln，执行 Clean Solution → Rebuild Solution，Release | x64。必须包含新的 ControlIconCatalog.cpp；仅复制 Icon.cpp 而不更新项目会缺少图标目录的链接实现。资源编译也必须重新执行，避免 EXE 使用旧 XAML。

Release 的 /MT、/GS-、/sdl- 和可执行目标 /NXCOMPAT:NO 保持原配置。本版没有新增 Win32 Timer、STL 或项目模板。

验证范围见 docs/VERIFICATION_V1204.md。便携测试及 SVG 栅格化检查不是 Windows SDK/MSBuild 编译或 Windows 实机 GUI 验证。
