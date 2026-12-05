# LumaDesigner 使用指南

中文 · [English](DESIGNER_GUIDE_EN.md) · [项目首页](../readme.md)

LumaDesigner 是随 LumaUI 源码提供的可视化 XAML 布局工具。它将控件工具箱、设计画布、页面结构、属性编辑和 XAML 源码放在同一个工作区，适合搭建窗口布局、调整控件属性，并在独立窗口中检查交互。

本指南对应 **LumaUI 1.20.29**。设计器保存的是 LumaUI XAML；业务逻辑和事件处理仍在应用的 C++ 代码中编写。

![LumaDesigner 操作流程示意](../images/diagrams/designer-workflow.svg)

*上图是操作流程示意，不是 Windows 实机截图。*

## 1. 编译和启动

在 Windows 10 或更高版本上，使用安装了“使用 C++ 的桌面开发”工作负载和 Windows SDK 的 Visual Studio 2022：

1. 打开根目录的 `LumaSln.sln`。
2. 选择 `Release | x64`，生成解决方案。
3. 将 **LumaDesigner** 设为启动项目后运行。也可以直接打开 `LumaDesigner\.bin\x64\Release\LumaDesigner.exe`。

首次运行会加载输出目录中的 `DesignerSample.xaml`。它包含 Canvas、表单、Grid、TabControl 和浮层依附示例。建议先用 **文件 → 另存为** 保存自己的副本，再进行编辑。

## 2. 认识工作区

| 区域 | 用途 | 常用操作 |
|---|---|---|
| 顶部菜单 | 文件、编辑、视图、布局、运行、资源、帮助 | 打开、保存、应用 XAML、运行预览 |
| 左侧控件工具箱 | 6 类、40 个控件／布局模板 | 双击插入，或拖到画布 |
| 中间设计画布 | 选择元素、查看布局、调整 Canvas 坐标和控件尺寸 | 单击选择，拖动，拖右下角尺寸柄 |
| 中间下方 XAML | 直接编辑布局源码 | 高亮、折叠、格式化、应用源码 |
| 右上页面结构 | 查看和调整 XAML 父子关系 | 选择节点，拖放重挂接，调整同级顺序 |
| 右下属性列表 | 按分类编辑所选元素 | 双击或 F2 编辑，Enter 提交，Esc 取消 |

拖动工作区的四条分隔线可以调整各区域大小。**F8** 显示或隐藏 XAML 区，**视图 → 恢复默认分区大小** 恢复初始布局。分区尺寸只保留到本次运行结束。

## 3. 从零制作一个设置窗口

### 新建与放入控件

按 **Ctrl+N** 新建。初始文档有一个 Window 和 Canvas 根布局。

在页面结构树中选中 Canvas，然后从工具箱拖入 TextBox、CheckBox 和 Button。也可以先选中允许接收该控件的容器，再双击工具箱中的模板。双击插入时，如果当前节点不能容纳目标类型，设计器会查找可用的父容器。

在属性列表中依次设置：

| 控件 | 属性 | 示例值 |
|---|---|---|
| TextBox | `Name` / `Placeholder` | `userName` / `请输入用户名` |
| CheckBox | `Name` / `Text` | `remember` / `记住设置` |
| Button | `Name` / `Text` / `Type` | `saveButton` / `保存` / `Primary` |

`Name` 用于在 C++ 中查找控件，也用于部分元素引用。保持同一窗口中的名称唯一。

### 移动与调整尺寸

**只有直接位于 Canvas 下的元素可以自由拖动位置**，操作会写回 `Canvas.Left` 和 `Canvas.Top`。选中控件后拖动右下角尺寸柄，会写回 `Width` 和 `Height`。鼠标释放时提交，位置和尺寸按 4 DIP 网格吸附，一次操作对应一次设计历史记录。

Grid、StackPanel、WrapPanel 等容器继续遵循自己的布局规则。在这些容器中，使用 `Grid.Row`、`Grid.Column`、`Margin`、`Padding`、`Spacing` 或同级顺序调整布局。不要把 Canvas 的绝对定位方法套到所有容器上。若拖动需要替换已有的位置或尺寸绑定，设计器会先询问。

### 修改属性

选中控件，在右侧双击属性值，或选中属性行后按 **F2**。布尔值和枚举使用下拉框，普通值使用文本编辑器。右键菜单可编辑或恢复默认值；`Bounds` 是布局计算结果，只读。

属性提交会同步更新源码和画布。属性或候选布局无效时，设计器保留原来的有效布局，并显示错误信息。

## 4. 用结构树调整层级

结构树可以编辑实际父子关系：

- 拖到目标行**中间**：作为目标的子元素。
- 拖到目标行**上沿／下沿**：放在目标前面／后面，成为同级节点。
- 拖动时停留在折叠节点约 600 ms：展开节点。
- **Alt+↑／Alt+↓**：调整所选节点在同级中的顺序。

例如，在随附示例中把 `gridButton` 拖到 `pages → pageOne` 行的中间，可以将按钮移入第一个 TabItem。直接拖到 `pages` 不合适：TabControl 接收 TabItem，而不是普通 Button。选中某个 TabItem 下的内容时，画布会切换到对应页。

不能把节点放进自身或其后代；不能给单内容容器放入第二个内容。非法落点不会提交。删除所选节点使用 **Delete**，根 Window 和根内容布局有保护。源码、结构树和画布通过同一次提交保持同步。

## 5. 编辑、应用和保存 XAML

源码区支持元素／属性／注释高亮、行号、层级线，以及元素、注释和 CDATA 折叠。

