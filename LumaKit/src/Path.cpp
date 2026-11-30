#include <LumaKit/IO/Path.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

namespace
{
    LKT::usize LastSeparator(const LKT::String& path)
    {
        for (LKT::usize i = path.Length(); i > 0; --i)
        {
            const wchar_t ch = path[i - 1];
            if (ch == L'\\' || ch == L'/')
                return i - 1;
        }
        return static_cast<LKT::usize>(-1);
    }
}

namespace LKT
{
    String Path::Combine(const String& left, const String& right)
    {
        if (left.IsEmpty())
            return right;
        if (right.IsEmpty())
            return left;

        String result(left);
        const wchar_t last = result.Back();
        if (last != L'\\' && last != L'/')
            result.Append(L'\\');
        const wchar_t* start = right.CStr();
        if (start[0] == L'\\' || start[0] == L'/')
            ++start;
        result.Append(start);
        return result;
    }

    String Path::FileName(const String& path)
    {
        const usize separator = LastSeparator(path);
        return separator == static_cast<usize>(-1) ? path : path.SubString(separator + 1);
    }

    String Path::Extension(const String& path)
    {
        const usize separator = LastSeparator(path);
        for (usize i = path.Length(); i > 0; --i)
        {
            const usize index = i - 1;
            if (index == separator)
                break;
            if (path[index] == L'.')
                return path.SubString(index);
        }
        return String();
    }

    String Path::Parent(const String& path)
    {
        const usize separator = LastSeparator(path);
        return separator == static_cast<usize>(-1) ? String() : path.SubString(0, separator);
    }

    String Path::TempFile(const wchar_t* fileName)
    {
        wchar_t buffer[MAX_PATH + 1]{};
        const DWORD length = ::GetTempPathW(MAX_PATH, buffer);
        if (length == 0 || length > MAX_PATH)
            return String(fileName);
        return Combine(String(buffer, length), String(fileName));
    }
}
