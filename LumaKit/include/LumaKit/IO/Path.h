#pragma once

#include <LumaKit/Text/String.h>

namespace LKT
{
    class Path final
    {
    public:
        static String Combine(const String& left, const String& right);
        static String FileName(const String& path);
        static String Extension(const String& path);
        static String Parent(const String& path);
        static String TempFile(const wchar_t* fileName);
    };
}
