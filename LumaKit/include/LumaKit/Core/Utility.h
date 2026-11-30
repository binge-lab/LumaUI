#pragma once

#include <LumaKit/Core/Types.h>

namespace LKT
{
    inline int Min(int left, int right) noexcept
    {
        return right < left ? right : left;
    }

    inline int Max(int left, int right) noexcept
    {
        return left < right ? right : left;
    }

    inline int Clamp(int value, int minimum, int maximum) noexcept
    {
        return value < minimum ? minimum : (maximum < value ? maximum : value);
    }

    inline long Min(long left, long right) noexcept
    {
        return right < left ? right : left;
    }

    inline long Max(long left, long right) noexcept
    {
        return left < right ? right : left;
    }

    inline long Clamp(long value, long minimum, long maximum) noexcept
    {
        return value < minimum ? minimum : (maximum < value ? maximum : value);
    }

    inline usize Min(usize left, usize right) noexcept
    {
        return right < left ? right : left;
    }

    inline usize Max(usize left, usize right) noexcept
    {
        return left < right ? right : left;
    }

    inline usize Clamp(usize value, usize minimum, usize maximum) noexcept
    {
        return value < minimum ? minimum : (maximum < value ? maximum : value);
    }

    inline float Min(float left, float right) noexcept
    {
        return right < left ? right : left;
    }

    inline float Max(float left, float right) noexcept
    {
        return left < right ? right : left;
    }

    inline float Clamp(float value, float minimum, float maximum) noexcept
    {
        return value < minimum ? minimum : (maximum < value ? maximum : value);
    }

    inline double Min(double left, double right) noexcept
    {
        return right < left ? right : left;
    }

    inline double Max(double left, double right) noexcept
    {
        return left < right ? right : left;
    }

    inline double Clamp(double value, double minimum, double maximum) noexcept
    {
        return value < minimum ? minimum : (maximum < value ? maximum : value);
    }
}
