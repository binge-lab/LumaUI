#include <LumaKit/IO/File.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

namespace
{
    bool ReadWholeFile(const LKT::String& path, LKT::ByteBuffer& data)
    {
        HANDLE file = ::CreateFileW(
            path.CStr(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
            return false;

        LARGE_INTEGER size{};
        if (!::GetFileSizeEx(file, &size) || size.QuadPart < 0 || size.QuadPart > 0x7fffffff)
        {
            ::CloseHandle(file);
            return false;
        }

        data.Resize(static_cast<LKT::usize>(size.QuadPart));
        DWORD read = 0;
        const BOOL ok =
            data.Count() == 0 || ::ReadFile(file, data.Data(), static_cast<DWORD>(data.Count()), &read, nullptr);
        ::CloseHandle(file);
        return ok && read == static_cast<DWORD>(data.Count());
    }
}

namespace LKT
{
    bool File::Exists(const String& path)
    {
        const DWORD attributes = ::GetFileAttributesW(path.CStr());
        return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
    }

    bool File::ReadAllBytes(const String& path, ByteBuffer& data)
    {
        return ReadWholeFile(path, data);
    }

    bool File::WriteAllBytes(const String& path, const ByteBuffer& data)
    {
        HANDLE file =
            ::CreateFileW(path.CStr(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
            return false;

        DWORD written = 0;
        const BOOL ok =
            data.Count() == 0 || ::WriteFile(file, data.Data(), static_cast<DWORD>(data.Count()), &written, nullptr);
        ::CloseHandle(file);
        return ok && written == static_cast<DWORD>(data.Count());
    }

    bool File::ReadAllTextUtf8(const String& path, String& text)
    {
        ByteBuffer bytes;
        if (!ReadWholeFile(path, bytes))
            return false;

        usize offset = 0;
        if (bytes.Count() >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF)
            offset = 3;

        const int byteCount = static_cast<int>(bytes.Count() - offset);
        if (byteCount == 0)
        {
            text.Clear();
            return true;
        }

        const int required = ::MultiByteToWideChar(
            CP_UTF8, MB_ERR_INVALID_CHARS, reinterpret_cast<const char*>(bytes.Data() + offset), byteCount, nullptr, 0);
        if (required <= 0)
            return false;

        text.Resize(static_cast<usize>(required));
        const int converted = ::MultiByteToWideChar(CP_UTF8,
                                                    MB_ERR_INVALID_CHARS,
                                                    reinterpret_cast<const char*>(bytes.Data() + offset),
                                                    byteCount,
                                                    text.Data(),
                                                    required);
        return converted == required;
    }

    bool File::WriteAllTextUtf8(const String& path, const String& text)
    {
        const int wideLength = static_cast<int>(text.Length());
        const int required =
            wideLength == 0 ? 0
                            : ::WideCharToMultiByte(CP_UTF8, 0, text.CStr(), wideLength, nullptr, 0, nullptr, nullptr);
        if (wideLength != 0 && required <= 0)
            return false;

        ByteBuffer bytes;
        bytes.Resize(static_cast<usize>(required));
        if (required > 0)
        {
            const int converted = ::WideCharToMultiByte(
                CP_UTF8, 0, text.CStr(), wideLength, reinterpret_cast<char*>(bytes.Data()), required, nullptr, nullptr);
            if (converted != required)
                return false;
        }
        return WriteAllBytes(path, bytes);
    }
}
