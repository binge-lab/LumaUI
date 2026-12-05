<p align="center">
  <img src="./Images/branding/lumaui-banner-zh.svg" alt="LumaUI：用 C++ 与 XAML 构建 Windows 桌面界面" width="100%">
</p>

<h1 align="center">LumaUI</h1>

<p align="center">
  面向 Windows 的 C++ 原生 UI 工具库，包含自绘控件、主题、XAML 布局与可视化 Designer。<br>
  <strong>中文</strong> · <a href="readme_en.md">English</a> ·
  <a href="docs/COMPONENTS.md">控件示例</a> ·
  <a href="docs/DESIGNER_GUIDE.md">Designer 指南</a> ·
  <a href="releases.txt">更新记录</a>
</p>

<p align="center"><strong>Windows 10+</strong> &nbsp; · &nbsp; C++17 &nbsp; · &nbsp; VS2022 / v143 &nbsp; · &nbsp; Direct2D / DirectWrite &nbsp; · &nbsp; v1.20.29</p>
<img src="./Images/about.png">
<a id="project-story"></a>

## 🤖 这个项目是怎样做出来的？

**LumaUI 是我使用 ChatGPT Pro 套餐，通过自然语言对话生成并持续迭代的 Windows UI 项目。代码由 ChatGPT 生成，我负责提出想法、验证效果和推动改进。**

我做的事情，就是把自己想要的功能、界面和交互描述出来，编译运行后检查效果，再把问题和新的想法反馈给 ChatGPT，让它继续修改代码。经过一轮轮“描述 → 生成 → 验证 → 反馈 → 改进”，项目逐步变成了我想要的样子。

### 项目统计

统计截至 **2026-12-05**，源码版本 **v1.20.29**。

| 项目 | 可核实的记录 |
|---|---|
| 开发历程 | **88 个自然日（含首尾）**：2026-09-09 至 2026-12-05，日期间隔为 87 天 |
| 已记录迭代 | **114 条版本／修订记录，111 个不同版本号** |
| 累计需求描述字／词数 | **待统计**：尚缺完整历史对话原文 |
| 当前主体代码规模 | **84,560 行 C/C++ 源码，272 个文件**；其中非空行 78,502 行 |

天数从首个可追溯版本记录起算；迭代数按版本日志中的记录统计。源码行数包含注释和空行，不含测试、工具、XAML 和外部地图数据文件；它是当前保留的源码规模。完整对话轮数、描述字／词数及历次累计生成代码量，需要完整历史原文才能核实。详见 [开发过程与统计口径](docs/PROJECT_STATS.md) 和 [统计数据](docs/project-stats.json)。

## ✨ 特性

- **原生 Windows 界面**：Win32 窗口承载，Direct2D 绘图、DirectWrite 文本与 WIC 图像，使用 LumaKit 的字符串和容器。
- **统一控件体系**：按钮、输入、选择、导航、列表、表格、树、进度、浮层、地图，以及常用布局容器。
- **10 套内置主题**：统一窗口、背景、文字、边框和强调色，可在运行时切换主题或覆盖强调色。
- **XAML 与 C++ 配合**：用 XAML 声明布局、资源和样式，通过 `FindName`、事件接口和数据源接入业务逻辑。
- **代码编辑**：TextBox / Edit 的代码模式和独立 CodeEditor 支持 C、C++、JavaScript、HTML、CSS、Python 的词法高亮、折叠和重缩进。
- **自定义窗口体验**：可自定义 Caption，Icon 弹出 LumaUI 菜单；Glass 背景、窗口三键和 Splitter 拖动采用项目自己的交互规则。
- **配套 LumaDesigner**：控件拖放、属性编辑、结构树、XAML 源码编辑和独立运行预览，保存后可直接接入 LumaUI 项目。

