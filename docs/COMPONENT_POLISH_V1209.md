# LumaSln v1.20.9 — 控件修订与进度条扩展

基线：用户提供的 v1.20.8 完整工程。日期：2026-10-18。

## 1. Transfer 正式移除

删除 Transfer.h/.cpp、TransferItem.h、私有 TransferListSource.h/.cpp；同步移除公开总头文件、
XAML 创建/数据子项解析、属性分支、工程项、图标和 Demo/分类树入口。不保留类型别名。
双列表业务可使用 ListView、Button 和 Grid/StackPanel 组合。BindingManager::Transfer 是
原有数据绑定方法，与穿梭控件无关，保留。主展示页从42个变为41个。
历史发布说明及历史验证脚本保留版本记录；当前验证入口是 Tests/validate_v1209.py。

## 2. Badge 增加 Ribbon（丝带/折角标签）

保留原数字、圆点、文字徽标；新 Mode="Ribbon" 在依附目标边缘绘制圆角矩形标签，突出部分下面
带深色三角折角。示例使用蓝色标签及白色 6.0.0，与用户给出的 badge-1 图片形式一致。

```xml
<Window.Badges>
    <Badge
        Name="versionRibbon"
        TargetName="releaseCard"
        Mode="Ribbon"
        Text="6.0.0"
        Placement="TopRight"
        BadgeColor="#FF1677FF"
        RibbonInset="10"
        RibbonHeight="26"
        RibbonOverhang="8" />
</Window.Badges>
```

releaseCard 是页面上已经命名的 Button/Border 等目标。Placement 支持 TopRight/TopLeft/
BottomRight/BottomLeft；示例展示左右两个上角。RibbonInset 是沿目标上下边的内缩距离，
RibbonOverhang 是横向突出量及折角尺寸，RibbonHeight 是不含折角的标签高度；单位均为 DIP。
默认值分别为8、8、24。OffsetX/Y 继续有效，BadgeColor 决定标签底色，折角使用该色的深色变体。

```cpp
badge.SetMode(LUI::BadgeMode::Ribbon);
badge.SetRibbonHeight(26.0f);
badge.SetRibbonInset(10.0f);
badge.SetRibbonOverhang(8.0f);
```

徽标依旧不参与布局、不拦截点击，跟随目标位置、可见性、祖先裁剪与透明度。绘制范围包含折角，
不会因为只按标签正文矩形做裁剪/遮挡判断而遗漏尾部。Mode="Standard" 恢复普通徽标。
很长的 Ribbon 标签有360 DIP宽度上限，超出部分裁剪，不会无界扩张。

设计参考：Ant Design Badge/Ribbon（https://ant.design/components/badge-cn/）；本项目是原生
D2D 实现，不使用 React/DOM，也不新增公开 Ribbon 类。

## 3. ComboBox 光标及状态修复

### 旧 Hover 状态残留

原 Window 的部分 Popup 打开/关闭路径只把 m_hovered 置空，没有把旧元素及祖先的
IsPointerWithin 清为 false。原目标于是可能一直显示 Hover 边框，看起来像多个控件同时 Focus。
新增 ClearPointerHoverState()，在弹窗切换、关闭和交互重置路径清理旧状态并发出离开通知。
点击普通页面非焦点区域时，也清除真实的逻辑焦点。

这里没有把“鼠标离开”和“失去键盘焦点”混为一谈。鼠标移出正在编辑的输入框，不会中止编辑或
输入法；真正有键盘焦点的一个输入框仍显示焦点反馈。点击别的输入框或空白页后，旧框必须复原。

### 编辑光标和白色点状残影

取消 ComboBox 自己对已绘制 Back 的重复覆盖和左侧遮罩补绘；背景统一由 Control 绘制一次，
避免半透明底色重复叠加。空文本不调用文字绘制。文本及光标限定在扣除 Padding 的编辑区域内；
光标改为物理像素对齐、1物理像素宽的实心矩形，不用贴近裁剪边缘的细描边线。
OnGotFocus/OnLostFocus 管理闪烁注册，约500ms切换，使用原 Master Timer。
失焦或闪烁隐藏阶段不提交光标绘制；不可见时只更新状态，不为闪烁请求绘制。

