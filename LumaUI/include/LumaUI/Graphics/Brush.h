#pragma once

#include <LumaUI/Graphics/Color.h>
#include <LumaUI/Graphics/Geometry.h>
#include <LumaKit/Text/String.h>
#include <d2d1.h>

namespace LUI
{
    class Brush
    {
    public:
        virtual ~Brush() = default;
        virtual ID2D1Brush* CreateNativeBrush(ID2D1RenderTarget* target, const Rect& bounds) const = 0;

        // Returns a newly allocated brush. The caller owns the returned pointer.
        static Brush* Parse(const LKT::String& text);
    };

    class SolidColorBrush final : public Brush
    {
    public:
        explicit SolidColorBrush(const Color& color) noexcept : m_color(color)
        {
        }

        const Color& GetColor() const noexcept
        {
            return m_color;
        }

        void SetColor(const Color& color) noexcept
        {
            m_color = color;
        }

        ID2D1Brush* CreateNativeBrush(ID2D1RenderTarget* target, const Rect& bounds) const override;

    private:
        Color m_color{};
    };

    class LinearGradientBrush final : public Brush
    {
    public:
        LinearGradientBrush(const Color& startColor,
                            const Color& endColor,
                            Point startPoint = {0.0f, 0.0f},
                            Point endPoint = {1.0f, 1.0f}) noexcept
            : m_startColor(startColor), m_endColor(endColor), m_startPoint(startPoint), m_endPoint(endPoint)
        {
        }

        const Color& StartColor() const noexcept
        {
            return m_startColor;
        }

        const Color& EndColor() const noexcept
        {
            return m_endColor;
        }

        Point StartPoint() const noexcept
        {
            return m_startPoint;
        }

        Point EndPoint() const noexcept
        {
            return m_endPoint;
        }

        ID2D1Brush* CreateNativeBrush(ID2D1RenderTarget* target, const Rect& bounds) const override;

    private:
        Color m_startColor{};
        Color m_endColor{};
        Point m_startPoint{};
        Point m_endPoint{1.0f, 1.0f};
    };
}
