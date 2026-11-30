# LumaSln v1.20.10 — ComboBox 编辑区白色点状痕迹修正

基线：`LumaSln_v1209_2026_10_18.zip`。本版主要改动 `ComboBox.h` 和 `ComboBox.cpp`，不改变公共使用方式。

## 已确认的源码问题

Demo 的两个可编辑 ComboBox 实际带有初始文本 `Custom profile` 和 `Development`。
XAML 读取时先设置 IsEditable/Text，随后才将控件加入窗口并执行布局。

v1.20.9 的 `SetText()` 会立即调用 `EnsureCaretVisible()`。此时 Bounds 尚未分配，编辑区宽度为零。
旧代码仍然用文字末尾的位置减去这个零宽编辑区的右边界，并把差值保存为 `m_editOffsetX`。
之后 ComboBox 没有自己的 ArrangeOverride 来纠正该偏移。绘制时文字原点减去这个偏移，
即使后来编辑框宽度已经足够，文字仍然被推到左侧裁剪区外。

这能解释“应该显示初始文字的位置只剩白色碎点”的机制：可能是被裁掉的字形边缘，
不必是已经失焦的插入光标继续绘制。对用户当前 Windows 环境的具体像素痕迹，仍需实机复测；
本次证实和修复的是这条确定存在的布局／滚动计算错误，而不是把模拟结果当成截图验证。

## 可重复的负向对照

使用同一组非零、变宽度量测试，给旧版赋值后再布局：

```text
v1.20.9
  initial text: Custom profile
  synthetic measured text width: 98 DIP
  offset before layout: 102
  offset after layout:  102
  final viewport left: 36
  final text origin:   -64

v1.20.10
  offset before layout: 0
  offset after layout:  0
  final viewport left: 36
  final text origin:   38 (2-DIP text inset)
```

98／102 是测试替身的确定度量，不表示真实 Segoe UI 字体的测量值。负向对照仅替换测试脚手架，
未修改旧版运行时代码；旧版确实触发断言，修正版通过。

上一版测试宿主始终返回空 Application/DirectWrite factory，MeasureText 返回空尺寸，
因此只覆盖了备用光标路径，没有覆盖 Windows 正常运行中的文字度量分支。这是上一轮验证的缺口。

## 本次修改

1. 编辑区宽度不足或高度为零时，横向偏移直接归零，不在未布局状态下判断文字溢出。
2. 新增 ComboBox::ArrangeOverride，在实际布局完成后校正偏移；父布局、Padding、字号、
   标签占位和宽度改变均经过同一个范围检查。这里只修改内部几何状态，不再次请求布局、
   不重发鼠标事件、不重启光标闪烁。
3. 使用实际文字度量将偏移限制在 `[0, max(0, 文字宽度 - 编辑区有效宽度)]`；能放下整段文字时必为零。
4. 编辑文字的绘制、光标定位、鼠标命中共用 EditTextLayoutRect() 的原点和有限尺寸。
   去掉绘制时固定 100000 DIP 的宽度；100000 只保留为不换行文字的测量约束，不作为绘制矩形。
5. 失焦时保留已校正的阅读位置，不强制把长文本跳回开头；不主动滚动未获得焦点的控件到末尾。
   多选提交清空编辑串时也清空旧偏移。
6. 保留 v1.20.9 的 1 物理像素光标、已有 Hover/Focus 状态修复及单次背景绘制。
   不增加遮罩补丁、HWND、计时器、STL、模板或第三方运行时依赖。

DirectWrite 的 HitTestTextPosition 返回相对布局原点的位置，而 Direct2D 可以将文字裁剪到布局矩形；
因此绘制与命中必须使用一致的原点。官方参考：

- https://learn.microsoft.com/en-us/windows/win32/api/dwrite/nf-dwrite-idwritetextlayout-hittesttextposition
- https://learn.microsoft.com/en-us/windows/win32/api/d2d1/ne-d2d1-d2d1_draw_text_options

## 应用修复

完整包：解压到新目录，打开根 `LumaSln.sln`，Clean + Rebuild，选择 Release | x64。
核心补丁只涉及以下两份运行时文件：

```text
LumaUI/include/LumaUI/UI/ComboBox.h
LumaUI/src/ComboBox.cpp
```

补丁适用于 v1.20.9；存在本地修改时先检查差异再合并。没有必要关闭焦点效果或把控件改成不可编辑。

## Windows 验收

打开 ComboBox 展示页。两个编辑框启动时应分别显示 `Custom profile`、`Development`，
反复进入／移出、点击、Tab 切换及下拉选择后，不应仅剩文字边缘。
继续输入长内容测试真实横向滚动；删除成短内容或加宽窗口后，短内容必须重新从左内边距显示。
清空后只有获得焦点且处于闪烁可见阶段的输入框显示插入光标，失焦后为空。

本次仍未执行 Windows SDK/MSBuild 完整编译、真实 Direct2D 渲染或 Windows 截图验收。
