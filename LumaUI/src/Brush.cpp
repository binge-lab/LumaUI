#include <LumaUI/Graphics/Brush.h>
#include <LumaKit/Text/StringUtil.h>
#include <d2d1helper.h>

namespace
{
    D2D1_COLOR_F ToNativeColor(const LUI::Color& value)
    {
        return D2D1::ColorF(value.r, value.g, value.b, value.a);
    }
}

namespace LUI
{
    ID2D1Brush* SolidColorBrush::CreateNativeBrush(ID2D1RenderTarget* target, const Rect&) const
    {
        if (!target || m_color.a <= 0.0f)
            return nullptr;

        ID2D1SolidColorBrush* brush = nullptr;
        if (FAILED(target->CreateSolidColorBrush(ToNativeColor(m_color), &brush)))
            return nullptr;
        return brush;
    }

    ID2D1Brush* LinearGradientBrush::CreateNativeBrush(ID2D1RenderTarget* target, const Rect& bounds) const
    {
        if (!target)
            return nullptr;

        D2D1_GRADIENT_STOP stops[2]{};
        stops[0].position = 0.0f;
        stops[0].color = ToNativeColor(m_startColor);
        stops[1].position = 1.0f;
        stops[1].color = ToNativeColor(m_endColor);

        ID2D1GradientStopCollection* collection = nullptr;
        if (FAILED(target->CreateGradientStopCollection(stops, 2, &collection)))
            return nullptr;

        const D2D1_POINT_2F start =
            D2D1::Point2F(bounds.x + bounds.width * m_startPoint.x, bounds.y + bounds.height * m_startPoint.y);
        const D2D1_POINT_2F end =
            D2D1::Point2F(bounds.x + bounds.width * m_endPoint.x, bounds.y + bounds.height * m_endPoint.y);

        ID2D1LinearGradientBrush* brush = nullptr;
        const HRESULT result =
            target->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(start, end), collection, &brush);
        collection->Release();
        return SUCCEEDED(result) ? brush : nullptr;
    }

    Brush* Brush::Parse(const LKT::String& text)
    {
        const LKT::String value = LKT::StringUtil::Trim(text);
        Color solid{};
        if (Color::TryParse(value, solid))
            return new SolidColorBrush(solid);

        const LKT::String lower = LKT::StringUtil::ToLower(value);
        const LKT::String prefix(L"lineargradient(");
        if (lower.Length() <= prefix.Length() || !lower.StartsWith(prefix) || value.Back() != L')')
            return nullptr;

        const LKT::String body = value.SubString(prefix.Length(), value.Length() - prefix.Length() - 1);
        const LKT::StringArray parts = LKT::StringUtil::Split(body, L',');
        if (parts.Count() != 2 && parts.Count() != 6)
            return nullptr;

        Color startColor{};
        Color endColor{};
        if (!Color::TryParse(LKT::StringUtil::Trim(parts[0]), startColor) ||
            !Color::TryParse(LKT::StringUtil::Trim(parts[1]), endColor))
            return nullptr;

        Point start{0.0f, 0.0f};
        Point end{1.0f, 1.0f};
        if (parts.Count() == 6)
        {
            if (!LKT::StringUtil::TryParseFloat(LKT::StringUtil::Trim(parts[2]), start.x) ||
                !LKT::StringUtil::TryParseFloat(LKT::StringUtil::Trim(parts[3]), start.y) ||
                !LKT::StringUtil::TryParseFloat(LKT::StringUtil::Trim(parts[4]), end.x) ||
                !LKT::StringUtil::TryParseFloat(LKT::StringUtil::Trim(parts[5]), end.y))
                return nullptr;
        }

        return new LinearGradientBrush(startColor, endColor, start, end);
    }
}
