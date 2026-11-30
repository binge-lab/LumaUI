#include <LumaUI/UI/ColorPicker.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Graphics/Brush.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Core/Utility.h>
#include <Windows.h>
#include <d2d1helper.h>
#include <wchar.h>
#include <math.h>

namespace
{
    const LUI::Color PresetPalette[] = {LUI::Color::FromRgb(239, 68, 68),
                                        LUI::Color::FromRgb(249, 115, 22),
                                        LUI::Color::FromRgb(245, 158, 11),
                                        LUI::Color::FromRgb(34, 197, 94),
                                        LUI::Color::FromRgb(20, 184, 166),
                                        LUI::Color::FromRgb(6, 182, 212),
                                        LUI::Color::FromRgb(59, 130, 246),
                                        LUI::Color::FromRgb(99, 102, 241),
                                        LUI::Color::FromRgb(139, 92, 246),
                                        LUI::Color::FromRgb(236, 72, 153),
                                        LUI::Color::FromRgb(15, 23, 42),
                                        LUI::Color::FromRgb(255, 255, 255)};
    const int PresetPaletteCount = sizeof(PresetPalette) / sizeof(PresetPalette[0]);

    float Clamp01(float value)
    {
        if (value < 0.0f)
            return 0.0f;
        if (value > 1.0f)
            return 1.0f;
        return value;
    }

    int ClampInt(int value, int low, int high)
    {
        if (value < low)
            return low;
        if (value > high)
            return high;
        return value;
    }

    unsigned char Channel(float value)
    {
        return static_cast<unsigned char>(Clamp01(value) * 255.0f + 0.5f);
    }

    LUI::Color HsvToRgb(float hue, float saturation, float value, float alpha)
    {
        hue -= floorf(hue);
        saturation = Clamp01(saturation);
        value = Clamp01(value);

        if (saturation <= 0.00001f)
            return {value, value, value, Clamp01(alpha)};

        const float scaled = hue * 6.0f;
        const int sector = static_cast<int>(floorf(scaled));
        const float fraction = scaled - static_cast<float>(sector);
        const float p = value * (1.0f - saturation);
        const float q = value * (1.0f - saturation * fraction);
        const float t = value * (1.0f - saturation * (1.0f - fraction));

        LUI::Color result{};
        switch (sector % 6)
        {
            case 0:
                result = {value, t, p, alpha};
                break;
            case 1:
                result = {q, value, p, alpha};
                break;
            case 2:
                result = {p, value, t, alpha};
                break;
            case 3:
                result = {p, q, value, alpha};
                break;
            case 4:
                result = {t, p, value, alpha};
                break;
            default:
                result = {value, p, q, alpha};
                break;
        }
        result.a = Clamp01(alpha);
        return result;
    }

    void RgbToHsv(const LUI::Color& color, float& hue, float& saturation, float& value)
    {
        const float maximum = LKT::Max(color.r, LKT::Max(color.g, color.b));
        const float minimum = LKT::Min(color.r, LKT::Min(color.g, color.b));
        const float delta = maximum - minimum;

        value = maximum;
        saturation = maximum <= 0.00001f ? 0.0f : delta / maximum;
        if (delta <= 0.00001f)
        {
            hue = 0.0f;
            return;
        }

        if (maximum == color.r)
            hue = (color.g - color.b) / delta;
        else if (maximum == color.g)
            hue = 2.0f + (color.b - color.r) / delta;
        else
            hue = 4.0f + (color.r - color.g) / delta;

        hue /= 6.0f;
        if (hue < 0.0f)
            hue += 1.0f;
    }

    D2D1_COLOR_F NativeColor(const LUI::Color& color)
    {
        return D2D1::ColorF(color.r, color.g, color.b, color.a);
    }

    D2D1_RECT_F NativeRect(const LUI::Rect& rect)
    {
        return D2D1::RectF(rect.x, rect.y, rect.x + rect.width, rect.y + rect.height);
    }

