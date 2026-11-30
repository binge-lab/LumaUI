#include <LumaUI/Core/Application.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/Platform/TrayIcon.h>

#include <objbase.h>

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "ole32.lib")

namespace LUI
{
    Application* Application::s_current = nullptr;

    Application::Application()
    {
        if (s_current == nullptr)
            s_current = this;
    }

    Application::~Application()
    {
        if (m_masterTimerId != 0)
        {
            ::KillTimer(nullptr, m_masterTimerId);
            m_masterTimerId = 0;
        }
        m_windows.Clear();
        m_trayIcons.Clear();
        m_dispatcher.Shutdown();
        if (m_dwriteFactory)
            m_dwriteFactory->Release();
        if (m_d2dFactory)
            m_d2dFactory->Release();
        if (m_comInitialized)
            ::CoUninitialize();
        if (s_current == this)
            s_current = nullptr;
    }

    bool Application::Initialize()
    {
        if (!m_dispatcher.InitializeOnCurrentThread())
            return false;
        if (m_initialized)
            return true;

        // Prefer per-monitor DPI awareness v2. Fall back to the Windows 8.1 per-monitor API,
        // then to system-DPI awareness on older Windows 10 runtimes.
        bool dpiConfigured = false;
        HMODULE user32 = ::GetModuleHandleW(L"user32.dll");
        if (user32)
        {
            typedef BOOL(WINAPI * SetProcessDpiAwarenessContextFn)(DPI_AWARENESS_CONTEXT);
            SetProcessDpiAwarenessContextFn setDpiContext = reinterpret_cast<SetProcessDpiAwarenessContextFn>(
                ::GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
            if (setDpiContext)
                dpiConfigured = setDpiContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2) != FALSE;
        }

        if (!dpiConfigured)
        {
            HMODULE shcore = ::LoadLibraryW(L"Shcore.dll");
            if (shcore)
            {
                typedef HRESULT(WINAPI * SetProcessDpiAwarenessFn)(int);
                SetProcessDpiAwarenessFn setDpiAwareness =
                    reinterpret_cast<SetProcessDpiAwarenessFn>(::GetProcAddress(shcore, "SetProcessDpiAwareness"));
                if (setDpiAwareness)
                    dpiConfigured = SUCCEEDED(setDpiAwareness(2)); // PROCESS_PER_MONITOR_DPI_AWARE
                ::FreeLibrary(shcore);
            }
        }

        if (!dpiConfigured)
            ::SetProcessDPIAware();

        const HRESULT comResult = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (SUCCEEDED(comResult))
            m_comInitialized = true;
        else if (comResult != RPC_E_CHANGED_MODE)
            return false;

        if (FAILED(::D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &m_d2dFactory)))
            return false;

        if (FAILED(::DWriteCreateFactory(
                DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&m_dwriteFactory))))
            return false;

        // One UI-thread master clock drives every logical timer in LumaUI.
        // Individual windows and controls never create their own Win32 timers.
        m_masterTimerId = ::SetTimer(nullptr, 0, MasterTimerIntervalMs, &Application::MasterTimerProc);
        if (m_masterTimerId == 0)
            return false;

        m_initialized = true;
        return true;
    }

    void CALLBACK Application::MasterTimerProc(HWND, UINT, UINT_PTR timerId, DWORD)
    {
        Application* app = s_current;
        if (!app || app->m_masterTimerId == 0 || timerId != app->m_masterTimerId)
            return;
        app->TickMasterTimer();
    }

    void Application::TickMasterTimer()
    {
        if (!m_dispatcher.CheckAccess())
            return;

        const ULONGLONG now = ::GetTickCount64();
        LKT::usize index = 0;
        while (index < m_windows.Count())
        {
            Window* window = static_cast<Window*>(m_windows.At(index));
            if (!window)
            {
                m_windows.RemoveAt(index);
                continue;
            }

            window->OnMasterTimer(now);

            // A logical timer callback may destroy/unregister the current window.
            // Only advance when the same window still occupies this slot.
            if (index < m_windows.Count() && m_windows.At(index) == window)
                ++index;
        }
        for (LKT::usize i = 0; i < m_trayIcons.Count(); ++i)
        {
            TrayIcon* tray = static_cast<TrayIcon*>(m_trayIcons.At(i));
            if (tray)
                tray->OnMasterTimer(now);
        }
    }

    void Application::RegisterWindow(Window* window)
    {
        if (!window || !m_dispatcher.CheckAccess())
            return;
        for (LKT::usize i = 0; i < m_windows.Count(); ++i)
            if (m_windows.At(i) == window)
                return;
        m_windows.Add(window);
    }

    void Application::UnregisterWindow(Window* window)
    {
        if (!window)
            return;
        for (LKT::usize i = 0; i < m_windows.Count(); ++i)
        {
            if (m_windows.At(i) == window)
            {
                m_windows.RemoveAt(i);
                return;
            }
        }
    }

    void Application::RegisterTrayIcon(TrayIcon* tray)
    {
        if (!tray || !m_dispatcher.CheckAccess())
            return;
        for (LKT::usize i = 0; i < m_trayIcons.Count(); ++i)
            if (m_trayIcons.At(i) == tray)
                return;
        m_trayIcons.Add(tray);
    }

    void Application::UnregisterTrayIcon(TrayIcon* tray)
    {
        if (!tray)
            return;
        for (LKT::usize i = 0; i < m_trayIcons.Count(); ++i)
        {
            if (m_trayIcons.At(i) == tray)
            {
                m_trayIcons.RemoveAt(i);
                return;
            }
        }
    }

    int Application::Run()
    {
        MSG message{};
        while (true)
        {
            const BOOL result = ::GetMessageW(&message, nullptr, 0, 0);
            if (result == 0)
            {
                m_dispatcher.ProcessPending();
                return static_cast<int>(message.wParam);
            }
            if (result < 0)
                return -1;

            if (message.hwnd == nullptr && message.message == Dispatcher::WakeMessage)
            {
                m_dispatcher.ProcessPending();
                continue;
            }

            ::TranslateMessage(&message);
            ::DispatchMessageW(&message);
            m_dispatcher.ProcessPending();
        }
    }

    void Application::Quit(int exitCode)
    {
        if (m_dispatcher.CheckAccess())
            ::PostQuitMessage(exitCode);
        else if (m_dispatcher.ThreadId() != 0)
            ::PostThreadMessageW(m_dispatcher.ThreadId(), WM_QUIT, static_cast<WPARAM>(exitCode), 0);
    }
}
