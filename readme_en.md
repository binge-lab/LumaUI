<p align="center">
  <img src="./images/branding/lumaui-banner-en.svg" alt="LumaUI: native Windows interfaces with C++ and XAML" width="100%">
</p>

<h1 align="center">LumaUI</h1>

<p align="center">
  A native C++ UI toolkit for Windows, with custom-rendered controls, themes, XAML layouts and a visual designer.<br>
  <a href="readme.md">中文</a> · <strong>English</strong> ·
  <a href="docs/COMPONENTS_EN.md">Components</a> ·
  <a href="docs/DESIGNER_GUIDE_EN.md">Designer guide</a> ·
  <a href="releases.txt">Changelog</a>
</p>

<p align="center"><strong>Windows 10+</strong> &nbsp; · &nbsp; C++17 &nbsp; · &nbsp; VS2022 / v143 &nbsp; · &nbsp; Direct2D / DirectWrite &nbsp; · &nbsp; v1.20.29</p>

<a id="project-story"></a>

## 🤖 How this project was made

**LumaUI is a Windows UI project I generated and iteratively developed through natural-language conversations using a ChatGPT Pro subscription. ChatGPT generates the code; I describe my ideas, verify the results, and guide improvements.**

My part is to describe the features, appearance, and interactions I want, build and run the project, check the results, and feed problems and new ideas back to ChatGPT for further code changes. Repeating “describe → generate → verify → give feedback → improve” has gradually shaped the project into what I wanted it to be.

### Project statistics

Measured as of **2026-12-05**, source version **v1.20.29**.

| Metric | Verifiable record |
|---|---|
| Development period | **88 calendar dates inclusive**, from 2026-09-09 to 2026-12-05; 87 days elapsed |
| Recorded iterations | **114 release/revision entries across 111 distinct version numbers** |
| Total characters/words in requirement prompts | **Not yet measured**: the complete conversation history is unavailable |
| Current main source size | **84,560 lines of C/C++ across 272 files**, including 78,502 nonblank lines |

The period starts with the earliest traceable release record, and iteration counts come from changelog entries. Source line counts include comments and blank lines and exclude tests, tooling, XAML, and the external map-data source file. They measure the source currently retained. Complete conversation rounds, prompt characters/words, and all code generated across earlier revisions require the full original history. See [Development process and measurement notes](docs/PROJECT_STATS_EN.md) and [the statistics data](docs/project-stats.json).

## ✨ Features

- **Native Windows interfaces**: Win32 windows, Direct2D graphics, DirectWrite text and WIC images, supported by LumaKit strings and containers.
- **A shared control system**: buttons, inputs, selectors, navigation, lists, tables, trees, progress indicators, floating panels, maps and layout containers.
- **10 built-in themes**: coordinated window, surface, text, border and accent colors, with runtime theme switching and accent overrides.
- **XAML and C++ together**: declare layouts, resources and styles in XAML, then connect application logic through `FindName`, event callbacks and data sources.
- **Code editing**: the TextBox / Edit code mode and standalone CodeEditor support lexical highlighting, folding and reindentation for C, C++, JavaScript, HTML, CSS and Python.
- **Custom window behavior**: custom captions, LumaUI popup menus for caption icons, an application-owned Glass background and a splitter drag preview.
- **LumaDesigner included**: place controls, edit properties and hierarchy, work with XAML source, run a separate preview window, and save layouts for your application.