    void DrawCheckerboard(LUI::RenderContext& context, const LUI::Rect& rect, float cellSize)
    {
        context.FillRectangle(rect, LUI::Color::FromRgb(255, 255, 255));
        bool alternateRow = false;
        for (float y = rect.y; y < rect.y + rect.height; y += cellSize)
        {
            bool alternate = alternateRow;
            for (float x = rect.x; x < rect.x + rect.width; x += cellSize)
            {
                if (alternate)
                {
                    const float w = LKT::Min(cellSize, rect.x + rect.width - x);
                    const float h = LKT::Min(cellSize, rect.y + rect.height - y);
                    context.FillRectangle({x, y, w, h}, LUI::Color::FromRgb(203, 213, 225));
                }
                alternate = !alternate;
            }
            alternateRow = !alternateRow;
        }
    }

    void DrawHueGradient(LUI::RenderContext& context, const LUI::Rect& rect)
    {
        ID2D1RenderTarget* target = context.NativeTarget();
        if (!target)
            return;

        D2D1_GRADIENT_STOP stops[7]{};
        const LUI::Color colors[7] = {LUI::Color::FromRgb(255, 0, 0),
                                      LUI::Color::FromRgb(255, 255, 0),
                                      LUI::Color::FromRgb(0, 255, 0),
                                      LUI::Color::FromRgb(0, 255, 255),
                                      LUI::Color::FromRgb(0, 0, 255),
                                      LUI::Color::FromRgb(255, 0, 255),
                                      LUI::Color::FromRgb(255, 0, 0)};
        for (int i = 0; i < 7; ++i)
        {
            stops[i].position = static_cast<float>(i) / 6.0f;
            stops[i].color = NativeColor(colors[i]);
        }

        ID2D1GradientStopCollection* collection = nullptr;
        if (FAILED(target->CreateGradientStopCollection(stops, 7, &collection)) || !collection)
            return;
        ID2D1LinearGradientBrush* brush = nullptr;
        const HRESULT result = target->CreateLinearGradientBrush(
            D2D1::LinearGradientBrushProperties(D2D1::Point2F(rect.x, rect.y),
                                                D2D1::Point2F(rect.x + rect.width, rect.y)),
            collection,
            &brush);
        collection->Release();
        if (SUCCEEDED(result) && brush)
        {
            target->FillRectangle(NativeRect(rect), brush);
            brush->Release();
        }
    }

    void DrawCircle(LUI::RenderContext& context,
                    LUI::Point center,
                    float radius,
                    const LUI::Color& fill,
                    const LUI::Color& stroke,
                    float strokeWidth)
    {
        ID2D1RenderTarget* target = context.NativeTarget();
        if (!target)
            return;
        ID2D1SolidColorBrush* fillBrush = nullptr;
        ID2D1SolidColorBrush* strokeBrush = nullptr;
        if (SUCCEEDED(target->CreateSolidColorBrush(NativeColor(fill), &fillBrush)) && fillBrush)
        {
            target->FillEllipse(D2D1::Ellipse(D2D1::Point2F(center.x, center.y), radius, radius), fillBrush);
            fillBrush->Release();
        }
        if (SUCCEEDED(target->CreateSolidColorBrush(NativeColor(stroke), &strokeBrush)) && strokeBrush)
        {
            target->DrawEllipse(
                D2D1::Ellipse(D2D1::Point2F(center.x, center.y), radius, radius), strokeBrush, strokeWidth);
            strokeBrush->Release();
        }
    }

    class ColorPalettePopup final : public LUI::Control
    {
    public:
        explicit ColorPalettePopup(LUI::ColorPicker* owner) : m_owner(owner)
        {
            SetFocusable(true);
            SetCornerRadius(10.0f);
            SetClipToBounds(true);
            if (m_owner)
            {
                m_initialColor = m_owner->SelectedColor();
                m_alpha = m_initialColor.a;
                RgbToHsv(m_initialColor, m_hue, m_saturation, m_value);
            }
        }

