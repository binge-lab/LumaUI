#pragma once

#include <LumaKit/Text/String.h>
#include <LumaKit/Text/StringArray.h>

namespace LKT
{
    class StringUtil final
    {
    public:
        static String Trim(const String& value);
        static String ToLower(const String& value);
        static bool EqualsIgnoreCase(const String& left, const String& right);
        static bool EqualsIgnoreCase(const String& left, const wchar_t* right);
        static bool TryParseInt(const String& value, int& result);
        static bool TryParseFloat(const String& value, float& result);
        static StringArray Split(const String& value, wchar_t delimiter, bool keepEmpty = false);
    };
}
