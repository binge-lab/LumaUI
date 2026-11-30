#include "DesignerApp.h"
#include <LumaUI/Core/Application.h>

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
    LUI::Application app;
    if (!app.Initialize())
    {
        ::MessageBoxW(nullptr, L"LumaUI initialization failed.", L"LumaDesigner", MB_ICONERROR);
        return 1;
    }
    DesignerApp designer;
    if (!designer.Create(instance, showCommand))
    {
        ::MessageBoxW(nullptr, L"Unable to create the LumaUI designer workspace.", L"LumaDesigner", MB_ICONERROR);
        return 2;
    }
    designer.LoadInitialDocument();
    // Same dispatcher/message loop and sole 10ms Master Timer as LumaDemo.
    // Accelerators belong to this LumaUI Window, not a global Win32 HACCEL table.
    return app.Run();
}