        LUI::CursorKind QueryCursor(LUI::Point point) const noexcept override
        {
            if (HitField(point) != 0)
                return LUI::CursorKind::IBeam;
            if (SaturationValueRect().Contains(point) || HueRect().Contains(point) || AlphaRect().Contains(point) ||
                InitialPreviewRect().Contains(point) || HitPreset(point) >= 0)
                return LUI::CursorKind::Hand;
            return LUI::CursorKind::Arrow;
        }

        void OnMouseCaptureLost() override
        {
            m_dragArea = 0;
            InvalidateVisual();
        }

        void OnMouseMove(LUI::MouseEventArgs& args) override
        {
            if (m_dragArea != 0 && args.leftButtonDown)
            {
                UpdateFromPoint(m_dragArea, args.position);
                args.handled = true;
                return;
            }
            m_hoverPreset = HitPreset(args.position);
            InvalidateVisual();
            args.handled = true;
        }

        void OnMouseLeave(LUI::MouseEventArgs& args) override
        {
            m_hoverPreset = -1;
            InvalidateVisual();
            args.handled = true;
        }

        void OnMouseDown(LUI::MouseEventArgs& args) override
        {
            Focus();
            if (SaturationValueRect().Contains(args.position))
            {
                EndEdit();
                m_dragArea = 1;
                UpdateFromPoint(1, args.position);
                args.handled = true;
                return;
            }
            if (HueRect().Contains(args.position))
            {
                EndEdit();
                m_dragArea = 2;
                UpdateFromPoint(2, args.position);
                args.handled = true;
                return;
            }
            if (AlphaRect().Contains(args.position))
            {
                EndEdit();
                m_dragArea = 3;
                UpdateFromPoint(3, args.position);
                args.handled = true;
                return;
            }

            const int field = HitField(args.position);
            if (field != 0)
            {
                BeginEdit(field);
                args.handled = true;
                return;
            }

            if (InitialPreviewRect().Contains(args.position))
            {
                EndEdit();
                SetFromColor(m_initialColor, true);
                args.handled = true;
                return;
            }

            const int preset = HitPreset(args.position);
            if (preset >= 0)
            {
                EndEdit();
                SetFromColor(PresetPalette[preset], true);
                args.handled = true;
                return;
            }

            EndEdit();
            args.handled = true;
        }

        void OnMouseUp(LUI::MouseEventArgs& args) override
        {
            if (m_dragArea != 0)
            {
                m_dragArea = 0;
                args.handled = true;
            }
        }

        void OnKeyDown(LUI::KeyEventArgs& args) override
        {
            if (m_activeField != 0)
            {
                if (args.virtualKey == VK_BACK)
                {
                    if (!m_editBuffer.IsEmpty())
                        m_editBuffer.Resize(m_editBuffer.Length() - 1);
                    m_replaceOnType = false;
                    ApplyEdit(false);
                    InvalidateVisual();
                    args.handled = true;
                    return;
                }
                if (args.virtualKey == VK_DELETE)
                {
                    m_editBuffer.Clear();
                    m_replaceOnType = false;
                    InvalidateVisual();
                    args.handled = true;
                    return;
                }
                if (args.virtualKey == VK_RETURN)
                {
                    ApplyEdit(true);
                    EndEdit();
                    args.handled = true;
                    return;
                }
                if (args.virtualKey == VK_ESCAPE)
                {
                    EndEdit();
                    args.handled = true;
                    return;
                }
            }
            else if (args.virtualKey == VK_ESCAPE && m_owner)
            {
                m_owner->SetOpen(false);
                args.handled = true;
            }
        }

