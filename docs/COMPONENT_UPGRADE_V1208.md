# LumaSln v1.20.8 — TextBlock、Transfer、Badge、依附 FloatPanel 和组合 Button

发布日期：2026-10-18。基线为用户上传的 `LumaSln_v1207_2026_10_18(1).zip`，不是前几次未完成工作目录的假定版本。
基线 SHA-256：`2bc624d6db71b043e29515de738396fbcd0df6949f158f221b1d946beed8134c`。

本包为完整源代码解决方案。新增文件已加入 vcxproj/filters，磁盘布局、打包输入、RCDATA 中的加密布局 ZIP 已同步。没有新增 Win32 Timer，不引入 STL、模板、外部 GUI 或 ZIP 运行库。保留 v1.20.7 的 Windows `near` 宏修复及既有 Release 编译设置。

## 一、TextBlock 段落、展开/收起和复制

普通 TextBlock 的兼容行为保持；需要随父布局换行时设置 `TextWrapping="True"`。`Ellipsis="True"` 同时启用换行和行数限制。父布局先扣除 Padding，UIElement 再扣除 Margin，TextBlock 处理自身显式 Padding；不要为了换行给每个文本指定宽度。需要展开后增高时不要指定固定 Height。

```xml
<Border Width="720" Padding="18">
    <StackPanel Padding="6" Spacing="12">
        <TextBlock
            Name="article"
            Text="完整的长正文……"
            TextWrapping="True"
            Ellipsis="True"
            EllipsisRows="3"
            Expandable="True"
            ExpandText="展开"
            CollapseText="收起"
            Copyable="True" />
    </StackPanel>
</Border>
```

实际窗口中由 DirectWrite 排版，依据行数决定是否省略，而不是按字符数硬截取。折叠预览在最后保留的正文后追加 `...`；展开/收起和复制是实 Button 子控件，保留主题、手形光标、Hover/Pressed、Tab 和键盘操作。实际未溢出时不显示展开按钮。展开后重新测量 DesiredSize，并请求父布局重排，不覆盖后面的控件。

复制图标跟随正文末尾（或展开操作之后），不是固定贴在控件最右侧。空间不足时操作区换到下一行；极窄宽度下操作区可能占用额外行，`EllipsisRows` 限制的是正文行数。文本更新或宽度改变会使排版缓存失效。UTF-16 代理对和 CR/LF 不在省略边界拆开。

复制始终写入完整 `Text()`，不包含省略号、展开/收起标签或按钮提示。使用 CF_UNICODETEXT；只有剪贴板写入成功才显示勾选图标，约 1.5 秒后恢复复制图标。复用现有 Master Timer，不每帧重新布局。错误不会删除原文。

主要 C++ 接口：
```cpp
paragraph.SetTextWrapping(true);
paragraph.SetEllipsis(true);
paragraph.SetEllipsisRows(3);
paragraph.SetExpandable(true);
paragraph.SetExpanded(false);
paragraph.SetCopyable(true);
bool copied = paragraph.CopyText();

static void OnExpanded(LUI::TextBlock& sender, bool expanded, void* context)
{
    // Application-specific state handling.
}
static void OnCopied(LUI::TextBlock& sender, bool success, void* context)
{
    // success is true only after the clipboard write succeeds.
}
paragraph.SetExpandedChangedHandler(&OnExpanded, context);
paragraph.SetCopiedHandler(&OnCopied, context);
```
`Text()` 永远是原文；`DisplayText()` 是最近一次布局生成的可见预览；`HasOverflow()` 也是布局后的状态。普通 Text 模式提供上述段落操作；已有 Alert 的标题、描述、按钮、关闭和恢复流程保持独立，不强制在 Alert 上附加段落按钮。

## 二、TextBlock Divider 模式

没有再建立第二个公开 Divider 控件。使用现有 TextBlock：

```xml
<TextBlock Mode="Divider" />
<TextBlock Mode="Divider" Text="高级设置" TitlePlacement="Start"
           DividerVariant="Dashed" DividerTitleGap="12" />
<TextBlock Mode="Divider" Text="详细信息" TitlePlacement="Center"
           DividerVariant="Dotted" DividerThickness="1" />
<TextBlock Mode="Divider" DividerOrientation="Vertical" Width="16" Height="24" />
```

