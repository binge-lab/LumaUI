# 已知边界（更新至 v1.20.28）

## v1.20.28 的 Button 与 Glass Caption

默认 Button 前景按有效填充选择，显式 Foreground 保持用户设置。任意图片／复杂渐变以及未知桌面内容上的每个像素对比度不属于主题配对保证；测试覆盖范围见本版说明。

纯 Win32 DWM Caption 颜色接口不能接收 LumaUI 自研模糊位图。Glass 开启时三键采用 Window 宿主绘制与指针跟踪，保持非客户区命中和 Windows 命令；Glass 关闭恢复原生 DWM。该模式不声称与 Windows 系统按钮每个像素一致，不引入 Windows App SDK 或系统 backdrop。真实 Windows 合成、缩放、Snap、辅助功能与交互仍须原生验收。

[本版实现与验证](THEME_BUTTON_GLASS_CAPTION_V12028.md)。下面旧版本条目按当时版本阅读；v1.20.27 中“运行时三键始终由 DWM 绘制”在 Glass 模式下已被本版取代。

| 领域 | 当前边界 |
|---|---|
| 发布状态 | 无真实Windows构建/GUI记录；不保证生产可用性，不附未经验证二进制 |
| Tooltip | 使用现有系统 tracking tooltip；已修复 TOOLINFO 结构版本兼容和注册失败处理，真实 Common Controls 显示、DPI 与像素仍需 Windows 验收 |
| Caption 查询接口迁移 | v1.20.24 的 IsMinimized / IsMaximized 与 windowsx.h 宏冲突；v1.20.25 改为 IsWindowMinimized / IsWindowMaximized，调用方需同步改名并全量重编 |
| 自定义 Caption | SystemCaptionButtons 为显式启用项，需 CustomCaption=True 和具备系统 Caption／菜单样式的顶层窗口。Glass 关闭由 Windows/DWM 绘制和跟踪；Glass 开启由 Window 在同一毛玻璃表面绘制标准符号并跟踪非客户区点击，保留系统命令。当前环境没有原生 DWM 像素、Win11 Snap、DPI／远程桌面 GUI 验收记录。设计器离屏预览仅保留系统按钮占位，实际三键见运行窗口 |
| 窗口系统菜单 | 用 LumaUI PopupMenu 呈现系统菜单的文字、状态与文字子菜单；原生 owner-draw／纯位图且无文字的自定义菜单项不能映射到当前文字菜单控件。弹出层受当前 Window 客户区约束 |
| 按钮焦点 | 普通 Button 家族不显示 focus 描边，但仍接收键盘焦点和键盘触发；原正常 Border 保留。复选框、Classic Radio、开关指示器及输入控件的 focus 规则独立保留 |
| 代码编辑 | v1.20.22 的 TextBox / Edit 代码模式与 CodeEditor 提供词法高亮、折叠和重缩进；没有编译执行、LSP、语义诊断或完整 AST 格式化。代码模式不软换行，密码/数字/掩码模式不能同时使用 |
| 代码格式化 | 保留原有换行及行内内容；保护字符串、注释、宏、HTML 混合内容和已识别的预格式化区域。HTML 外部 CSS / class 的 white-space 语义不能完整推断；不承诺任意 HTML 渲染等价。结构不完整时可拒绝格式化并保留原文，详见 CODE_EDITING_V12022.md |
| Designer | v1.20.18已支持工具箱拖放、Canvas拖动缩放和属性回写；未实现多选对齐、缩放倍率、事件代码生成、数据服务设计；原生GUI仍待验收，见DESIGNER.md |
| Designer文件 | UTF-8读写，编辑大小4M code units，原子替换路径受临时文件API长度约束；未做崩溃自动恢复 |
| XAML | 本项目的XmlLite子集，不是WPF/UWP XAML完整标准；strictAttributes不是完整schema，也不验证全部特殊子元素/Style Setter值 |
| 数据绑定 | ElementName/直接UIElement属性，单目标单绑定；不是业务对象反射或ObservableCollection，未承诺每个setter通知 |
| 事件 | 语义回调为主，通用输入/属性观察为单槽、不取消操作；不是完整隧道冒泡事件图；不能同步删当前sender |
| 大数据 | 数据源回调须廉价、UI线程；排序/过滤/分组/索引重建仍可能遍历全量，虚拟化不等于任意百万数据操作都实时 |
| DataGrid | 数据展示/选择/列操作，不是含内嵌编辑器、公式和数据库事务的完整表格产品 |
| 图像 | res ZIP像素已缓存；普通文件图片仍采用原有WIC链；缺图可查IsSourceLoaded，不自动弹错误框；没有所有格式/显卡回归 |
| 资源包 | STORE条目和传统ZipCrypto，不支持任意压缩法/AES；资源加密是兼容/混淆，不保证密码保密 |
| Popup/浮层 | Windowless受宿主客户区与浮层规则限制，既有通用Popup单槽边界仍保留 |
| Accessibility | 部分Invoke/Toggle/Value与类型信息；虚拟项逐项Provider、完整屏幕阅读器体验尚不完整 |
| 线程/生命周期 | UI对象线程亲和，数据源/context默认借用；应用负责异步任务取消和context寿命 |
| 风格/ABI | UIElement和其他头文件结构新增字段/虚函数后，必须全量重编，不承诺静态库ABI跨版本兼容 |
| 安全/许可 | Release保留用户的关闭防护选项；LICENSE/NOTICE和资产来源未由权利人正式放行 |

这些边界是有意标明的范围，不代表每个控件无效。业务采用前应将所需能力对应到公开头文件、Demo和RELEASE_CHECKLIST，而不是根据控件名称推断完整生态功能。
