# LumaDemo resource build fix — v1.19.0

## Symptom

LumaDemo reports `Unable to find the requested XAML/ZIP resource` when the demo is configured to load `IDC_FILE_MAIN_WINDOW_XAML` or `IDC_MAIN_ZIP`.

## Cause

The executable does not contain the requested `RCDATA` entry when an older LumaDemo project was created without a compiled `.rc` file, or when the project file was updated without reloading and rebuilding it.

## Files

- `Examples/LumaDemo/resource.h` — canonical numeric resource identifiers.
- `Examples/LumaDemo/LumaDemo.rc` — embeds the raw XAML and both ZIP packages.
- `Examples/LumaDemo/ResourceIds.h` — compatibility wrapper that includes `resource.h`.

## Embedded resources

| Symbol | ID | Type | File |
|---|---:|---|---|
| `IDR_LUMA_DEMO_RESOURCES` | 201 | `RCDATA` | `Resources\\DemoResources.zip` |
| `IDC_FILE_MAIN_WINDOW_XAML` | 202 | `RCDATA` | `MainWindow.xaml` |
| `IDC_MAIN_ZIP` | 203 | `RCDATA` | `Resources\\MainWindowPackage.zip` |

`LumaDemo.vcxproj` includes `LumaDemo.rc` as a `ResourceCompile` item without configuration exclusions.

## Build procedure

1. Close Visual Studio if it still has the old project model loaded.
2. Delete `Examples/LumaDemo/.build` and `.bin`, or run **Clean Solution**.
3. Reopen `LumaSln.sln`.
4. Run **Rebuild Solution**.

The resource compiler produces a `.res` file, and the linker places the three `RCDATA` entries in `LumaDemo.exe`.