支持：
- `DividerOrientation="Horizontal|Vertical"`；
- `TitlePlacement="Start|Center|End"`，同时接收 Left/Right 别名；
- `DividerVariant="Solid|Dashed|Dotted"`；
- `DividerThickness`、`DividerTitleGap`、`DividerColor`；
- 标题使用 Text 和既有文字样式，无标题时绘制整条线。

水平线会避开标题并留下空隙；垂直线不绘制标题。颜色默认取主题 Border。Divider 没有拖动分割行为，不替代 Splitter。现有 Text/Alert 模式保持。

## 三、Transfer 双栏穿梭控件

`Transfer : Panel`，两侧复用现有 ListView，搜索框、全选框、移动和分页按钮均为真实控件。数据记录为 `TransferItem`，不会给每条记录创建独立 UIElement。

```xml
<Transfer Name="members" Height="340"
          SourceTitle="可选项目" TargetTitle="已选项目"
          ShowSearch="True" ShowSelectAll="True"
          TargetKeys="beta" PageSize="12">
    <TransferItem Key="alpha" Title="项目 A" Description="研发" />
    <TransferItem Key="beta" Title="项目 B" Description="运营" />
    <TransferItem Key="gamma" Title="项目 C" Description="不可移动" Disabled="True" />
</Transfer>
```

每条记录需要非空唯一 Key。TargetKeys 是右侧实际成员；SelectedKeys 是临时勾选状态，两者不是同一个东西。单击行或在列表内按 Space/Enter 切换勾选，方向按钮移动勾选记录。禁用记录不能由用户勾选或移动。

支持搜索标题/描述（默认忽略大小写）、自定义过滤、左右独立搜索和分页、全选/部分选择/取消、整体禁用、单条禁用、双向移动及 OneWay 单向外观。分页启用时，全选只作用于当前过滤页；翻页和搜索不会悄悄清除其他页已勾选的记录；移动操作作用于该侧所有合格勾选记录。

OneWay 模式将返回操作替换为“删除右侧已勾选项”，没有显示反向箭头。本版不是逐行垃圾桶按钮，不提供表格/树形 Render Props 替换接口。它是保留状态的原生 C++ 控件，不是 React 受控组件实现。

```cpp
transfer.BeginUpdate();
transfer.AddItem(L"a", L"项目 A", L"研发");
transfer.AddItem(L"b", L"项目 B", L"运营");
transfer.AddItem(L"c", L"项目 C", L"已禁用", true);
LKT::StringArray targets;
targets.Add(L"b");
transfer.SetTargetKeys(targets);
transfer.EndUpdate();

transfer.SetPageSize(12); // 0 means no pagination.
transfer.SetPage(LUI::TransferDirection::Source, 0); // Zero-based page index.
transfer.SetSearch(LUI::TransferDirection::Source, L"研发");

LKT::StringArray result = transfer.GetTargetKeys();
```

事件：
```cpp
static void OnTransfer(
    LUI::Transfer& sender,
    LUI::TransferDirection destination,
    const LKT::StringArray& movedKeys,
    void* context)
{
    LKT::StringArray targets = sender.GetTargetKeys();
    // destination is Source or Target; movedKeys is a callback-local snapshot.
}
transfer.SetChangedHandler(&OnTransfer, context);
```
还提供 `SetSelectionChangedHandler`、`SetSearchHandler`、`SetFilterHandler`。选项移动清理勾选后会先通知选择状态，再通知转移事件。程序设置 TargetKeys 是状态赋值，不伪装成用户“移动”事件；不认识的 Key 拒绝整次赋值。过滤回调必须是纯判定，不能在重建视图时修改控件。所有事件在 UI 线程运行，回调不能同步删除发送者；需要删除时应延后执行。

当前数据由 Transfer 持有；绘制仅访问可见 ListView 行，但过滤/分页视图重建会扫描数据集合。这不是百万记录 O(1) 筛选的承诺。

## 四、Badge 依附徽标

Badge 由 Window 管理生命周期，依附任意适合的 UIElement；不要求目标从某个特定 Button 类继承。它不是普通布局子控件，不占用父布局尺寸。XAML 使用 `Window.Badges`：

