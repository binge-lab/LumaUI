# v1.20.23：Splitter 虚线拖动预览

Splitter 默认使用轻量拖动预览，减少连续鼠标移动期间的两侧区域布局重算。原来的 Lazy 属性继续使用，默认值改为 true。

2026-11-13 修订：按最新交互要求移除停顿自动提交，虚线预览只在释放鼠标左键时提交尺寸。

## 拖动过程

1. 按下可调整的分割线时，记录起始位置和两侧区域大小。
2. 持续移动时，虚线预览跟随目标位置；不在每次 MouseMove 中修改区域大小。
3. 按住左键停顿时，两侧区域大小保持不变；无论停顿多久都不自动提交。
4. 继续移动时仍按同一拖动起点计算目标，虚线预览继续跟随受约束的目标位置。
5. 释放鼠标左键时一次提交最终目标，即使松开前没有对应的最后一次 MouseMove。

目标位置始终受两侧区域的 Min / Max 等约束限制；横向和纵向分割都使用同样的交互策略。Capture 丢失时取消虚线预览，不提交尺寸。显式实时模式下已经改变的尺寸仍保留。

预览由包含所有 SplitterPanel 的 Splitter 自身绘制，在子项内容之后显示，不创建系统窗口或单独计时器，也不再为拖动注册 Master Timer 动画客户。现有折叠按钮、尺寸约束、双击重置及 ResizeStart / Resize / ResizeEnd 入口继续保留；Lazy 拖动过程中不触发 Resize，释放且尺寸实际改变时触发一次。

## 选择交互方式

```xml
<!-- 默认：虚线预览，仅释放鼠标左键后提交 -->
<Splitter Orientation="Horizontal" Lazy="True">
  <SplitterPanel DefaultSize="300" Min="160"/>
  <SplitterPanel Min="160"/>
</Splitter>

<!-- 显式选择原来的实时缩放 -->
<Splitter Orientation="Horizontal" Lazy="False">
  <SplitterPanel DefaultSize="300" Min="160"/>
  <SplitterPanel Min="160"/>
</Splitter>
```

C++ 的 SetLazy(true / false) 同样有效。Lazy=true 表示“仅释放鼠标左键时提交”，取代本版初次交付的停顿提交行为。默认 Designer 分区也使用这一预览策略。

## Demo 与验证边界

进入 LumaDemo 的 Splitter 页，拖动嵌套横向 / 纵向分区，持续移动或按住停顿时确认只有虚线预览、实际区域大小不变；释放左键后才调整区域。检查约束边界、长时间停顿后继续移动、最终释放位置、取消捕获和双击重置。

本版消除的是持续拖动中的逐次区域尺寸与布局更新，未增加局部重绘 API 或整窗位图缓存。现有 Window 重绘调度继续使用原来的合并机制；因此本包不声称已测得某个 Windows 帧率。实际便携回归与尚未执行的原生交互检查见 [VERIFICATION_V12023](VERIFICATION_V12023.md)。