        void OnTextInput(LUI::TextInputEventArgs& args) override
        {
            if (m_activeField == 0 || args.character < 0x20)
                return;
            const wchar_t c = args.character;
            const bool isDigit = c >= L'0' && c <= L'9';
            const bool isHex = isDigit || (c >= L'a' && c <= L'f') || (c >= L'A' && c <= L'F');
            if ((m_activeField == 1 && !isHex) || (m_activeField != 1 && !isDigit))
                return;

            const LKT::usize maximum = m_activeField == 1 ? 8 : 3;
            if (m_replaceOnType)
            {
                m_editBuffer.Clear();
                m_replaceOnType = false;
            }
            if (m_editBuffer.Length() < maximum)
                m_editBuffer.Append(c);
            ApplyEdit(false);
            InvalidateVisual();
            args.handled = true;
        }

    protected:
        LUI::Size MeasureOverride(const LUI::Size& availableSize) override
        {
            return {LKT::Min(availableSize.width, 372.0f), LKT::Min(availableSize.height, 440.0f)};
        }

        void OnRender(LUI::RenderContext& context) override
        {
            const LUI::Rect b = Bounds();
            const LUI::Color surface = ResolveThemeColor(LUI::ThemeColorRole::Surface, LUI::Color::FromRgb(17, 24, 39));
            const LUI::Color border = ResolveThemeColor(LUI::ThemeColorRole::Border, LUI::Color::FromRgb(71, 85, 105));
            context.FillRoundedRectangle(b, 10.0f, surface);
            context.DrawRoundedRectangle(b, 10.0f, border, 1.0f);

            const LUI::Rect sv = SaturationValueRect();
            const LUI::Color hueColor = HsvToRgb(m_hue, 1.0f, 1.0f, 1.0f);
            LUI::LinearGradientBrush whiteToHue(LUI::Color::White(), hueColor, {0.0f, 0.5f}, {1.0f, 0.5f});
            context.FillRectangle(sv, whiteToHue);
            LUI::LinearGradientBrush clearToBlack(
                LUI::Color::FromArgb(0, 0, 0, 0), LUI::Color::Black(), {0.5f, 0.0f}, {0.5f, 1.0f});
            context.FillRectangle(sv, clearToBlack);
            context.DrawRectangle(sv, border, 1.0f);

            const float selectorX = sv.x + m_saturation * sv.width;
            const float selectorY = sv.y + (1.0f - m_value) * sv.height;
            DrawCircle(context, {selectorX, selectorY}, 7.0f, LUI::Color::Transparent(), LUI::Color::White(), 2.2f);
            DrawCircle(context,
                       {selectorX, selectorY},
                       4.8f,
                       LUI::Color::Transparent(),
                       LUI::Color::FromRgb(15, 23, 42),
                       1.0f);

            const LUI::Rect hue = HueRect();
            DrawHueGradient(context, hue);
            context.DrawRectangle(hue, border, 1.0f);
            DrawBarThumb(context, hue, m_hue);

            const LUI::Rect alpha = AlphaRect();
            DrawCheckerboard(context, alpha, 7.0f);
            const LUI::Color opaque = HsvToRgb(m_hue, m_saturation, m_value, 1.0f);
            LUI::Color transparent = opaque;
            transparent.a = 0.0f;
            LUI::LinearGradientBrush alphaGradient(transparent, opaque, {0.0f, 0.5f}, {1.0f, 0.5f});
            context.FillRectangle(alpha, alphaGradient);
            context.DrawRectangle(alpha, border, 1.0f);
            DrawBarThumb(context, alpha, m_alpha);

            DrawPreviews(context);
            DrawFields(context);
            DrawPresets(context);
        }

    private:
        LUI::Rect SaturationValueRect() const
        {
            const LUI::Rect b = Bounds();
            return {b.x + 16.0f, b.y + 16.0f, b.width - 32.0f, 190.0f};
        }

        LUI::Rect HueRect() const
        {
            const LUI::Rect b = Bounds();
            return {b.x + 16.0f, b.y + 220.0f, b.width - 32.0f, 14.0f};
        }

        LUI::Rect AlphaRect() const
        {
            const LUI::Rect b = Bounds();
            return {b.x + 16.0f, b.y + 248.0f, b.width - 32.0f, 14.0f};
        }

