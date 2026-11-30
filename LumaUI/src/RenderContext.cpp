#include <LumaUI/Graphics/RenderContext.h>
#include <LumaKit/Core/Utility.h>
#include <d2d1helper.h>
#include <math.h>
#include <wchar.h>
#include <wctype.h>

namespace
{
    D2D1_COLOR_F NativeColor(const LUI::Color& value)
    {
        return D2D1::ColorF(value.r, value.g, value.b, value.a);
    }

    D2D1_RECT_F NativeRect(const LUI::Rect& value)
    {
        return D2D1::RectF(value.x, value.y, value.x + value.width, value.y + value.height);
    }

    struct RoundedClipState
    {
        ID2D1Layer* layer = nullptr;
        ID2D1Geometry* geometry = nullptr;
        bool axisAligned = false;
    };

    struct CullState
    {
        LUI::Rect previous{};
        bool hadPrevious = false;
    };

    LUI::Rect IntersectRect(const LUI::Rect& a, const LUI::Rect& b) noexcept
    {
        const float left = LKT::Max(a.x, b.x);
        const float top = LKT::Max(a.y, b.y);
        const float right = LKT::Min(a.x + a.width, b.x + b.width);
        const float bottom = LKT::Min(a.y + a.height, b.y + b.height);
        return {left, top, LKT::Max(0.0f, right - left), LKT::Max(0.0f, bottom - top)};
    }

    D2D1_DASH_STYLE NativeDashStyle(LUI::StrokeStyle style)
    {
        switch (style)
        {
            case LUI::StrokeStyle::Dash:
                return D2D1_DASH_STYLE_DASH;
            case LUI::StrokeStyle::Dot:
                return D2D1_DASH_STYLE_DOT;
            case LUI::StrokeStyle::DashDot:
                return D2D1_DASH_STYLE_DASH_DOT;
            case LUI::StrokeStyle::DashDotDot:
                return D2D1_DASH_STYLE_DASH_DOT_DOT;
            default:
                return D2D1_DASH_STYLE_SOLID;
        }
    }

    ID2D1StrokeStyle* CreateNativeStrokeStyle(ID2D1RenderTarget* target, LUI::StrokeStyle style)
    {
        if (!target || style == LUI::StrokeStyle::Solid)
            return nullptr;
        ID2D1Factory* factory = nullptr;
        target->GetFactory(&factory);
        if (!factory)
            return nullptr;
        D2D1_STROKE_STYLE_PROPERTIES properties{};
        const bool dotted = style == LUI::StrokeStyle::Dot;
        properties.startCap = dotted ? D2D1_CAP_STYLE_ROUND : D2D1_CAP_STYLE_FLAT;
        properties.endCap = dotted ? D2D1_CAP_STYLE_ROUND : D2D1_CAP_STYLE_FLAT;
        properties.dashCap = dotted ? D2D1_CAP_STYLE_ROUND : D2D1_CAP_STYLE_FLAT;
        properties.lineJoin = D2D1_LINE_JOIN_MITER;
        properties.miterLimit = 10.0f;
        properties.dashStyle = NativeDashStyle(style);
        properties.dashOffset = 0.0f;
        ID2D1StrokeStyle* stroke = nullptr;
        factory->CreateStrokeStyle(properties, nullptr, 0, &stroke);
        factory->Release();
        return stroke;
    }

    LUI::Point RoundedRectPointAt(const LUI::Rect& rect, float radius, float distance, float perimeter)
    {
        const float r = LKT::Min(LKT::Max(0.0f, radius), LKT::Min(rect.width, rect.height) * 0.5f);
        const float straightW = LKT::Max(0.0f, rect.width - r * 2.0f);
        const float straightH = LKT::Max(0.0f, rect.height - r * 2.0f);
        const float arc = 3.14159265358979323846f * 0.5f * r;
        while (distance < 0.0f)
            distance += perimeter;
        while (distance >= perimeter)
            distance -= perimeter;
        float d = distance;
        if (d <= straightW)
            return {rect.x + r + d, rect.y};
        d -= straightW;
        if (d <= arc && r > 0.0f)
        {
            const float a = -1.57079632679f + (d / arc) * 1.57079632679f;
            return {rect.x + rect.width - r + cosf(a) * r, rect.y + r + sinf(a) * r};
        }
        d -= arc;
        if (d <= straightH)
            return {rect.x + rect.width, rect.y + r + d};
        d -= straightH;
        if (d <= arc && r > 0.0f)
        {
            const float a = (d / arc) * 1.57079632679f;
            return {rect.x + rect.width - r + cosf(a) * r, rect.y + rect.height - r + sinf(a) * r};
        }
        d -= arc;
        if (d <= straightW)
            return {rect.x + rect.width - r - d, rect.y + rect.height};
        d -= straightW;
        if (d <= arc && r > 0.0f)
        {
            const float a = 1.57079632679f + (d / arc) * 1.57079632679f;
            return {rect.x + r + cosf(a) * r, rect.y + rect.height - r + sinf(a) * r};
        }
        d -= arc;
        if (d <= straightH)
            return {rect.x, rect.y + rect.height - r - d};
        d -= straightH;
        if (r > 0.0f)
        {
            const float a = 3.14159265359f + (d / arc) * 1.57079632679f;
            return {rect.x + r + cosf(a) * r, rect.y + r + sinf(a) * r};
        }
        return {rect.x, rect.y};
    }

    void SkipSvgSeparators(const wchar_t*& cursor)
    {
        while (cursor && *cursor && (iswspace(*cursor) || *cursor == L','))
            ++cursor;
    }

    bool ReadSvgNumber(const wchar_t*& cursor, float& value)
    {
        SkipSvgSeparators(cursor);
        if (!cursor || !*cursor)
            return false;
        wchar_t* end = nullptr;
        value = wcstof(cursor, &end);
        if (!end || end == cursor)
            return false;
        cursor = end;
        SkipSvgSeparators(cursor);
        return true;
    }