1. 修改 XAML。
2. 可按 **Ctrl+Shift+F** 整理结构缩进。
3. 按 **Ctrl+Enter** 将源码应用到画布。
4. 按 **Ctrl+S** 保存，或 **Ctrl+Shift+S** 另存为。

**应用与保存是两个操作。** 源码修改后、尚未成功应用时，画布保留上一份有效布局，并暂停可视化修改。保存会保存当前编辑器中的完整文本，因此“已保存”不代表“已通过布局加载”。建议先应用成功，再保存交付的界面文件。

源码折叠只影响显示，不删除内容。格式化可以撤销，并保留属性值、绑定、混合文本及需要保留空白的内容。错误发生时，状态信息会指出原因；具有行列位置的 XML 错误会定位到源码。

文件使用 UTF-8。当前源码编辑上限为 4 Mi 个 UTF-16 代码单元；不要用它打开大型日志或非 XAML 数据文件。

## 6. F5 独立运行预览

按 **F5** 从当前有效 XAML 创建独立的 LumaUI 窗口；有待应用源码时会先尝试应用。此时可以实际操作输入、Tab 切换、折叠、选择和弹出行为。通过 **运行 → 关闭预览** 结束预览。

设计画布主要服务于选择和布局。某些动画、临时弹出层、Caption 和 Glass 效果需要在 F5 窗口中检查，不能只看画布。业务回调、真实数据源和应用服务不会由 Designer 自动注入；这些行为需在应用里绑定后运行检查。

## 7. 资源图片与 FloatPanel

### ZIP 资源

通过 **资源 → 选择资源 ZIP...** 指定资源包，使用资源菜单设置密码，再点击 **应用资源并预览**。无密码包留空。密码只保存在当前 Designer 实例中，不写入 XAML；重新打开文档后需要重新选择资源包。

普通相对文件资源以 XAML 所在目录为基础解析。项目集成时，应同时复制对应图片文件，或通过加载选项提供资源 ZIP，保持与设计时的路径一致。

### 浮层依附

选中 `Window.FloatPanels` 中的 FloatPanel，在属性列表的“浮层”分类双击 **PlacementTarget**，从列表选择主页面中的目标控件。目标尚无 `Name` 时，设计器可以自动分配唯一名称。

也可以把 FloatPanel 的结构树节点拖到目标行中间；这是设置依附目标，浮层仍归 `Window.FloatPanels` 所有。清空 PlacementTarget 后恢复为窗口范围。选中浮层时，画布使用绿色虚线标出依附区域。

先选目标，再双击工具箱 FloatPanel，可以创建依附浮层。使用 F5 检查 `Free` 模式的拖动边界。完整示例见 [FloatPanel 依附编辑](DESIGNER_PLACEMENT_V12021.md)。

## 8. 将设计结果接入 C++ 项目

保存得到的 `.xaml` 可以由 `LUI::XamlReader` 加载。最小应用的实际源码见 [HelloLuma/Main.cpp](../Examples/HelloLuma/Main.cpp)：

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

以上片段放在已成功初始化 `LUI::Application` 的入口函数中。应用负责把 XAML 放到可访问的路径，再通过 `window.FindName(L"saveButton")` 查找命名控件，绑定自己的事件处理和业务数据。Designer 不生成事件处理器，也不把控件点击自动变成保存业务数据的代码。

Demo 的资源加载和回调接入可参考 [LumaDemo/Main.cpp](../Examples/LumaDemo/Main.cpp)。应用与 Designer 必须使用一致版本的 LumaUI 头文件和静态库。

## 常用快捷键

| 操作 | 快捷键 |
|---|---|
| 新建／打开 | Ctrl+N / Ctrl+O |
| 保存／另存为 | Ctrl+S / Ctrl+Shift+S |
| 应用源码到画布 | Ctrl+Enter |
| 格式化 XAML | Ctrl+Shift+F |
| 独立运行预览 | F5 |
| 显示／隐藏 XAML | F8 |
| 撤销／重做 | Ctrl+Z / Ctrl+Y，或 Ctrl+Shift+Z |
| 编辑选中属性 | F2 |
| 删除选中节点 | Delete |
| 同级节点上移／下移 | Alt+↑ / Alt+↓ |
| 源码区缩进／反缩进 | Tab / Shift+Tab |
| 从源码区切换焦点 | Ctrl+Tab / Ctrl+Shift+Tab |

撤销／复制等命令按当前编辑目标工作：源码编辑使用文本历史，画布和结构树使用设计历史。

## 当前范围

支持单个节点选择、布局编辑、属性回写、文档历史和独立预览。暂不提供多选对齐、缩放倍率、事件代码生成、LSP／智能补全或业务数据源设计。XAML 是 LumaUI 的子集，不等于 WPF／WinUI 的完整 XAML。

本次文档根据源码核对，未在当前 Linux 环境中编译或运行 Windows 版 Designer。Windows 实际界面、DPI、输入法和拖放效果需要使用原生构建检查。

实现依据：[应用与菜单](../LumaDesigner/DesignerApp.cpp)、[画布交互](../LumaDesigner/DesignerSurface.cpp)、[工具箱与属性目录](../LumaDesigner/DesignerCatalog.cpp)、[属性编辑](../LumaDesigner/DesignerPropertyList.cpp)、[树拖放](../LumaDesigner/DesignerTreeDrop.cpp)、[文件读写](../LumaDesigner/DesignerDocument.cpp)。

## 运行截图

<!-- LUMA:DESIGNER:BEGIN -->
**已采集 0/6 项真实界面。** 图片已附使用说明；其余项目仍待采集。详见 [采集记录](../images/capture-result.json)。
<!-- LUMA:DESIGNER:END -->
