# LumaUI v1.20.13 — WrapPanel 瀑布流与紧凑填空

基线：`LumaSln_v12012_2026_10_21.zip`。

## 本版改变

现有 `WrapPanel` 默认改为紧凑排列，不再按照“一行取最高项目，再统一换下一行”的方式布局。无需新标签或开关；原有 XAML 配置直接生效。没有另建第二个未接入的 Masonry 控件。

### 等宽、不等高：最短列瀑布流

`ItemWidth="160"`，不设置 ItemHeight。扣除 Padding 后计算容得下的列数，每次将下一个项目放到当前最短列；列底高度相同时优先左列。前一张卡片下面只保留 VerticalSpacing，不会因为相邻卡片更高而留出整行空白。

例如宽度允许三列，项目高度依次是100、180、140、80、70：第四项放在第一项下方，第五项放在第三项下方，而不是都等到第二项的180高度之后。变窄后重新计算列数和位置。

```xml
<ScrollViewer HorizontalScrollEnabled="False" ShowScrollBars="True">
    <WrapPanel
        ItemWidth="160"
        Padding="12"
        HorizontalSpacing="12"
        VerticalSpacing="12">

        <Border Padding="12" BorderThickness="1">
            <TextBlock Text="短卡片" TextWrapping="True" />
        </Border>
        <Border Padding="12" BorderThickness="1">
            <TextBlock Text="这张卡片的正文更长，在固定宽度内自动换行，形成不同的自然高度。"
                       TextWrapping="True" />
        </Border>
        <!-- 继续添加任意数量的项目 -->
    </WrapPanel>
</ScrollViewer>
```

### 等高、不等宽：后续短项回填前面的空位

`ItemHeight="40"`，不设置 ItemWidth，按钮按文字、图标和 Padding 测量宽度。较长按钮放不进剩余空间时会放到更下面，但该空位不会被遗忘；后面的较短按钮能够放进去时，可以回填到上方。

例如可用宽度200、横向间距10，项目宽度依次为120、100、60：第二项放到下一层，第三项回填第一项右边的70宽空位。不会为了凑满空间压缩按钮文字。

```xml
<WrapPanel ItemHeight="40" Padding="12"
           HorizontalSpacing="10" VerticalSpacing="10">
    <Button Text="较长的操作名称" />
    <Button Text="导出完整报告" />
    <Button Text="确定" />
</WrapPanel>
```

### 宽高各不相同：二维空闲矩形填充

两个统一尺寸都不设置。按子控件集合顺序依次处理，每个项目寻找能同时容纳其宽度和高度的最靠上空闲矩形；顶部相同时优先靠左。

使用过一个位置后，更新所有与其相交的空闲矩形，保留宽卡片下方的洞，而不是只记录一个高度轮廓。后续小项目也可以填入这种洞。项目过高或过宽，不能塞入该空位时保留空位，继续寻找下一个位置。

```xml
<WrapPanel Padding="12" HorizontalSpacing="10" VerticalSpacing="10">
    <Border Width="100" Height="40" BorderThickness="1" />
    <Border Width="90" Height="140" BorderThickness="1" />
    <Border Width="200" Height="30" BorderThickness="1" />
    <Border Width="100" Height="50" BorderThickness="1" />
</WrapPanel>
```

布局采用确定性的贪心填充，不承诺数学意义上最高利用率；它不会移动已放好的项目反复求全局最优，也不会旋转或任意缩小项目来填洞。无法容纳后续项目的空隙可以保留。

## 尺寸、顺序与状态

- 保留现有 `Orientation`、`Padding`、`HorizontalSpacing`、`VerticalSpacing`、`ItemWidth`、`ItemHeight` API，没有新增 XAML 属性。
- `Orientation="Vertical"` 交换两个轴：有限高度内从上到下寻找位置，向右增长；统一 ItemHeight 时使用最短横向通道。要有实际有限的高度约束。
- Padding 先扣除。统一 ItemWidth/ItemHeight 仍指包含 Margin 的布局槽位尺寸；子控件的显式 Width/Height 与对齐在槽位内生效。
- 正常项目不因空隙较窄而缩小。单个项目本身超过整个可用宽度／高度约束时，仍按原规则限制在内容范围内。
- 实际所需高度取所有已放置项目的最大底边再加上下 Padding，不添加末尾多余间距。Grid 的后续 Auto 行和 ScrollViewer 范围据此计算。
- 任一方向尺寸为零、不具有可排布面积的项目不占用空间，也不额外制造间距。
- 容器大小变化后重新测量并紧凑排列，不销毁／重建子控件，不写入子控件 Width/Height，不重排 `ChildAt()` 集合。
- **视觉位置可以先后交错**：后添加的小项可能出现在先添加的大项上方。Tab 焦点遍历和事件对应仍按既有控件树与 TabIndex，不会为了视觉顺序重排业务数据。
- 如须严格逐行阅读顺序，使用其他顺序布局；本版 WrapPanel 的目标就是紧凑填空。

## 实现与性能边界

代码仍在 `WrapPanel.h/.cpp` 中，继承 `Panel`。等主轴尺寸采用最短列快速路径；混合尺寸维护空闲矩形并去除被包含的冗余空间。测量阶段计算局部坐标；仅位置变化、约束不变的 Arrange 重用这些坐标。尺寸或子项数变化时重新测量。

槽位、空闲矩形和通道高度缓冲保留容量用于后续布局；不在 Render 中求解排列，不增加 Timer、HWND、STL 或模板。混合尺寸填洞比逐行排布有更多计算及临时空间，不能将其声称为线性复杂度或百万控件虚拟化。大规模数据仍适合 ListView 等数据虚拟化控件。

## Demo

`Layout & containers → WrapPanel` 保留三组独立可拖动 Splitter 示例：

1. `Masonry / equal width`：8张160 DIP宽、自然高度的卡片。
2. `Dense / equal height`：12个40 DIP高、宽度自适应的按钮，短按钮可以回填较早空位。
3. `Dense / mixed sizes`：8个不同尺寸的卡片、按钮和输入组，后续小项填入上方空隙。

各组不固定 WrapPanel 宽高，关闭外层横向滚动，保留纵向滚动。拖动分割线和调整窗口大小均可观察。第三组的 TextBox 和复选框可以验证输入和勾选状态不会丢失。页头和分类树仍共用 ControlWrapPanel 图标。

磁盘 MainWindow.xaml、MainPackageInput 中的布局、EXE RCDATA 加密 MainWindowPackage.zip 已同步。该版本必须重新编译资源，不能仅替换磁盘 XAML。

## 构建与验证

请解压完整工程到新目录，打开 LumaSln.sln，选择 Release | x64，Clean Solution → Rebuild Solution。WrapPanel 新增内部缓存和析构实现，需要重新编译库及调用工程，不要混用旧 `.obj/.lib`。

便携回归使用真实 WrapPanel、Panel、Grid、StackPanel、Border、ScrollViewer 的相关布局代码，包含独立坐标穷举、缩放、不重叠、Padding/Margin、状态保留检查。Win32、渲染及文本测量等宿主为测试替身，尚未执行 Windows SDK/MSBuild 或 Windows 实机 GUI 测试。详见 VERIFICATION_V12013.md。
