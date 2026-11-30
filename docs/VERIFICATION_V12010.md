# v1.20.10 验证记录

## 实际执行

- 在带非零、比例字符/CJK 度量的宿主中运行真实 ComboBox.cpp。
- 使用 v1.20.9 完整源码做负向对照，同一项“先赋值、后布局”测试失败；未修改其运行时代码。
- 修正版通过 **890 项 ComboBox 文字布局检查**。
- 同一测试程序中包含既有组件/FloatPanel 用例，总计 **7,450 项断言**，不是与分项相加后的重复统计。
- 上述完整程序通过 AddressSanitizer + UndefinedBehaviorSanitizer。
- 新版工程、XAML、资源 ID、文件引用和 Release 配置检查通过 **1,761 项**。
- 旧版 near/far 宏冲突与局部变量遮蔽回归复跑通过（包括期望失败的诊断对照）。
- EXE 资源打包输入与磁盘 MainWindow.xaml 字节相同；加密 ZIP 解密后的布局与之相同。
- 完整包包含 v1.20.9 的所有基线文件，没有删除任何基线文件。

## 用例要点

预布局赋值；初始文本显示原点；Hover 反复进入移出；Focus/blur；无效旧偏移修复；
长文本真实溢出；缩窄/放宽/零尺寸恢复；缩短文本；IME 提交；字号及 Padding 改变；
标签增删导致的编辑区宽度变化；字符命中与绘制原点一致；96/120/144/168/192 DPI 几何计算。

```text
python Tests/ComboBoxEditRegression/run.py --sanitize
python Tests/ComboBoxEditRegression/run.py --baseline-zip <v1209源码包路径>
python Tests/validate_v12010.py
python Tests/WindowsBuildRegression/run.py
```

## 边界

文字度量/命中为确定性替身；绘制只记录参数，不进行 Microsoft DirectWrite shaping、
Direct2D GPU 光栅化或像素截图比对。Win32、剪贴板、宿主窗口和部分布局环境仍使用既有替身。
DPI 用例验证坐标和偏移，不代表在对应分辨率显示器上做过图形验收。

未运行：Windows SDK/MSBuild 全解决方案编译链接，Windows GUI 及白点消失的实机像素确认。
包内不含声称已经在 Windows 验证的预编译 EXE/LIB。

本版只对 ComboBox 的滚动/布局路径做功能修订。主题、普通按钮、其他控件、菜单焦点逻辑、
窗口毛玻璃和布局算法没有被重写。
