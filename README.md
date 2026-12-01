LumaUI - Native Windows UI Framework
===================================

1. OVERVIEW
-----------
LumaUI is a lightweight native Windows UI framework written in C/C++.
It is designed to provide a modern, customizable and efficient user
interface framework for Windows desktop applications, using Win32,
Direct2D and DirectWrite.

The project focuses on native performance, consistent rendering,
reusable controls, flexible layouts and minimal external dependencies.

2. DESIGN PRINCIPLES
--------------------
- Native Windows desktop application development.
- Lightweight architecture with minimal external dependencies.
- Hardware-accelerated 2D rendering through Direct2D.
- High-quality text rendering through DirectWrite.
- Consistent themes, control states and event handling.
- Reusable controls and declarative XAML-based UI development.
- Clear separation of rendering, layout and application logic.
- Maintainable and extensible C/C++ source code.

3. PROJECT COMPONENTS
---------------------
LumaUI       Core UI framework and control library.
LumaKit      Lightweight utility classes and common infrastructure.
LumaDesigner Visual UI design and development tools.
Demo         Control demonstrations and functional test applications.

4. CONTROL SYSTEM
-----------------
The control system covers common desktop UI requirements, including:

- Buttons, icons, labels and text input controls.
- CheckBox, Radio and ToggleSwitch.
- TextBox with integrated suggestions and autocomplete.
- ListBox, TreeView and TabControl.
- GroupBox, menus and tooltips.
- ColorPicker and DatePicker.
- Code-oriented editing and syntax highlighting.
- Map controls and layered rendering.
- Custom window captions and window controls.

Individual features may be under active development. Consult the source
code and demonstration projects for their current implementation status.

5. RENDERING AND UI ARCHITECTURE
--------------------------------
- Win32 window and message management.
- Direct2D rendering and DirectWrite typography.
- Theme-based colors, borders and control states.
- ARGB background colors and independent visual-tree opacity.
- Centralized layout, input handling and control rendering.
- Shared Master Timer for scheduled UI updates and animations.

6. DEVELOPMENT ENVIRONMENT
--------------------------
Operating system : Windows 10 / Windows 11
IDE              : Microsoft Visual Studio 2022
Language         : C / C++
Toolchain        : Microsoft Visual C++ (MSVC)
Graphics         : Direct2D / DirectWrite
Platform API     : Win32 / Windows SDK

7. BUILD INSTRUCTIONS
---------------------
1. Install Visual Studio 2022 with the Desktop development with C++
   workload and an appropriate Windows SDK.
2. Clone or download the repository.
3. Open the Visual Studio solution (.sln).
4. Select the desired platform and build configuration.
5. Build the solution and run the available demonstration application.

Refer to the actual solution configuration for project dependencies,
supported architectures and required resources.

8. DEVELOPMENT GUIDELINES
-------------------------
- Do not introduce STL, std:: containers, C++ templates, MFC, ATL or WTL.
- Prefer existing LumaKit classes and native Windows APIs.
- Write source code comments in English.
- Maintain consistent naming conventions and control interfaces.
- Reuse the shared Master Timer rather than creating per-control timers.
- Preserve compatibility with Windows 10 and Windows 11.
- Validate changes through compilation and functional regression tests.

9. PROJECT STATUS
-----------------
LumaUI is under active development. APIs, controls and implementation
details may change as the framework evolves.

10. LICENSE
-----------
Licensing terms have not yet been specified. No open-source license is
implied by the availability of this repository.

LumaUI Project