    bool IsSvgCommand(wchar_t ch)
    {
        switch (ch)
        {
            case L'M':
            case L'm':
            case L'L':
            case L'l':
            case L'H':
            case L'h':
            case L'V':
            case L'v':
            case L'C':
            case L'c':
            case L'S':
            case L's':
            case L'Q':
            case L'q':
            case L'T':
            case L't':
            case L'A':
            case L'a':
            case L'Z':
            case L'z':
                return true;
            default:
                return false;
        }
    }

    D2D1_POINT_2F SvgPoint(
        float x, float y, const LUI::Rect& rect, float viewBoxWidth, float viewBoxHeight, float rotationDegrees)
    {
        const float sx = rect.width / LKT::Max(0.001f, viewBoxWidth);
        const float sy = rect.height / LKT::Max(0.001f, viewBoxHeight);
        const float scale = LKT::Min(sx, sy);
        float px = rect.x + (rect.width - viewBoxWidth * scale) * 0.5f + x * scale;
        float py = rect.y + (rect.height - viewBoxHeight * scale) * 0.5f + y * scale;
        if (rotationDegrees != 0.0f)
        {
            const float radians = rotationDegrees * 3.14159265358979323846f / 180.0f;
            const float c = cosf(radians);
            const float sn = sinf(radians);
            const float cx = rect.x + rect.width * 0.5f;
            const float cy = rect.y + rect.height * 0.5f;
            const float dx = px - cx;
            const float dy = py - cy;
            px = cx + dx * c - dy * sn;
            py = cy + dx * sn + dy * c;
        }
        return D2D1::Point2F(px, py);
    }

    float SvgUniformScale(const LUI::Rect& rect, float viewBoxWidth, float viewBoxHeight)
    {
        const float sx = rect.width / LKT::Max(0.001f, viewBoxWidth);
        const float sy = rect.height / LKT::Max(0.001f, viewBoxHeight);
        return LKT::Min(sx, sy);
    }

    ID2D1StrokeStyle* CreateSvgStrokeStyle(ID2D1RenderTarget* target)
    {
        if (!target)
            return nullptr;
        ID2D1Factory* factory = nullptr;
        target->GetFactory(&factory);
        if (!factory)
            return nullptr;
        D2D1_STROKE_STYLE_PROPERTIES properties{};
        properties.startCap = D2D1_CAP_STYLE_ROUND;
        properties.endCap = D2D1_CAP_STYLE_ROUND;
        properties.dashCap = D2D1_CAP_STYLE_ROUND;
        properties.lineJoin = D2D1_LINE_JOIN_ROUND;
        properties.miterLimit = 4.0f;
        properties.dashStyle = D2D1_DASH_STYLE_SOLID;
        properties.dashOffset = 0.0f;
        ID2D1StrokeStyle* stroke = nullptr;
        factory->CreateStrokeStyle(properties, nullptr, 0, &stroke);
        factory->Release();
        return stroke;
    }

    IDWriteTextFormat* CreateFormat(IDWriteFactory* factory,
                                    float fontSize,
                                    DWRITE_TEXT_ALIGNMENT alignment,
                                    DWRITE_PARAGRAPH_ALIGNMENT paragraphAlignment,
                                    bool wrap)
    {
        if (!factory)
            return nullptr;
        IDWriteTextFormat* format = nullptr;
        if (FAILED(factory->CreateTextFormat(L"Segoe UI",
                                             nullptr,
                                             DWRITE_FONT_WEIGHT_NORMAL,
                                             DWRITE_FONT_STYLE_NORMAL,
                                             DWRITE_FONT_STRETCH_NORMAL,
                                             fontSize,
                                             L"en-us",
                                             &format)))
            return nullptr;
        format->SetTextAlignment(alignment);
        format->SetParagraphAlignment(paragraphAlignment);
        format->SetWordWrapping(wrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
        return format;
    }

    IDWriteTextLayout* CreateLayout(
        IDWriteFactory* factory, const LKT::String& text, float fontSize, float width, float height, bool wrap)
    {
        IDWriteTextFormat* format =
            CreateFormat(factory, fontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR, wrap);
        if (!format)
            return nullptr;
        IDWriteTextLayout* layout = nullptr;
        factory->CreateTextLayout(text.CStr(),
                                  static_cast<UINT32>(text.Length()),
                                  format,
                                  LKT::Max(1.0f, width),
                                  LKT::Max(1.0f, height),
                                  &layout);
        format->Release();
        return layout;
    }
}

namespace LUI
{
    RenderContext::RenderContext(ID2D1RenderTarget* target,
                                 IDWriteFactory* dwriteFactory,
                                 unsigned long long renderPassId) noexcept
        : m_target(target), m_dwriteFactory(dwriteFactory), m_renderPassId(renderPassId)
    {
        if (m_target)
        {
            const D2D1_SIZE_F size = m_target->GetSize();
            m_cullBounds = {0.0f, 0.0f, size.width, size.height};
            m_hasCullBounds = size.width > 0.0f && size.height > 0.0f;
        }
    }

    RenderContext::~RenderContext()
    {
        while (!m_roundedClipStates.IsEmpty())
            PopRoundedClip();
        while (!m_transformStates.IsEmpty())
            PopTransform();
        while (!m_opacityLayers.IsEmpty())
            PopOpacity();
        while (!m_cullStates.IsEmpty())
        {
            CullState* state = static_cast<CullState*>(m_cullStates.At(m_cullStates.Count() - 1));
            m_cullStates.RemoveAt(m_cullStates.Count() - 1);
            delete state;
        }
    }

