> Historical v1.20.12 behavior. Superseded by [v1.20.13 dense masonry](WRAPPANEL_DENSE_V12013.md).

# LumaUI v1.20.12 — WrapPanel 自动换行布局

基线：LumaSln v1.20.11（2026-10-19）。本版新增 WrapPanel；既有控件功能、接口和 Release 构建设置保持不变。

## 源码与继承

```text
UIElement → FrameworkElement → Panel → WrapPanel

LumaUI/include/LumaUI/UI/WrapPanel.h
LumaUI/src/WrapPanel.cpp
```

可直接使用 `#include <LumaUI/UI/WrapPanel.h>`，也已加入 `LumaUI.h`。XAML 创建入口、属性读写、样式、数值属性访问、工程编译项及 Filters 已接入。

WrapPanel 直接容纳任意 UIElement，不需要单独的 Item 类型。它不创建或重建项目，不改变子控件顺序，不给子控件写入新的 Width/Height。所有权沿用 Panel::AddChild/RemoveChildAt 规则。

## 布局规则

- 默认 `Orientation="Horizontal"`：从左到右排列，放不下时换下一行。
- `Orientation="Vertical"`：从上到下排列，高度不足时换下一列。必须有有限的高度约束才会换列。
- 每行高度取该行最高项目；竖向时每列宽度取该列最宽项目。行内顶部对齐，列内左侧对齐。不向较矮项目下面回填，不是瀑布流。
- 父布局先分配空间，WrapPanel 再扣除自己的 Padding。每个项目的 DesiredSize 包括该项目 Margin，排列时由 UIElement::Arrange 扣除 Margin 一次，不重复扣除。
- `ItemWidth` / `ItemHeight` 是统一分配的**布局槽位尺寸，包含 Margin**。默认 Auto；C++ 用 -1 恢复 Auto。子控件显式尺寸和对齐仍在槽位内部生效。要看到真正等宽/等高，避免对子控件另外指定不一致的 Width/Height/Margin。
- 没有统一尺寸时，使用各子控件的测量尺寸。不会为凑满当前行而压缩正常项目，完整项目移到下一行。
- 单个项目本身比可用主轴空间还大时，独占一行/列，并限制在内容区范围内；显式固定尺寸此时可能被裁小。内容要求完整时，应保持足够的父容器最小宽度或允许文本换行。
- 没有固定 Height 的横向 WrapPanel 会报告换行后的自然高度。固定高度不足时由祖先/自身裁剪，建议放入 ScrollViewer。
- 每次布局按子项数量线性扫描，不维护逐项布局对象/排序索引，不新增 Timer，不使用 STL 或项目模板。该控件是普通保留式布局，不是百万项虚拟化列表；大量数据仍使用 ListView/TreeView/DataGrid。

## 属性

| XAML | C++ | 默认 |
|---|---|---|
| Orientation | SetOrientation / GetOrientation | Horizontal |
| Padding | SetPadding / Padding | 0 |
| HorizontalSpacing | SetHorizontalSpacing / HorizontalSpacing | 0 |
| VerticalSpacing | SetVerticalSpacing / VerticalSpacing | 0 |
| ItemWidth | SetItemWidth / ItemWidth | Auto（-1） |
| ItemHeight | SetItemHeight / ItemHeight | Auto（-1） |

尺寸和间距使用 DIP。Padding/间距的负数或非有限数归零；非有限统一尺寸恢复 Auto。

## 三种配置

### 1. 等宽、不等高

```xml
<WrapPanel ItemWidth="160" Padding="12"
           HorizontalSpacing="12" VerticalSpacing="12">
    <Border Padding="12" BorderThickness="1">
        <TextBlock Text="短文字" TextWrapping="True" />
    </Border>
    <Border Padding="12" BorderThickness="1">
        <TextBlock Text="内容较多的卡片会按照固定的项目宽度换行，自动计算自己需要的高度。"
                   TextWrapping="True" />
    </Border>
</WrapPanel>
```

只限定 ItemWidth，不指定 ItemHeight 或子卡片 Height。换行后的下一行从上一行最高卡片的下方开始。

### 2. 等高、不等宽

```xml
<WrapPanel ItemHeight="40" Padding="12"
           HorizontalSpacing="10" VerticalSpacing="10">
    <Button Text="新建" Icon="Plus" />
    <Button Text="打开文件" Icon="Folder" />
    <Button Text="导出完整报告" Icon="Download" />
    <Button Text="设置" Icon="Settings" />
</WrapPanel>
```

不为按钮写 Width/Height，按钮按文字、图标与自身 Padding 测量宽度，槽位统一为40 DIP高。

### 3. 宽高各不相同

```xml
<WrapPanel Padding="12" HorizontalSpacing="12" VerticalSpacing="12">
    <Button Text="小按钮" />
    <Border Width="220" Height="130" Padding="12" BorderThickness="1">
        <TextBlock Text="较宽的卡片" TextWrapping="True" />
    </Border>
    <Border Width="144" Height="180" Padding="12" BorderThickness="1">
        <TextBlock Text="较高的卡片" TextWrapping="True" />
    </Border>
</WrapPanel>
```

也可以放入 Grid、StackPanel 或输入控件组成的复合项目。长宽均不强制统一。

## ScrollViewer 与父布局

横向换行放进 ScrollViewer 时，必须关闭横向滚动，让 WrapPanel 获得有限宽度：

```xml
<ScrollViewer HorizontalScrollEnabled="False" ShowScrollBars="True">
    <WrapPanel ItemWidth="160" HorizontalSpacing="12" VerticalSpacing="12">
        <!-- 项目 -->
    </WrapPanel>
</ScrollViewer>
```

不要给示例 WrapPanel 写一个固定的很宽 Width，否则窗口变窄时仍会按那个固定尺寸测量。纵向换列则需要限制高度；ScrollViewer 纵向测量是开放的，不能指望它自动限制换列高度。

## Demo 验收入口

左侧 `Layout & containers → WrapPanel`，页头和树共用 `ControlWrapPanel` 图标。

三个子页分别是：

1. `Equal width / varying height`：8张160 DIP槽宽的自然高度文字卡片。
2. `Equal height / varying width`：12个40 DIP槽高的按钮，宽度自动测量。
3. `Mixed width and height`：8个不同尺寸的按钮、卡片、输入组和勾选组。

每组的分割线都是真实 Splitter：拖动中即时重新排列，双击恢复默认宽度；需要更多行时可纵向滚动。主窗口改变大小同样会重排。

第三组含 `wrapRetainedInput`。输入文字后反复改变宽度，文本应保持；复选框状态也应保持。没有通过删除/重建子项来假装重排。

三个示例没有额外的 C++ 回调文件：尺寸变化由既有 Splitter/ScrollViewer 调用真实 WrapPanel 布局完成。动态添加/移除项目可使用继承的 Panel API。

## 资源与构建

磁盘 MainWindow.xaml、Resources/MainPackageInput/MainWindow.xaml 和加密 MainWindowPackage.zip 内的布局已同步；资源 ZIP 仍为现有 STORE + ZipCrypto，Demo密码不变。

新增 WrapPanel.cpp 已列入 LumaUI.vcxproj，不需要手动添加。请解压完整工程到新目录，打开根 LumaSln.sln，执行 Clean Solution → Rebuild Solution，选择 Release | x64。

已进行便携式布局、属性、父容器和回归检查，未执行 Windows SDK/MSBuild 编译链接或 Windows 原生图形界面测试。详见同目录 VERIFICATION_V12012.md。
