#include <LumaUI/UI/GroupBox.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Text/StringUtil.h>
#include <Windows.h>
#include <wchar.h>
#include <math.h>

namespace LUI
{
    Size GroupBox::MeasureOverride(const Size& a)
    {
        Size d{120.0f, m_headerFontSize + 28.0f};
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (!child)
                continue;
            child->Measure({LKT::Max(0.0f, a.width - 24.0f), LKT::Max(0.0f, a.height - m_headerFontSize - 30.0f)});
            d.width = LKT::Max(d.width, child->DesiredSize().width + 24.0f);
            d.height = LKT::Max(d.height, child->DesiredSize().height + m_headerFontSize + 30.0f);
        }
        return {LKT::Min(a.width, d.width), LKT::Min(a.height, d.height)};
    }

    void GroupBox::ArrangeOverride(const Size&)
    {
        Rect r = Bounds();
        r.x += 12.0f;
        r.y += m_headerFontSize + 14.0f;
        r.width = LKT::Max(0.0f, r.width - 24.0f);
        r.height = LKT::Max(0.0f, r.height - m_headerFontSize - 26.0f);
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child)
                child->Arrange(r);
        }
    }

    void GroupBox::OnRender(RenderContext& c)
    {
        Rect frame = Bounds();
        frame.y += m_headerFontSize * 0.5f;
        frame.height -= m_headerFontSize * 0.5f;
        const Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));

        // The title interrupts the top border. Draw the same rounded frame through
        // three non-overlapping clip regions instead of drawing a line behind text.
        const float headerLeft = Bounds().x + 14.0f;
        const float maxHeaderWidth = LKT::Max(0.0f, Bounds().width - 28.0f);
        const Size measured =
            c.MeasureText(m_header, m_headerFontSize, maxHeaderWidth, m_headerFontSize + 10.0f, false);
        const float textWidth = LKT::Min(maxHeaderWidth, measured.width);
        const float gapLeft = LKT::Max(frame.x + 8.0f, headerLeft - 5.0f);
        const float gapRight = LKT::Min(frame.x + frame.width - 8.0f, headerLeft + textWidth + 5.0f);

        if (!m_header.IsEmpty() && gapRight > gapLeft)
        {
            Rect leftClip{
                frame.x - 2.0f, frame.y - 2.0f, LKT::Max(0.0f, gapLeft - frame.x + 2.0f), frame.height + 4.0f};
            c.PushClip(leftClip);
            c.DrawRoundedRectangle(frame, 8.0f, border, 1.0f);
            c.PopClip();

            Rect rightClip{
                gapRight, frame.y - 2.0f, LKT::Max(0.0f, frame.x + frame.width - gapRight + 2.0f), frame.height + 4.0f};
            c.PushClip(rightClip);
            c.DrawRoundedRectangle(frame, 8.0f, border, 1.0f);
            c.PopClip();

            // Restore the center part of the side/bottom frame while keeping the
            // top-border row excluded from the title gap.
            Rect lowerClip{gapLeft, frame.y + 1.5f, gapRight - gapLeft, LKT::Max(0.0f, frame.height + 0.5f)};
            c.PushClip(lowerClip);
            c.DrawRoundedRectangle(frame, 8.0f, border, 1.0f);
            c.PopClip();
        }
        else
        {
            c.DrawRoundedRectangle(frame, 8.0f, border, 1.0f);
        }

        // DirectWrite's glyph box sits slightly lower than the geometric top edge.
        // Lift the title a little so its visual center aligns with the interrupted
        // top border instead of looking sunken inside the GroupBox.
        const float headerOffsetY = -2.0f;
        Rect header{headerLeft, Bounds().y + headerOffsetY, maxHeaderWidth, m_headerFontSize + 10.0f};
        c.DrawText(m_header,
                   header,
                   m_headerFontSize,
                   ResolveThemeColor(ThemeColorRole::Text, Color::FromRgb(226, 232, 240)),
                   DWRITE_TEXT_ALIGNMENT_LEADING,
                   DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child && !ChildFullyOccludedByLaterSibling(i))
                child->Render(c);
        }
    }
}