    bool RenderContext::IsRectVisible(const Rect& rect, float inflate) const noexcept
    {
        if (rect.width <= 0.0f || rect.height <= 0.0f)
            return false;
        if (!m_hasCullBounds)
            return true;
        const float amount = LKT::Max(0.0f, inflate);
        const Rect expanded{rect.x - amount, rect.y - amount, rect.width + amount * 2.0f, rect.height + amount * 2.0f};
        return expanded.x < m_cullBounds.x + m_cullBounds.width && expanded.x + expanded.width > m_cullBounds.x &&
               expanded.y < m_cullBounds.y + m_cullBounds.height && expanded.y + expanded.height > m_cullBounds.y;
    }

    void RenderContext::PushCullBounds(const Rect& rect)
    {
        CullState* state = new CullState();
        if (!state)
            return;
        state->previous = m_cullBounds;
        state->hadPrevious = m_hasCullBounds;
        if (!m_cullStates.Add(state))
        {
            delete state;
            return;
        }
        m_cullBounds = m_hasCullBounds ? IntersectRect(m_cullBounds, rect) : rect;
        m_hasCullBounds = true;
    }

    void RenderContext::PopCullBounds()
    {
        if (m_cullStates.IsEmpty())
            return;
        const LKT::usize index = m_cullStates.Count() - 1;
        CullState* state = static_cast<CullState*>(m_cullStates.At(index));
        m_cullStates.RemoveAt(index);
        if (!state)
            return;
        m_cullBounds = state->previous;
        m_hasCullBounds = state->hadPrevious;
        delete state;
    }

    void RenderContext::FillRectangle(const Rect& rect, const Color& color)
    {
        SolidColorBrush brush(color);
        FillRectangle(rect, brush);
    }

    void RenderContext::FillRectangle(const Rect& rect, const Brush& brush)
    {
        if (!m_target)
            return;
        ID2D1Brush* nativeBrush = brush.CreateNativeBrush(m_target, rect);
        if (!nativeBrush)
            return;
        m_target->FillRectangle(NativeRect(rect), nativeBrush);
        nativeBrush->Release();
    }

    void RenderContext::FillRoundedRectangle(const Rect& rect, float radius, const Color& color)
    {
        SolidColorBrush brush(color);
        FillRoundedRectangle(rect, radius, brush);
    }

    void RenderContext::FillRoundedRectangle(const Rect& rect, float radius, const Brush& brush)
    {
        if (!m_target)
            return;
        ID2D1Brush* nativeBrush = brush.CreateNativeBrush(m_target, rect);
        if (!nativeBrush)
            return;
        const D2D1_ROUNDED_RECT rounded{NativeRect(rect), radius, radius};
        m_target->FillRoundedRectangle(rounded, nativeBrush);
        nativeBrush->Release();
    }

    void RenderContext::DrawRectangle(const Rect& rect, const Color& color, float strokeWidth, StrokeStyle strokeStyle)
    {
        if (!m_target || color.a <= 0.0f)
            return;
        ID2D1SolidColorBrush* brush = nullptr;
        if (SUCCEEDED(m_target->CreateSolidColorBrush(NativeColor(color), &brush)))
        {
            ID2D1StrokeStyle* nativeStroke = CreateNativeStrokeStyle(m_target, strokeStyle);
            m_target->DrawRectangle(NativeRect(rect), brush, strokeWidth, nativeStroke);
            if (nativeStroke)
                nativeStroke->Release();
            brush->Release();
        }
    }

    void RenderContext::DrawRoundedRectangle(
        const Rect& rect, float radius, const Color& color, float strokeWidth, StrokeStyle strokeStyle)
    {
        if (!m_target || color.a <= 0.0f)
            return;
        ID2D1SolidColorBrush* brush = nullptr;
        if (SUCCEEDED(m_target->CreateSolidColorBrush(NativeColor(color), &brush)))
        {
            const D2D1_ROUNDED_RECT rounded{NativeRect(rect), radius, radius};
            ID2D1StrokeStyle* nativeStroke = CreateNativeStrokeStyle(m_target, strokeStyle);
            m_target->DrawRoundedRectangle(rounded, brush, strokeWidth, nativeStroke);
            if (nativeStroke)
                nativeStroke->Release();
            brush->Release();
        }
    }

    void RenderContext::DrawLine(Point start, Point end, const Color& color, float strokeWidth, StrokeStyle strokeStyle)
    {
        if (!m_target || color.a <= 0.0f)
            return;
        ID2D1SolidColorBrush* brush = nullptr;
        if (SUCCEEDED(m_target->CreateSolidColorBrush(NativeColor(color), &brush)))
        {
            ID2D1StrokeStyle* nativeStroke = CreateNativeStrokeStyle(m_target, strokeStyle);
            m_target->DrawLine(
                D2D1::Point2F(start.x, start.y), D2D1::Point2F(end.x, end.y), brush, strokeWidth, nativeStroke);
            if (nativeStroke)
                nativeStroke->Release();
            brush->Release();
        }
    }

