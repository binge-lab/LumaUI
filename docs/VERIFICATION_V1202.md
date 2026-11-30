# v1.20.2 验证范围

本版以实际挂载的 `LumaSln_v1201_2026_10_14.zip` 为基线新增 Navigation。基线 SHA-256：

`0bde07b7b0e0b8e4247bbf950cce54d7332ee95350ab041f4ed7ffcba39bad4c`

## 已执行的测试

| 测试入口 | 结果 | 使用的实现与范围 |
|---|---:|---|
| `Tests/NavigationRegression/run.py --sanitize` | 544 个逻辑断言 + 109 个解析/属性断言通过 | 真实 Navigation/NavigationItem、PopupMenu/PopupMenuView、相关 Window popup 生命周期、布局/滚动；从源码提取的 Navigation XAML 解析器与属性分支；测试用操作系统、渲染、pull-reader 与部分基础宿主。 |
| `Tests/MenuPlacementRegression/run.py --sanitize` | 28,833 项通过 | 既有菜单边界、根/子菜单定位、Window 布局、命中、键盘和输入选区；OS/绘制替身。几何循环会形成较多断言，不表示同等数量的独立功能。 |
| `Tests/TextEditingRegression/run.py --sanitize` | 394 项通过 | 真实 TextBox 命令、默认 PopupMenu、Window 路由；剪贴板正常/故障替身。 |
| `Tests/PopoverLayoutRegression/run.py --sanitize` | 1,116 项通过 | 既有 Popover/Confirm 与父布局；模拟 OS、文字测量和绘制。 |
| `Tests/ListViewRegression/run.py --sanitize` | 2,894 项通过 | 既有 ListView 模型、几何、输入、滚动；包含整个 Property.cpp 的测试 SDK 语法检查。 |
| `Tests/TabHeaderRegression/run.py` | 260 项通过 | TabItem/TabControl 已有行为；基础宿主和绘制替身。 |
| `Tests/InteractionRegression/run.py` | 384 项通过 | Splitter、Tab、Cursor 和原有分类导航关联。 |
| `Tests/ControlSplitRegression/run.py` | 24 个独立头文件 + 29 个实现单元通过语法检查 | 包含 Navigation/NavigationItem、原 Menu 类与已有拆分类；测试 SDK 声明。 |
| `Tests/validate_v1202.py` | 1,861 项通过 | 四个工程、40个根展示页、源码/属性/资源/工程项检查；内嵌加密布局与磁盘布局逐字节一致，Release 配置不变。 |

带 `--sanitize` 的上述运行通过 AddressSanitizer / UndefinedBehaviorSanitizer。NavigationDemo.cpp 也使用实际公开头文件和测试 SDK 做过独立 C++17 语法检查。

Navigation 新测试覆盖唯一键/非法父级、分支深度、原子选择、单多选、禁用/不参与选择、按键与鼠标状态分离、匹配松开、capture 取消、父 Padding、折叠宽度恢复、内部滚动、只绘制 viewport 行、水平 More、三层 PopupMenu 路径、Hover 延时、鼠标/键盘切换、标题提示禁用、被隐藏时不打开待办菜单、动态移除菜单项后的旧回调隔离、选择/展开通知及六组 Demo XML 的模型读取。

打包后另执行 ZIP CRC 完整性检查，并生成外部 SHA-256 文件。`Tests/validate_v1202.py` 是本版入口；旧 `validate_v119x.py`/`validate_v1200.py` 等保留历史固定页数或版本断言，不应作为本版打包入口。

## 未执行 / 不应推断的结论

此环境没有 Windows SDK/MSBuild，未运行 VS2022 的 Win32/x64 编译和链接，也未运行实际 LumaDemo.exe。

测试中的 Win32 消息、实际显示器 DPI、Direct2D 文字/图标、鼠标捕获、系统 Tooltip、IME/剪贴板、辅助技术等不是完整的 Windows 实机实现。pull-reader 测试读取 Python 解析后的 XML 事件，验证生产 Navigation 解析流程，但不等价于直接运行原生 XmlLite 或全部资源加载流程。

这些结果不能证明无任何界面缺陷，也不提供真实 FPS/内存/延迟性能结论。新容器具有 UIA Menu 类型，但未实现逐项辅助技术 provider。

## Windows 验收

解压到新目录，使用包含新增 .cpp 的完整工程；打开根 `LumaSln.sln`，Clean Solution → Rebuild Solution → Release | x64。

在左侧 `Navigation → Navigation` 打开展示页。依次检查 Layouts 中的顶部、Inline 与 Vertical；检查多级子菜单靠右/靠下的翻转；按 Tab、方向键、Enter、Esc，并确认只移动焦点时不切页面。Collapse and pages 检查折叠宽度、展开状态恢复、主题及触发方式切换，再点 Overview/Documents/Settings 验证局部页面。Overflow and selection 检查 More、禁用项、多选、内部滚动。

拖动窗口并在100%/150%/200%缩放下检查图标、指示线、命中与 Tooltip。随后回归 Input 右键菜单、Popover Confirm、Splitter 拖动及 Tab 的 Hover/翻页，特别确认键盘输入不会被静止鼠标覆盖。
