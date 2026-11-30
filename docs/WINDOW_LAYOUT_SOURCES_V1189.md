# LumaUI v1.18.9 — Window layout source loading

`XamlReader` can create the root `Window` from four deployment forms. All four paths use the same XmlLite parser and therefore produce the same control tree, resources, bindings and animations.

## 1. Direct disk XAML

```cpp
LUI::Window window;
LKT::String error;

if (!LUI::XamlReader::LoadWindow(
        L"MainWindow.xaml",
        window,
        &error))
{
    // Handle error.
}
```

This remains source-compatible with earlier LumaUI releases.

## 2. Disk ZIP package

The ZIP contains `MainWindow.xaml` by default plus any files referenced with `res://`.

Unencrypted package:

```cpp
LUI::Window window;
LKT::String error;

if (!LUI::XamlReader::LoadWindow(
        L"main.zip",
        window,
        &error))
{
    // Handle error.
}
```

Encrypted package (compact overload):

```cpp
LUI::XamlReader::LoadWindow(
    L"main.zip",
    window,
    L"MyPassword",
    &error);
```

The options form additionally supports a custom entry name or a ZIP file without a `.zip` extension:

```cpp
LUI::XamlWindowLoadOptions options{};
options.sourceKind = LUI::XamlWindowSourceKind::Zip;
options.xamlEntry = L"MainWindow.xaml";
options.zipPassword = L"MyPassword";

if (!LUI::XamlReader::LoadWindow(
        L"main.zip",
        window,
        options,
        &error))
{
    // Handle error.
}
```

Equivalent explicit API:

```cpp
LUI::XamlReader::LoadWindowFromZip(
    L"main.zip",
    window,
    L"MyPassword",
    L"MainWindow.xaml",
    &error);
```

A ZIP used as the root Window source automatically becomes `Window::AssetResources()`. Therefore the same package can contain:

```text
MainWindow.xaml
Assets/Logo.png
Text/About.txt
```

and the XAML may use:

```xml
<ImageControl Source="res://Assets/Logo.png" />
```

## 3. Raw MainWindow.xaml embedded as RCDATA

Resource identifiers are ordinary integer macros. The requested names are supported directly:

```cpp
#define IDC_FILE_MAIN_WINDOW_XAML 202
```

Resource script:

```rc
IDC_FILE_MAIN_WINDOW_XAML RCDATA "MainWindow.xaml"
```

Load it with:

```cpp
LUI::Window window;
LKT::String error;

if (!LUI::XamlReader::LoadWindow(
        IDC_FILE_MAIN_WINDOW_XAML,
        window,
        &error))
{
    // Handle error.
}
```

`LoadWindowFromResource` inspects the resource bytes, so the caller does not need to label the source as XAML explicitly.

## 4. main.zip embedded as RCDATA

Resource definitions:

```cpp
#define IDC_MAIN_ZIP 203
```

```rc
IDC_MAIN_ZIP RCDATA "Resources\\main.zip"
```

Unencrypted ZIP:

```cpp
LUI::XamlReader::LoadWindow(
    IDC_MAIN_ZIP,
    window,
    &error);
```

Encrypted ZIP:

```cpp
LUI::XamlWindowLoadOptions options{};
options.sourceKind = LUI::XamlWindowSourceKind::Zip;
options.xamlEntry = L"MainWindow.xaml";
options.zipPassword = L"MyPassword";

if (!LUI::XamlReader::LoadWindow(
        IDC_MAIN_ZIP,
        window,
        options,
        &error))
{
    // Handle error.
}
```

Equivalent explicit API:

```cpp
LUI::XamlReader::LoadWindowFromZipResource(
    IDC_MAIN_ZIP,
    window,
    L"MyPassword",
    L"MainWindow.xaml",
    &error);
```

## Custom module and resource type

For a resource stored in a DLL or a custom resource type:

```cpp
LUI::XamlWindowLoadOptions options{};
options.resourceModule = moduleHandle;
options.resourceType = L"LUMA_LAYOUT";

LUI::XamlReader::LoadWindowFromResource(
    resourceId,
    window,
    options,
    &error);
```

The default module is the current EXE and the default type is `RT_RCDATA`.

## ZIP requirements

The dependency-free runtime reader supports the format produced by `Tools/PackResources.py`:

- standard ZIP container;
- STORE entries (`method 0`);
- optional traditional PKZIP/ZipCrypto password protection;
- UTF-8 entry names;
- default root entry `MainWindow.xaml`.

ZipCrypto is deployment obfuscation/compatibility rather than modern high-strength encryption.

## Resource precedence

When the root XAML itself is loaded from a ZIP, that source ZIP becomes the active `res://` archive and takes precedence over a `ResourceZipId` attribute inside the XAML. This avoids a circular dependency and allows one package to contain both the layout and all assets.

When the root XAML is loaded directly from disk or raw RCDATA, the existing XAML attributes remain available:

```xml
<Window ResourceZipId="201"
        ResourceZipPassword="MyPassword">
```