    ID2D1PathGeometry* RenderContext::CreateSvgPathGeometry(const wchar_t* pathData,
                                                            const Rect& rect,
                                                            float viewBoxWidth,
                                                            float viewBoxHeight,
                                                            bool filled,
                                                            float rotationDegrees) const
    {
        if (!m_target || !pathData || !*pathData || rect.width <= 0.0f || rect.height <= 0.0f || viewBoxWidth <= 0.0f ||
            viewBoxHeight <= 0.0f)
            return nullptr;
        ID2D1Factory* factory = nullptr;
        m_target->GetFactory(&factory);
        if (!factory)
            return nullptr;
        ID2D1PathGeometry* geometry = nullptr;
        const HRESULT createHr = factory->CreatePathGeometry(&geometry);
        factory->Release();
        if (FAILED(createHr) || !geometry)
            return nullptr;

        ID2D1GeometrySink* sink = nullptr;
        if (FAILED(geometry->Open(&sink)) || !sink)
        {
            geometry->Release();
            return nullptr;
        }
        sink->SetFillMode(D2D1_FILL_MODE_WINDING);

        const wchar_t* cursor = pathData;
        wchar_t command = 0;
        float currentX = 0.0f, currentY = 0.0f;
        float figureStartX = 0.0f, figureStartY = 0.0f;
        float lastCubicX = 0.0f, lastCubicY = 0.0f;
        float lastQuadraticX = 0.0f, lastQuadraticY = 0.0f;
        bool hasLastCubic = false, hasLastQuadratic = false;
        bool figureOpen = false;
        bool ok = true;

        while (cursor && *cursor)
        {
            SkipSvgSeparators(cursor);
            if (!*cursor)
                break;
            if (IsSvgCommand(*cursor))
                command = *cursor++;
            else if (command == 0)
            {
                ok = false;
                break;
            }

            const bool relative = command >= L'a' && command <= L'z';
            const wchar_t upper = relative ? static_cast<wchar_t>(command - (L'a' - L'A')) : command;
            float a = 0, b = 0, c = 0, d = 0, e = 0, f = 0;

            if (upper == L'Z')
            {
                if (figureOpen)
                {
                    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                    currentX = figureStartX;
                    currentY = figureStartY;
                    figureOpen = false;
                    hasLastCubic = false;
                    hasLastQuadratic = false;
                }
                command = 0;
                continue;
            }
            if (upper == L'M')
            {
                if (!ReadSvgNumber(cursor, a) || !ReadSvgNumber(cursor, b))
                {
                    ok = false;
                    break;
                }
                if (relative)
                {
                    a += currentX;
                    b += currentY;
                }
                if (figureOpen)
                    sink->EndFigure(D2D1_FIGURE_END_OPEN);
                sink->BeginFigure(SvgPoint(a, b, rect, viewBoxWidth, viewBoxHeight, rotationDegrees),
                                  filled ? D2D1_FIGURE_BEGIN_FILLED : D2D1_FIGURE_BEGIN_HOLLOW);
                figureOpen = true;
                currentX = a;
                currentY = b;
                figureStartX = a;
                figureStartY = b;
                hasLastCubic = false;
                hasLastQuadratic = false;
                command = relative ? L'l' : L'L';
                continue;
            }
            if (!figureOpen)
            {
                ok = false;
                break;
            }
            if (upper == L'L')
            {
                if (!ReadSvgNumber(cursor, a) || !ReadSvgNumber(cursor, b))
                {
                    ok = false;
                    break;
                }
                if (relative)
                {
                    a += currentX;
                    b += currentY;
                }
                sink->AddLine(SvgPoint(a, b, rect, viewBoxWidth, viewBoxHeight, rotationDegrees));
                currentX = a;
                currentY = b;
                hasLastCubic = false;
                hasLastQuadratic = false;
                continue;
            }
            if (upper == L'H')
            {
                if (!ReadSvgNumber(cursor, a))
                {
                    ok = false;
                    break;
                }
                if (relative)
                    a += currentX;
                sink->AddLine(SvgPoint(a, currentY, rect, viewBoxWidth, viewBoxHeight, rotationDegrees));
                currentX = a;
                hasLastCubic = false;
                hasLastQuadratic = false;
                continue;
            }
            if (upper == L'V')
            {
                if (!ReadSvgNumber(cursor, b))
                {
                    ok = false;
                    break;
                }
                if (relative)
                    b += currentY;
                sink->AddLine(SvgPoint(currentX, b, rect, viewBoxWidth, viewBoxHeight, rotationDegrees));
                currentY = b;
                hasLastCubic = false;
                hasLastQuadratic = false;
                continue;
            }
            if (upper == L'C')
            {
                if (!ReadSvgNumber(cursor, a) || !ReadSvgNumber(cursor, b) || !ReadSvgNumber(cursor, c) ||
                    !ReadSvgNumber(cursor, d) || !ReadSvgNumber(cursor, e) || !ReadSvgNumber(cursor, f))
                {
                    ok = false;
                    break;
                }
                if (relative)
                {
                    a += currentX;
                    b += currentY;
                    c += currentX;
                    d += currentY;
                    e += currentX;
                    f += currentY;
                }
                D2D1_BEZIER_SEGMENT seg{SvgPoint(a, b, rect, viewBoxWidth, viewBoxHeight, rotationDegrees),
                                        SvgPoint(c, d, rect, viewBoxWidth, viewBoxHeight, rotationDegrees),
                                        SvgPoint(e, f, rect, viewBoxWidth, viewBoxHeight, rotationDegrees)};
                sink->AddBezier(seg);
                lastCubicX = c;
                lastCubicY = d;
                hasLastCubic = true;
                hasLastQuadratic = false;
                currentX = e;
                currentY = f;
                continue;
            }
            if (upper == L'S')
            {
                if (!ReadSvgNumber(cursor, c) || !ReadSvgNumber(cursor, d) || !ReadSvgNumber(cursor, e) ||
                    !ReadSvgNumber(cursor, f))
                {
                    ok = false;
                    break;
                }
                if (relative)
                {
                    c += currentX;
                    d += currentY;
                    e += currentX;
                    f += currentY;
                }
                a = hasLastCubic ? currentX * 2.0f - lastCubicX : currentX;
                b = hasLastCubic ? currentY * 2.0f - lastCubicY : currentY;
                D2D1_BEZIER_SEGMENT seg{SvgPoint(a, b, rect, viewBoxWidth, viewBoxHeight, rotationDegrees),
                                        SvgPoint(c, d, rect, viewBoxWidth, viewBoxHeight, rotationDegrees),
                                        SvgPoint(e, f, rect, viewBoxWidth, viewBoxHeight, rotationDegrees)};
                sink->AddBezier(seg);
                lastCubicX = c;
                lastCubicY = d;
                hasLastCubic = true;
                hasLastQuadratic = false;
                currentX = e;
                currentY = f;
                continue;
            }
            if (upper == L'Q')
            {
                if (!ReadSvgNumber(cursor, a) || !ReadSvgNumber(cursor, b) || !ReadSvgNumber(cursor, c) ||
                    !ReadSvgNumber(cursor, d))
                {
                    ok = false;
                    break;
                }
                if (relative)
                {
                    a += currentX;
                    b += currentY;
                    c += currentX;
                    d += currentY;
                }
                D2D1_QUADRATIC_BEZIER_SEGMENT seg{SvgPoint(a, b, rect, viewBoxWidth, viewBoxHeight, rotationDegrees),
                                                  SvgPoint(c, d, rect, viewBoxWidth, viewBoxHeight, rotationDegrees)};
                sink->AddQuadraticBezier(seg);
                lastQuadraticX = a;
                lastQuadraticY = b;
                hasLastQuadratic = true;
                hasLastCubic = false;
                currentX = c;
                currentY = d;
                continue;
            }
            if (upper == L'T')
            {
                if (!ReadSvgNumber(cursor, c) || !ReadSvgNumber(cursor, d))
                {
                    ok = false;
                    break;
                }
                if (relative)
                {
                    c += currentX;
                    d += currentY;
                }
                a = hasLastQuadratic ? currentX * 2.0f - lastQuadraticX : currentX;
                b = hasLastQuadratic ? currentY * 2.0f - lastQuadraticY : currentY;
                D2D1_QUADRATIC_BEZIER_SEGMENT seg{SvgPoint(a, b, rect, viewBoxWidth, viewBoxHeight, rotationDegrees),
                                                  SvgPoint(c, d, rect, viewBoxWidth, viewBoxHeight, rotationDegrees)};
                sink->AddQuadraticBezier(seg);
                lastQuadraticX = a;
                lastQuadraticY = b;
                hasLastQuadratic = true;
                hasLastCubic = false;
                currentX = c;
                currentY = d;
                continue;
            }
            if (upper == L'A')
            {
                float rx = 0.0f, ry = 0.0f, axisRotation = 0.0f, largeArc = 0.0f, sweep = 0.0f, x = 0.0f, y = 0.0f;
                if (!ReadSvgNumber(cursor, rx) || !ReadSvgNumber(cursor, ry) || !ReadSvgNumber(cursor, axisRotation) ||
                    !ReadSvgNumber(cursor, largeArc) || !ReadSvgNumber(cursor, sweep) || !ReadSvgNumber(cursor, x) ||
                    !ReadSvgNumber(cursor, y))
                {
                    ok = false;
                    break;
                }
                if (relative)
                {
                    x += currentX;
                    y += currentY;
                }
                if (rx <= 0.0f || ry <= 0.0f)
                    sink->AddLine(SvgPoint(x, y, rect, viewBoxWidth, viewBoxHeight, rotationDegrees));
                else
                {
                    const float scale = SvgUniformScale(rect, viewBoxWidth, viewBoxHeight);
                    D2D1_ARC_SEGMENT arc{};
                    arc.point = SvgPoint(x, y, rect, viewBoxWidth, viewBoxHeight, rotationDegrees);
                    arc.size = D2D1::SizeF(fabsf(rx) * scale, fabsf(ry) * scale);
                    arc.rotationAngle = axisRotation + rotationDegrees;
                    arc.sweepDirection =
                        sweep != 0.0f ? D2D1_SWEEP_DIRECTION_CLOCKWISE : D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE;
                    arc.arcSize = largeArc != 0.0f ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL;
                    sink->AddArc(arc);
                }
                currentX = x;
                currentY = y;
                hasLastCubic = false;
                hasLastQuadratic = false;
                continue;
            }
            ok = false;
            break;
        }

        if (figureOpen)
            sink->EndFigure(D2D1_FIGURE_END_OPEN);
        const HRESULT closeHr = sink->Close();
        sink->Release();
        if (!ok || FAILED(closeHr))
        {
            geometry->Release();
            return nullptr;
        }

        return geometry;
    }