便携测试验证了上述路径及96/144 DPI坐标；没有 Windows 实机复现，因此不能把测试称为对
截图中特定显卡/字体渲染环境的视觉验收。

## 4. TextBlock 末尾操作图标

原 Ellipsis/Expandable/Copyable 用法不变：

```xml
<TextBlock
    Text="需要完整保留、按父布局自动换行的正文……"
    TextWrapping="True"
    Ellipsis="True"
    EllipsisRows="3"
    Expandable="True"
    Copyable="True" />
```

折叠时使用蓝色 More（三点）图标；展开后换成蓝色 Up（收起）图标。颜色为 #1677FF。
ExpandText/CollapseText 继续有效，作为悬浮提示，不再绘制为可见文本按钮。
如果不允许展开，则仍使用普通文本省略号，不出现不可操作的假按钮。
复制图标同为蓝色，成功后的 Check 反馈继续保留；复制内容始终是完整原文。

这些是真实 Button 子控件，鼠标是 Hand，仍保留 Tab/Shift+Tab 与 Enter/Space 操作，
但仅这几个段落操作按钮设 FocusBorderThickness=0，不绘制焦点边框。
没有关闭整个框架或普通按钮的焦点反馈。没有重复绘制“普通省略号+三点按钮”。

## 5. Button 自动宽度和 FloatPanel 焦点框

### 自动宽度

Button 的自然宽度改为 DirectWrite 实际文字宽度（缓存）加图标、间距、Padding 和 Split 副区。
绘制正文使用同一文字测量结果，不再按字符数乘固定的半字宽估算，避免中文被过窄的文字矩形裁掉。
在未创建 Application/测试宿主中才使用有限的宽字符估算，正式 Windows 程序使用 DWrite。
文字或字体大小改变、关联 Window 时清理测量缓存。

```xml
<StackPanel Orientation="Horizontal" Spacing="8">
    <Button Text="全选" Icon="Check" />
    <Button Text="复制全部内容" Icon="Copy" />
    <Button Text="清空" Icon="Delete" />
    <Button Text="发送" Icon="Right" Type="Primary" />
</StackPanel>
```

不要为了追求等长而给所有短/长文字按钮设置同一个过小 Width。显式 Width 仍作为约束保留；
自动宽度也受父布局可用空间限制，不会为了完整文字无限扩张并覆盖邻居。

### 普通 Button 焦点框

普通 Button 的默认焦点框改为在自身 Bounds 内缩半个线宽后绘制；不依赖 FloatPanel 多留外边距。
Control 自带边框的显式配置仍复用 Control 的内缩边框通道，不重复叠画。
因此正常按钮在 FloatPanel 内获得焦点时仍有可见边框。

依附编辑器的工具栏取消自己的固定 Width，也取消四个按钮的 Width；保留 Height=42，
Padding=4。四个按钮 Height=34。Free mixed toolbar 中的文字按钮也取消固定 Width。

“全选”和“清空”示例执行后主动将焦点交回输入框，因此按钮不应继续显示焦点框；
“复制”“发送”没有主动交回焦点。判断焦点时应区分这个业务回调与边框被裁剪。

## 6. ProgressBar 六种形态

仍使用一个 ProgressBar，不新增另一套圆形/分段控件。

| 形态 | Type | Steps |
|---|---|---|
| 连续横条 | Line | 0 |
| 横向指示块 | Line | 大于0 |
| 连续圆环 | Circle | 0 |
| 环形指示块 | Circle | 大于0 |
| 连续半环 | Dashboard，GapDegree=180 | 0 |
| 半环指示块 | Dashboard，GapDegree=180 | 大于0 |

```xml
<ProgressBar
    Name="circleProgress"
    Type="Circle"
    Value="45"
    Width="180"
    Height="180"
    ShowInfo="True"
    StrokeWidth="10"
    AnimationDuration="500" />

<ProgressBar
    Type="Dashboard"
    GapDegree="180"
    GapPlacement="Bottom"
    Steps="20"
    StepGap="3"
    Value="45"
    Width="180"
    Height="116"
    StrokeWidth="12"
    ShowInfo="True" />

<ProgressBar
    Type="Line"
    Steps="20"
    StepGap="4"
    Value="45"
    Height="24"
    ShowInfo="True" />
```

