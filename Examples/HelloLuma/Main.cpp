#include <LumaUI/LumaUI.h>
#include <LumaKit/LumaKit.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int showCommand)
{
    LUI::Application app;
    if (!app.Initialize())
    {
        ::MessageBoxW(nullptr, L"LumaUI initialization failed.", L"HelloLuma", MB_ICONERROR);
        return 1;
    }

    LUI::Window window;
    LKT::String error;
    if (!LUI::XamlReader::LoadWindow(L"MainWindow.xaml", window, &error))
    {
        ::MessageBoxW(nullptr, error.CStr(), L"HelloLuma XAML error", MB_ICONERROR);
        return 2;
    }

    window.Show(showCommand);
    return app.Run();
}