        LUI::Rect CurrentPreviewRect() const
        {
            const LUI::Rect b = Bounds();
            return {b.x + 16.0f, b.y + 278.0f, 44.0f, 34.0f};
        }

        LUI::Rect InitialPreviewRect() const
        {
            const LUI::Rect b = Bounds();
            return {b.x + 72.0f, b.y + 278.0f, 44.0f, 34.0f};
        }

        LUI::Rect FieldRect(int field) const
        {
            const LUI::Rect b = Bounds();
            const float y = b.y + 350.0f;
            if (field == 1)
                return {b.x + 16.0f, y, 116.0f, 34.0f};
            const float x = b.x + 140.0f + static_cast<float>(field - 2) * 52.0f;
            return {x, y, 46.0f, 34.0f};
        }

        LUI::Rect PresetRect(int index) const
        {
            const LUI::Rect b = Bounds();
            return {b.x + 16.0f + static_cast<float>(index) * 28.0f, b.y + 400.0f, 24.0f, 24.0f};
        }

        int HitPreset(LUI::Point point) const
        {
            for (int i = 0; i < PresetPaletteCount; ++i)
                if (PresetRect(i).Contains(point))
                    return i;
            return -1;
        }

        int HitField(LUI::Point point) const
        {
            for (int i = 1; i <= 5; ++i)
                if (FieldRect(i).Contains(point))
                    return i;
            return 0;
        }

        void UpdateFromPoint(int area, LUI::Point point)
        {
            if (area == 1)
            {
                const LUI::Rect rect = SaturationValueRect();
                m_saturation = Clamp01((point.x - rect.x) / rect.width);
                m_value = Clamp01(1.0f - (point.y - rect.y) / rect.height);
            }
            else if (area == 2)
            {
                const LUI::Rect rect = HueRect();
                m_hue = Clamp01((point.x - rect.x) / rect.width);
            }
            else if (area == 3)
            {
                const LUI::Rect rect = AlphaRect();
                m_alpha = Clamp01((point.x - rect.x) / rect.width);
            }
            Commit();
        }

        void SetFromColor(const LUI::Color& color, bool notify)
        {
            m_alpha = Clamp01(color.a);
            RgbToHsv(color, m_hue, m_saturation, m_value);
            if (notify)
                Commit();
            else
                InvalidateVisual();
        }

        void Commit()
        {
            if (m_owner)
                m_owner->SetColor(HsvToRgb(m_hue, m_saturation, m_value, m_alpha));
            InvalidateVisual();
        }

        void BeginEdit(int field)
        {
            m_activeField = field;
            m_replaceOnType = true;
            FormatRawField(field, m_editBuffer);
            InvalidateVisual();
        }

        void EndEdit()
        {
            m_activeField = 0;
            m_editBuffer.Clear();
            m_replaceOnType = false;
            InvalidateVisual();
        }

        void FormatRawField(int field, LKT::String& result) const
        {
            const LUI::Color color = HsvToRgb(m_hue, m_saturation, m_value, m_alpha);
            wchar_t text[24]{};
            if (field == 1)
            {
                if (m_alpha < 0.999f)
                    swprintf(text,
                             24,
                             L"%02X%02X%02X%02X",
                             Channel(m_alpha),
                             Channel(color.r),
                             Channel(color.g),
                             Channel(color.b));
                else
                    swprintf(text, 24, L"%02X%02X%02X", Channel(color.r), Channel(color.g), Channel(color.b));
            }
            else if (field == 2)
                swprintf(text, 24, L"%u", static_cast<unsigned int>(Channel(color.r)));
            else if (field == 3)
                swprintf(text, 24, L"%u", static_cast<unsigned int>(Channel(color.g)));
            else if (field == 4)
                swprintf(text, 24, L"%u", static_cast<unsigned int>(Channel(color.b)));
            else
                swprintf(text, 24, L"%u", static_cast<unsigned int>(m_alpha * 100.0f + 0.5f));
            result = text;
        }

