# README screenshots and image maintenance

[中文](SCREENSHOTS.md) · English · [Project home](../readme_en.md) · [Image directory](../images/README.md)

This workflow produces **real Windows screenshots** for the GitHub landing pages and guides, with control usage, interaction instructions and code added to each image.

**Delivery status:** the capture script and opt-in Demo entry point are provided, but were not run on Windows during this Linux documentation session. Existing SVG files are branding and explanatory diagrams, not runtime screenshots.

## 1. Capture scope

| Category | Count | Contents |
|---|---:|---|
| Themes | 10 | One image for each ThemeKind, using the same Demo page for comparison |
| Glass | 1 | Blurred backdrop, full caption and three caption buttons; visible blur must be confirmed |
| Controls / use cases | 57 | 49 public types plus code, masks, suggestions and floating-panel examples |
| Designer | 6 | Workspace, inserting controls, properties, hierarchy, FloatPanel targets and F5 preview |
| Total | **74** | Chinese and English annotations use the same catalog |

[capture-catalog.json](../images/capture-catalog.json) specifies stable IDs, actual pages and nested tabs, target names, interactions, code, source references and output paths.

## 2. Run on Windows

Use an **interactive, unlocked Windows 10+ desktop**, Visual Studio 2022 with C++ desktop development and the Windows SDK, and Python 3 for updating the Markdown galleries. Capture changes the foreground window and cursor position; reserve this desktop session for the process.

From the repository root:

```powershell
powershell -ExecutionPolicy Bypass -File .\Tools\CaptureReadme.ps1 -InteractiveManual
python .\Tools\UpdateReadmeGallery.py
python .\Tools\UpdateReadmeGallery.py --check --require-complete
```

The first command locates MSBuild, builds the solution, launches LumaDemo, selects pages/themes and captures images. The final command succeeds only when all 74 entries have valid image receipts. **A partial capture is not a complete gallery**; pending entries remain explicit.

Provide a large visible desktop area, preferably at least 1920 × 1080 at 100% scaling for wide table examples, or a larger equivalent workspace. Keep the target window fully on-screen and unobscured. Fix the workspace before retrying if those conditions are not met.

### Parameters

| Parameter | Purpose |
|---|---|
| `-Configuration Release` | Debug or Release; default Release |
| `-Platform x64` | Win32 or x64; default x64 |
| `-MSBuildPath "...\MSBuild.exe"` | Override automatic vswhere discovery |
| `-SkipBuild` | Reuse binaries already built from this source; does not establish a new successful build |
| `-Only button` | Capture a selected ID for a targeted retry |
| `-SettleMilliseconds 2500` | Allow more time for the interface to settle |
| `-InteractiveManual` | Enable Glass confirmation and guided TrayIcon / Designer steps |

For example, recapture Button with an existing build:

```powershell
powershell -ExecutionPolicy Bypass -File .\Tools\CaptureReadme.ps1 -SkipBuild -Only button
python .\Tools\UpdateReadmeGallery.py
```

A targeted retry updates the selected entries. Valid receipts for entries not attempted in that run should remain available. A failed attempt must not be recorded as a newly successful capture; use the receipts and logs to diagnose it.

## 3. Automatic and guided steps

### Themes and most controls

The opt-in Demo command line uses the existing Window, controls and renderer. It selects actual Gallery pages and named elements, performing the required popup, floating-panel or Tooltip action.

Panel, ToggleButton, Canvas and standalone CodeEditor appear on a capture-only **Readme samples** page. They are real LumaUI controls added to provide direct examples. Normal Demo startup does not add this page.

### Glass

A Glass refresh request may only have queued asynchronous work; a successful request does not prove that a blurred bitmap is visible. This entry therefore requires `-InteractiveManual`:

1. Wait for the Glass window, with a visibly colored or textured background behind it.
2. Confirm visible blur rather than a flat fallback color.
3. Enter **G** at the prompt and follow the capture countdown. Without confirmation, skip the entry.

A diagram, blur applied in image editing or a flat theme cannot fill this slot. The receipt must contain `glass_verified_by_operator=true` before the gallery updater accepts the image.

Glass excludes its own window from capture to prevent feedback. The opt-in capture entry temporarily suspends that exclusion for the current Demo HWND only while copying the screen pixels, then restores it. It does not change normal startup or the LumaUI core Glass scheduling.

### System tray

TrayIcon appears in the Windows notification area. The script asks you to open the real Demo tray icon/menu, use **Win+Shift+S** to save that region as a PNG, and provide its path. The Demo's tray-description page is not a substitute for the notification-area image.

### Designer

The workspace overview can capture the default interface. Other entries show step-by-step terminal instructions followed by a preparation countdown:

| ID | Required state |
|---|---|
| `designer-overview` | Five workspace regions, menus and status area |
| `designer-insert` | A new Canvas with a TextBox, CheckBox and Button |
| `designer-properties` | Button selected with the Type property editor open |
| `designer-hierarchy` | Reparent the sample button to a TabItem's content |
| `designer-floatpanel` | FloatPanel PlacementTarget editor and the target region |
| `designer-preview` | The independent F5 preview window, not the design canvas |

Designer does not support opening an arbitrary XAML file through command-line arguments. The capture workflow uses its actual startup behavior; complete editing steps in the interface. See the [Designer guide](DESIGNER_GUIDE_EN.md).

## 4. Images and annotations

Raw images go to `images/raw/<kind>/<id>.png`. Annotated images use the catalog paths under `images/themes/`, `images/glass/`, `images/controls/` or `images/designer/`.

The image preserves the original UI pixels and aspect ratio. Additional margins contain:

- A Chinese/English title.
- Chinese/English usage or interaction notes.
- A code snippet or shortcut instructions.

Do not cover controls, error messages or state indicators with captions. `raw/` is ignored by Git; publish the annotated PNGs and retain the raw evidence locally for review.

## 5. Update both Markdown languages

`UpdateReadmeGallery.py` reads `capture-result.json` and updates existing `LUMA` marker blocks. It verifies entry IDs, expected paths, PNG headers, minimum dimensions and SHA-256 hashes. Only successful captures with `native_execution=true` enter the galleries.

- Landing pages show the ten themes, Glass, selected controls and Designer images.
- Each control image goes into its section in the [component guide](COMPONENTS_EN.md).
- The full Designer gallery goes into both Designer guides.
- Both languages reference the same annotated PNGs.
- Missing or failed entries remain pending without broken image links.

An image file is not proof that all interactions are correct. Review text readability, cropping, the selected theme, popup state and correspondence to the current source before committing it.

## 6. Logs and completion

Build/capture logs live under `.build/readme-capture/`. The latest receipts are in [capture-result.json](../images/capture-result.json).

| Condition | Result |
|---|---|
| No interactive Windows desktop | No native capture or success claim |
| MSBuild failure | Preserve the error and fix the build first |
| Missing target, occlusion, missing Tooltip or blank image | Fail the entry and retry after diagnosis |
| Manual steps disabled or explicitly skipped | `skipped_manual`, not a successful image |
| A successful PNG with its hash | Eligible for documentation; visual review still required |
| All 74 entries captured and reviewed | A complete gallery for these README files |

Verify each entry against the catalog. Starting the script is not the same as completing the screenshots.
