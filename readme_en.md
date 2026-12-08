<p align="center">
  <img src="./Images/branding/lumaui-banner-zh.svg" alt="LumaUI: Build Windows desktop interfaces with C++ and XAML" width="100%">
</p>

<h1 align="center">LumaUI</h1>

<p align="center">
  A native C++ UI toolkit for Windows, with custom-drawn controls, themes, XAML layouts, and a visual Designer.<br>
  <a href="README.md">中文</a> · <strong>English</strong> ·
  <a href="docs/COMPONENTS.md">Control examples</a> ·
  <a href="docs/DESIGNER_GUIDE.md">Designer guide</a> ·
  <a href="releases.txt">Release notes</a>
</p>

<p align="center"><strong>Windows 10+</strong> &nbsp; · &nbsp; C++17 &nbsp; · &nbsp; VS2022 / v143 &nbsp; · &nbsp; Direct2D / DirectWrite &nbsp; · &nbsp; v1.20.29</p>
<img src="./Images/about.png">
<a id="project-story"></a>

## 🤖 How was this project built?

**LumaUI is a Windows UI project that I generated and continuously refined through natural-language conversations with ChatGPT, using a ChatGPT Pro subscription. ChatGPT generated the code; I provided the ideas, validated the results, and guided improvements.**

My role was to describe the features, interfaces, and interactions I wanted, compile and run the project to check the results, and then feed issues and new ideas back to ChatGPT for further changes. Through repeated cycles of “describe → generate → validate → give feedback → improve,” the project gradually took the shape I had in mind.

### Project statistics

Statistics as of **2026-12-05**, for source version **v1.20.29**.

| Metric | Verifiable record |
|---|---|
| Development timeline | **88 calendar days, including both endpoints**: 2026-09-09 to 2026-12-05, an elapsed interval of 87 days |
| Recorded iterations | **114 release/revision entries, covering 111 distinct version numbers** |
| Total characters/words used to describe requirements | **Not yet available**: the complete original conversation history is needed |
| Current main codebase | **84,560 lines of C/C++ source across 272 files**, including 78,502 nonblank lines |

The timeline starts with the earliest traceable release record; iterations are counted from entries in the release history. Source line counts include comments and blank lines but exclude tests, tools, XAML, and the external map data file. They describe the source retained in the current snapshot. The full number of conversation turns, characters/words used to describe requirements, and cumulative code generated across all iterations can only be verified from the complete original history. See [Development process and measurement methods](docs/PROJECT_STATS.md) and [Statistics data](docs/project-stats.json).

## ✨ Features

- **Native Windows interfaces**: Win32 window hosting, Direct2D drawing, DirectWrite text, and WIC imaging, using LumaKit strings and containers.
- **A consistent control system**: Buttons, input and selection controls, navigation, lists, grids, trees, progress indicators, overlays, maps, and common layout containers.
- **10 built-in themes**: Coordinated window, background, text, border, and accent colors, with runtime theme switching and accent overrides.
- **XAML with C++**: Declare layouts, resources, and styles in XAML; connect application logic through `FindName`, event interfaces, and data sources.
- **Code editing**: Code mode in TextBox / Edit and the standalone CodeEditor support syntax highlighting, folding, and reindentation for C, C++, JavaScript, HTML, CSS, and Python.
- **Custom window behavior**: Customizable Caption content, an Icon that opens a LumaUI menu, Glass backgrounds, window control buttons, and Splitter dragging with the project's own interaction rules.
- **LumaDesigner included**: Drag-and-drop controls, property editing, a hierarchy tree, XAML source editing, and a separate interactive preview. Saved layouts can be used directly in LumaUI projects.