        LKT::String DisplayField(int field) const
        {
            if (field == m_activeField)
                return m_editBuffer;
            LKT::String result;
            FormatRawField(field, result);
            if (field == 1)
            {
                LKT::String withHash(L"#");
                withHash.Append(result);
                return withHash;
            }
            return result;
        }

        void ApplyEdit(bool final)
        {
            if (m_activeField == 0 || m_editBuffer.IsEmpty())
                return;
            if (m_activeField == 1)
            {
                if (m_editBuffer.Length() != 6 && m_editBuffer.Length() != 8)
                {
                    if (final)
                        FormatRawField(1, m_editBuffer);
                    return;
                }
                LKT::String encoded(L"#");
                encoded.Append(m_editBuffer);
                LUI::Color parsed{};
                if (LUI::Color::TryParse(encoded, parsed))
                    SetFromColor(parsed, true);
                return;
            }

            wchar_t* end = nullptr;
            long parsed = wcstol(m_editBuffer.CStr(), &end, 10);
            if (end == m_editBuffer.CStr() || *end != L'\0')
                return;
            if (m_activeField == 5)
            {
                parsed = ClampInt(static_cast<int>(parsed), 0, 100);
                m_alpha = static_cast<float>(parsed) / 100.0f;
                Commit();
                return;
            }

            parsed = ClampInt(static_cast<int>(parsed), 0, 255);
            LUI::Color color = HsvToRgb(m_hue, m_saturation, m_value, m_alpha);
            const float normalized = static_cast<float>(parsed) / 255.0f;
            if (m_activeField == 2)
                color.r = normalized;
            else if (m_activeField == 3)
                color.g = normalized;
            else if (m_activeField == 4)
                color.b = normalized;
            SetFromColor(color, true);
        }

        void DrawBarThumb(LUI::RenderContext& context, const LUI::Rect& bar, float position)
        {
            const float x = bar.x + Clamp01(position) * bar.width;
            const LUI::Rect outer{x - 4.0f, bar.y - 3.0f, 8.0f, bar.height + 6.0f};
            context.FillRoundedRectangle(
                outer, 4.0f, ResolveThemeColor(LUI::ThemeColorRole::Surface, LUI::Color::FromRgb(248, 250, 252)));
            context.DrawRoundedRectangle(
                outer, 4.0f, ResolveThemeColor(LUI::ThemeColorRole::Border, LUI::Color::FromRgb(15, 23, 42)), 1.0f);
        }

        void DrawPreviewSwatch(LUI::RenderContext& context, const LUI::Rect& rect, const LUI::Color& color)
        {
            DrawCheckerboard(context, rect, 7.0f);
            context.FillRectangle(rect, color);
            context.DrawRectangle(
                rect, ResolveThemeColor(LUI::ThemeColorRole::Border, LUI::Color::FromRgb(100, 116, 139)), 1.0f);
        }

