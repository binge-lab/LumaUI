#include "DesignerDocument.h"
#include <LumaKit/IO/File.h>
#include <LumaKit/IO/Path.h>
#include <Windows.h>
#include <wchar.h>

LKT::String DesignerDocument::ExecutableDirectory()
{
    wchar_t path[32768]{};
    const DWORD count = ::GetModuleFileNameW(nullptr, path, 32768);
    return count > 0 && count < 32768 ? LKT::Path::Parent(LKT::String(path)) : LKT::String();
}

bool DesignerDocument::Read(const LKT::String& path, LKT::String& text, LKT::String& error)
{
    error.Clear();
    LKT::String candidate;
    if (!LKT::File::ReadAllTextUtf8(path, candidate))
    {
        error = L"Unable to read UTF-8 XAML. Convert UTF-16/legacy files to UTF-8 before opening.";
        return false;
    }
    if (candidate.Length() > 4u * 1024u * 1024u)
    {
        error = L"The Designer editor supports up to 4 million UTF-16 code units.";
        return false;
    }
    for (LKT::usize i = 0; i < candidate.Length(); ++i)
    {
        if (candidate[i] == 0)
        {
            error = L"XAML contains an embedded NUL character and cannot be edited safely.";
            return false;
        }
    }
    text = candidate;
    return true;
}

bool DesignerDocument::WriteAtomic(const LKT::String& path, const LKT::String& text, LKT::String& error)
{
    error.Clear();
    wchar_t fullPath[32768]{};
    const DWORD count = ::GetFullPathNameW(path.CStr(), 32768, fullPath, nullptr);
    if (!count || count >= 32768)
    {
        error = L"Unable to resolve the save path.";
        return false;
    }
    const LKT::String directory = LKT::Path::Parent(LKT::String(fullPath));
    if (directory.Length() >= MAX_PATH - 20)
    {
        error = L"Save directory is too long for this transactional-save implementation.";
        return false;
    }
    if (!text.IsEmpty() && ::WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.CStr(),
        static_cast<int>(text.Length()), nullptr, 0, nullptr, nullptr) <= 0)
    {
        error = L"The editor contains invalid UTF-16; the original file was not changed.";
        return false;
    }
    wchar_t temporary[MAX_PATH]{};
    if (!::GetTempFileNameW(directory.CStr(), L"LMD", 0, temporary))
    {
        error = L"Unable to create a temporary save file beside the destination.";
        return false;
    }
    // The destination is never truncated before a complete UTF-8 file exists.
    const bool written = LKT::File::WriteAllTextUtf8(LKT::String(temporary), text);
    const bool committed = written && ::MoveFileExW(temporary, fullPath,
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
    if (!committed)
    {
        const DWORD code = ::GetLastError();
        ::DeleteFileW(temporary);
        wchar_t detail[160]{};
        swprintf_s(detail, 160, L"Save failed (Win32 %lu). The destination was not replaced.", code);
        error = detail;
        return false;
    }
    return true;
}
