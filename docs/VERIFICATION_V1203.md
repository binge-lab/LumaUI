# v1.20.3 验证范围

基线：实际挂载的 LumaSln_v1202_2026_10_14.zip。
SHA-256：`0e84cb3411d7d699e110f5cb465786841026542e83e8db0aada165796acf37c9`。

## 已执行

| 入口 | 最终结果 | 范围 |
|---|---:|---|
| Tests/NavigationRegression/run.py --sanitize | 729个逻辑/绘制调用断言 + 138个解析/属性断言 | 真实 Navigation/NavigationItem、PopupMenu/PopupMenuView、相关 Window 路由/浮层生命周期与布局；测试 OS、绘制和 XML pull-reader |
| Tests/MenuPlacementRegression/run.py --sanitize | 28,833项通过 | 既有菜单几何/边界/命中/焦点；数量包含参数化几何循环，不代表独立功能数 |
| Tests/TextEditingRegression/run.py --sanitize | 394项通过 | 既有输入命令、菜单、剪贴板故障路径 |
| Tests/PopoverLayoutRegression/run.py --sanitize | 1,116项通过 | 既有 Popover/Confirm 与父布局 |
| Tests/ListViewRegression/run.py --sanitize | 2,894项通过 | 既有 ListView；含 Property.cpp 的测试SDK语法检查 |
| Tests/TabHeaderRegression/run.py | 260项通过 | 既有 Tab 页头 |
| Tests/InteractionRegression/run.py | 384项通过 | 既有 Splitter、Tab、Cursor、分类树 |
| Tests/ControlSplitRegression/run.py | 24个公开头文件、29个实现单元通过语法检查 | 独立包含/编译，测试SDK |
| NavigationDemo.cpp 单独 C++17 -fsyntax-only | 通过 | 真实公开头文件；测试SDK |
| Tests/validate_v1203.py | 1,906项通过 | 四工程、40个根展示页、声明/实现、项目路径、资源/布局、原Release配置 |

所有列出 --sanitize 的运行启用了 AddressSanitizer 和 UndefinedBehaviorSanitizer。

Navigation 本轮新增覆盖：只绘制一级图标（记录绘制调用，文本调用必须为0）、缺少图标时的后备图标、分组标题/分隔线/子行隐藏、Padding与图标居中、Inline与Vertical收起宽度、水平模式的偏好暂存、展开状态/选中项/滚动恢复、Click配置下的Hover二级和三级菜单、根图标切换、点击已弹出的根不关闭、无子菜单提示、禁用项、定时开关/取消、键盘导航、静止光标不重开、真实移动重新触发、删除仍有旧菜单的项、靠右时向左弹出，以及Demo初始收起与属性顺序。

运行时资源 ZIP 已用密码解密，MainWindow.xaml 与磁盘版逐字节一致，条目均为STORE。完成外层 ZIP CRC 和 SHA-256 检查。旧 validate_v1202.py 等保留历史版本断言，本版用 validate_v1203.py。

## 未执行

此环境没有 Windows SDK/MSBuild，没有运行 VS2022 的 Win32/x64 编译链接，也没有运行 LumaDemo.exe。

测试中的系统光标、鼠标捕获、窗口焦点、Tooltip、DPI、Direct2D绘制和部分基础宿主均为测试替身。绘制调用测试证明生产分支提交了图标而没有提交标签文本，不代表真实Direct2D截图验收。解析测试执行生产的Navigation分支和延迟属性逻辑，但不等价于完整XmlLite/Win32资源加载实机运行。

不提供实际 FPS、内存占用或响应延迟数据，也不宣称完全没有界面缺陷。

## Windows 验收

在完整新版工程中 Clean → Rebuild，Release | x64。进入左侧 Navigation → Navigation，默认第一子页应为 Collapsed sidebar，显示5个图标，不显示一级文字、下拉箭头或内嵌子项。

不点击Folder，悬停等待一次打开延时后应出现Library子菜单；移动到Archive打开第三级。移动到Settings切换根菜单，进入弹窗后不闪退。点击叶子切换右侧预览且侧栏保持收起。Help只显示提示并可点击，禁用图标保持不可操作。

点Expand navigation应恢复250 DIP和Library展开状态，再收起恢复64 DIP；切换Vertical后收起仍有效。检查状态文字和按钮名称。将窗口移到较小尺寸、在右边缘弹出菜单检查向左翻转，检查100%/150%/200%缩放和Tab/方向键/Enter/Esc。

最后回归普通Menu、TextBox右键菜单、Popover Confirm、Tab Hover和Splitter拖动。确认是新编译的EXE，避免旧RCDATA布局造成“仍然只有展开态”的误判。
