#pragma once

#include <LumaKit/Text/String.h>

namespace LUI
{
    struct Color
    {
        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;
        float a = 1.0f;

        static Color FromArgb(unsigned char alpha, unsigned char red, unsigned char green, unsigned char blue) noexcept;
        static Color FromRgb(unsigned char red, unsigned char green, unsigned char blue) noexcept;
        static bool TryParse(const LKT::String& value, Color& color);

        static Color Transparent() noexcept
        {
            return {0.0f, 0.0f, 0.0f, 0.0f};
        }

        static Color Black() noexcept
        {
            return {0.0f, 0.0f, 0.0f, 1.0f};
        }

        static Color White() noexcept
        {
            return {1.0f, 1.0f, 1.0f, 1.0f};
        }
    };
}
