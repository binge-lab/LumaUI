# LumaSln v1.20.5 — verification record

Base: LumaSln_v1204_Readable_2026_10_15.zip. Change: FloatButton removal and generic FloatPanel/Window floating layer.

## Executed checks

| Suite | Actual result | Scope |
|---|---:|---|
| FloatPanelRegression | 290 assertions, normal and ASan/UBSan | Production floating geometry, container layout, capture/focus/ownership and real TextBox/Navigation menus; simulated OS/rendering. |
| NavigationRegression | 729 behavior + 151 parser/property assertions | Existing Navigation and menus after adding Window floating roots; test pull-reader and OS/renderer. |
| TextEditingRegression | 394 assertions | TextBox edit commands, clipboard failure paths, real PopupMenu and selected Window routing methods; simulated platform. |
| MenuPlacementRegression | 28,833 assertions, ASan/UBSan | Parameterized menu anchor/overflow geometry plus real Window popup input/focus lifecycle; simulated platform. |
| PopoverLayoutRegression | 1,116 assertions | Existing Popover/Popconfirm, real parent layouts and popup lifecycle after floating roots were added. |
| InteractionRegression | 607 assertions | Real Splitter/Tab/cursor/gallery-navigation code, with test TreeView/Window OS host. |
| TabHeaderRegression | 260 assertions | Existing Tab interactions, including static left header icons. |
| ControlIconRegression | 5,494 assertions, ASan/UBSan | Real shared icon registry/Tab code; recorded SVG draw calls, not actual pixels. FloatPanel replaces the removed symbol. |
| ControlSplitRegression | 25 public headers + 30 implementation units | Standalone C++17 syntax with test Windows/graphics declarations. |
| Property.cpp, FloatPanelDemo.cpp | syntax success | Test SDK declarations, not full production MSVC linking. |
| validate_v1205.py | 933 invariants | Current source/project/Filters/XAML/name/mode/Release/RC/embedded ZIP checks. |

Counts include parameterized geometric and draw-argument checks; they are not counts of independently exercised Windows scenarios. Historical test scripts tied to old filenames and immutable formatting snapshots are not claimed to pass against the changed current architecture.

## Resource and build integration

- FloatPanel.h/.cpp and WindowFloatPanels.cpp are in LumaUI.vcxproj and Filters; FloatButton compilation/include items are removed.
- FloatPanelDemo.h/.cpp are in the Demo project. The actual RC is retained with 201/202/203.
- MainWindow.xaml equals Resources/MainPackageInput/MainWindow.xaml and the decrypted MainWindow.xaml inside MainWindowPackage.zip.
- Every embedded package entry is STORE + ZipCrypto and decrypts with the Demo password; asset bytes are unchanged.
- Root solution retains LumaDemo. Release settings remain MultiThreaded (/MT), BufferSecurityCheck=false, SDLCheck=false, and DataExecutionPrevention=false for executable link configurations.
- No project template/STL dependency, new Win32 timer, or native popup HWND is introduced by FloatPanel.
- The baseline readable source policy is retained. No claim is made that clang-format was executed in this environment; its executable is not installed.

## Not executed

Windows SDK/MSBuild/cl.exe/rc.exe linking and execution, real mouse/capture/WM_SETCURSOR behavior, Direct2D screenshots, real display DPI transitions, desktop/frosted-glass capture interaction and Windows UIA client verification were not available here. Tests use platform doubles and selected Window implementations, not the complete native message loop. Full XmlLite root loading from an actual PE RCDATA resource must be verified on Windows.

## Manual acceptance on Windows

1. Extract to a fresh directory; open LumaSln.sln; Clean and Rebuild Release | x64. Verify LumaDemo.rc builds and the new FloatPanel source units compile. Do not merge with stale FloatButton.obj/.lib/.res.
2. Go to Layout & containers → FloatPanel. Click bottom-right Plus and verify the fixed toolbar contains ordinary Buttons. Switch Dark/Light and close/reopen it.
3. Show Snap Navigation. Drag only its top grip to left/right/bottom; release and confirm nearest allowed edge. Hover a collapsed root with children; its menu stays usable and opens left when needed at the right edge. Select a real page and verify the panel remains present and the gallery tree stays synchronized.
4. Expand/collapse floating Navigation and resize the main Window. Confirm no part of the panel escapes the content bounds.
5. Show Free mixed toolbar; drag within the content viewport. Button clicks and TextBox text selection must not move the panel. Test Ctrl+A/C/V, default context menu, input caret and toggle state.
6. During a drag, press Esc or cause capture loss. Check that the panel returns to the pre-drag placement and no stuck cursor/capture remains. Repeat at min/max bounds and after shrinking the Window.
7. Switch mixed-toolbar modes, use Show all/Hide all and Reset. Tab between normal and floating controls. Close a panel while its menu is open, reopen it, and verify retained text/selection with no stale popup.
8. Recheck Modal/Popover priority, all ten themes, transparent Back, custom Caption and both FrostedGlass interactive modes. These are required GUI checks, not certified here.
