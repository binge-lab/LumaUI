# v1.20.16 发布就绪评估

v1.20.28 增量：Button 主题文字／背景配对、Split 状态色，以及 Glass Caption 的连续背景。当前实际验证和原生验收边界见 [THEME_BUTTON_GLASS_CAPTION_V12028](THEME_BUTTON_GLASS_CAPTION_V12028.md)。Glass 开启时三键符号与跟踪由 Window 宿主实现；Windows 命令与 HTMAXBUTTON 语义保留，Snap 仍需实机验证。

v1.20.27 增量：Windows 原生 Caption 三键、统一 LumaUI 窗口系统菜单，以及普通按钮无 focus 描边。DWM 原生绘制和 Snap 的实际效果需要 Windows 10/11 验收；当前执行范围见 [NATIVE_CAPTION_MENU_V12027](NATIVE_CAPTION_MENU_V12027.md)。

v1.20.26 增量：Demo 标题栏四按钮调整、真实 Icon 的语义点击和视觉状态、LumaUI PopupMenu，以及 Tooltip 结构版本兼容修复。实际验证见 [CAPTION_MENU_TOOLTIP_V12026](CAPTION_MENU_TOOLTIP_V12026.md)。原生 Windows 构建与 GUI 仍待执行。

v1.20.25 修复：新增 Caption 状态查询避开 windowsx.h 同名宏；两种包含顺序和原版负向对照纳入回归。详见 [WINDOWS_MACRO_FIX_V12025](WINDOWS_MACRO_FIX_V12025.md)。本版仍未执行原生 Windows SDK / MSBuild 构建，不把便携宏验证视为完整 Windows 构建通过。

v1.20.24 增量：Window.Caption、CaptionHitTest、系统菜单与窗口命令、Demo 真居中标题和 About 对话框、Designer 内容槽支持。实际验证见 [VERIFICATION_V12024](VERIFICATION_V12024.md)。原生 Windows 构建和 GUI 尚未验收。

v1.20.23 增量：Radio 指示器焦点、代码当前行虚框、Tab 图标整体交互、Glass 本窗事件刷新和 Splitter 虚线预览（修订为仅释放左键提交）。实际结果见 [VERIFICATION_V12023](VERIFICATION_V12023.md)。以下历史评估继续保留，原生 Windows 验收仍待执行。

v1.20.22 增量：新增 Edit 代码模式和 CodeEditor，并修复 CheckBox / ToggleSwitch 的指示器焦点。本次实际便携编译、运行回归与未执行项见 [VERIFICATION_V12022](VERIFICATION_V12022.md)。以下保留原始发布就绪评估；新增功能不改变其中尚未完成的 Windows 验收结论。

评估基线：v1.20.15 源码包。评估日期：2026-10-31。修订包：v1.20.16。依据：实际源码、测试输出与工程文件，不以过去聊天中的“已完成”措辞代替证据。

## 当前结论

**适合作为受控开发/集成验证源码包，不应直接宣布生产稳定版或对外商用SDK已验收。** 本版修复了可证实的问题，并提供原生构建/冒烟和人工验收入口。真实 Windows SDK/MSBuild、Windows GUI、性能基线和许可放行没有执行证据，不能标为 PASS。

“控件多、便携断言多”不等于“已能发布”。数据获取/展示具备明确接口，语义回调已有广泛覆盖，但不是所有 setter 都可绑定，也不是所有控件都有完整逐项 UIA；此评估以v1.20.16为历史基线；v1.20.18的Designer已增加拖放和属性写回，详见DESIGNER.md，但原生Windows验收仍未执行。详细限制见 KNOWN_LIMITATIONS。

## 已发现并修改

| 问题 | 修改 | 证据/边界 |
|---|---|---|
| Binding 全局 guard 丢失 A→B→C 通知 | 排队传播、相同值短路、循环上限、诊断 | 真实 Binding.cpp＋模拟属性宿主的新增独立测试 |
| OneTime 被 RefreshAll 再赋值 | 首次成功后不再传递 | 同上 |
| 未找到命名源就丢弃绑定 | 保留前向引用，完整树附着后解析；提供 unresolved 计数 | 独立测试；真实 XmlLite 路径列入 NativeReleaseSmoke |
| final 控件缺少通用事件订阅入口 | UIElement 输入/属性观察槽位，Window KeyUp 路由 | 相关真实路由/便携测试；不声称是完整路由事件系统 |
| DataGrid 无法 -1 取消选择、缺少变更通知/刷新入口 | 支持取消选择、SelectedIndex/RowCount 通知、GetCellText/RefreshDataSource | 31项真实 DataGrid 便携断言＋原生测试入口；真实Windows未执行 |
| XML reader 没有完整收尾校验 | 全文预检、DTD禁用、深度128、根/重复Name/行列诊断 | 实现检查＋NativeReleaseSmoke；不是不可信输入沙箱 |
| Designer 临时文件预览、失败丢旧预览 | 内存加载候选，成功后替换；失败保留旧预览 | 新文件组织和原生验收流程 |
| Designer 缺少完整保存/诊断/资源流程 | SaveAs、dirty提示、同目录替换写入、错误定位、assets ZIP、运行时树 | 原生文档 I/O 测试已提供，人工GUI未执行 |
| ZIP 图片可能依赖失效的临时编码字节 | WIC解码期间缓存像素，不保留对临时缓冲的懒解码依赖 | 源码＋WIC原生冒烟入口；真实像素验收未执行 |
| 文档分散于历史记录 | 现行文档入口、API/通知索引、示例、限制和迁移说明 | 本包文档与源码链接检查 |

## 发布证据层级

1. **本次可执行**：便携 C++ 回归、真实 Binding.cpp 的独立测试、源/工程/资源/文档一致性检查。测试结果放在 `Tests/Reports/v12016`。
2. **已提供、未运行**：`Tests/NativeReleaseSmoke` 真实 Win32/XmlLite/WIC/DirectWrite 测试，`Tools/TestRelease.ps1` 的 Debug/Release×Win32/x64 构建矩阵，GitHub Windows workflow 模板。
3. **必须人工完成**：中文输入法/剪贴板、鼠标捕获/菜单/焦点、100/150/200% DPI、多屏、Designer失败恢复/保存提示、图片/布局视觉效果、长期内存增长、屏幕阅读器。

各项不能互相替代。CI模板文件存在不代表CI跑过，源码检查通过不代表MSVC链接通过。

## 未放行项

- 未取得真实 Windows 构建、原生冒烟和人工 GUI 记录。当前未附已认证 EXE/LIB。
- 保留 `/GS- /sdl- /NXCOMPAT:NO` 的 Release 策略。公共分发前应由负责人确认风险例外，或另行决定更安全的生产构建策略；本版不擅自改动用户指定选项。
- 基线未发现统一 LICENSE/NOTICE；地图、图片、图标等来源与许可需要权利人确认。本包不代填或虚构许可。
- UIA 支持仍为局部模式/类型，不应宣传全量屏幕阅读器兼容。
- 性能示例和 FPS overlay 不是版本性能认证。须记录 Release下真实数据集、机器、DPI、内存和交互耗时；观察 FPS overlay 的主动刷新也会影响测量。

建议外部标识为 **Developer Preview / integration candidate**。通过 RELEASE_CHECKLIST 所有强制项并留下记录后，由项目负责人决定提升为稳定发布，不由当前版本号自动决定。
