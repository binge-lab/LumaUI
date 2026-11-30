# LumaSln v1.20.14 — 验证记录

日期：2026-10-21。基线：LumaSln v1.20.13。

## 已实际执行

| 检查 | 结果 | 范围和边界 |
|---|---|---|
| 综合 FloatPanel 回归，ASan/UBSan | 20,046 项综合断言通过 | 编译真实 FloatPanel、标准内容、Window浮层/选定输入路由、真实布局/控件；Win32、渲染及部分宿主替身 |
| 其中本版 presentation 回归 | 623 项通过 | 十二方向/边界、触发与关闭、目标释放、确认token、模态焦点、嵌套、真实文本框菜单、计时、Demo消息池，以及155项新增属性检查 |
| Navigation XAML模型/属性子测试 | 另151项通过 | 生产解析分支，测试pull-reader；不是真实XmlLite/COM |
| ControlIcon 回归，ASan/UBSan | 6,074 项通过 | 图标注册、真实Tab绘制参数、当前41主页面图标；不是真实SVG像素 |
| TabHeader 回归 | 260项通过 | 实际TabItem/TabControl实现，模拟宿主 |
| Interaction 回归 | 618项通过 | 实际Splitter/Tab/cursor/分类树映射；无浮层的专用测试宿主，浮层另由综合套件覆盖 |
| 独立头文件/实现语法 | 30个公开头文件、42个实际实现单元通过 | clang C++17和测试SDK声明，不是Windows SDK编译 |
| Windows宏/遮蔽专项 | 10项通过，包含预期失败的负向探针 | 保留near/far空宏，生产FloatPanel/Drawer/Collapse/WindowFloatPanels/PopupMenuView语法及shadow检查 |
| 当前静态检查器 | 1,239项通过 | 新/旧类型、声明/实现、工程/Filters路径、Release标志、XAML名称/目标、RC ID、加密ZIP内容一致性 |

综合测试日志中有分项小计互相包含，不能将所有打印的小计再相加。例如Progress 5,779项已包含在组件扩展6,105项里。20,046为该测试程序最终汇总；Navigation解析151项另行报告。

综合套件还覆盖原有163项AutoHide、890项ComboBox编辑区、259项Collapse/Drawer、394项文本编辑、729项Navigation，以及WrapPanel的10,517项布局+74项属性。新功能修改后，它们实际复跑通过，不是引用历史通过记录。

第一次综合ASan构建受运行工具超时中断在最后一个Border单元；同一组编译参数随后完成该单元编译、全对象链接及最终完整测试执行。成功记录以最终运行输出为准，没有把超时当成通过。

## 可复现命令

在源码根目录，使用有clang++/Python的便携测试环境：

```sh
python Tests/FloatPanelRegression/run.py --presentations --combo-layout --collapse-drawer --shared-regressions --sanitize
python Tests/ControlIconRegression/run.py --sanitize
python Tests/TabHeaderRegression/run.py
python Tests/InteractionRegression/run.py
python Tests/ControlSplitRegression/run.py
python Tests/WindowsBuildRegression/run.py
python Tests/validate_v12014.py
```

全量便携构建可能需要数分钟；可加 `--build-dir` 保存FloatPanel测试对象到源码树之外。

Tests/TextEditingRegression、NavigationRegression、WrapPanelRegression 的运行入口已切换到共享的真实浮层宿主，避免各自保留已删除的ModalDialog替身。旧 PopoverLayoutRegression 入口重定向到本版气泡/确认与布局测试；不再编译独立Popover控件。

历史 validate_v119*.py / validate_v1201*.py 是相应版本的快照，可能刻意要求旧页面数量或旧类型；本版静态检查使用 validate_v12014.py。迁移不是重新满足所有历史快照。

## 手动 Windows 验收建议

1. 全新目录解压，VS2022根LumaSln.sln，Clean/Rebuild Release|x64；确认新增四个LumaUI单元及两个Demo单元均编译，旧Popover/ModalDialog不再链接。
2. FloatPanel → Message：连续点四次验证最多三条；Loading原位更新；Key更新不新增面板；鼠标悬停暂停、移走继续；关闭并反复使用无无限增长。
3. Notification：四角分别测试、缩小窗口测试排列、进度、手动关闭、操作按钮打开Dialog。
4. Popover / 确认：Click/Hover/Focus、边缘翻转、禁用、条件跳过、第一次校验失败、异步等待时重复点、关闭重开后旧回调忽略。
5. Dialog：Tab循环、底层遮罩、Esc、关闭焦点恢复、第二层返回第一层、内置帮助气泡、输入框右键菜单保留选区。
6. 旧工具栏、局部依附、自动收入细线、四向Drawer、Collapse和WrapPanel三个瀑布流例子回归。
7. 默认入口来自EXE加密资源ZIP，检查标题为v1.20.14且FloatPanel有五个子页，独立Popover/Modal页不存在。

## 未执行 / 不构成保证的项目

未执行Windows SDK/MSBuild/MSVC全工程编译链接、rc.exe生成并检查PE资源、真实Win32鼠标/焦点/输入法消息、Windows剪贴板、UIA、DPI/GPU/DirectWrite像素截图或Windows图形界面实测。测试替身的文字度量不等同真实字体度量。原生性能、边界位置、窗口激活行为仍需Windows验收。

没有附带未经验证的exe/lib；ZIP是完整源码、Demo、资源及测试。构建策略沿用既有/MT /GS- /sdl-和exe /NXCOMPAT:NO，不新增运行库依赖或Win32 Timer。