    ID2D1Geometry* RenderContext::CreateRoundedGeometry(const Rect& rect, float radius) const
    {
        if (!m_target || rect.width <= 0.0f || rect.height <= 0.0f)
            return nullptr;
        ID2D1Factory* factory = nullptr;
        m_target->GetFactory(&factory);
        if (!factory)
            return nullptr;
        ID2D1RoundedRectangleGeometry* geometry = nullptr;
        const float r = LKT::Max(0.0f, LKT::Min(radius, LKT::Min(rect.width, rect.height) * 0.5f));
        factory->CreateRoundedRectangleGeometry(D2D1::RoundedRect(NativeRect(rect), r, r), &geometry);
        factory->Release();
        return geometry;
    }

    void RenderContext::FillGeometry(ID2D1Geometry* geometry, const Rect& brushBounds, const Color& color)
    {
        SolidColorBrush brush(color);
        FillGeometry(geometry, brushBounds, brush);
    }

    void RenderContext::FillGeometry(ID2D1Geometry* geometry, const Rect& brushBounds, const Brush& brush)
    {
        if (!m_target || !geometry)
            return;
        ID2D1Brush* nativeBrush = brush.CreateNativeBrush(m_target, brushBounds);
        if (!nativeBrush)
            return;
        m_target->FillGeometry(geometry, nativeBrush);
        nativeBrush->Release();
    }

    void RenderContext::DrawGeometry(ID2D1Geometry* geometry,
                                     const Color& color,
                                     float strokeWidth,
                                     StrokeStyle strokeStyle)
    {
        if (!m_target || !geometry || color.a <= 0.0f || strokeWidth <= 0.0f)
            return;
        ID2D1SolidColorBrush* brush = nullptr;
        if (FAILED(m_target->CreateSolidColorBrush(NativeColor(color), &brush)) || !brush)
            return;
        ID2D1StrokeStyle* nativeStroke = CreateNativeStrokeStyle(m_target, strokeStyle);
        m_target->DrawGeometry(geometry, brush, strokeWidth, nativeStroke);
        if (nativeStroke)
            nativeStroke->Release();
        brush->Release();
    }

