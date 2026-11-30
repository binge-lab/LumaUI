#include <LumaUI/Graphics/Color.h>
#include <LumaKit/Text/StringUtil.h>
#include <wchar.h>

namespace
{
    bool ParseHex(const LKT::String& text, unsigned long& value)
    {
        wchar_t* end = nullptr;
        value = wcstoul(text.CStr(), &end, 16);
        return end != text.CStr() && *end == L'\0';
    }
}

namespace LUI
{
    Color Color::FromArgb(unsigned char alpha, unsigned char red, unsigned char green, unsigned char blue) noexcept
    {
        const float scale = 1.0f / 255.0f;
        return {red * scale, green * scale, blue * scale, alpha * scale};
    }

    Color Color::FromRgb(unsigned char red, unsigned char green, unsigned char blue) noexcept
    {
        return FromArgb(255, red, green, blue);
    }

    bool Color::TryParse(const LKT::String& value, Color& color)
    {
        const LKT::String input = LKT::StringUtil::Trim(value);
        if (input.IsEmpty())
            return false;

        if (input[0] == L'#')
        {
            unsigned long parsed = 0;
            if (input.Length() == 7 && ParseHex(input.SubString(1), parsed))
            {
                color = FromRgb(static_cast<unsigned char>((parsed >> 16) & 0xFF),
                                static_cast<unsigned char>((parsed >> 8) & 0xFF),
                                static_cast<unsigned char>(parsed & 0xFF));
                return true;
            }
            if (input.Length() == 9 && ParseHex(input.SubString(1), parsed))
            {
                color = FromArgb(static_cast<unsigned char>((parsed >> 24) & 0xFF),
                                 static_cast<unsigned char>((parsed >> 16) & 0xFF),
                                 static_cast<unsigned char>((parsed >> 8) & 0xFF),
                                 static_cast<unsigned char>(parsed & 0xFF));
                return true;
            }
            return false;
        }

        const LKT::String name = LKT::StringUtil::ToLower(input);
        if (name == L"transparent")
            color = Transparent();
        else if (name == L"black")
            color = Black();
        else if (name == L"white")
            color = White();
        else if (name == L"red")
            color = FromRgb(255, 0, 0);
        else if (name == L"green")
            color = FromRgb(0, 128, 0);
        else if (name == L"blue")
            color = FromRgb(0, 0, 255);
        else if (name == L"gray" || name == L"grey")
            color = FromRgb(128, 128, 128);
        else if (name == L"yellow")
            color = FromRgb(255, 255, 0);
        else if (name == L"cyan")
            color = FromRgb(0, 255, 255);
        else if (name == L"magenta")
            color = FromRgb(255, 0, 255);
        else
            return false;
        return true;
    }
}
