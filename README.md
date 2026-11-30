# LumaSln v1.20.25 — Windows SDK 标题栏编译修复

本版修复 v1.20.24 新增的窗口状态方法与 `windowsx.h` 宏同名导致的编译失败。查询接口统一改为 `IsWindowMinimized()` / `IsWindowMaximized()`，实现、Demo、示例和 API 索引同步更新。旧方法名不再保留；使用 v1.20.24 接口的应用需同步改名。修复说明和实际验证见 [WINDOWS_MACRO_FIX_V12025](docs/WINDOWS_MACRO_FIX_V12025.md)。

自 v1.20.24 起提供 `Window.Caption` 视觉内容槽。用户可使用普通布局、TextBlock、Button 或自定义控件组合标题栏，并通过 `CaptionHitTest` 区分拖动区域与普通客户端交互。

LumaDemo 的左侧图标打开真实系统菜单，标题按整个窗口居中，右侧依次为 `?` 关于、最小化、还原、最大化四个独立按钮。关于按钮打开 LumaUI 对话框；窗口标题和还原/最大化状态通过 CaptionChanged 回调同步。

使用说明和可复用示例：[自定义 Caption](docs/CUSTOM_CAPTION_V12024.md)。本版验证：[Windows SDK 宏修复](docs/WINDOWS_MACRO_FIX_V12025.md)。完整增量清单：[改动清单](docs/CHANGED_FILES_V12025.md)。v1.20.24 功能验证保留为历史记录：[VERIFICATION_V12024](docs/VERIFICATION_V12024.md)。

保留 v1.20.23 修订版的 Splitter 虚线预览（**仅释放左键提交尺寸**）、Glass 本窗事件刷新、Tab 页头统一交互及指示器焦点/代码当前行修复，保留 v1.20.22 的六语言代码编辑。

未执行 Windows SDK/MSBuild 或 Windows GUI 验收。解压完整工程后 Clean + Rebuild，设置 LumaDemo 为启动项目检查新标题栏。

## 从这里开始

| 需要做什么 | 文档 |
|---|---|
| 首次编译与运行 | [开始使用](docs/GETTING_STARTED.md) |
| IsZoomed / IsIconic 编译报错及接口迁移 | [Windows SDK 宏修复](docs/WINDOWS_MACRO_FIX_V12025.md) |
| 自定义标题栏、系统菜单、窗口命令 | [Caption](docs/CUSTOM_CAPTION_V12024.md) |
| 按控件查接口、类和头文件 | [API 索引](docs/API_INDEX.md) |
| Edit 代码模式、高亮、折叠、格式化 | [代码编辑](docs/CODE_EDITING_V12022.md) |
| Radio 指示器焦点、代码当前行、Tab 页头图标 | [本版交互修复](docs/FOCUS_CURRENT_LINE_V12023.md) |
| Glass 刷新触发、Splitter 拖动策略 | [Glass](docs/GLASS_EVENT_REFRESH_V12023.md)、[Splitter](docs/SPLITTER_PREVIEW_V12023.md) |
| 注册点击、选择、键盘、属性事件 | [事件约定](docs/EVENTS.md) |
| 取值、赋值、校验、绑定、虚拟数据源 | [数据与绑定](docs/DATA_BINDING.md) |
| 使用 XAML 设计器 | [Designer 指南](docs/DESIGNER.md) |
| XAML/ZIP/RCDATA 与相对图片 | [资源与诊断](docs/XAML_RESOURCES.md) |
| 是否可以发布 | [本版评估](docs/RELEASE_READINESS.md)、[发布验收单](docs/RELEASE_CHECKLIST.md) |
| 已知限制与兼容性 | [已知边界](docs/KNOWN_LIMITATIONS.md)、[本版迁移](docs/MIGRATION_V12016.md) |

完整目录见 [docs/README.md](docs/README.md)。旧版记录保留在 [releases.txt](releases.txt) 和 [历史 README](docs/history/README_through_v12015.md)。旧文档只代表对应版本，不覆盖本版接口。

## 工程

- `LumaKit`：非模板的字符串、数组、文件、资源和线程基础。
- `LumaUI`：Win32 宿主、Direct2D/DirectWrite、自绘控件、布局和 XAML。
- `LumaDesigner`：分类工具箱、真实控件画布、拖放与尺寸编辑、分类属性写回、源码树与有界历史；F5独立运行预览。
- `Examples/LumaDemo`：交互验收示例，本版使用自定义 Caption，并新增 About 对话框；其他 Gallery 页面保留。
- `Tests/NativeReleaseSmoke`：新增的真实 Windows SDK 冒烟工程，已加入根解决方案。

## Windows 上执行验收

使用 VS2022 的 Desktop development with C++、v143 和 Windows 10/11 SDK。解压到新目录，打开 `LumaSln.sln`，先 Clean 再 Rebuild。

```powershell
powershell -ExecutionPolicy Bypass -File .\Tools\TestRelease.ps1 -AllConfigurations
```

脚本构建 Debug/Release × Win32/x64 并运行原生控制台断言，保存日志和 JSON；不会自动将人工 GUI 检查标记为通过。CI 工作流模板在 `.github/workflows/windows-build.yml`；本次没有连接或触发远程 CI。

## 保持的约束

C++17；项目运行时代码不使用 std/STL、项目模板、WTL/ATL/MFC；统一 10ms Application Master Timer。代码编辑器没有系统 Edit HWND 或私有计时器。Release 保留用户既定 `/MT /GS- /sdl-` 和可执行文件 `/NXCOMPAT:NO`，Debug 未统一改写。既有策略说明保留在发布文档。

## 对外分发前

本基线未找到统一 LICENSE/NOTICE。**本包不替权利人选择许可证，也不授予第三方再分发权。** 对外发布须确认源码许可、图标/地图/示例图片来源、依赖许可、签名和分发责任；详见验收单。
