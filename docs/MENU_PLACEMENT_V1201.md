# LumaSln v1.20.1 — 菜单按鼠标锚点翻转

基线：v1.20.0；本版日期：2026-10-14。

## 使用结果

TextBox 默认右键菜单无需新增配置。PopupMenu 的 Show / ShowAtCursor 自动采用下面的规则，仍使用现有 Window 的浮层，不创建新的 HWND。

| 空间情况 | 放置方式 |
|---|---|
| 右方和下方均足够 | 菜单左上角位于触发点，向右下展开 |
| 下方不足，上方足够 | 向上展开，菜单底边与触发点 y 齐平 |
| 右方不足，左方足够 | 向左展开，菜单右边与触发点 x 齐平 |
| 右下均不足，左上足够 | 向左上展开，菜单右下角位于触发点 |
| 两个方向都不足或菜单大于客户区 | 最终约束到客户区；高度受限的菜单可滚动，此时可能无法同时保持锚点边缘对齐 |

例如客户区为 1000×700 DIP、鼠标点为 (980,690)、菜单大小为 270×168 DIP：

```text
x = 980 - 270 = 710
y = 690 - 168 = 522
菜单右边 = 980
菜单底边 = 690
```

不是简单设置 `x = 客户区宽度 - 菜单宽度`，也不是把菜单移到整个 TextBox 顶部。

## 坐标与布局

所有放置计算使用客户端 DIP。Window 客户区边界扣除自定义标题栏后传给菜单，主内容区的父控件 Padding 不限制 PopupMenu 的绘制区域。

鼠标调用保留本次点击的点位；ShowAtCursor 通过既有 ScreenPixelToClientDip 转换屏幕坐标。键盘菜单键和 Shift+F10 延续 TextBox 的插入点锚点，不依赖屏幕上的鼠标停留位置。窗口改变大小或 DPI 后按原始锚点和新的可用范围重新放置；不是每次布局时都重新读取鼠标并让菜单追着鼠标移动。

微软的坐标定义可用于核对实现边界：
- WM_CONTEXTMENU 的鼠标位置是屏幕坐标；键盘调用给出 (-1,-1)，应使用当前选择位置，而不是把 (-1,-1) 当鼠标点。https://learn.microsoft.com/en-us/windows/win32/menurc/wm-contextmenu
- GetClientRect 返回客户区相对坐标，右／下边界为排除端点。https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getclientrect

## 子菜单与长菜单

根菜单只按自身项目计算宽高，不再预留整棵菜单树的最大深度宽度与最大高度。打开子菜单不应把根菜单重新移到别处。

子菜单按所属行定位，正常向右展开；右侧不足时向左展开，随后保持该分支的展开方向，必要时再次翻转。高度按当前客户区约束。只有已打开的菜单列参与绘制和命中；联合包围矩形中的空白区域不再吞掉点击。框架仍最多同时展示16级菜单。

长菜单支持滚轮、上下键、Home／End、PageUp／PageDown。键盘选中行会滚动到可见范围；绘制和命中使用相同的列内滚动偏移及裁剪。高度极小、连一行都放不下的窗口不能保证完整行可见，但矩形尺寸不会变成负数。宽度小于正常菜单宽度时进行收窄和裁剪，不改变 Window 大小。

布局后会发生指针重新命中。键盘导航期间，停在原地的鼠标不会因该重新命中夺回 Hover；实际鼠标移动或滚轮操作后恢复鼠标控制。

## API：普通调用不变

```cpp
#include <LumaUI/UI/PopupMenu.h>

// 默认右下优先、必要时向上/左翻转。
menu.ShowAtCursor(window, handler, context, popupOwner);

// clientPoint 是客户区 DIP，不是屏幕像素。
menu.Show(window, clientPoint, handler, context, popupOwner);

// TextBox 的内建菜单继续保留编辑焦点和选区。
menu.Show(window, clientPoint, handler, context, &input, true);

// 明确相邻方向的按钮菜单仍按按钮矩形定位，必要时翻到相反方向。
menu.ShowAdjacent(window, button.Bounds(), LUI::PopupMenuPlacement::Top,
    handler, context, &button, 8.0f);
```

Window 增加了可选的 Popup 内容几何契约，通过 UIElement 的默认虚函数保持普通控件原有行为：

```cpp
virtual bool ResolvePopupBounds(const Rect& viewport, Rect& bounds);
virtual bool ContainsPopupPoint(Point point) const noexcept;
```

PopupMenuView 实现这两个函数。它自己的菜单锚点优先于 owner 的 GetOwnedPopupBounds；owner 仍负责生命周期和焦点恢复。Popover、ComboBox、Suggestions 等未选择此契约的浮层继续使用原有控件锚点路径。

本版不改动密码框复制规则、只读状态、默认菜单条目、TextBox 的掩码和虚影数据隔离。已处于单一通用 Popup 子树内的 TextBox 仍不能再打开第二个通用右键浮层；保留 v1.20.0 的生命周期边界。

## 文件组织

```text
LumaUI/include/LumaUI/UI/MenuBar.h
LumaUI/src/MenuBar.cpp
LumaUI/include/LumaUI/UI/PopupMenu.h
LumaUI/src/PopupMenu.cpp
LumaUI/src/PopupMenuView.h          # 私有显示器
LumaUI/src/PopupMenuView.cpp
LumaUI/src/MenuText.h               # 无控件状态的共享助记键文本工具
```

原先包含 MenuBar.h 的代码仍能获得 PopupMenu 声明；也可以直接包含 PopupMenu.h。两个新增编译单元已加入所有工程配置。未增加 Win32 Timer，未引入 STL、项目模板或外部运行库。

## Demo 与资源

左侧树进入 Menu。底部有默认右键菜单、右下角默认菜单、多级菜单和超长菜单四个 TextBox。默认菜单可先选中部分文字，再右击靠近字段右侧／底部的位置验证边缘对齐和选区保留。Nested 示例追加 More tools → Advanced；Long 示例追加32项。

该页面通过 Grid 的星号行把输入框置于当前页底部，不使用固定屏幕坐标。磁盘 MainWindow.xaml、Resources/MainPackageInput/MainWindow.xaml 和 Resources/MainWindowPackage.zip 内的布局已保持一致，RC 资源 201/202/203 的约定不变。

## 重新编译

请使用完整源码包。打开根 LumaSln.sln，执行 Clean Solution → Rebuild Solution，选择 Release | x64。新虚接口和新的 PopupMenu.cpp／PopupMenuView.cpp 必须一起更新，不能混用旧 Window / MenuBar 对象文件及旧 LumaUI.lib。Release /MT、/GS-、/sdl-、可执行程序 /NXCOMPAT:NO 保持原配置。

测试范围与 Windows 实测限制见 VERIFICATION_V1201.md。
