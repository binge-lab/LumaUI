# v1.20.23：Radio 焦点、代码当前行虚框与 Tab 页头

本版基于 v1.20.22 完整源码，补齐三项绘制与交互行为。已有代码编辑、CheckBox / ToggleSwitch 焦点与 Designer 功能继续保留。

## Radio 的焦点绘制

Classic Radio 的焦点边框现在沿圆形指示器绘制，右侧文字长度不再扩大焦点框。Small / 默认 / Large 分别使用原有 16 / 18 / 20 DIP 指示器，焦点描边向内收，保持圆形。

显式 FocusBackColor 只填充圆形指示器。文字区域继续使用正常 Back，背景 alpha 只影响背景，文字、图标和边框继续使用各自的绘制透明度。主题焦点色、焦点粗细和线型沿用已有配置；禁用、Loading 与失焦状态不画活动焦点框。

横向和纵向 RadioGroup 中，每个 Classic Radio 都使用自己的圆形位置。Block 为无独立圆点的分段按钮，继续沿分段按钮边界显示焦点，不额外增加圆形标记。

根因是 RadioButton 虽然已有正确的 GetFocusVisual 圆形范围，却仍继承 Button 的整项 Bounds 自定义焦点绘制路径。本版覆盖实际 OnRenderBorder 路径，并同步处理焦点背景及背景覆盖判断。RadioGroup 的选择与分组生产逻辑没有修改。

```xml
<RadioGroup Orientation="Vertical">
  <RadioButton Text="Long label: focus follows the circular indicator"
               IsChecked="True"/>
  <RadioButton Text="Another option"/>
</RadioGroup>
```

无需增加新的属性即可获得修正后的表现。

## 代码模式的当前行

TextBox / Edit 的代码模式，以及使用相同视图的独立 CodeEditor，现在为光标所在行增加一条 **1 DIP 虚线矩形轮廓**。既有淡行背景继续保留，虚框便于定位当前编辑行。

- 虚框只覆盖文字可视区，避让行号、折叠标记和滚动条区域。
- 左右边界固定于编辑器可视区，水平滚动长行时不会随文档横移。
- 上下位置按折叠后的可见行计算；移动光标、滚动和展开/折叠时会跟随当前行。
- 空行和文档末尾的空行同样可标识；部分可见行按文字区裁剪。
- 虚框在选区与 IME 背景之后、插入光标之前绘制，跨行选择不会把它完全盖住。
- 使用主题 Border 色，获焦时较清晰，失焦时减弱，禁用时隐藏；不会随插入光标的闪烁而闪烁。

TextBox 内部 CodeEditor 通过既有输入代理读取 TextBox 的焦点，因此不会因为焦点属于外层 TextBox 而错误显示为失焦。此项为共享视图的默认绘制行为，不新增 XAML / C++ 属性，不改变文本、选区、折叠文档映射或撤销历史。

代码模式用法仍为：

```xml
<TextBox CodeLanguage="Cpp"
         ShowLineNumbers="True"
         CodeFolding="True"
         Height="320"
         Text="int main() {&#10;    return 0;&#10;}"/>
```

## Tab 图标与页头作为整体

左侧图标现在属于该页头的 Header 区域，鼠标在图标、图标与文字间的空隙、文字之间移动时保持同一页头的 hover 状态。图标与文字采用相同的 hover / pressed 前景色，点击图标按点击页头处理，选择对应页签。

图标不成为独立按钮，不单独获取焦点或触发菜单。右侧菜单、关闭、新增和溢出滚动按钮仍保留各自的命中区域与取消规则；禁用页签的图标与标题同样禁用。

这项改变修正了旧实现把图标命中标为 Icon 后又清空 hover 的路径，并替代旧版“左图标不可交互”的约定。Icon / MenuIcon 枚举值保留以维持声明兼容；左图标区域对外报告为 Header。四种页头方向和溢出裁剪继续使用同一套页头几何。

## Demo 检查入口

解压完整工程，打开 LumaSln.sln，Clean + Rebuild，设置 LumaDemo 为启动项目。

1. 进入 **Radio** 页，用 Tab / Shift+Tab 在长标签 Classic Radio 之间移动焦点，检查圆形范围。横向和纵向分组各检查一次；Block 分组保持分段按钮形态。
2. 进入 **Input → Code**，用方向键或鼠标移动光标，检查当前行虚框。此页下方同时有 CheckBox、ToggleSwitch 和 Radio 的长标签焦点示例。
3. 在代码区选择多行，或输入中文，检查虚框位于背景上方并保持稳定；等待光标闪烁时，虚框应持续显示。
4. 折叠结构、移到折叠后的行，检查虚框对应可见行；对长行水平滚动，检查虚框左右边界保持在文字区。
5. 切换浅色/深色主题，并在 100% / 150% / 200% DPI 下检查实际轮廓和文字位置。
6. 进入 **Tabs** 页，反复在图标和标题之间移动鼠标，检查 hover 连续；点击图标应选择页签，右侧菜单与关闭按钮仍执行各自操作。也检查禁用页签和溢出滚动后的页头。

磁盘 MainWindow.xaml 与嵌入资源包已同步。保留 C++17、无 std/STL/项目模板及唯一 Application Master Timer 等既有约束。

上述 Windows 操作是提供给原生环境的检查步骤，并不表示本次已经执行。实际运行的记录渲染器与整合回归见 [VERIFICATION_V12023](VERIFICATION_V12023.md)。