| Start here | Contents |
|---|---|
| [Development process and statistics](#project-story) | ChatGPT Pro workflow, iteration records, and source size |
| [Build and run](#build) | Requirements, Visual Studio and command-line builds |
| [Quick start](#usage) | One XAML layout and one C++ entry point |
| [Themes and Glass](#themes) | Theme selection, accents, Glass and caption buttons |
| [Component examples](docs/COMPONENTS_EN.md) | Usage, code, Demo locations and screenshot entries |
| [Designer](#designer) | Create, place, edit, preview and save |
| [Screenshot maintenance](docs/SCREENSHOTS_EN.md) | Capture real Windows interfaces with usage annotations |

<a id="build"></a>

## 🖥 Build and run

### Requirements

| Item | Requirement |
|---|---|
| Operating system | Windows 10 or later |
| IDE / toolchain | Visual Studio 2022, v143, C++17 |
| Installed components | Desktop development with C++ and the Windows 10/11 SDK |
| Platforms / configurations | Win32 / x64, Debug / Release |
| Python | Python 3 for resource packing, documentation art and selected regression tools |

1. Download or clone this repository and open **`LumaSln.sln`** at its root.
2. Select **Release | x64** and build the solution.
3. Set **LumaDemo** as the startup project for the control gallery, or **LumaDesigner** for the visual designer.

Alternatively, run these commands from the repository root in **Developer PowerShell for VS 2022**:

```powershell
msbuild .\LumaSln.sln /m /t:Build /p:Configuration=Release /p:Platform=x64
& .\Examples\LumaDemo\.bin\x64\Release\LumaDemo.exe
& .\LumaDesigner\.bin\x64\Release\LumaDesigner.exe
```

LumaKit, LumaUI and each application write their outputs to their own `.bin/<Platform>/<Configuration>/` directory. Clean and rebuild when changing source versions so that public headers, object files and static libraries match.

LumaDemo loads its default layout from an encrypted XAML resource embedded in the EXE. After changing the layout, update the resource inputs, repack and rebuild; replacing the XAML beside the EXE is not sufficient for this loading mode. See [XAML resources and diagnostics](docs/XAML_RESOURCES.md) (Chinese).

<a id="usage"></a>

## 🔨 Quick start

### 1. Define a layout

Save this as `MainWindow.xaml`:

```xml
<Window Title="Hello LumaUI" Width="800" Height="520" Theme="Light">
  <StackPanel Padding="28" Spacing="16">
    <TextBlock Text="Hello, LumaUI" FontSize="28" Height="44" />
    <TextBox Name="nameInput" Placeholder="Enter your name" Height="38" />
    <CheckBox Text="Remember settings" />
    <Button Name="helloButton" Text="Get started" Type="Primary"
            Width="144" Height="40" />
  </StackPanel>
</Window>
```

### 2. Load it and connect an event

Use this entry point in a Windows C++ project linked with LumaKit and LumaUI:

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

Set the working directory to the folder containing `MainWindow.xaml`, or supply an explicit path. `FindName` returns a borrowed pointer; update UI objects on their owning thread. Further details are in [Getting started](docs/GETTING_STARTED.md), [Events](docs/EVENTS.md) and [Data and binding](docs/DATA_BINDING.md) (Chinese).

<a id="themes"></a>

## 🎨 Themes and Glass

![Source colors and usage for all ten built-in themes](images/diagrams/theme-palette.svg)

*This palette diagram is generated from `Theme.cpp`. It shows WindowBack, Surface, Accent, Focus and text colors.*

```cpp
window.SetTheme(LUI::ThemeKind::OceanBlue);
window.SetThemeAccent(LUI::Color::FromRgb(22, 119, 255));
window.ClearThemeAccent(); // Restore the selected theme's default accent.
```

Available themes: `Dark`, `Light`, `OceanBlue`, `NeonViolet`, `CrimsonEmber`, `MintTeal`, `SunsetSurf`, `OrchidHaze`, `SolarBloom` and `PearlSilk`.

<!-- LUMA:THEMES:BEGIN -->
**0/10 native captures available.** Images include usage annotations. Remaining entries require capture; see [the capture record](images/capture-result.json).
<!-- LUMA:THEMES:END -->

### Application-owned Glass and captions

```cpp
window.SetFrostedGlassEnabled(true);
window.SetFrostedGlassBlurRadius(18.0f);
```

Glass uses LumaUI's own desktop-capture and blur pipeline. Automatic refreshes are tied to position/size changes, activation and enabling the effect. A custom caption can contain an icon, a centered title and an About action.

The Demo uses `Button.Icon` for Minimize, Maximize/Restore and Close. Normal backgrounds remain transparent; icons and interaction states follow the theme through the same rendering path with Glass on or off. Window state changes synchronize the Maximize/Restore icon, and nonfocusable caption actions preserve editor focus. Native `SystemCaptionButtons` remains available as a separate mode. See [Caption icon buttons](docs/CAPTION_THEME_BUTTONS_V12029.md) for integration and the Windows 11 Snap-menu boundary, and [Glass refresh behavior](docs/GLASS_EVENT_REFRESH_V12023.md) (Chinese).

<!-- LUMA:GLASS:BEGIN -->
**0/1 native captures available.** Images include usage annotations. Remaining entries require capture; see [the capture record](images/capture-result.json).
<!-- LUMA:GLASS:END -->

## 📦 Components and examples

| Category | Controls and capabilities |
|---|---|
| Basics and actions | Button, ToggleButton, Icon, TextBlock, ImageControl, Badge |
| Input and selection | TextBox / Edit, CodeEditor, CheckBox, RadioButton / RadioGroup, ToggleSwitch, ComboBox, ColorPicker, DatePicker, Slider, Rate |
| Navigation and organization | MenuBar / PopupMenu, Navigation, TabControl, Anchor, Breadcrumb, TreeView |
| Data and presentation | ListView, DataGrid, ProgressBar, Timeline, Carousel, Watermark, Map |
| Layout and containers | Panel, StackPanel, WrapPanel, Grid, Canvas, Border, GroupBox, ScrollViewer, Splitter / SplitterPanel, Collapse, DockManager / DockPane |
| Windows and overlays | Window / Caption, FloatPanel, ToolTip, TrayIcon; Popover, Dialog, Drawer, Message and Notification examples |

The [component guide](docs/COMPONENTS_EN.md) provides purpose, minimal code, Demo locations and usage instructions. Helper Item types are documented with their owning controls. `AutoComplete` remains a compatibility entry point; use TextBox Suggestions for new suggestion inputs.

<!-- LUMA:CONTROLS:BEGIN -->
**0/57 native captures available.** Images include usage annotations. Remaining entries require capture; see [the capture record](images/capture-result.json).
<!-- LUMA:CONTROLS:END -->

<a id="designer"></a>

## 🧩 LumaDesigner

LumaDesigner combines a toolbox, design surface, structure tree, property list and XAML editor. The current toolbox contains **40 control/layout templates in six categories**.

![Designer workflow: create, place, edit, preview and save](images/diagrams/designer-workflow.svg)

1. Run **LumaDesigner**, open the sample or press **Ctrl+N** to create a document.
2. Drag controls from the toolbox. Direct Canvas children can be moved freely; the lower-right handle changes width and height.
3. Double-click a property value or press **F2** to edit. Use the structure tree to change parent/child relationships and sibling order.
4. After editing XAML, press **Ctrl+Enter** to apply it and **Ctrl+Shift+F** to format it.
5. Press **F5** for a separate live preview window and **Ctrl+S** to save UTF-8 XAML.

**Applying and saving are separate operations.** Apply successfully before saving a layout for use. Grid and StackPanel determine child positions through layout; free positioning applies to Canvas children. Designer saves layouts, while C++ supplies application callbacks.

<!-- LUMA:DESIGNER:BEGIN -->
**0/6 native captures available.** Images include usage annotations. Remaining entries require capture; see [the capture record](images/capture-result.json).
<!-- LUMA:DESIGNER:END -->

[Read the complete Designer guide →](docs/DESIGNER_GUIDE_EN.md)

## 🏗 Project layout

![LumaUI architecture from application and XAML to Win32 rendering](images/diagrams/runtime-stack.svg)

| Directory | Contents |
|---|---|
| `LumaKit/` | Nontemplate strings, containers, files and utilities |
| `LumaUI/` | Windows, rendering, controls, layout, themes and XAML |
| `LumaDesigner/` | Visual layout editor |
| `Examples/LumaDemo/` | Control gallery and interactive examples |
| `Examples/HelloLuma/` | Minimal source example |
| `images/` | Branding, diagrams, theme/Glass/component/Designer captures and capture catalog |
| `docs/` | Guides, API references, resources, releases and verification records |
| `Tools/`, `Tests/` | Resource, build, screenshot and targeted regression tools |

## 📚 Documentation and development

- [Documentation index](docs/README.md) · [API index](docs/API_INDEX.md) · [Event signatures](docs/EVENT_SIGNATURES.md)
- [XAML and resources](docs/XAML_RESOURCES.md) · [Data binding](docs/DATA_BINDING.md) · [Code editing](docs/CODE_EDITING_V12022.md)
- [Implementation requirements](docs/IMPLEMENTATION_REQUIREMENTS.md) · [Known limitations](docs/KNOWN_LIMITATIONS.md) · [Changelog](releases.txt)

The detailed reference documents above are primarily in Chinese. Runtime code uses English comments and LumaKit strings and containers, following the project's nontemplate and no std/STL/WTL/ATL/MFC conventions. Controls share the Application Master Timer. Keep public headers, Demo examples, resources and documentation in sync when changing a control.

When reporting an issue, include the Windows version, DPI, build configuration, theme, a minimal XAML/C++ reproduction and complete error output. Use this repository's Issues and Pull Requests to discuss changes.

### Generate README screenshots

From an interactive Windows desktop, run this from the repository root:

```powershell
powershell -ExecutionPolicy Bypass -File .\Tools\CaptureReadme.ps1 -InteractiveManual
python .\Tools\UpdateReadmeGallery.py
```

The script builds and launches the Demo, captures the catalog entries, and adds Chinese/English usage notes outside the original screenshot pixels. See [Screenshot maintenance](docs/SCREENSHOTS_EN.md) for parameters, output files and additional captures.

### Verification status

<!-- LUMA:CAPTURE_STATUS:BEGIN -->
**Windows runtime screenshots are pending.** This documentation was prepared on Linux; no Windows SDK / MSVC build or native screenshot capture was performed here. SVG assets are branding and explanatory diagrams. [Capture status](images/capture-result.json).
<!-- LUMA:CAPTURE_STATUS:END -->

See [v1.20.29 verification](docs/VERIFICATION_V12029.md) for the checks actually executed. Portable behavior/syntax checks do not establish a Windows build, GUI run or native screenshot-tool execution.

To run the Windows build and native smoke gate:

```powershell
powershell -ExecutionPolicy Bypass -File .\Tools\TestRelease.ps1 -AllConfigurations
```

## License

This source package does not yet include a unified `LICENSE`. Usage and redistribution permissions must be established by the maintainer. This README does not assign a license to the source or third-party assets.

## ☕ Support LumaUI

If LumaUI has been useful to you, consider buying the author a coffee to support ongoing maintenance and improvements. Donations are entirely optional, and any amount is appreciated. Stars, bug reports, and code contributions are also welcome. Thank you for your support!

| WeChat Pay | PayPal |
|:---:|:---:|
| <a href="images/donate/wechat-qr.webp"><img src="images/donate/wechat-qr.webp" alt="WeChat Pay donation QR code" width="260"></a> | <a href="images/donate/paypal-qr.webp"><img src="images/donate/paypal-qr.webp" alt="PayPal donation QR code" width="260"></a> |

Click a QR code to view the original image.