    bool RenderContext::GeometryContainsPoint(ID2D1Geometry* geometry, Point point) const noexcept
    {
        if (!geometry)
            return false;
        BOOL contains = FALSE;
        return SUCCEEDED(geometry->FillContainsPoint(D2D1::Point2F(point.x, point.y), nullptr, &contains)) &&
               contains != FALSE;
    }

    bool RenderContext::DrawSvgPath(const wchar_t* pathData,
                                    const Rect& rect,
                                    float viewBoxWidth,
                                    float viewBoxHeight,
                                    const Color& color,
                                    float strokeWidth,
                                    bool filled,
                                    float rotationDegrees)
    {
        if (!m_target || color.a <= 0.0f)
            return false;
        ID2D1PathGeometry* geometry =
            CreateSvgPathGeometry(pathData, rect, viewBoxWidth, viewBoxHeight, filled, rotationDegrees);
        if (!geometry)
            return false;
        if (filled)
            FillGeometry(geometry, rect, color);
        if (!filled || strokeWidth > 0.0f)
            DrawGeometry(geometry, color, LKT::Max(0.1f, strokeWidth), StrokeStyle::Solid);
        geometry->Release();
        return true;
    }

    void RenderContext::DrawBorderBeam(const Rect& rect,
                                       float radius,
                                       const Color& color,
                                       const Color& tailColor,
                                       float lineWidth,
                                       float beamLength,
                                       float progress)
    {
        if (!m_target || rect.width <= 0.0f || rect.height <= 0.0f || lineWidth <= 0.0f || beamLength <= 0.0f)
            return;

        const float r = LKT::Min(LKT::Max(0.0f, radius), LKT::Min(rect.width, rect.height) * 0.5f);
        const float straightW = LKT::Max(0.0f, rect.width - r * 2.0f);
        const float straightH = LKT::Max(0.0f, rect.height - r * 2.0f);
        const float arc = 3.14159265358979323846f * 0.5f * r;
        const float perimeter = straightW * 2.0f + straightH * 2.0f + arc * 4.0f;
        if (perimeter <= 0.01f)
            return;

        progress -= floorf(progress);
        const float head = progress * perimeter;
        const float length = LKT::Min(beamLength, perimeter * 0.92f);
        const int segments = 36;
        const float step = length / static_cast<float>(segments);
        for (int i = 0; i < segments; ++i)
        {
            const float t0 = static_cast<float>(i) / static_cast<float>(segments);
            const float t1 = static_cast<float>(i + 1) / static_cast<float>(segments);
            const float d0 = head - length + step * static_cast<float>(i);
            const float d1 = head - length + step * static_cast<float>(i + 1);
            const float mix = (t0 + t1) * 0.5f;
            Color c{tailColor.r + (color.r - tailColor.r) * mix,
                    tailColor.g + (color.g - tailColor.g) * mix,
                    tailColor.b + (color.b - tailColor.b) * mix,
                    tailColor.a + (color.a - tailColor.a) * mix};
            DrawLine(RoundedRectPointAt(rect, r, d0, perimeter),
                     RoundedRectPointAt(rect, r, d1, perimeter),
                     c,
                     lineWidth,
                     StrokeStyle::Solid);
        }
    }

    void RenderContext::DrawText(const LKT::String& text,
                                 const Rect& rect,
                                 float fontSize,
                                 const Color& color,
                                 DWRITE_TEXT_ALIGNMENT alignment,
                                 DWRITE_PARAGRAPH_ALIGNMENT paragraphAlignment)
    {
        DrawTextEx(text, rect, fontSize, color, false, alignment, paragraphAlignment);
    }

    void RenderContext::DrawTextEx(const LKT::String& text,
                                   const Rect& rect,
                                   float fontSize,
                                   const Color& color,
                                   bool wrap,
                                   DWRITE_TEXT_ALIGNMENT alignment,
                                   DWRITE_PARAGRAPH_ALIGNMENT paragraphAlignment)
    {
        if (!m_target || !m_dwriteFactory || text.IsEmpty() || color.a <= 0.0f)
            return;
        IDWriteTextFormat* format = CreateFormat(m_dwriteFactory, fontSize, alignment, paragraphAlignment, wrap);
        if (!format)
            return;
        ID2D1SolidColorBrush* brush = nullptr;
        if (SUCCEEDED(m_target->CreateSolidColorBrush(NativeColor(color), &brush)))
        {
            m_target->DrawTextW(text.CStr(),
                                static_cast<UINT32>(text.Length()),
                                format,
                                NativeRect(rect),
                                brush,
                                D2D1_DRAW_TEXT_OPTIONS_CLIP);
            brush->Release();
        }
        format->Release();
    }

    Size RenderContext::MeasureText(
        const LKT::String& text, float fontSize, float maxWidth, float maxHeight, bool wrap) const
    {
        if (!m_dwriteFactory || text.IsEmpty())
            return {};
        IDWriteTextLayout* layout = CreateLayout(m_dwriteFactory, text, fontSize, maxWidth, maxHeight, wrap);
        Size result{};
        if (layout)
        {
            DWRITE_TEXT_METRICS metrics{};
            if (SUCCEEDED(layout->GetMetrics(&metrics)))
                result = {metrics.widthIncludingTrailingWhitespace, metrics.height};
            layout->Release();
        }
        return result;
    }

    bool RenderContext::HitTestTextPoint(const LKT::String& text,
                                         float fontSize,
                                         const Rect& rect,
                                         Point point,
                                         bool wrap,
                                         LKT::usize& textPosition,
                                         bool& trailing) const
    {
        textPosition = 0;
        trailing = false;
        if (!m_dwriteFactory)
            return false;
        IDWriteTextLayout* layout = CreateLayout(m_dwriteFactory, text, fontSize, rect.width, rect.height, wrap);
        if (!layout)
            return false;
        BOOL inside = FALSE;
        BOOL nativeTrailing = FALSE;
        DWRITE_HIT_TEST_METRICS metrics{};
        const HRESULT hr = layout->HitTestPoint(point.x - rect.x, point.y - rect.y, &nativeTrailing, &inside, &metrics);
        if (SUCCEEDED(hr))
        {
            textPosition = static_cast<LKT::usize>(metrics.textPosition);
            trailing = nativeTrailing != FALSE;
            if (trailing)
                textPosition = LKT::Min(text.Length(), textPosition + static_cast<LKT::usize>(metrics.length));
        }
        layout->Release();
        return SUCCEEDED(hr);
    }

