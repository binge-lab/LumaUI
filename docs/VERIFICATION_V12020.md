# v1.20.20 verification — LumaUI self-hosted Designer

The following checks ran in a Linux container with Clang. Windows SDK/MSBuild compilation/linking and Windows desktop interaction were NOT run. Portable API declarations and OS/render/text-metric/clipboard doubles do not validate native ABI, Direct2D composition or IME behavior.

## Executed behavioral suites

| Suite | Actual result | Boundary |
|---|---:|---|
| New LumaUI Designer shell/tree/inspector cases | 413 assertions, ASan/UBSan pass | Actual DesignerShell/TreeView/PropertyList + actual LumaUI layout/list/input code, with OS/renderer doubles and test canvas/editor leaves |
| Integrated FloatPanel/components + new Designer cases | 6,973 aggregate assertions, ASan/UBSan pass | This includes the 413 above and older component suites; not 6,973 new Designer checks |
| Existing Designer source/fold/tree/model suite | 60,845 assertions, ASan/UBSan pass | Actual pure models; old manual workspace model remains only in legacy test files, not production |
| Existing source/catalog/history suite | 1,765 assertions, ASan/UBSan pass | Overlaps models above; listed separately, not added as unique coverage |
| Splitter/Tab/cursor/gallery interaction regression | 629 assertions pass | Actual affected methods; OS/layout/TreeView mocks; verifies default capture-cursor contract remains unchanged |

New shell tests cover five areas/four dividers, constrained repeated resizing, source pane detach/restore with preserved state and size, focus exclusion while hidden, six category/39 control icon coverage, actual tree row/scroll/expand handling, drag acceptance/cancellation/capture cursor, text and enumeration property commits and stale deferred-edit rejection.

## Full-unit syntax checks

13 complete production Designer translation units were checked with actual project headers and portable Win32/DirectWrite declarations, with -Werror and SDK near/far/small macros. In addition, the exact Window::RenderPreview body and complete updated NativeReleaseSmoke/DesignerCases.cpp were syntax-checked. This is not Windows SDK compilation or linking.

The unchanged DesignerDocument.cpp was not part of this portable full-unit list. Tests/DesignerRegression/run_windows.cmd includes it for the real SDK check.

## Delivery consistency

Run Tests/DesignerLumaUIRegression/validate.py. It invokes the shared project/XML/resource validator and adds shell architecture, actual SVG registration, source hide/lifetime, native-widget absence, project membership, hidden preview and capture cursor guards. With --baseline, it checks all LumaKit and LumaDemo inputs against the v1.20.19 ZIP byte-for-byte. The final run passed 821 checks (457 shared + 364 Designer/baseline checks); all 68 LumaKit/LumaDemo files matched the baseline. Exact results and command logs are under Tests/Reports/v12020.

Release configuration remains /MT, /GS-, /sdl-, and executable /NXCOMPAT:NO. The archive contains source/tests/docs only, no Windows release binaries. Build directories for the portable runs were outside the delivery tree.

## Native acceptance still required

Use VS2022 x64 Native Tools:

```
Tests\DesignerRegression\run_windows.cmd
powershell -ExecutionPolicy Bypass -File .\Tools\TestRelease.ps1 -AllConfigurations
```

Neither command was run in this delivery environment. These scripts are an acceptance entry, not recorded successful Windows results. Manually verify menus overlay the canvas/editor, four dividers, source hide/restore during editing, toolbox and outline drag/reparent, property edit/validation/undo, Unicode IME and clipboard, resource ZIP, save/reopen, F5 interaction preview, DPI and multiple monitors.

No native UI screenshots were generated. The new shell is single-selection editing; no multi-selection alignment, LSP completion, business event-code generation or guaranteed animation playback in design mode.
