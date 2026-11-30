#pragma once

#include <LumaKit/Core/Utility.h>

namespace LUI
{
    struct Point
    {
        float x = 0.0f;
        float y = 0.0f;
    };

    struct Size
    {
        float width = 0.0f;
        float height = 0.0f;
    };

    struct Rect
    {
        float x = 0.0f;
        float y = 0.0f;
        float width = 0.0f;
        float height = 0.0f;

        bool Contains(Point point) const noexcept
        {
            return point.x >= x && point.y >= y && point.x < (x + width) && point.y < (y + height);
        }
    };

    struct Thickness
    {
        float left = 0.0f;
        float top = 0.0f;
        float right = 0.0f;
        float bottom = 0.0f;

        Thickness() = default;

        explicit Thickness(float uniform) : left(uniform), top(uniform), right(uniform), bottom(uniform)
        {
        }

        Thickness(float l, float t, float r, float b) : left(l), top(t), right(r), bottom(b)
        {
        }
    };

    inline bool RoundedRectContains(const Rect& rect, float radius, Point point) noexcept
    {
        if (!rect.Contains(point))
            return false;
        const float r = LKT::Min(LKT::Max(0.0f, radius), LKT::Min(rect.width, rect.height) * 0.5f);
        if (r <= 0.01f)
            return true;
        const float left = rect.x + r;
        const float right = rect.x + rect.width - r;
        const float top = rect.y + r;
        const float bottom = rect.y + rect.height - r;
        if (point.x >= left && point.x <= right)
            return true;
        if (point.y >= top && point.y <= bottom)
            return true;
        const float cx = point.x < left ? left : right;
        const float cy = point.y < top ? top : bottom;
        const float dx = point.x - cx;
        const float dy = point.y - cy;
        return dx * dx + dy * dy <= r * r;
    }

    inline Size Deflate(Size size, const Thickness& value) noexcept
    {
        return {LKT::Max(0.0f, size.width - value.left - value.right),
                LKT::Max(0.0f, size.height - value.top - value.bottom)};
    }
}
