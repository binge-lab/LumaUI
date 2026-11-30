#include <LumaUI/Platform/Clipboard.h>
#include <string.h>

namespace LUI
{
    bool Clipboard::SetText(HWND owner, const LKT::String& text) noexcept
    {
        const SIZE_T maxSize = static_cast<SIZE_T>(-1);
        if (text.Length() > maxSize / sizeof(wchar_t) - 1)
            return false;
        const SIZE_T bytes = (text.Length() + 1) * sizeof(wchar_t);
        HGLOBAL memory = ::GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (!memory)
            return false;
        void* buffer = ::GlobalLock(memory);
        if (!buffer)
        {
            ::GlobalFree(memory);
            return false;
        }
        memcpy(buffer, text.CStr(), bytes);
        ::GlobalUnlock(memory);
        if (!::OpenClipboard(owner))
        {
            ::GlobalFree(memory);
            return false;
        }
        const bool success = ::EmptyClipboard() != FALSE &&
                             ::SetClipboardData(CF_UNICODETEXT, memory) != nullptr;
        ::CloseClipboard();
        if (!success)
            ::GlobalFree(memory);
        return success;
    }
}