    bool RenderContext::HitTestTextPosition(const LKT::String& text,
                                            float fontSize,
                                            const Rect& rect,
                                            LKT::usize textPosition,
                                            bool trailing,
                                            bool wrap,
                                            Rect& caretRect) const
    {
        caretRect = {};
        if (!m_dwriteFactory)
            return false;
        IDWriteTextLayout* layout = CreateLayout(m_dwriteFactory, text, fontSize, rect.width, rect.height, wrap);
        if (!layout)
            return false;
        FLOAT x = 0.0f;
        FLOAT y = 0.0f;
        DWRITE_HIT_TEST_METRICS metrics{};
        const UINT32 position = static_cast<UINT32>(LKT::Min(text.Length(), textPosition));
        const HRESULT hr = layout->HitTestTextPosition(position, trailing ? TRUE : FALSE, &x, &y, &metrics);
        if (SUCCEEDED(hr))
            caretRect = {rect.x + x, rect.y + y, 1.2f, LKT::Max(fontSize * 1.25f, metrics.height)};
        layout->Release();
        return SUCCEEDED(hr);
    }

    void RenderContext::DrawTextSelection(const LKT::String& text,
                                          float fontSize,
                                          const Rect& rect,
                                          LKT::usize selectionStart,
                                          LKT::usize selectionLength,
                                          bool wrap,
                                          const Color& color)
    {
        if (!m_target || !m_dwriteFactory || selectionLength == 0 || selectionStart >= text.Length())
            return;
        selectionLength = LKT::Min(selectionLength, text.Length() - selectionStart);
        IDWriteTextLayout* layout = CreateLayout(m_dwriteFactory, text, fontSize, rect.width, rect.height, wrap);
        if (!layout)
            return;
        UINT32 count = 0;
        layout->HitTestTextRange(
            static_cast<UINT32>(selectionStart), static_cast<UINT32>(selectionLength), 0.0f, 0.0f, nullptr, 0, &count);
        if (count > 0)
        {
            DWRITE_HIT_TEST_METRICS* metrics = new DWRITE_HIT_TEST_METRICS[count];
            if (SUCCEEDED(layout->HitTestTextRange(static_cast<UINT32>(selectionStart),
                                                   static_cast<UINT32>(selectionLength),
                                                   0.0f,
                                                   0.0f,
                                                   metrics,
                                                   count,
                                                   &count)))
            {
                for (UINT32 i = 0; i < count; ++i)
                {
                    Rect highlight{
                        rect.x + metrics[i].left, rect.y + metrics[i].top, metrics[i].width, metrics[i].height};
                    FillRectangle(highlight, color);
                }
            }
            delete[] metrics;
        }
        layout->Release();
    }