| 快速入口 | 内容 |
|---|---|
| [开发过程与统计](#project-story) | ChatGPT Pro 生成过程、迭代记录与代码规模 |
| [编译与运行](#build) | 环境要求、Visual Studio 与命令行构建 |
| [快速使用](#usage) | 一份 XAML + 一个 C++ 入口 |
| [主题与 Glass](#themes) | 10 套主题、强调色、毛玻璃和 Caption |
| [控件示例](docs/COMPONENTS.md) | 按控件查看用途、代码和截图位置 |
| [Designer](#designer) | 新建、拖放、编辑、预览与保存 |
| [截图维护](docs/SCREENSHOTS.md) | 在 Windows 采集真实界面并添加用法说明 |

<a id="build"></a>

## 🖥 编译与运行

### 开发环境

| 项目 | 要求 |
|---|---|
| 操作系统 | Windows 10 或更高版本 |
| IDE / 工具链 | Visual Studio 2022，v143，C++17 |
| 安装组件 | “使用 C++ 的桌面开发”与 Windows 10/11 SDK |
| 平台与配置 | Win32 / x64，Debug / Release |
| Python | 仅资源打包、文档图生成和部分回归工具需要 Python 3 |

1. 下载或克隆本仓库，打开根目录的 **`LumaSln.sln`**。
2. 选择 **Release | x64**，生成解决方案。
3. 将 **LumaDemo** 设为启动项目，运行控件 Gallery；将 **LumaDesigner** 设为启动项目，运行设计器。

也可以在 **Developer PowerShell for VS 2022** 的仓库根目录执行：

```powershell
msbuild .\LumaSln.sln /m /t:Build /p:Configuration=Release /p:Platform=x64
& .\Examples\LumaDemo\.bin\x64\Release\LumaDemo.exe
& .\LumaDesigner\.bin\x64\Release\LumaDesigner.exe
```

`LumaKit`、`LumaUI` 和各应用分别输出到自己项目的 `.bin/<Platform>/<Configuration>/`。切换源码版本时，先 Clean 再 Rebuild，使公共头文件、对象文件和静态库保持一致。

LumaDemo 默认加载 EXE 内嵌的加密 XAML 资源。修改示例布局时，要同步资源输入文件并重新打包、编译，不能只替换 EXE 旁的 XAML。步骤见 [资源与诊断](docs/XAML_RESOURCES.md)。

<a id="usage"></a>

## 🔨 快速使用

### 1. 定义界面

保存为 `MainWindow.xaml`：

```xml
<Window Title="Hello LumaUI" Width="800" Height="520" Theme="Light">
  <StackPanel Padding="28" Spacing="16">
    <TextBlock Text="Hello, LumaUI" FontSize="28" Height="44" />
    <TextBox Name="nameInput" Placeholder="请输入名称" Height="38" />
    <CheckBox Text="记住设置" />
    <Button Name="helloButton" Text="开始使用" Type="Primary"
            Width="144" Height="40" />
  </StackPanel>
</Window>
```

### 2. 加载并连接事件

在链接 LumaKit、LumaUI 的 Windows C++ 项目中使用：

```cpp
#include <LumaUI/LumaUI.h>

static void OnHello(LUI::Button&, LUI::RoutedEventArgs&, void*)
{
    ::MessageBoxW(nullptr, L"Hello, LumaUI!", L"Hello", MB_OK);
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int showCommand)
{
    LUI::Application app;
    if (!app.Initialize())
        return 1;

    LUI::Window window;
    LKT::String error;
    if (!LUI::XamlReader::LoadWindow(L"MainWindow.xaml", window, &error))
    {
        ::MessageBoxW(nullptr, error.CStr(), L"XAML error", MB_ICONERROR);
        return 2;
    }

    auto* button = dynamic_cast<LUI::Button*>(window.FindName(L"helloButton"));
    if (button)
        button->SetClickHandler(&OnHello);

    window.Show(showCommand);
    return app.Run();
}
```

将工作目录设为 `MainWindow.xaml` 所在目录，或改用明确的文件路径。`FindName` 返回借用指针；UI 更新在所属线程执行。更多接口与生命周期约定见 [开始使用](docs/GETTING_STARTED.md)、[事件](docs/EVENTS.md) 和 [数据与绑定](docs/DATA_BINDING.md)。

<a id="themes"></a>

## 🎨 主题与 Glass

![10 套主题的实际源码配色及切换用法](Images/diagrams/theme-palette.svg)

*上图从 `Theme.cpp` 的色值生成，展示 WindowBack、Surface、Accent、Focus 和文字色；它是配色说明图。*

```cpp
window.SetTheme(LUI::ThemeKind::OceanBlue);
window.SetThemeAccent(LUI::Color::FromRgb(22, 119, 255));
window.ClearThemeAccent(); // Restore the selected theme's default accent.
```

主题枚举：`Dark`、`Light`、`OceanBlue`、`NeonViolet`、`CrimsonEmber`、`MintTeal`、`SunsetSurf`、`OrchidHaze`、`SolarBloom`、`PearlSilk`。

<!-- LUMA:THEMES:BEGIN -->
**已采集 0/10 项真实界面。** 图片已附使用说明；其余项目仍待采集。详见 [采集记录](Images/capture-result.json)。
<!-- LUMA:THEMES:END -->

<img src="./Images/theme_dark.png">
<img src="./Images/theme_light.png">
<img src="./Images/theme_mint_teal.png">

### 自研 Glass 与标题栏

```cpp
window.SetFrostedGlassEnabled(true);
window.SetFrostedGlassBlurRadius(18.0f);
```

Glass 使用 LumaUI 自己的桌面捕获和模糊管线，自动刷新围绕位置／大小变化、窗口激活和启用时机处理。自定义 Caption 可以放置 Icon、居中标题和 About 操作。

Demo 使用 `Button.Icon` 实现最小化、最大化／还原和关闭：正常背景透明，图标及交互状态跟随主题，Glass 开关均使用同一套绘制。窗口状态变化会同步最大化／还原图标，非聚焦标题栏操作保留编辑焦点。原生 `SystemCaptionButtons` 模式继续作为可选能力保留。接入及 Windows 11 Snap 菜单边界见 [标题栏图标按钮](docs/CAPTION_THEME_BUTTONS_V12029.md)，Glass 说明见 [刷新规则](docs/GLASS_EVENT_REFRESH_V12023.md)。

<img src="./Images/glass-neon-violet.png">
<img src="./Images/glass-oecan-blue.png">

<!-- LUMA:GLASS:BEGIN -->
**已采集 0/1 项真实界面。** 图片已附使用说明；其余项目仍待采集。详见 [采集记录](Images/capture-result.json)。
<!-- LUMA:GLASS:END -->

## 📦 控件与使用示例

| 分类 | 主要控件与能力 |
|---|---|
| 基础与动作 | Button、ToggleButton、Icon、TextBlock、ImageControl、Badge |
| 输入与选择 | TextBox / Edit、CodeEditor、CheckBox、RadioButton / RadioGroup、ToggleSwitch、ComboBox、ColorPicker、DatePicker、Slider、Rate |
| 导航与组织 | MenuBar / PopupMenu、Navigation、TabControl、Anchor、Breadcrumb、TreeView |
| 数据与展示 | ListView、DataGrid、ProgressBar、Timeline、Carousel、Watermark、Map |
| 布局与容器 | Panel、StackPanel、WrapPanel、Grid、Canvas、Border、GroupBox、ScrollViewer、Splitter / SplitterPanel、Collapse、DockManager / DockPane |
| 窗口与浮层 | Window / Caption、FloatPanel、ToolTip、TrayIcon；Popover、Dialog、Drawer、Message、Notification 等示例组合 |

每个示例的用途、最小代码、Demo 位置和操作说明都整理在 [控件使用指南](docs/COMPONENTS.md)。辅助 Item 类型随所属控件介绍；`AutoComplete` 为兼容入口，新的建议输入使用 TextBox Suggestions。

<!-- LUMA:CONTROLS:BEGIN -->
**已采集 0/57 项真实界面。** 图片已附使用说明；其余项目仍待采集。详见 [采集记录](Images/capture-result.json)。
<!-- LUMA:CONTROLS:END -->

<a id="designer"></a>

## 🧩 LumaDesigner 可视化设计器

LumaDesigner 将工具箱、画布、结构树、属性列表和 XAML 编辑器放在同一工作台，提供 **6 类、40 个控件／布局模板**。

![Designer 的新建、拖放、编辑、预览和保存流程](Images/diagrams/designer-workflow.svg)

<img src="./Images/designer.png" />
1. 运行 **LumaDesigner**，打开示例或按 **Ctrl+N** 新建。
2. 从工具箱拖入控件；Canvas 直接子元素可自由移动，右下角尺寸柄调整宽高。
3. 双击属性值或按 **F2** 修改，使用结构树调整父子关系与同级顺序。
4. 编辑 XAML 后按 **Ctrl+Enter** 应用，**Ctrl+Shift+F** 格式化。
5. 按 **F5** 在独立窗口中预览交互，按 **Ctrl+S** 保存 UTF-8 XAML。

**应用与保存相互独立**：建议先成功应用，再保存。Grid / StackPanel 中的位置由布局计算；自由拖动位置针对 Canvas。Designer 保存布局，业务回调仍由 C++ 注册。

<!-- LUMA:DESIGNER:BEGIN -->
**已采集 0/6 项真实界面。** 图片已附使用说明；其余项目仍待采集。详见 [采集记录](Images/capture-result.json)。
<!-- LUMA:DESIGNER:END -->

[阅读 Designer 完整使用指南 →](docs/DESIGNER_GUIDE.md)

## 🏗 项目结构

![LumaUI 从应用和 XAML 到 Win32 渲染的结构](Images/diagrams/runtime-stack.svg)

| 目录 | 内容 |
|---|---|
| `LumaKit/` | 非模板字符串、容器、文件和基础工具 |
| `LumaUI/` | 窗口、渲染、控件、布局、主题、XAML |
| `LumaDesigner/` | 可视化布局编辑工具 |
| `Examples/LumaDemo/` | 控件 Gallery 与交互示例 |
| `Examples/HelloLuma/` | 最小源代码示例 |
| `Images/` | 项目视觉、说明图、主题／Glass／控件／Designer 截图及采集清单 |
| `docs/` | 使用指南、API、资源、版本与验证记录 |
| `Tools/`、`Tests/` | 资源、构建、截图和定向回归工具 |

## 📚 文档与开发

- [文档入口](docs/README.md) · [API 索引](docs/API_INDEX.md) · [事件签名](docs/EVENT_SIGNATURES.md)
- [XAML 与资源](docs/XAML_RESOURCES.md) · [数据绑定](docs/DATA_BINDING.md) · [代码编辑](docs/CODE_EDITING_V12022.md)
- [实现约束](docs/IMPLEMENTATION_REQUIREMENTS.md) · [已知边界](docs/KNOWN_LIMITATIONS.md) · [版本记录](releases.txt)

运行时代码使用英文注释，采用 LumaKit 字符串与容器，遵循项目的非模板、无 std/STL/WTL/ATL/MFC 约定。共享的 Application Master Timer 为控件提供时序服务。修改控件时，同时维护头文件、Demo、资源及相关文档。

报告问题时，请附 Windows 版本、DPI、构建配置、主题、最小 XAML／C++ 复现和完整错误输出。欢迎通过仓库的 Issues 和 Pull Requests 讨论改进。

### 控件

#### TextBlock

<img src="./Images/TextBlock.png" />

#### Button

<img src="./Images/Button.png" />

#### Icons

<img src="./Images/Icons.png" />

#### FloatPanel

<img src="./Images/FloatPanel-1.png" />
<img src="./Images/FloatPanel-2.png" />
<img src="./Images/FloatPanel-3.png" />
<img src="./Images/FloatPanel-4.png" />

#### CheckBox

<img src="./Images/CheckBox.png" />

#### Radio

<img src="./Images/Radio.png" />

#### Toggle

<img src="./Images/Toggleswitch.png" />

#### Input

<img src="./Images/Input-1.png" />
<img src="./Images/Input-2.png" />
<img src="./Images/Input-3.png" />
<img src="./Images/Input-4.png" />
<img src="./Images/Input-5.png" />

#### ComboBox

<img src="./Images/Combobox.png" />

#### ListView

<img src="./Images/listview-1.png" />
<img src="./Images/listview-2.png" />
<img src="./Images/listview-3.png" />

#### Badge

<img src="./Images/Badge.png" />

#### TreeView

<img src="./Images/Treeview.png" />

#### Slider

<img src="./Images/Slider.png" />


#### Progress

<img src="./Images/Progress.png" />


#### Collapse

<img src="./Images/Collapse.png" />


#### Splitter

<img src="./Images/Splitter.png" />


#### WrapPanel

<img src="./Images/WrapPanel-1.png" />
<img src="./Images/WrapPanel-2.png" />
<img src="./Images/WrapPanel-3.png" />

#### Map

<img src="./Images/Map.png" />

#### Watermark

<img src="./Images/Watermark.png" />

#### Carousel

<img src="./Images/Carousel.png" />

#### Rate

<img src="./Images/Rate.png" />

#### Timeline

<img src="./Images/Timeline.png" />


#### DataGrid

<img src="./Images/DataGrid.png" />

#### Navigation

<img src="./Images/Navigation.png" />


## Support data binding

<img src="./Images/EventData.png" />

## 许可证

当前源码包尚未提供统一的 `LICENSE`。使用和分发授权以维护者补充的许可为准；本 README 不替源码及第三方资源指定许可证。

## ☕ 支持与打赏

如果 LumaUI 对你有所帮助，欢迎请作者喝杯咖啡，支持项目的持续维护与完善。打赏完全自愿，金额随心。你也可以通过 Star、提交问题或贡献代码支持项目。感谢每一份支持！

| 微信支付 | PayPal |
|:---:|:---:|
| <a href="Images/donate/wechat-qr.webp"><img src="Images/donate/wechat-qr.webp" alt="微信支付打赏二维码" width="260"></a> | <a href="Images/donate/paypal-qr.webp"><img src="Images/donate/paypal-qr.webp" alt="PayPal 打赏二维码" width="260"></a> |

点击二维码可查看原图。
