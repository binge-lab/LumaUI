# LumaUI 文档入口（v1.20.29）

## GitHub 项目首页与使用指南

- [中文首页](../readme.md) · [English](../readme_en.md)
- [开发过程与项目统计](PROJECT_STATS.md) · [Development process and statistics](PROJECT_STATS_EN.md)
- [控件示例](COMPONENTS.md) · [Component examples](COMPONENTS_EN.md)
- [Designer 使用指南](DESIGNER_GUIDE.md) · [Designer guide](DESIGNER_GUIDE_EN.md)
- [截图维护](SCREENSHOTS.md) · [Screenshot maintenance](SCREENSHOTS_EN.md)


## v1.20.29：标题栏图标按钮跟随主题

- [Button.Icon、窗口动作、焦点与 Glass](CAPTION_THEME_BUTTONS_V12029.md)
- [本版验证记录](VERIFICATION_V12029.md)
- [本版改动清单](CHANGED_FILES_V12029.md)

Demo 右侧采用 LumaUI 图标按钮；正常背景透明，状态与图标颜色随主题更新。系统原生按钮模式继续保留为可选能力。下方各版本记录保留其历史含义。

## v1.20.28：Button 主题配色与 Glass Caption

- [实现、验证与兼容性](THEME_BUTTON_GLASS_CAPTION_V12028.md)
- [完整改动清单](CHANGED_FILES_V12028.md)
- [当前 Caption 接入说明](CUSTOM_CAPTION_V12024.md)

普通按钮默认前景与最终背景成对解析。Glass 下的系统三键区域复用 LumaUI 毛玻璃；关闭 Glass 时恢复原生 DWM 绘制。下面的旧版本条目保留历史含义。

## v1.20.27 Windows 原生三键与 LumaUI 系统菜单

- [原生 Caption、统一系统菜单、按钮无 focus 描边及验证](NATIVE_CAPTION_MENU_V12027.md)
- [当前 Caption 使用说明](CUSTOM_CAPTION_V12024.md)
- [本版文件改动清单](CHANGED_FILES_V12027.md)

## v1.20.26 Caption 菜单与 Tooltip

- [四按钮、Icon 语义点击、LumaUI 菜单与 Tooltip 兼容修复](CAPTION_MENU_TOOLTIP_V12026.md)
- [本版文件改动清单](CHANGED_FILES_V12026.md)

## v1.20.25 Windows SDK 编译修复

- [宏冲突原因、接口更名、链接错误与实际验证](WINDOWS_MACRO_FIX_V12025.md)
- [本版文件改动清单](CHANGED_FILES_V12025.md)

## v1.20.24 用户自定义 Caption

- [内容槽、命中区域、C++ 窗口命令与 Demo](CUSTOM_CAPTION_V12024.md)
- [本版实际验证范围](VERIFICATION_V12024.md)

## v1.20.23 交互绘制与刷新优化

- [绘制行为、Demo 入口与检查步骤](FOCUS_CURRENT_LINE_V12023.md)
- [Glass 仅按本窗事件自动刷新](GLASS_EVENT_REFRESH_V12023.md)
- [Splitter 虚线预览，仅释放左键提交](SPLITTER_PREVIEW_V12023.md)
- [本版实际验证范围](VERIFICATION_V12023.md)

## v1.20.22 Edit 代码编辑与指示器焦点

- [六语言高亮、折叠、格式化、C++ / XAML 接口与焦点修复](CODE_EDITING_V12022.md)
- [本版实际验证范围](VERIFICATION_V12022.md)

## v1.20.21 Designer placement editing

- [FloatPanel 依附控件选择、树拖放和创建](DESIGNER_PLACEMENT_V12021.md)
- [本版实际验证范围](VERIFICATION_V12021.md)

## v1.20.20 Designer implementation

- [LumaUI 自研设计器、菜单与五区布局](DESIGNER_LUMAUI_V12020.md)
- [v1.20.20 实际验证范围](VERIFICATION_V12020.md)

## v1.20.19 Designer 更新

- [五区分隔、结构树拖放、自绘源码编辑器](DESIGNER_WORKSPACE_V12019.md)
- [本轮验证范围](VERIFICATION_V12019.md)

## 基础文档与 v1.20.18 Designer

本版升级 LumaDesigner 为可视化编辑器，见 [Designer指南](DESIGNER.md) 与 [本次验证记录](VERIFICATION_V12018.md)。发布就绪评估仍待 Windows 验收，未自动升级为稳定版。

先读本目录中的现行专题，历史 `*_Vxxxx.md` 是旧版实现记录，不是所有功能在当前版本的保证。

| 顺序 | 文档 | 内容 |
|---|---|---|
| 1 | [GETTING_STARTED](GETTING_STARTED.md) | 环境、工程、示例、最小宿主 |
| 2 | [API_INDEX](API_INDEX.md) | 根据当前公开头文件生成的类/方法名/回调入口索引 |
| 3 | [EVENTS](EVENTS.md) | 语义回调、通用观察、线程/上下文/重入约束 |
| 4 | [DATA_BINDING](DATA_BINDING.md) | 读取与写回、提交校验、绑定链、虚拟数据源 |
| 5 | [XAML_RESOURCES](XAML_RESOURCES.md) | 文件/ZIP/RCDATA/内存、资源基目录与错误诊断 |
| 6 | [DESIGNER](DESIGNER.md) | 编辑、保存、预览、资源、控件树，支持与不支持边界 |
| 7 | [RELEASE_READINESS](RELEASE_READINESS.md) | 审查发现、实际修改、证据层级和当前结论 |
| 8 | [RELEASE_CHECKLIST](RELEASE_CHECKLIST.md) | 真实 Windows 构建、GUI、性能、安全/许可放行记录 |
| 9 | [KNOWN_LIMITATIONS](KNOWN_LIMITATIONS.md) | 不把未实现能力写成已完成 |
| 10 | [MIGRATION_V12016](MIGRATION_V12016.md) | 新增接口及行为变化 |

原有架构与专题文档：[ARCHITECTURE](ARCHITECTURE.md)、[THREADING](THREADING.md)、[CODING_RULES](CODING_RULES.md)、[XAML](XAML.md)、[AUTOMATION](AUTOMATION.md)。现行源码声明优先于早期说明；删除的 ListBox、FloatButton、Popover、ModalDialog 不因历史文档出现而恢复。

维护 API 索引：`python Tools/GenerateApiIndex.py`。维护发布静态检查：`python Tests/DesignerRegression/validate_delivery.py`。API 索引是**源码导航**，不把所有 C++ 方法等同于 XAML 属性或绑定属性。

本次实际检查：[VERIFICATION_V12016](VERIFICATION_V12016.md)；修改范围：[CHANGED_FILES_V12016](CHANGED_FILES_V12016.md)。