### 样式参数

- Type/ProgressType: Line（默认）、Circle、Dashboard。SemiCircle 是 Dashboard + 180度缺口的别名。
- Steps: 0是连续，1..1000是块数。StepGap 是相邻块间的 DIP 间距；圆环中换算为弧度。
- StrokeWidth: DIP，0自动。不是 Ant Design 圆环接口里的百分比。Line 的0使用可用高度；Circle/Dashboard
  的0约为直径6%。厚度和间隔会按有限空间限制，不产生负尺寸。
- GapDegree: 0..295。此实现默认180以满足“半环”，Ant常见75度仪表盘可显式设置75。
- GapPlacement: Bottom（默认）、Top、Left、Right；XAML另兼容Start/End为Left/Right。
- RoundCaps: 连续样式圆头（默认True）；块状样式保持平整分段。Circle中间不会填充不透明方形底板。
- StrokeColor: 活动部分颜色（Foreground别名）；TrackColor/RailColor/TrailColor: 轨道色。
  默认沿用 Window Theme；已有 Line 的 BackBrush 渐变轨道仍保留。
- ShowInfo/ShowValue: 显示整数百分比或状态图标，默认False以兼容旧ProgressBar。
- Status: Normal、Success、Exception（Error别名），后两者显示Check/Close；没有开启ShowInfo则不绘制文字/图标。

### 数值动画

```cpp
progress.SetProgressType(LUI::ProgressBarType::Dashboard);
progress.SetGapDegree(180.0f);
progress.SetSteps(20);
progress.SetAnimationEnabled(true);
progress.SetAnimationDuration(500);
progress.SetValue(80);   // 从当前显示值平滑增长
progress.SetValue(30);   // 动画中再次调用，也从当前显示值平滑减少
```

Value() 总是返回业务目标值；DisplayedValue() 返回当前动画显示值。动画默认开启、默认300ms，
Demo使用500ms。AnimationDuration=0或AnimationEnabled=False立即显示目标值。
首次未关联Window/尚未布局时赋值立即生效，不在启动时播放无意义的过渡。
Minimum/Maximum 改变时夹紧并立即同步显示值；NaN/Infinity不会写入状态。

递增/递减均使用平滑插值；动画中改目标从当时显示值接续，不跳回旧起点。指示块允许最后一块
部分填充，使增长/减少连续；这不是按整块四舍五入的离散模式。动画完成后注销客户端；
完全不可见时仍推进时间但不触发绘制，恢复后显示当前进度。

同时修正 Window 动画客户端遍历：客户端在当前tick完成并注销自身时，不跳过后移到该索引的邻居。

本次参考：https://ant.design/components/progress-cn/。范围是本需求的六种样式和数值动画，
不是全量复制Ant API；未增加React/DOM、环形渐变色、多重成功段或active流光效果。

## 7. Demo / 构建 / 验收

Badge页：左右 Ribbon；TextBlock页：蓝色.../收起/复制；ComboBox页：原编辑/选择示例；
FloatPanel页：多行输入框右下角工具栏；Button页：新增不设Width的中文/长文字按钮；
Progress页：六种同步进度以及-10、+10、0%、50%、100%、动画开关，另有状态/75度/侧向缺口。

磁盘 MainWindow.xaml、MainPackageInput/MainWindow.xaml、MainWindowPackage.zip中的MainWindow.xaml
逐字节一致。根资源ID和Demo密码LumaDemo#2026不变。Release配置、布局来源四种方式和单MasterTimer保持。

建议解压到新目录，打开 LumaSln.sln，Clean Solution -> Rebuild Solution -> Release | x64。
需要重新编译资源，不要混用旧的Transfer.obj、旧lib或旧res。

Windows人工验收重点：96/120/144/192 DPI的ComboBox空值/长文本/半透明Back、在多个ComboBox间选择后
点击空白区域、键盘焦点在编辑器/工具栏间切换、段落图标点击/键盘操作、Progress快速正反向设值与
切换离开Progress页面再返回。详细已执行检查范围见 VERIFICATION_V1209.md。
