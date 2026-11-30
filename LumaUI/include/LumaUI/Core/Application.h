#pragma once

#include <LumaKit/Core/NonCopyable.h>
#include <LumaUI/Core/Dispatcher.h>
#include <LumaKit/Collections/PointerArray.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <d2d1.h>
#include <dwrite.h>

namespace LUI
{
    class Window;
    class TrayIcon;

    class Application final : private LKT::NonCopyable
    {
    public:
        Application();
        ~Application();

        bool Initialize();
        int Run();
        void Quit(int exitCode = 0);

        ID2D1Factory* D2DFactory() const noexcept
        {
            return m_d2dFactory;
        }

        IDWriteFactory* DWriteFactory() const noexcept
        {
            return m_dwriteFactory;
        }

        Dispatcher& GetDispatcher() noexcept
        {
            return m_dispatcher;
        }

        const Dispatcher& GetDispatcher() const noexcept
        {
            return m_dispatcher;
        }

        static Application* Current() noexcept
        {
            return s_current;
        }

    private:
        friend class Window;
        friend class TrayIcon;

        static constexpr UINT MasterTimerIntervalMs = 10;

        static void CALLBACK MasterTimerProc(HWND hwnd, UINT message, UINT_PTR timerId, DWORD time);
        void TickMasterTimer();
        void RegisterWindow(Window* window);
        void UnregisterWindow(Window* window);
        void RegisterTrayIcon(TrayIcon* tray);
        void UnregisterTrayIcon(TrayIcon* tray);

        static Application* s_current;
        ID2D1Factory* m_d2dFactory = nullptr;
        IDWriteFactory* m_dwriteFactory = nullptr;
        bool m_comInitialized = false;
        bool m_initialized = false;
        Dispatcher m_dispatcher;
        LKT::PointerArray m_windows;
        LKT::PointerArray m_trayIcons;
        UINT_PTR m_masterTimerId = 0;
    };
}
