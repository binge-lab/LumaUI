> 历史首页归档。当前项目介绍见 [中文首页](../../readme.md) 与 [English](../../readme_en.md)。

# LumaSln v1.20.28 — Button 主题配色与 Caption Glass 连续背景

本版修复 Button 的文字与背景分开解析导致的低对比问题。默认文字色根据实际填充和主题计算；保留显式 Foreground、Back 和各状态颜色。覆盖普通 Button、ToggleButton、Split Button 与 Radio 的按钮呈现，继续不绘制普通按钮 focus 边框。

Demo 标题栏保留 Icon、居中标题、`?` 关于及最小化／最大化还原／关闭三键。Glass 关闭时使用原生 DWM 三键；Glass 开启时由 Window 宿主将标准三键符号与透明状态层画在同一张 LumaUI 毛玻璃上，保留 Windows 非客户区命中及系统命令。Glass 路径的符号与指针跟踪由宿主实现，不声称是原生 DWM 像素或系统内置按钮跟踪。

Icon、Alt+Space 和自定义标题栏右键继续使用 LumaUI PopupMenu。Glass 的捕获／模糊仍由 LumaUI 实现，不使用系统 blur、Acrylic 或 Mica；自动刷新触发保持几何变化、激活和启用。Splitter 继续只在释放左键时提交虚线预览的尺寸。

使用说明：[自定义 Caption](../../docs/CUSTOM_CAPTION_V12024.md)。本版实现与实际验证：[主题与 Glass 修复](../../docs/THEME_BUTTON_GLASS_CAPTION_V12028.md)。完整增量：[改动清单](../../docs/CHANGED_FILES_V12028.md)。旧版记录仅代表各自版本。

当前交付没有 Windows SDK/MSVC 构建或 Windows GUI 验收结果。解压完整工程后 Clean + Rebuild；头文件、静态库和对象文件须来自同一版。

## 从这里开始

| 需要做什么 | 文档 |
|---|---|
| 首次编译与运行 | [开始使用](../../docs/GETTING_STARTED.md) |
| Button 主题配色、Glass 标题栏与系统三键 | [本版说明与验证](../../docs/THEME_BUTTON_GLASS_CAPTION_V12028.md) |
| IsZoomed / IsIconic 编译报错及接口迁移 | [Windows SDK 宏修复](../../docs/WINDOWS_MACRO_FIX_V12025.md) |
| 自定义标题栏、系统菜单、窗口命令 | [Caption](../../docs/CUSTOM_CAPTION_V12024.md) |
| 按控件查接口、类和头文件 | [API 索引](../../docs/API_INDEX.md) |
| Edit 代码模式、高亮、折叠、格式化 | [代码编辑](../../docs/CODE_EDITING_V12022.md) |
| Radio 指示器焦点、代码当前行、Tab 页头图标 | [本版交互修复](../../docs/FOCUS_CURRENT_LINE_V12023.md) |
| Glass 刷新触发、Splitter 拖动策略 | [Glass](../../docs/GLASS_EVENT_REFRESH_V12023.md)、[Splitter](../../docs/SPLITTER_PREVIEW_V12023.md) |
| 注册点击、选择、键盘、属性事件 | [事件约定](../../docs/EVENTS.md) |
| 取值、赋值、校验、绑定、虚拟数据源 | [数据与绑定](../../docs/DATA_BINDING.md) |
| 使用 XAML 设计器 | [Designer 指南](../../docs/DESIGNER.md) |
| XAML/ZIP/RCDATA 与相对图片 | [资源与诊断](../../docs/XAML_RESOURCES.md) |
| 是否可以发布 | [本版评估](../../docs/RELEASE_READINESS.md)、[发布验收单](../../docs/RELEASE_CHECKLIST.md) |
| 已知限制与兼容性 | [已知边界](../../docs/KNOWN_LIMITATIONS.md)、[本版迁移](../../docs/MIGRATION_V12016.md) |

完整目录见 [docs/README.md](../../docs/README.md)。旧版记录保留在 [releases.txt](../../releases.txt) 和 [历史 README](../../docs/history/README_through_v12015.md)。旧文档只代表对应版本，不覆盖本版接口。

## 工程

- `LumaKit`：非模板的字符串、数组、文件、资源和线程基础。
- `LumaUI`：Win32 宿主、Direct2D/DirectWrite、自绘控件、布局和 XAML。
- `LumaDesigner`：分类工具箱、真实控件画布、拖放与尺寸编辑、分类属性写回、源码树与有界历史；F5独立运行预览。
- `Examples/LumaDemo`：交互验收示例，本版采用自定义 Caption；三键根据 Glass 状态选择系统或宿主绘制，保留 About 对话框与其他 Gallery 页面。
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
