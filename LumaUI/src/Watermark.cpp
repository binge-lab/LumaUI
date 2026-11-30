#include <LumaUI/UI/Watermark.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaKit/Core/Utility.h>
#include <d2d1helper.h>

namespace LUI
{
    Watermark::Watermark()
    {
        SetClipToBounds(true);
    }

    Size Watermark::MeasureOverride(const Size& a)
    {
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* c = ChildAt(i);
            if (c)
                c->Measure(a);
        }
        return a;
    }

    void Watermark::ArrangeOverride(const Size&)
    {
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* c = ChildAt(i);
            if (c)
                c->Arrange(Bounds());
        }
    }

    void Watermark::OnRender(RenderContext& c)
    {
        if (BackBrush())
            c.FillRectangle(Bounds(), *BackBrush());
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child && !ChildFullyOccludedByLaterSibling(i))
                child->Render(c);
        }
        if (m_content.IsEmpty())
            return;
        ID2D1RenderTarget* rt = c.NativeTarget();
        if (!rt)
            return;
        D2D1_MATRIX_3X2_F old{};
        rt->GetTransform(&old);
        Color color = m_colorExplicit ? m_color : ResolveThemeColor(ThemeColorRole::MutedText, m_color);
        if (!m_colorExplicit)
            color.a *= 0.22f;
        const Size text = c.MeasureText(m_content, m_fontSize);
        const float cellW = LKT::Max(text.width + 20.0f, m_gapX), cellH = LKT::Max(text.height + 20.0f, m_gapY);
        for (float y = Bounds().y + m_offsetY - cellH; y < Bounds().y + Bounds().height + cellH; y += cellH)
            for (float x = Bounds().x + m_offsetX - cellW; x < Bounds().x + Bounds().width + cellW; x += cellW)
            {
                const float cx = x + cellW * 0.5f, cy = y + cellH * 0.5f;
                rt->SetTransform(D2D1::Matrix3x2F::Rotation(m_rotate, D2D1::Point2F(cx, cy)) * old);
                Rect tr{x, y, cellW, cellH};
                c.DrawText(
                    m_content, tr, m_fontSize, color, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            }
        rt->SetTransform(old);
    }
}