    void RenderContext::PushClip(const Rect& rect)
    {
        if (!m_target)
            return;
        m_target->PushAxisAlignedClip(NativeRect(rect), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        PushCullBounds(rect);
    }

    void RenderContext::PopClip()
    {
        if (!m_target)
            return;
        m_target->PopAxisAlignedClip();
        PopCullBounds();
    }

    void RenderContext::PushRoundedClip(const Rect& rect, float radius)
    {
        if (!m_target)
            return;
        RoundedClipState* state = new RoundedClipState();
        if (!state)
            return;

        if (radius <= 0.01f)
        {
            m_target->PushAxisAlignedClip(NativeRect(rect), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            state->axisAligned = true;
            if (!m_roundedClipStates.Add(state))
            {
                m_target->PopAxisAlignedClip();
                delete state;
            }
            else
                PushCullBounds(rect);
            return;
        }

        ID2D1Factory* factory = nullptr;
        m_target->GetFactory(&factory);
        ID2D1RoundedRectangleGeometry* geometry = nullptr;
        if (factory)
        {
            const float r = LKT::Max(0.0f, LKT::Min(radius, LKT::Min(rect.width, rect.height) * 0.5f));
            factory->CreateRoundedRectangleGeometry(D2D1::RoundedRect(NativeRect(rect), r, r), &geometry);
            factory->Release();
        }

        ID2D1Layer* layer = nullptr;
        if (!geometry || FAILED(m_target->CreateLayer(nullptr, &layer)) || !layer)
        {
            if (geometry)
                geometry->Release();
            m_target->PushAxisAlignedClip(NativeRect(rect), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            state->axisAligned = true;
            if (!m_roundedClipStates.Add(state))
            {
                m_target->PopAxisAlignedClip();
                delete state;
            }
            else
                PushCullBounds(rect);
            return;
        }

        D2D1_LAYER_PARAMETERS parameters = D2D1::LayerParameters(
            NativeRect(rect), geometry, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE, D2D1::Matrix3x2F::Identity(), 1.0f);
        m_target->PushLayer(parameters, layer);
        state->layer = layer;
        state->geometry = geometry;
        if (!m_roundedClipStates.Add(state))
        {
            m_target->PopLayer();
            geometry->Release();
            layer->Release();
            delete state;
        }
        else
            PushCullBounds(rect);
    }

    void RenderContext::PopRoundedClip()
    {
        if (!m_target || m_roundedClipStates.IsEmpty())
            return;
        const LKT::usize index = m_roundedClipStates.Count() - 1;
        RoundedClipState* state = static_cast<RoundedClipState*>(m_roundedClipStates.At(index));
        m_roundedClipStates.RemoveAt(index);
        if (!state)
            return;
        if (state->axisAligned)
            m_target->PopAxisAlignedClip();
        else
        {
            m_target->PopLayer();
            if (state->geometry)
                state->geometry->Release();
            if (state->layer)
                state->layer->Release();
        }
        delete state;
        PopCullBounds();
    }

    void RenderContext::PushGeometryClip(ID2D1Geometry* geometry, const Rect& contentBounds)
    {
        if (!m_target || !geometry)
            return;
        RoundedClipState* state = new RoundedClipState();
        if (!state)
            return;
        ID2D1Layer* layer = nullptr;
        if (FAILED(m_target->CreateLayer(nullptr, &layer)) || !layer)
        {
            delete state;
            m_target->PushAxisAlignedClip(NativeRect(contentBounds), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            state = new RoundedClipState();
            if (!state)
            {
                m_target->PopAxisAlignedClip();
                return;
            }
            state->axisAligned = true;
            if (!m_roundedClipStates.Add(state))
            {
                m_target->PopAxisAlignedClip();
                delete state;
            }
            else
                PushCullBounds(contentBounds);
            return;
        }
        geometry->AddRef();
        D2D1_LAYER_PARAMETERS parameters = D2D1::LayerParameters(
            NativeRect(contentBounds), geometry, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE, D2D1::Matrix3x2F::Identity(), 1.0f);
        m_target->PushLayer(parameters, layer);
        state->layer = layer;
        state->geometry = geometry;
        if (!m_roundedClipStates.Add(state))
        {
            m_target->PopLayer();
            geometry->Release();
            layer->Release();
            delete state;
        }
        else
            PushCullBounds(contentBounds);
    }

    void RenderContext::PopGeometryClip()
    {
        PopRoundedClip();
    }

    void RenderContext::PushTransform(const D2D1_MATRIX_3X2_F& transform)
    {
        if (!m_target)
            return;
        D2D1_MATRIX_3X2_F* previous = new D2D1_MATRIX_3X2_F();
        if (!previous)
            return;
        m_target->GetTransform(previous);
        // Direct2D composes M * N as "apply M, then N". A pushed local
        // transform must therefore precede the already-active parent transform.
        D2D1_MATRIX_3X2_F combined{};
        combined._11 = transform._11 * previous->_11 + transform._12 * previous->_21;
        combined._12 = transform._11 * previous->_12 + transform._12 * previous->_22;
        combined._21 = transform._21 * previous->_11 + transform._22 * previous->_21;
        combined._22 = transform._21 * previous->_12 + transform._22 * previous->_22;
        combined._31 = transform._31 * previous->_11 + transform._32 * previous->_21 + previous->_31;
        combined._32 = transform._31 * previous->_12 + transform._32 * previous->_22 + previous->_32;
        m_target->SetTransform(combined);
        if (!m_transformStates.Add(previous))
        {
            m_target->SetTransform(*previous);
            delete previous;
        }
    }

    void RenderContext::PopTransform()
    {
        if (!m_target || m_transformStates.IsEmpty())
            return;
        const LKT::usize index = m_transformStates.Count() - 1;
        D2D1_MATRIX_3X2_F* previous = static_cast<D2D1_MATRIX_3X2_F*>(m_transformStates.At(index));
        m_transformStates.RemoveAt(index);
        if (previous)
        {
            m_target->SetTransform(*previous);
            delete previous;
        }
    }

    void RenderContext::PushOpacity(const Rect& rect, float opacity)
    {
        if (!m_target || opacity >= 0.999f)
        {
            m_opacityLayers.Add(nullptr);
            return;
        }
        ID2D1Layer* layer = nullptr;
        if (FAILED(m_target->CreateLayer(nullptr, &layer)) || !layer)
        {
            m_opacityLayers.Add(nullptr);
            return;
        }
        D2D1_LAYER_PARAMETERS params = D2D1::LayerParameters(NativeRect(rect),
                                                             nullptr,
                                                             D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                                             D2D1::Matrix3x2F::Identity(),
                                                             LKT::Clamp(opacity, 0.0f, 1.0f));
        m_target->PushLayer(params, layer);
        m_opacityLayers.Add(layer);
    }

    void RenderContext::PopOpacity()
    {
        if (m_opacityLayers.IsEmpty())
            return;
        ID2D1Layer* layer = static_cast<ID2D1Layer*>(m_opacityLayers.At(m_opacityLayers.Count() - 1));
        m_opacityLayers.RemoveAt(m_opacityLayers.Count() - 1);
        if (layer && m_target)
        {
            m_target->PopLayer();
            layer->Release();
        }
    }
}

namespace LUI
{
    TextFlowMetrics RenderContext::MeasureTextFlow(
        const LKT::String& text, float fontSize, float maxWidth, bool wrap) const
    {
        TextFlowMetrics result{};
        if (!m_dwriteFactory || maxWidth <= 0.0f)
            return result;
        IDWriteTextLayout* layout = CreateLayout(m_dwriteFactory, text, fontSize, maxWidth, 1000000.0f, wrap);
        if (!layout)
            return result;
        DWRITE_TEXT_METRICS metrics{};
        if (SUCCEEDED(layout->GetMetrics(&metrics)))
        {
            result.size = {metrics.widthIncludingTrailingWhitespace, metrics.height};
            result.lineCount = metrics.lineCount;
            result.lastLineHeight = metrics.lineCount ? metrics.height / metrics.lineCount : fontSize * 1.45f;
            DWRITE_HIT_TEST_METRICS hit{};
            FLOAT x = 0.0f, y = 0.0f;
            if (SUCCEEDED(layout->HitTestTextPosition(static_cast<UINT32>(text.Length()), FALSE, &x, &y, &hit)))
            {
                result.trailing = {x, y};
                if (hit.height > 0.0f)
                    result.lastLineHeight = hit.height;
            }
        }
        layout->Release();
        return result;
    }
}