```xml
<Window Title="Badges" Width="900" Height="600">
    <Grid>
        <Button Name="inbox" Text="收件箱" Width="120" Height="40" Margin="30" />
    </Grid>
    <Window.Badges>
        <Badge Name="unread" TargetName="inbox"
               Count="8" OverflowCount="99" Placement="TopRight" />
    </Window.Badges>
</Window>
```

支持 Count、OverflowCount（默认99）、ShowZero（默认False）、Dot、Text、Small、BadgeVisible、BadgeColor，以及 Default/Success/Processing/Error/Warning 状态色。Text 非空时优先于数值显示；Dot 优先显示圆点。Processing 当前是状态颜色，不含呼吸动画。

Placement 支持四角，默认 TopRight；OffsetX/OffsetY 为相对角点偏移（正值向右/下）。徽标中心落在目标角点，故默认会向外凸出约半个自身尺寸，父容器需留足边距。

绘制发生在目标本身及其内容绘制完成后、目标自己的整体透明度层结束前。徽标越过目标自己的内容裁剪，但仍受祖先裁剪、透明度及正常前后绘制顺序控制；后画的其他控件依然可以覆盖它。安全遮挡剔除考虑向外凸出的徽标，不能只依据目标矩形误删徽标。Badge 没有鼠标命中、点击和 Tab 停靠，不阻挡目标按钮。

C++：
```cpp
LUI::Badge* unread = new LUI::Badge();
unread->SetTargetName(L"inbox");
unread->SetCount(8);
if (!window.AddBadge(unread))
{
    delete unread; // Ownership transfers only on success.
}
```
也可 `SetTarget(&control)` 直接依附同一 Window 的控件。拒绝依附自身、另一个 Badge 或其他 Window。目标删除/离开 Window 时解除指针，不再绘制；命名依附在后续布局可重新关联同名替代目标。`SetBadgeVisible(false)` 隐藏徽标，不隐藏目标。

## 五、FloatPanel 依附目标范围

继续使用 Window.FloatPanels，不将浮层强行插入 TextBox 子树。新增 `PlacementTarget="目标名称"`，`TargetName` 是同义入口。

```xml
<Window Title="Editor toolbar" Width="1000" Height="700">
    <Grid Padding="24">
        <TextBox Name="editor"
                 AcceptsReturn="True"
                 TextWrapping="True"
                 Padding="14,14,14,86"
                 Height="260" />
    </Grid>

    <Window.FloatPanels>
        <FloatPanel Name="editorTools"
                    PlacementTarget="editor"
                    Mode="Fixed" Anchor="BottomRight"
                    Width="380" Height="42" EdgeMargin="10"
                    Orientation="Horizontal" Spacing="6"
                    Padding="0" Back="#00000000"
                    ShowDragHandle="False">
            <Button Name="selectAll" Text="全选" Width="86" />
            <Button Name="copyAll" Text="复制" Width="86" />
            <Button Name="clearEditor" Text="清空" Width="86" />
            <Button Name="sendEditor" Text="发送" Width="86" Type="Primary" />
        </FloatPanel>
    </Window.FloatPanels>
</Window>
```

这是布局示例，业务按钮需绑定回调；本包 `ComponentUpgradeDemo` 已包含全部回调。
- 全选：将焦点交给编辑器并 SelectAll。
- 复制：该示例明确复制整个编辑器文档；编辑器内部 Ctrl+C 保持复制选区的原有语义。
- 清空：清空内容并返回编辑焦点。
- 发送：仅进入本地回调并显示收到的字符数，不发送网络请求。

Fixed 的锚点/偏移、Free 的提交坐标、SnapEdges 的吸附边和自动隐藏感应线，都改用依附目标的 Bounds，而非整个 Window。SetPosition 的坐标相对该目标矩形原点。实际绘制和命中再与 Window 内容区及祖先矩形 Clip 求交；目标的某一边已被滚动裁掉时，位于该边的工具栏也会被裁掉，不会自动跳到滚动可视区边缘。边缘仍保留 EdgeMargin。不足空间时容器限制尺寸并裁剪内容，不自动把一排固定宽度按钮改成多行。

```cpp
toolbar.SetPlacementTarget(&editor);
toolbar.SetMode(LUI::FloatPanelMode::Free);
toolbar.SetDragHandleVisible(true);
toolbar.SetPosition({20.0f, 20.0f});
```