| Quick links | Contents |
|---|---|
| [Development process and statistics](#project-story) | Development with ChatGPT Pro, iteration records, and codebase size |
| [Build and run](#build) | Requirements, Visual Studio, and command-line builds |
| [Quick start](#usage) | One XAML file and a C++ entry point |
| [Themes and Glass](#themes) | 10 themes, accent colors, frosted glass, and Caption |
| [Control examples](docs/COMPONENTS.md) | Usage, code, and screenshot locations for each control |
| [Designer](#designer) | Create, drag, edit, preview, and save |
| [Screenshot maintenance](docs/SCREENSHOTS.md) | Capture real interfaces on Windows and add usage instructions |

<a id="build"></a>

## 🖥 Build and run

### Development environment

| Item | Requirement |
|---|---|
| Operating system | Windows 10 or later |
| IDE / toolchain | Visual Studio 2022, v143, C++17 |
| Installed components | Desktop development with C++ and a Windows 10/11 SDK |
| Platforms and configurations | Win32 / x64, Debug / Release |
| Python | Python 3 is required only for resource packaging, documentation diagram generation, and some regression tools |

1. Download or clone this repository and open **`LumaSln.sln`** in the repository root.
2. Select **Release | x64** and build the solution.
3. Set **LumaDemo** as the startup project to run the control gallery, or **LumaDesigner** to run the visual designer.

Alternatively, run the following from the repository root in **Developer PowerShell for VS 2022**:

```powershell
msbuild .\LumaSln.sln /m /t:Build /p:Configuration=Release /p:Platform=x64
& .\Examples\LumaDemo\.bin\x64\Release\LumaDemo.exe
& .\LumaDesigner\.bin\x64\Release\LumaDesigner.exe
```

`LumaKit`, `LumaUI`, and each application write their outputs to their own project's `.bin/<Platform>/<Configuration>/` directory. When switching source versions, Clean and then Rebuild so that public headers, object files, and static libraries remain consistent.

By default, LumaDemo loads encrypted XAML resources embedded in the executable. When changing the demo layout, update the resource input file, repack the resources, and rebuild; replacing only the XAML file next to the executable is insufficient. See [Resources and diagnostics](docs/XAML_RESOURCES.md).

<a id="usage"></a>

## 🔨 Quick start

### 1. Define the interface

Save the following as `MainWindow.xaml`:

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

### 2. Load the layout and connect events

Use the following in a Windows C++ project linked against LumaKit and LumaUI:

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

Set the working directory to the directory containing `MainWindow.xaml`, or use an explicit file path. `FindName` returns a borrowed pointer; update UI objects on their owning thread. For more interfaces and lifetime rules, see [Getting started](docs/GETTING_STARTED.md), [Events](docs/EVENTS.md), and [Data and binding](docs/DATA_BINDING.md).

<a id="themes"></a>

## 🎨 Themes and Glass

![Colors from the source code for all 10 themes, with theme-switching examples](Images/diagrams/theme-palette.svg)

*The diagram above is generated from the color values in `Theme.cpp`. It illustrates WindowBack, Surface, Accent, Focus, and text colors.*

```cpp
window.SetTheme(LUI::ThemeKind::OceanBlue);
window.SetThemeAccent(LUI::Color::FromRgb(22, 119, 255));
window.ClearThemeAccent(); // Restore the selected theme's default accent.
```

Theme enumeration values: `Dark`, `Light`, `OceanBlue`, `NeonViolet`, `CrimsonEmber`, `MintTeal`, `SunsetSurf`, `OrchidHaze`, `SolarBloom`, and `PearlSilk`.

<!-- LUMA:THEMES:BEGIN -->
**0/10 native screenshots recorded.** Usage instructions accompany captured images; the remaining items are awaiting capture. See the [capture record](Images/capture-result.json).
<!-- LUMA:THEMES:END -->

<img src="./Images/theme_dark.png">
<img src="./Images/theme_light.png">
<img src="./Images/theme_mint_teal.png">

### Custom Glass and title bar

```cpp
window.SetFrostedGlassEnabled(true);
window.SetFrostedGlassBlurRadius(18.0f);
```

Glass uses LumaUI's own desktop capture and blur pipeline. Automatic refresh is triggered by position/size changes, window activation, and enabling Glass. A custom Caption can contain an Icon, a centered title, and an About action.

The Demo uses `Button.Icon` for Minimize, Maximize/Restore, and Close: normal backgrounds are transparent, icons and interaction states follow the theme, and the same rendering path is used with Glass enabled or disabled. Window state changes synchronize the Maximize/Restore icon, while nonfocusable title-bar actions preserve editing focus. The native `SystemCaptionButtons` mode remains available as an option. See [Caption icon buttons](docs/CAPTION_THEME_BUTTONS_V12029.md) for integration details and Windows 11 Snap menu limitations, and [Refresh rules](docs/GLASS_EVENT_REFRESH_V12023.md) for Glass behavior.

<img src="./Images/glass-neon-violet.png">
<img src="./Images/glass-oecan-blue.png">

<!-- LUMA:GLASS:BEGIN -->
**0/1 native screenshots recorded.** Usage instructions accompany captured images; the remaining items are awaiting capture. See the [capture record](Images/capture-result.json).
<!-- LUMA:GLASS:END -->

## 📦 Controls and usage examples

| Category | Main controls and capabilities |
|---|---|
| Basics and actions | Button, ToggleButton, Icon, TextBlock, ImageControl, Badge |
| Input and selection | TextBox / Edit, CodeEditor, CheckBox, RadioButton / RadioGroup, ToggleSwitch, ComboBox, ColorPicker, DatePicker, Slider, Rate |
| Navigation and organization | MenuBar / PopupMenu, Navigation, TabControl, Anchor, Breadcrumb, TreeView |
| Data and presentation | ListView, DataGrid, ProgressBar, Timeline, Carousel, Watermark, Map |
| Layout and containers | Panel, StackPanel, WrapPanel, Grid, Canvas, Border, GroupBox, ScrollViewer, Splitter / SplitterPanel, Collapse, DockManager / DockPane |
| Windows and overlays | Window / Caption, FloatPanel, ToolTip, TrayIcon; example compositions such as Popover, Dialog, Drawer, Message, and Notification |

The [Control usage guide](docs/COMPONENTS.md) documents each example's purpose, minimal code, location in the Demo, and operating instructions. Auxiliary Item types are covered with their parent controls. `AutoComplete` is a compatibility entry point; use TextBox Suggestions for new suggestion-based input.

<!-- LUMA:CONTROLS:BEGIN -->
**0/57 native screenshots recorded.** Usage instructions accompany captured images; the remaining items are awaiting capture. See the [capture record](Images/capture-result.json).
<!-- LUMA:CONTROLS:END -->

<a id="designer"></a>

## 🧩 LumaDesigner visual designer

LumaDesigner brings the toolbox, canvas, hierarchy tree, property list, and XAML editor together in one workspace, with **40 control/layout templates in 6 categories**.

![Designer workflow: create, drag, edit, preview, and save](Images/diagrams/designer-workflow.svg)

<img src="./Images/designer.png" />

1. Run **LumaDesigner**, open a sample, or press **Ctrl+N** to create a new layout.
2. Drag controls from the toolbox. Direct children of Canvas can be moved freely; use the bottom-right resize handle to adjust width and height.
3. Double-click a property value or press **F2** to edit it. Use the hierarchy tree to change parent-child relationships and sibling order.
4. After editing XAML, press **Ctrl+Enter** to apply it or **Ctrl+Shift+F** to format it.
5. Press **F5** to preview interactions in a separate window, and **Ctrl+S** to save UTF-8 XAML.

**Applying and saving are separate operations**: apply the layout successfully before saving. Grid / StackPanel positions are calculated by the layout system; free positioning applies to Canvas. Designer saves the layout, while application callbacks are registered in C++.

<!-- LUMA:DESIGNER:BEGIN -->
**0/6 native screenshots recorded.** Usage instructions accompany captured images; the remaining items are awaiting capture. See the [capture record](Images/capture-result.json).
<!-- LUMA:DESIGNER:END -->

[Read the complete Designer guide →](docs/DESIGNER_GUIDE.md)

## 🏗 Project structure

![LumaUI architecture, from applications and XAML to Win32 rendering](Images/diagrams/runtime-stack.svg)

| Directory | Contents |
|---|---|
| `LumaKit/` | Non-template strings, containers, file handling, and foundational utilities |
| `LumaUI/` | Windows, rendering, controls, layouts, themes, and XAML |
| `LumaDesigner/` | Visual layout editor |
| `Examples/LumaDemo/` | Control gallery and interaction examples |
| `Examples/HelloLuma/` | Minimal source example |
| `Images/` | Project visuals, explanatory diagrams, theme/Glass/control/Designer screenshots, and capture manifests |
| `docs/` | Usage guides, APIs, resources, release notes, and verification records |
| `Tools/`, `Tests/` | Resource, build, screenshot, and targeted regression tools |

## 📚 Documentation and development

- [Documentation index](docs/README.md) · [API index](docs/API_INDEX.md) · [Event signatures](docs/EVENT_SIGNATURES.md)
- [XAML and resources](docs/XAML_RESOURCES.md) · [Data binding](docs/DATA_BINDING.md) · [Code editing](docs/CODE_EDITING_V12022.md)
- [Implementation requirements](docs/IMPLEMENTATION_REQUIREMENTS.md) · [Known limitations](docs/KNOWN_LIMITATIONS.md) · [Release history](releases.txt)

Runtime code uses English comments and LumaKit strings and containers, following the project's conventions: no templates, std/STL, WTL, ATL, or MFC. The shared Application Master Timer provides timing services for controls. When changing a control, keep its headers, Demo, resources, and related documentation in sync.

When reporting an issue, include the Windows version, DPI, build configuration, theme, a minimal XAML/C++ reproduction, and the complete error output. Suggestions and contributions are welcome through the repository's Issues and Pull Requests.

### Controls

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

<img src="./Images/ComboBox.png" />

#### ListView

<img src="./Images/ListView-1.png" />
<img src="./Images/ListView-2.png" />
<img src="./Images/ListView-3.png" />

#### Badge

<img src="./Images/Badge.png" />

#### TreeView

<img src="./Images/TreeView.png" />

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

## Data binding support

<img src="./Images/EventData.png" />

## License

Use and distribution are governed by the license provided by the maintainer. See [License information](docs/License.txt).

## ☕ Support and donations

If LumaUI is useful to you, you're welcome to buy the author a coffee and support its continued maintenance and improvement. Donations are entirely voluntary, and any amount is appreciated. You can also support the project by giving it a Star, reporting issues, or contributing code. Thank you for your support!

| WeChat Pay | PayPal |
|:---:|:---:|
| <a href="Images/donate/wechat-qr.webp"><img src="Images/donate/wechat-qr.webp" alt="WeChat Pay donation QR code" width="260"></a> | <a href="Images/donate/paypal-qr.webp"><img src="Images/donate/paypal-qr.webp" alt="PayPal donation QR code" width="260"></a> |

Click either QR code to view the original image.
