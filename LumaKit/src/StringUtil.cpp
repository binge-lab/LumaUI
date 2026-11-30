#include <LumaKit/Text/StringUtil.h>

#include <wctype.h>
#include <wchar.h>
#include <stdlib.h>

namespace LKT
{
    String StringUtil::Trim(const String& value)
    {
        usize first = 0;
        while (first < value.Length() && iswspace(value[first]))
            ++first;

        usize last = value.Length();
        while (last > first && iswspace(value[last - 1]))
            --last;

        return value.SubString(first, last - first);
    }

    String StringUtil::ToLower(const String& value)
    {
        String result(value);
        for (usize i = 0; i < result.Length(); ++i)
            result[i] = static_cast<wchar_t>(towlower(result[i]));
        return result;
    }

    bool StringUtil::EqualsIgnoreCase(const String& left, const String& right)
    {
        if (left.Length() != right.Length())
            return false;
        for (usize i = 0; i < left.Length(); ++i)
        {
            if (towlower(left[i]) != towlower(right[i]))
                return false;
        }
        return true;
    }

    bool StringUtil::EqualsIgnoreCase(const String& left, const wchar_t* right)
    {
        return EqualsIgnoreCase(left, String(right));
    }

    bool StringUtil::TryParseInt(const String& value, int& result)
    {
        const String input = Trim(value);
        if (input.IsEmpty())
            return false;
        wchar_t* end = nullptr;
        const long parsed = wcstol(input.CStr(), &end, 10);
        if (!end || end == input.CStr() || *end != 0)
            return false;
        result = static_cast<int>(parsed);
        return true;
    }

    bool StringUtil::TryParseFloat(const String& value, float& result)
    {
        const String input = Trim(value);
        if (input.IsEmpty())
            return false;
        wchar_t* end = nullptr;
        const double parsed = wcstod(input.CStr(), &end);
        if (!end || end == input.CStr() || *end != 0)
            return false;
        result = static_cast<float>(parsed);
        return true;
    }

    StringArray StringUtil::Split(const String& value, wchar_t delimiter, bool keepEmpty)
    {
        StringArray result;
        usize start = 0;
        for (usize i = 0; i <= value.Length(); ++i)
        {
            if (i != value.Length() && value[i] != delimiter)
                continue;
            const usize length = i - start;
            if (keepEmpty || length != 0)
                result.PushBack(value.SubString(start, length));
            start = i + 1;
        }
        return result;
    }
}
