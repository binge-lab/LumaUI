#include <LumaUI/Window/Window.h>
#include <LumaKit/IO/Path.h>
#include <Shlwapi.h>
#pragma comment(lib, "shlwapi.lib")

namespace LUI
{
    void Window::SetAssetBaseDirectory(const LKT::String& directory)
    {
        if (!CheckAccess())
            return;
        if (directory.IsEmpty())
        {
            m_assetBaseDirectory.Clear();
            return;
        }
        wchar_t fullPath[32768]{};
        const DWORD n = ::GetFullPathNameW(directory.CStr(), 32768, fullPath, nullptr);
        m_assetBaseDirectory = n > 0 && n < 32768 ? LKT::String(fullPath) : directory;
    }

    LKT::String Window::ResolveAssetPath(const LKT::String& source) const
    {
        if (source.IsEmpty() || m_assetBaseDirectory.IsEmpty() ||
            !::PathIsRelativeW(source.CStr()) || wcsncmp(source.CStr(), L"res://", 6) == 0)
            return source;
        return LKT::Path::Combine(m_assetBaseDirectory, source);
    }
}
