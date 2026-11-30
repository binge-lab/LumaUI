# v1.20.6 验证记录 — FloatPanel 三边吸附自动收起

## 验证基线和范围

输入基线：`LumaSln_v1205_2026_10_16.zip`。
输出版本：v1.20.6。此次没有新增运行时编译单元，沿用 `FloatPanel.cpp` 和 `WindowFloatPanels.cpp`，同时更新 Window 输入/焦点/动画调度、FloatPanel 属性解析、Demo 和加密布局资源。

以下是本次实际执行的便携测试结果，不是 Windows 实机结果。测试使用 clang++、实际相关 C++ 实现，以及测试用 Win32、绘制、测量和部分宿主替身。

## 已完成

| 项目 | 结果 | 验证边界 |
|---|---|---|
| FloatPanel 专项与既有浮层回归 | **455 项断言通过**，其中 **163 项**为新增自动收起测试 | 实际 FloatPanel、WindowFloatPanels、提取的 Window 焦点/输入/浮层方法；系统光标、鼠标状态和绘制调用使用替身 |
| Navigation 模型/布局/弹出/键盘回归 | **729 项断言通过** | 模拟操作系统和绘制；不是实际系统菜单或屏幕图像测试 |
| Navigation XAML 模型/解析/属性回归 | **151 项断言通过** | 测试 pull-reader，不是 Windows XmlLite 实机 |
| TextBox 编辑、剪贴板故障、PopupMenu 和 Window 路由 | **394 项断言通过** | 剪贴板、操作系统及部分布局为测试替身；该套测试以 ASan/UBSan 配置执行 |
| Popover/Popconfirm 与父布局回归 | **1116 项断言通过** | 实际控件/布局/浮层生命周期；操作系统、文字测量和绘制为替身 |
| Splitter、Tab、光标、分类导航交互 | **607 项断言通过** | 部分 TreeView、布局、操作系统为替身 |
| 独立头文件与实现单元语法检查 | **25 个公开头文件、30 个真实实现单元通过** | 测试 SDK，不等于 Windows SDK 编译和链接 |
| 完整 Property.cpp 与 FloatPanelDemo.cpp 额外语法检查 | **通过，退出码 0** | 包含完整生产文件，不仅检查被提取的属性分支；使用测试 SDK |
| 本版源码、工程、XML、内嵌资源检查 | **1008 项检查通过** | API 声明/实现、属性分支作用域、Master Timer 接入、Demo 名称、Release 配置和 ZIP/XAML 一致性等静态/数据检查 |

测试套件可能重叠检查相同功能，因此不将各套数量简单加成一个“全部功能覆盖率”。

## 新增自动收起测试覆盖

- 左、右、下三个吸附边，以及原有可配置 Top 的细线几何。
- 真实内容边缘、EdgeMargin 间隙、200% DPI 和负屏幕坐标原点的模拟转换。
- 离开延时、靠近延时、过渡、反向恢复、零时长立即变化。
- 完全隐藏后不绘制子控件、不按展开 Bounds 命中、不遮挡原页面；稳定隐藏时不反复请求重绘。
- 过渡不重新 Measure/Arrange，线条颜色、Alpha 和主题取值。
- 鼠标捕获、鼠标键按住、拖动、窗口移动/缩放、隐藏/最小化、模态和光标采样失败时的暂停。
- TextBox/Navigation 等子控件焦点和关联 Popup owner 保护。
- 单击主页面的非可聚焦空白区域后释放面板编辑焦点；Hover 不抢走焦点。
- 已隐藏面板的 Tab/快捷访问/直接焦点请求保护。
- 无关 Popup、其他 HWND、重叠细线的 Z 序和恢复限制。
- Fixed/Free 切换、开启/关闭 AutoHide、Close/Open/Reveal 和原有位置信息保留。
- 新 FloatPanel PropertyEngine Set/Get 的实际分支、非法值和上下限。

## 本次不列为完成的验证

- **没有 Windows SDK/MSBuild 编译链接，也没有运行 Windows GUI。** 不声明真实系统光标、窗口遮挡、DPI 切换、IME、鼠标捕获、UIA 或 Direct2D 图像实测通过。
- 最新完整 455 项 FloatPanel 套件的单独 ASan/UBSan 重建在本执行环境中超时，因此**没有将其计入“最新版全套 sanitizer 通过”**。普通构建的 455 项断言已完整运行通过。
- 独立的 MenuPlacement 专项重跑未在本轮时限内完成，不把旧版本结果当成本版新测试；上表的 TextEditing/Popover/Navigation 测试覆盖了其中部分共用菜单路径。
- 本次未安装/运行 clang-format；保留项目现有格式配置，新增 C++ 按展开的块式布局编写，不声称自动格式化零差异。

## 本地复测命令

在安装 clang++ 的便携测试环境中：

```text
python Tests/FloatPanelRegression/run.py
python Tests/NavigationRegression/run.py
python Tests/TextEditingRegression/run.py --sanitize
python Tests/PopoverLayoutRegression/run.py
python Tests/InteractionRegression/run.py
python Tests/ControlSplitRegression/run.py
python Tests/validate_v1206.py
```

浮层测试生成的临时文件在临时目录，或通过 `--build-dir` 指定的目录中；测试不依赖用户的旧 .obj/.lib。

## Windows 验收步骤

1. 将完整源码包解压到新目录，打开根目录 `LumaSln.sln`。
2. 执行 Clean Solution → Rebuild Solution → Release | x64，确保 RC 和内嵌加密布局资源也重新构建。
3. 进入 Layout & containers → FloatPanel，打开 Snap Navigation，离开后等待约 800 ms；应只剩所吸附边上的细线。
4. 鼠标靠近线条应自动恢复，无需点击。依次测试 Snap left/right/bottom 和拖动到另一边。
5. Hover Navigation 的子菜单并操作二、三级菜单，面板不应在关联菜单操作中收起。
6. 测试混合工具栏切换到 SnapEdges 后的文本编辑：面板保留焦点时不隐藏；单击主页面空白后，离开面板可以再次隐藏。
7. 测试 Pin open/Auto-hide on、Restore navigation、Close/Open、窗口缩放及 DPI 改变后的线条位置。
8. 切换 Fixed/Free，原来的固定/自由移动行为应保持，不自动收起。

最终分发 ZIP 在打包时执行 CRC 完整性测试，并计算独立 SHA-256；资源 MainWindowPackage.zip 用本项目 Demo 密码解密核对主布局。