依附目标所在 Tab/Carousel 页未展示、目标删除、名称未解析、完全离开有效可视矩形时，面板不绘制也不接收输入。不会退回 Window 范围“漂出来”。滚动、目标重排、窗口大小改变后重新同步。`ClearPlacementTarget()` 恢复原 Window 级范围。

这是矩形范围约束；本版不复刻依附控件任意 SVG/非矩形遮罩的精确轮廓。不支持依附另一个 FloatPanel 或其子控件，避免循环定位。面板内部打开的临时 PopupMenu 仍按 Window 客户区定位，不是把菜单强行裁到编辑器里。面板本体及拖动范围受到目标限制。

## 六、Button 组合/分割按钮

保留同一个 Button，右侧分出独立图标操作区：

```xml
<Button Name="save" Text="保存" Icon="Check"
        Type="Primary" Width="190" Height="42"
        Split="True" SplitIcon="Down" SplitWidth="36" />
```

```cpp
static void Save(LUI::Button&, LUI::RoutedEventArgs&, void* context)
{
    // Main command only.
}
static void More(LUI::Button&, LUI::RoutedEventArgs&, void* context)
{
    // Secondary command only; may open PopupMenu.
}
save.SetClickHandler(&Save, context);
save.SetSplitClickHandler(&More, context);
```

主区与右侧区独立 Hover、Pressed、鼠标光标和点击处理；同一区域按下松开才触发，跨区释放/移出/丢失捕获取消，不将两种回调连续触发。Loading 或整个按钮禁用时，两区都不可操作；`SplitEnabled="False"` 单独禁用右侧区。

键盘左右键选择内部操作区，Enter/Space执行当前区，Alt+Down执行右侧区；整个 Button 仍为一个 Tab 停靠点。右区不是独立 UIA 子按钮；本版未增加独立的两区域 UIA provider。

默认 `Split=False`，普通按钮行为不变。`PerformClick()` 仍是主区；`PerformSplitClick()` 专门执行右区。右侧图标可复用内置 SVG。

## 七、Demo 入口

| 页面 | 实例 |
|---|---|
| TextBlock | 长段落三行省略、展开/收起、复制全文；短文本复制；标题分割线及垂直分割线；旧 Alert |
| Transfer | 基础 XML 数据、120 条搜索/分页数据、禁用项、重置、整体禁用、OneWay |
| Badge | 数字/上限/零值/圆点/文字/容器依附；计数加减、显隐、点击原按钮 |
| FloatPanel | 多行编辑器底部四按钮；Fixed/Free/Snap 三模式依附范围测试；旧浮层示例 |
| Button | 主区计数、次区计数及菜单；右区单独禁用；整体禁用 |

新增 Transfer/Badge 进入分类树并配置共享 SVG 图标。主展示页共42个。既有点击树/切换 Tab 双向同步继续保留。

## 八、构建与验收

解压到新目录，打开根 `LumaSln.sln`，选择 Release | x64，Clean Solution 后 Rebuild Solution。需要完整更新工程文件，不要只复制新头文件，也不要混用旧 `.obj/.lib/.res`。

保留现有 `/MT /GS- /sdl-`，可执行程序 `/NXCOMPAT:NO`，根解决方案中的 Demo 及所有四种布局来源。RCDATA 201/202/203 和 ZIP 密码 `LumaDemo#2026` 保持一致；本包已重新生成 ZIP。

手工验收顺序：TextBlock缩放及复制全文 → Transfer勾选/分页/搜索后移动 → Badge目标按钮点击及切换页 → FloatPanel在编辑器内大幅拖动并滚动父容器 → Split按钮跨区释放和键盘操作。

便携验证范围及局限见 `VERIFICATION_V1208.md`。未进行 Windows SDK/MSBuild 编译链接或真实 Windows GUI/DirectWrite/剪贴板实测。

## 参考与实现范围

设计参考为 Ant Design 官方组件说明：
- https://ant.design/components/transfer-cn/
- https://ant.design/components/badge-cn/
- https://ant.design/components/divider-cn/
- https://ant.design/components/typography-cn/

上述页面用于交互设计参考；本包是 LumaUI 原生实现，不是 React/DOM API 的一对一移植。已支持与未包含的范围以上文为准。
