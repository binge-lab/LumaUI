#pragma once

#include <LumaUI/Window/Window.h>
#include <CommCtrl.h>

namespace LumaDemo
{
    // Opt-in documentation driver for the normal Demo renderer. It creates no
    // HWND, timer, worker or synthetic control image. See Tools/CaptureReadme.ps1.
    class ReadmeCapture final
    {
    public:
        ~ReadmeCapture();
        void Configure(LUI::Window& window, const wchar_t* commandLine);
        void Complete(LUI::Window& window);
        bool Requested() const noexcept { return m_requested; }

    private:
        static LRESULT CALLBACK SubclassProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
        bool ReadValue(const wchar_t* key, wchar_t* output, unsigned int capacity) const;
        bool RefreshResult(LUI::Window& window);
        void WriteResult(LUI::Window& window, const wchar_t* status);
        LUI::Window* m_window = nullptr;
        HWND m_hwnd = nullptr;
        bool m_captureExclusionSuspended = false;
        bool m_requested = false;
        bool m_ready = false;
        wchar_t m_request[2048]{};
        wchar_t m_result[2048]{};
        wchar_t m_target[256]{};
        wchar_t m_action[256]{};
        wchar_t m_error[256]{};
    };
}