        void DrawPreviews(LUI::RenderContext& context)
        {
            const LUI::Rect current = CurrentPreviewRect();
            const LUI::Rect initial = InitialPreviewRect();
            DrawPreviewSwatch(context, current, HsvToRgb(m_hue, m_saturation, m_value, m_alpha));
            DrawPreviewSwatch(context, initial, m_initialColor);
            context.DrawText(LKT::String(L"Current"),
                             {current.x, current.y + current.height + 1.0f, current.width, 16.0f},
                             10.0f,
                             ResolveThemeColor(LUI::ThemeColorRole::MutedText, LUI::Color::FromRgb(148, 163, 184)),
                             DWRITE_TEXT_ALIGNMENT_CENTER,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            context.DrawText(LKT::String(L"Original"),
                             {initial.x, initial.y + initial.height + 1.0f, initial.width, 16.0f},
                             10.0f,
                             ResolveThemeColor(LUI::ThemeColorRole::MutedText, LUI::Color::FromRgb(148, 163, 184)),
                             DWRITE_TEXT_ALIGNMENT_CENTER,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

            const LUI::Color color = HsvToRgb(m_hue, m_saturation, m_value, m_alpha);
            wchar_t rgba[96]{};
            swprintf(rgba,
                     96,
                     L"rgba(%u, %u, %u, %.2f)",
                     static_cast<unsigned int>(Channel(color.r)),
                     static_cast<unsigned int>(Channel(color.g)),
                     static_cast<unsigned int>(Channel(color.b)),
                     m_alpha);
            const LUI::Rect b = Bounds();
            context.DrawText(LKT::String(rgba),
                             {b.x + 132.0f, b.y + 279.0f, b.width - 148.0f, 30.0f},
                             12.0f,
                             ResolveThemeColor(LUI::ThemeColorRole::Text, LUI::Color::FromRgb(203, 213, 225)),
                             DWRITE_TEXT_ALIGNMENT_LEADING,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }

        void DrawFields(LUI::RenderContext& context)
        {
            const wchar_t* labels[5] = {L"HEX", L"R", L"G", L"B", L"A%"};
            for (int field = 1; field <= 5; ++field)
            {
                const LUI::Rect rect = FieldRect(field);
                context.DrawText(LKT::String(labels[field - 1]),
                                 {rect.x, rect.y - 18.0f, rect.width, 16.0f},
                                 10.0f,
                                 ResolveThemeColor(LUI::ThemeColorRole::MutedText, LUI::Color::FromRgb(148, 163, 184)),
                                 DWRITE_TEXT_ALIGNMENT_CENTER,
                                 DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                context.FillRoundedRectangle(
                    rect, 5.0f, ResolveThemeColor(LUI::ThemeColorRole::SurfaceHover, LUI::Color::FromRgb(30, 41, 59)));
                context.DrawRoundedRectangle(
                    rect,
                    5.0f,
                    field == m_activeField
                        ? ResolveThemeColor(LUI::ThemeColorRole::Focus, LUI::Color::FromRgb(56, 189, 248))
                        : ResolveThemeColor(LUI::ThemeColorRole::Border, LUI::Color::FromRgb(71, 85, 105)),
                    field == m_activeField ? 1.6f : 1.0f);
                context.DrawText(DisplayField(field),
                                 rect,
                                 field == 1 ? 12.0f : 12.0f,
                                 ResolveThemeColor(LUI::ThemeColorRole::Text, LUI::Color::FromRgb(226, 232, 240)),
                                 DWRITE_TEXT_ALIGNMENT_CENTER,
                                 DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            }
        }

        void DrawPresets(LUI::RenderContext& context)
        {
            for (int i = 0; i < PresetPaletteCount; ++i)
            {
                const LUI::Rect rect = PresetRect(i);
                if (i == m_hoverPreset)
                    context.FillRectangle(
                        {rect.x - 2.0f, rect.y - 2.0f, rect.width + 4.0f, rect.height + 4.0f},
                        ResolveThemeColor(LUI::ThemeColorRole::Border, LUI::Color::FromRgb(71, 85, 105)));
                DrawPreviewSwatch(context, rect, PresetPalette[i]);
            }
        }

        LUI::ColorPicker* m_owner = nullptr;
        LUI::Color m_initialColor = LUI::Color::White();
        float m_hue = 0.0f;
        float m_saturation = 0.0f;
        float m_value = 1.0f;
        float m_alpha = 1.0f;
        int m_dragArea = 0;
        int m_hoverPreset = -1;
        int m_activeField = 0;
        bool m_replaceOnType = false;
        LKT::String m_editBuffer;
    };
}

namespace LUI
{
    ColorPicker::ColorPicker()
    {
        SetFocusable(true);
        SetCornerRadius(8.0f);
        SetClipToBounds(true);
        SetPadding(Thickness(10.0f, 6.0f, 30.0f, 6.0f));
        SetBorderEnabled(true);
        SetBorderThickness(1.0f);
        SetFocusBorderThickness(2.0f);
    }

    LKT::String ColorPicker::Value() const
    {
        wchar_t text[16]{};
        if (m_color.a < 0.999f)
            swprintf(text,
                     16,
                     L"#%02X%02X%02X%02X",
                     Channel(m_color.a),
                     Channel(m_color.r),
                     Channel(m_color.g),
                     Channel(m_color.b));
        else
            swprintf(text, 16, L"#%02X%02X%02X", Channel(m_color.r), Channel(m_color.g), Channel(m_color.b));
        return LKT::String(text);
    }

    void ColorPicker::SetValue(const LKT::String& value)
    {
        Color color{};
        if (Color::TryParse(value, color))
            SetColor(color);
    }

    void ColorPicker::SetColor(const Color& value)
    {
        if (!CheckAccess())
            return;
        if (m_color.r == value.r && m_color.g == value.g && m_color.b == value.b && m_color.a == value.a)
            return;
        m_color = value;
        NotifyPropertyChanged(L"Color");
        NotifyPropertyChanged(L"Value");
        InvalidateVisual();
        if (m_changed)
            m_changed(*this, m_color, m_changedContext);
    }

    bool ColorPicker::IsOpen() const noexcept
    {
        return OwningWindow() && OwningWindow()->IsPopupOpenFor(this);
    }

    void ColorPicker::SetOpen(bool value)
    {
        if (!CheckAccess() || !OwningWindow())
            return;
        if (!value)
        {
            if (IsOpen())
                OwningWindow()->ClosePopup();
            return;
        }
        if (IsOpen())
            return;
        ColorPalettePopup* popup = new ColorPalettePopup(this);
        Rect r{Bounds().x, Bounds().y + Bounds().height + 2.0f, 372.0f, 440.0f};
        OwningWindow()->ShowPopup(popup, r, this);
    }

    void ColorPicker::OnMouseDown(MouseEventArgs& args)
    {
        Focus();
        SetOpen(!IsOpen());
        args.handled = true;
    }

    void ColorPicker::OnKeyDown(KeyEventArgs& args)
    {
        if (args.virtualKey == VK_RETURN || args.virtualKey == VK_SPACE || args.virtualKey == VK_F4)
        {
            SetOpen(!IsOpen());
            args.handled = true;
        }
        else if (args.virtualKey == VK_ESCAPE && IsOpen())
        {
            SetOpen(false);
            args.handled = true;
        }
    }

    bool ColorPicker::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    {
        if (!Focusable() || Bounds().width <= 0.0f || Bounds().height <= 0.0f)
            return false;
        rect = Bounds();
        cornerRadius = CornerRadius();
        return true;
    }

    Size ColorPicker::MeasureOverride(const Size& availableSize)
    {
        return {LKT::Min(availableSize.width, 220.0f), LKT::Min(availableSize.height, 42.0f)};
    }

    void ColorPicker::OnRender(RenderContext& context)
    {
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        const Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(148, 163, 184));
        const Color text = EffectiveForeground();
        const Color muted = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184));
        const Rect b = Bounds();
        Rect swatch{b.x + 10, b.y + (b.height - 24.0f) * 0.5f, 32.0f, 24.0f};
        DrawCheckerboard(context, swatch, 6.0f);
        context.FillRectangle(swatch, m_color);
        context.DrawRectangle(swatch, border, 1.0f);
        context.DrawText(Value(),
                         {swatch.x + 44, b.y, b.width - 82, b.height},
                         14.0f,
                         text,
                         DWRITE_TEXT_ALIGNMENT_LEADING,
                         DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        const float iconSize = 16.0f;
        const Rect icon{b.x + b.width - 25.0f, b.y + (b.height - iconSize) * 0.5f, iconSize, iconSize};
        Icon::DrawNamed(context, L"Down", icon, muted);
    }

    CursorKind ColorPicker::QueryCursor(Point) const noexcept
    {
        return CursorKind::Hand;
    }

}
